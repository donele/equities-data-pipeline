#include <jl_tickData/USnbbo.h>
#include <jl_lib/GEX.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/InputCounter.h>
#include <jl_lib/GODBC.h>
#include <jl_tickData/Tob2Nbbo.h>
#include <vector>
#include <algorithm>
#include <string>
using namespace std;

USnbbo::USnbbo(vector<string> markets)
:idate_(0),
nDiv_(1),
markets_(markets),
ticker_(""),
nbbo_dir_("\\\\smrc-nas10\\l\\tickC\\us\\book\\nbbo"),
tob_dir_("\\\\smrc-nas10\\l\\tickC\\us\\book\\tob")
{
	bookSources_.push_back("P");
	bookSources_.push_back("Q");
	bookSources_.push_back("N");
	bookSources_.push_back("C");
	bookSources_.push_back("D");
	bookSources_.push_back("J");
	bookSources_.push_back("Y");
	bookSources_.push_back("B");
	sort(bookSources_.begin(), bookSources_.end());
}

void USnbbo::nbbo_dir(string nbbo_dir)
{
	nbbo_dir_ = xpf(nbbo_dir);
	return;
}

void USnbbo::tob_dir(string tob_dir)
{
	tob_dir_ = xpf(tob_dir);
	return;
}

void USnbbo::ticker(string ticker)
{
	ticker_ = ticker;
	return;
}

void USnbbo::nDiv(int n)
{
	nDiv_ = n;
	return;
}

void USnbbo::run(int d1, int d2)
{
	vts_ = vector<TickStorage<QuoteInfo> >(nDiv_);
	Exchange* ex = GEX::Instance()->get("US");

	// Loop from day d1 to day d2.
	QuoteTime today(d1, 040000, "ET");
	int idate = (int)ex->NextOpen(today).Date();
	for(; idate <= d2; idate = (int)ex->NextOpen( QuoteTime(idate, 200000, "ET") ).Date() )
	{
		cout << idate << endl;
		idate_ = idate;
		beginDay();
		loopTickers();
		endDay();
	}

	return;
}

int USnbbo::get_iDiv(string ticker)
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

void USnbbo::beginDay()
{
	// Create TickAccessMulti and TickSeries for each market.
	mTaTs_.clear();
	for( vector<string>::iterator it = markets_.begin(); it != markets_.end(); ++it )
	{
		string market = *it;
		TickAccessMulti<QuoteInfo> ta;
		pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > p(ta, TickSeries<QuoteInfo>());

		mTaTs_[market] = p;
		add_bindir( mTaTs_[market].first, market );
	}

	return;
}

