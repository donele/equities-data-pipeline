#include <jl_tickData/Nbbo.h>
#include <jl_lib.h>
#include <jl_tickData/Tob2Nbbo.h>
#include <jl_tickData/Trade2Nbbo.h>
#include <vector>
#include <algorithm>
#include <string>
using namespace std;

Nbbo::Nbbo(string market, vector<string> books)
:idate_(0),
nDiv_(1),
write_trade_(false),
market_(market),
longTicker_(mto::longTicker(market)),
books_(books),
ticker_(""),
nbbo_dir_(""),
tob_dir_("")
{
	if( "US" == market_ )
	{
		for( vector<string>::iterator it = books_.begin(); it != books_.end(); ++it )
		{
			string book = *it;
			if( "UP" == book || "UQ" == book || "UN" == book || "UC" == book || "UD" == book )
				mBookLotsize_[book] = 1;
			else
				mBookLotsize_[book] = 100;
		}
	}
	else
	{
		write_trade_ = true;

		for( vector<string>::iterator it = books_.begin(); it != books_.end(); ++it )
		{
			string book = *it;
			mBookLotsize_[book] = 1;
		}
	}
}

void Nbbo::force(string book)
{
	books_forced_.insert(book);
	return;
}

void Nbbo::nbbo_dir(string nbbo_dir)
{
	nbbo_dir_ = xpf(nbbo_dir);
	return;
}

void Nbbo::tob_dir(string tob_dir)
{
	tob_dir_ = xpf(tob_dir);
	return;
}

void Nbbo::ticker(string ticker)
{
	ticker_ = ticker;
	return;
}

void Nbbo::nDiv(int n)
{
	nDiv_ = n;
	return;
}

void Nbbo::run(int d1, int d2)
{
	cout << "Creating NBBO for market " << market_ << " from the books ";
	copy( books_.begin(), books_.end(), ostream_iterator<string>(cout, " "));
	cout << endl;

	vtsQuote_ = vector<TickStorage<QuoteInfo> >(nDiv_);
	if( write_trade_ )
		vtsTrade_ = vector<TickStorage<TradeInfo> >(nDiv_);
	Exchange* ex = GEX::Instance()->get(market_);

	// Loop from day d1 to day d2.
	QuoteTime today(d1, 040000, mto::tz(market_));
	int idate = (int)ex->NextOpen(today).Date();
	for(; idate <= d2; idate = (int)ex->NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		cout << "idate " << idate << "\n";
		idate_ = idate;

		beginDayQuote(idate);
		loopTickersQuote();
		writeQuote();

		if( write_trade_ )
		{
			beginDayTrade(idate);
			loopTickersTrade();
			writeTrade();
		}
	}
	return;
}

void Nbbo::set_dir(string book, string dir)
{
	mDir_[book] = xpf(dir);
	return;
}

void Nbbo::beginDayQuote(int idate)
{
	// Create TickAccessMulti and TickSeries for each market.
	mTaTsQuote_.clear();
	for( vector<string>::iterator it = books_.begin(); it != books_.end(); ++it )
	{
		string book = *it;
		if( books_forced_.count(book) || !isECN(book) || mto::dataOK(book, idate) )
		{
			TickAccessMulti<QuoteInfo> ta;
			pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > p(ta, TickSeries<QuoteInfo>());

			mTaTsQuote_[book] = p;
			add_bindir( mTaTsQuote_[book].first, book );
		}
		else
		{
			cout << "book " << book << " is bad on " << idate << "\n";
		}
	}

	return;
}

void Nbbo::beginDayTrade(int idate)
{
	// Create TickAccessMulti and TickSeries for each market.
	mTaTsTrade_.clear();
	for( vector<string>::iterator it = books_.begin(); it != books_.end(); ++it )
	{
		string book = *it;
		if( books_forced_.count(book) || !isECN(book) || mto::dataOK(book, idate) )
		{
			TickAccessMulti<TradeInfo> ta;
			pair<TickAccessMulti<TradeInfo>, TickSeries<TradeInfo> > p(ta, TickSeries<TradeInfo>());

			mTaTsTrade_[book] = p;
			add_bindir( mTaTsTrade_[book].first, book );
		}
	}

	return;
}

void Nbbo::loopTickersQuote()
{
	// Get the list of the tickers.
	set<string> tickers = get_tickers_quote();

	std::map<unsigned char, int> exchCnt;
	InputCounter ic("#tickers: ");
	// Loop over the tickers to calculate NBBO.
	for( set<string>::iterator itt = tickers.begin(); itt != tickers.end(); ++itt )
	{
		string ticker = *itt;

		// Get the tick serieses from the markets.
		map<string, vector<QuoteInfo> > mvq;
		map<string, pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > >::iterator itm;
		for( itm = mTaTsQuote_.begin(); itm != mTaTsQuote_.end(); ++itm )
		{
			TickAccessMulti<QuoteInfo>& ta = itm->second.first;
			TickSeries<QuoteInfo>& ts = itm->second.second;
			ta.GetTickSeries( ticker, idate_, &ts );
			int nTicks = ts.NTicks();
			if( nTicks > 0 )
			{
				string book = itm->first;

				int lotSize = 1;
				if( "US" == market_ )
					mBookLotsize_[book];

				vector<QuoteInfo>& vq = mvq[book];
				QuoteInfo quote;
				ts.StartRead();
				for( int u=0; u<nTicks; ++u )
				{
					ts.Read(&quote);
					if( quote.msecs > 0 )
					{
						if( lotSize > 1 )
						{
							quote.bidSize *= lotSize;
							quote.askSize *= lotSize;
						}
						vq.push_back(quote);
					}
				}
			}
		}

		// Calculate the NBBO.
		TickSeries<QuoteInfo> tsOut;
		get_nbbo(tsOut, mvq);

		// Stat
		{
			int nticks= tsOut.NTicks();
			if( nticks > 0 )
			{
				QuoteInfo quote;
				tsOut.StartRead();
				for( int i=0; i<nticks; ++i )
				{
					tsOut.Read(&quote);
					++exchCnt[quote.askEx];
					++exchCnt[quote.bidEx];
				}
			}
		}


		int iDiv = get_iDiv(ticker);
		if( iDiv > 0 )
		{
			string tickerForTickdata = mto::compTicker(ticker, market_, idate_); // Follow the tickdata convention in the logged data.
			vtsQuote_[iDiv-1].Import(tickerForTickdata, tsOut);
		}
		++ic;
	}

	double totalCnt = 0;
	for( map<unsigned char, int>::iterator it = exchCnt.begin(); it != exchCnt.end(); ++it )
		totalCnt += it->second;

	printf("NBBO Summary:\n");
	printf("%8s %9s\n", "exchange", "count");
	for( map<unsigned char, int>::iterator it = exchCnt.begin(); it != exchCnt.end(); ++it )
	{
		double rat = (totalCnt > 0)? it->second / totalCnt * 100: 0;
		printf("%8c %9d %5.2f%%\n", it->first, it->second, rat);
	}

	return;
}

set<string> Nbbo::get_tickers_quote()
{
	set<string> tickers;
	string region = mto::region(market_);

	if( !ticker_.empty() )
		tickers.insert(ticker_);
	else if( region == "C" || region == "U" ) // Read the tickers from all the sources.
	{
		map<string, pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > >::iterator itm;
		for( itm = mTaTsQuote_.begin(); itm != mTaTsQuote_.end(); ++itm )
		{
			vector<string> names;
			itm->second.first.GetNames(idate_, &names);
			for( vector<string>::iterator itt = names.begin(); itt != names.end(); ++itt )
			{
				string ticker = *itt;
				if( !ticker.empty() )
					tickers.insert(ticker);
			}
		}
	}
	else if( region == "E" || region == "A" ) // Read the tickers from the main market.
	{
		map<string, pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > >::iterator itm;
		for( itm = mTaTsQuote_.begin(); itm != mTaTsQuote_.end(); ++itm )
		{
			string book = itm->first;
			if( book == market_ )
			{
				vector<string> names;
				itm->second.first.GetNames(idate_, &names);

				// Work with the compound ticker.
				for( vector<string>::iterator itt = names.begin(); itt != names.end(); ++itt )
				{
					string ticker = *itt;
					ticker = mto::compTicker(ticker, market_);
					if( !ticker.empty() )
						tickers.insert(ticker);
				}
			}
		}
	}
	return tickers;
}