void USnbbo::loopTickers()
{
	// Get the list of the tickers.
	set<string> tickers;
	if( !ticker_.empty() )
		tickers.insert(ticker_);
	else
	{
		map<string, pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > >::iterator itm;
		for( itm = mTaTs_.begin(); itm != mTaTs_.end(); ++itm )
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

	std::map<unsigned char, int> exchCnt;
	InputCounter ic("#tickers: ");
	// Loop over the tickers to calculate NBBO.
	for( set<string>::iterator itt = tickers.begin(); itt != tickers.end(); ++itt )
	{
		string ticker = *itt;

		// Get the tick serieses from the markets.
		map<string, vector<QuoteInfo> > mvq;
		map<string, pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > >::iterator itm;
		for( itm = mTaTs_.begin(); itm != mTaTs_.end(); ++itm )
		{
			TickAccessMulti<QuoteInfo>& ta = itm->second.first;
			TickSeries<QuoteInfo>& ts = itm->second.second;
			ta.GetTickSeries( ticker, idate_, &ts );
			int nTicks = ts.NTicks();
			if( nTicks > 0 )
			{
				string market = itm->first;
				/*
				int multSize = 100;
				if( binary_search(bookSources_.begin(), bookSources_.end(), market) )
					multSize = 1;
				*/
				int multSize = 1; 
				vector<QuoteInfo>& vq = mvq[market];
				QuoteInfo quote;
				ts.StartRead();
				for( int u=0; u<nTicks; ++u )
				{
					ts.Read(&quote);
					if( quote.msecs > 0 )
					{
						if( multSize > 1 )
						{
							quote.bidSize *= multSize;
							quote.askSize *= multSize;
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
			vts_[iDiv-1].Import(ticker, tsOut);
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

void USnbbo::endDay()
{
	for( int i=1; i<=nDiv_; ++i )
	{
		char dir[200];
		if( nDiv_ == 1 )
			sprintf(dir, "%s", nbbo_dir_.c_str());
		else
			sprintf(dir, "%s\\%d", nbbo_dir_.c_str(), i);
		vts_[i-1].WriteBIN(idate_, xpf(dir));
		vts_[i-1].Clear();
	}
	return;
}

void USnbbo::add_bindir(TickAccessMulti<QuoteInfo>& ta, string market)
{
	if( "P" == market || "Q" == market || "N" == market || "C" == market || "D" == market ||
		"J" == market || "Y" == market || "B" == market )
	{
		ta.AddRoot(xpf(tob_dir_ + "\\" + market));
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
			string dir1 = vvd[0][0] + "\\" + market;
			string dir2 = vvd[0][1] + "\\" + market;
			ta.AddRoot(xpf(dir1));
			ta.AddRoot(xpf(dir2));
		}
	}

	return;
}

void USnbbo::get_nbbo(TickSeries<QuoteInfo>& ts, map<string, vector<QuoteInfo> >& mvq)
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
/*
//
// Class USnbbo::Tob2Nbbo
//

USnbbo::Tob2Nbbo::Tob2Nbbo(string ticker, int idate)
:ticker_(ticker),
idate_(idate),
msecs_(0)
{}

void USnbbo::Tob2Nbbo::add_market(string market, vqi itBegin, vqi itEnd)
{
	// Two adjacent iterators for each market.
	mIters_.insert( make_pair(market, make_pair(itEnd, itBegin)) );
	mEnds_.insert( make_pair(market, itEnd) );

	return;
}

bool USnbbo::Tob2Nbbo::advance()
{
	// Find the markets with the next Quote at the closest future.
	multimap<int, string> mTimeMarket;
	map<string, pair<vqi, vqi> >::iterator it;
	for( it = mIters_.begin(); it != mIters_.end(); ++it )
	{
		string market = it->first;
		vqi it2 = it->second.second;
		vqi itE = mEnds_[market];
		if( it2 != itE )
			mTimeMarket.insert( make_pair(it2->msecs, market) );
	}

	if( !mTimeMarket.empty() )
	{
		int msecs = mTimeMarket.begin()->first;
		multimap<int, string>::iterator itm;
		multimap<int, string>::iterator upperBound = mTimeMarket.upper_bound(msecs);

		// Advance the iterators for the markets.
		for( itm = mTimeMarket.begin(); itm != upperBound; ++itm )
		{
			string market = itm->second;
			vqi& it1 = mIters_[market].first;
			vqi& it2 = mIters_[market].second;
			it1 = it2++;
		}

		msecs_ = msecs;
		return true;
	}

	return false;
}

bool USnbbo::Tob2Nbbo::update_quote()
{
	QuoteInfo qBid;
	QuoteInfo qAsk;

	// Loop over the markets and find the best quote.
	map<string, pair<vqi, vqi> >::iterator it;
	for( it = mIters_.begin(); it != mIters_.end(); ++it )
	{
		string market = it->first;
		vqi it1 = it->second.first;
		vqi itE = mEnds_[market];
		if( it1 != itE )
		{
			QuoteInfo& tobQuote = *(it1);

			// Update bid.
			update_bid(qBid, tobQuote);

			// Update ask.
			update_ask(qAsk, tobQuote);
		}
	}

	// Combine two sides.
	QuoteInfo nbboQuote;
	nbboQuote.ask = qAsk.ask;
	nbboQuote.askEx = qAsk.askEx;
	nbboQuote.askSize= qAsk.askSize;
	nbboQuote.bid = qBid.bid;
	nbboQuote.bidEx = qBid.bidEx;
	nbboQuote.bidSize = qBid.bidSize;

	// If there is any change, update and return true.
	bool changed = false;
	if( fabs(nbboQuote.bid - quote_.bid) > ltmb_ || nbboQuote.bidSize != quote_.bidSize || nbboQuote.bidEx != quote_.bidEx
		|| fabs(nbboQuote.ask - quote_.ask) > ltmb_ || nbboQuote.askSize != quote_.askSize || nbboQuote.askEx != quote_.askEx )
	{
		changed = true;
		quote_.ask = nbboQuote.ask;
		quote_.askEx = nbboQuote.askEx;
		quote_.askSize= nbboQuote.askSize;
		quote_.bid = nbboQuote.bid;
		quote_.bidEx = nbboQuote.bidEx;
		quote_.bidSize = nbboQuote.bidSize;
		quote_.msecs = msecs_;
	}
	return changed;
}

QuoteInfo USnbbo::Tob2Nbbo::get_quote()
{
	return quote_;
}

void USnbbo::Tob2Nbbo::update_bid( QuoteInfo& qBid, QuoteInfo& tobQuote )
{
	if( tobQuote.bid > ltmb_ // new price is valid.
		&& ( qBid.bid < ltmb_ // old price is not valid.
			|| tobQuote.bid - qBid.bid > ltmb_ // new price is better.
			|| (fabs(tobQuote.bid - qBid.bid) < ltmb_ && tobQuote.bidSize > qBid.bidSize) // prices are same, new size is better.
			|| (fabs(tobQuote.bid - qBid.bid) < ltmb_ && tobQuote.bidSize == qBid.bidSize && tobQuote.msecs < qBid.msecs) // same price and size, but earlier.
			)
		)
	{
		qBid.msecs = tobQuote.msecs;
		qBid.bid = tobQuote.bid;
		qBid.bidSize = tobQuote.bidSize;
		qBid.bidEx = tobQuote.bidEx;
	}

	return;
}

void USnbbo::Tob2Nbbo::update_ask( QuoteInfo& qAsk, QuoteInfo& tobQuote )
{
	if( tobQuote.ask > ltmb_ // new price is valid.
		&& ( qAsk.ask < ltmb_ // old price is not valid.
			|| qAsk.ask - tobQuote.ask > ltmb_ // new price is better.
			|| (fabs(qAsk.ask - tobQuote.ask) < ltmb_ && tobQuote.askSize > qAsk.askSize) // prices are same, new size is better.
			|| (fabs(tobQuote.ask - qAsk.ask) < ltmb_ && tobQuote.askSize == qAsk.askSize && tobQuote.msecs < qAsk.msecs) // same price and size, but earlier.
			)
		)
	{
		qAsk.msecs = tobQuote.msecs;
		qAsk.ask = tobQuote.ask;
		qAsk.askSize = tobQuote.askSize;
		qAsk.askEx = tobQuote.askEx;
	}

	return;
}*/