set<string> Nbbo::get_tickers_trade()
{
	set<string> tickers;
	string region = mto::region(market_);

	if( !ticker_.empty() )
		tickers.insert(ticker_);
	else if( region == "C" || region == "U" ) // Read the tickers from all the sources.
	{
		map<string, pair<TickAccessMulti<TradeInfo>, TickSeries<TradeInfo> > >::iterator itm;
		for( itm = mTaTsTrade_.begin(); itm != mTaTsTrade_.end(); ++itm )
		{
			vector<string> names;
			itm->second.first.GetNames(idate_, &names);
			for( vector<string>::iterator itt = names.begin(); itt != names.end(); ++itt )
			{
				string ticker = *itt;
				if( !ticker.empty() )
					tickers.insert(ticker);
			}
		}
	}
	else if( region == "E" || region == "A" ) // Read the tickers from the main market.
	{
		map<string, pair<TickAccessMulti<TradeInfo>, TickSeries<TradeInfo> > >::iterator itm;
		for( itm = mTaTsTrade_.begin(); itm != mTaTsTrade_.end(); ++itm )
		{
			string book = itm->first;
			if( book == market_ )
			{
				vector<string> names;
				itm->second.first.GetNames(idate_, &names);

				// Work with the compound ticker.
				for( vector<string>::iterator itt = names.begin(); itt != names.end(); ++itt )
				{
					string ticker = *itt;
					ticker = mto::compTicker(ticker, market_);
					if( !ticker.empty() )
						tickers.insert(ticker);
				}
			}
		}
	}
	return tickers;
}

void Nbbo::loopTickersTrade()
{
	/*
	// Get the list of the tickers.
	set<string> tickers;
	if( !ticker_.empty() )
		tickers.insert(ticker_);
	else
	{
		map<string, pair<TickAccessMulti<TradeInfo>, TickSeries<TradeInfo> > >::iterator itm;
		for( itm = mTaTsTrade_.begin(); itm != mTaTsTrade_.end(); ++itm )
		{
			vector<string> names;
			itm->second.first.GetNames(idate_, &names);
			for( vector<string>::iterator itt = names.begin(); itt != names.end(); ++itt )
			{
				string ticker = *itt;
				if( !ticker.empty() )
					tickers.insert(ticker);
			}
		}
	}
	*/
	set<string> tickers = get_tickers_trade();

	InputCounter ic("#tickers: ");
	// Loop over the tickers to calculate NBBO.
	for( set<string>::iterator itt = tickers.begin(); itt != tickers.end(); ++itt )
	{
		string ticker = *itt;

		// Get the tick serieses from the markets.
		map<string, vector<TradeInfo> > mvt;
		map<string, pair<TickAccessMulti<TradeInfo>, TickSeries<TradeInfo> > >::iterator itm;
		for( itm = mTaTsTrade_.begin(); itm != mTaTsTrade_.end(); ++itm )
		{
			TickAccessMulti<TradeInfo>& ta = itm->second.first;
			TickSeries<TradeInfo>& ts = itm->second.second;
			ta.GetTickSeries( ticker, idate_, &ts );
			int nTicks = ts.NTicks();
			if( nTicks > 0 )
			{
				string book = itm->first;

				vector<TradeInfo>& vt = mvt[book];
				TradeInfo trade;
				ts.StartRead();
				for( int u=0; u<nTicks; ++u )
				{
					ts.Read(&trade);
					if( trade.msecs > 0 )
						vt.push_back(trade);
				}
			}
		}

		// Calculate the NBBO.
		TickSeries<TradeInfo> tsOut;
		get_nbbo(tsOut, mvt);
		int iDiv = get_iDiv(ticker);
		if( iDiv > 0 )
			vtsTrade_[iDiv-1].Import(ticker, tsOut);
		++ic;
	}

	return;
}

void Nbbo::writeQuote()
{
	for( int i=1; i<=nDiv_; ++i )
	{
		char dir[200];
		if( nDiv_ == 1 )
			sprintf(dir, "%s", nbbo_dir_.c_str());
		else
			sprintf(dir, "%s\\%d", nbbo_dir_.c_str(), i);
		vtsQuote_[i-1].WriteBIN(idate_, xpf(dir), longTicker_);
		vtsQuote_[i-1].Clear();
		cout << "Wrote quotes at " << xpf(dir) << "\n";
	}
	return;
}

void Nbbo::writeTrade()
{
	for( int i=1; i<=nDiv_; ++i )
	{
		char dir[200];
		if( nDiv_ == 1 )
			sprintf(dir, "%s", nbbo_dir_.c_str());
		else
			sprintf(dir, "%s\\%d", nbbo_dir_.c_str(), i);
		vtsTrade_[i-1].WriteBIN(idate_, xpf(dir), longTicker_);
		vtsTrade_[i-1].Clear();
		cout << "Wrote trades at " << xpf(dir) << "\n";
	}
	return;
}

int Nbbo::get_iDiv(string ticker)
{
	int iDiv = 0;
	if( !ticker.empty() )
	{
		char c = ticker[0];
		int interval = ('Z' - 'A') / nDiv_;
		iDiv = min( max( (c - 'A')/interval + 1, 1), nDiv_ );
	}
	return iDiv;
}

template <class T>
void Nbbo::add_bindir(TickAccessMulti<T>& ta, string book)
{
	if( "US" == market_ )
	{
		if( "UP" == book || "UQ" == book || "UN" == book || "UC" == book || "UD" == book )
		{
			ta.AddRoot( xpf(tob_dir_ + "\\" + mto::code(book)), longTicker_);
		}
		else
		{
			vector<vector<string> > vvd;
			string cmd = (string)"select tobDirectory, tobNDQ "
				+ " from tickDataSources "
				+ " where switchDate <= " + itos(idate_)
				+ " order by switchDate desc ";
			GODBC::Instance()->get( "equityData" )->ReadTable( cmd, &vvd );

			if( !vvd.empty() )
			{
				string dir1 = vvd[0][0] + "\\" + mto::code(book);
				string dir2 = vvd[0][1] + "\\" + mto::code(book);
				ta.AddRoot(xpf(dir1), longTicker_);
				ta.AddRoot(xpf(dir2), longTicker_);
			}
		}
	}
	else if( "C" == mto::region(market_) || "E" == mto::region(market_) || "A" == mto::region(market_) )
	//{
	//	string dir = "";
	//	ta.AddRoot( tob_dir_ + "\\" + mto::code(book), longTicker_ );
	//}
	//else if( "E" == mto::region(market_) )
	{
		string dir = "";
		if( mDir_.count(book) )
			dir = mDir_[book];
		else
			dir = mto::bindir(book, idate_);
		ta.AddRoot( xpf(dir), longTicker_ );
		cout << "Adding " << book << " " << xpf(dir) << "\n";
	}

	return;
}

void Nbbo::get_nbbo(TickSeries<QuoteInfo>& ts, map<string, vector<QuoteInfo> >& mvq)
{
	// Initialize the iterators.
	Tob2Nbbo nbbo;
	for( map<string, vector<QuoteInfo> >::iterator itb = mvq.begin(); itb != mvq.end(); ++itb )
	{
		string book = itb->first;
		nbbo.add_book(book, itb->second.begin(), itb->second.end());
	}

	while( nbbo.advance() ) // Advance to the next time.
	{
		if( nbbo.update_quote() ) // If the best quote has changed,
			ts.Write( nbbo.get_quote() ); // write a new quote.
	}

	return;
}

void Nbbo::get_nbbo(TickSeries<TradeInfo>& ts, map<string, vector<TradeInfo> >& mvt)
{
	Trade2Nbbo nbbo;
	for( map<string, vector<TradeInfo> >::iterator itb = mvt.begin(); itb != mvt.end(); ++itb )
	{
		string book = itb->first;
		nbbo.add_book(book, itb->second.begin(), itb->second.end());
	}

	while( nbbo.advance() )
		ts.Write( nbbo.get_trade() );

	return;
}

