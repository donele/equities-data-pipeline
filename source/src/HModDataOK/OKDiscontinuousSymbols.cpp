#include <HModDataOK/OKDiscontinuousSymbols.h>
#include <jl_lib.h>
#include <algorithm>
#include <numeric>
using namespace std;

OKDiscontinuousSymbols::OKDiscontinuousSymbols()
:minNquotes_(200)
{}

OKDiscontinuousSymbols::OKDiscontinuousSymbols(string market, int idate)
:minNquotes_(200)
{
	int delayOpen = 10;
	int delayClose = 0;
	if( "CL" == market )
		delayClose = 15 * 60;
	sessions_ = Sessions(market, idate, delayOpen, delayClose);

	msecHour_ = 60 * 60 * 1000;
	msecOpen_ = mto::msecOpen(market, idate);
	msecClose_ = mto::msecClose(market, idate);
	if( "CL" == market )
		msecClose_ -= delayClose * 1000;

	last_quote_ = QuoteInfo();
	last_quote_bid_ = QuoteInfo();
	last_quote_ask_ = QuoteInfo();

	if( "EP" == market || "EF" == market || "EL" == market || "CJ" == market )
		minNquotes_ = 5000;
	else if( "AS" == market || "EM" == market || "EB" == market)
		minNquotes_ = 3000;
	else if( "MJ" == market )
		minNquotes_ = 2000;
	else
		minNquotes_ = 200;
}

void OKDiscontinuousSymbols::add(QuoteInfo& quote)
{
	if( sessions_.inSession(quote.msecs) )
	{
		if( quote.msecs > last_quote_.msecs )
		{
			int gap = quote.msecs - last_quote_.msecs;
			if( last_quote_.msecs > 0 && sessions_.inSession(last_quote_.msecs, quote.msecs) )
				vGap_.push_back( gap );
			last_quote_ = quote;
		}

		if( quote.msecs > last_quote_bid_.msecs && (quote.bid != last_quote_bid_.bid || quote.bidSize != last_quote_bid_.bidSize) )
		{
			int gap = quote.msecs - last_quote_bid_.msecs;
			if( last_quote_bid_.msecs > 0 && sessions_.inSession(last_quote_bid_.msecs, quote.msecs) )
				vGapBid_.push_back( gap );
			last_quote_bid_ = quote;
		}

		if( quote.msecs > last_quote_ask_.msecs && (quote.ask != last_quote_ask_.ask || quote.askSize != last_quote_ask_.askSize) )
		{
			int gap = quote.msecs - last_quote_ask_.msecs;
			if( last_quote_ask_.msecs > 0 && sessions_.inSession(last_quote_ask_.msecs, quote.msecs) )
				vGapAsk_.push_back( gap );
			last_quote_ask_ = quote;
		}
	}

	return;
}

void OKDiscontinuousSymbols::processTicker(const TickSeries<QuoteInfo>* ptsQ, string ticker, bool inuniv)
{
  int ntq = ptsQ->NTicks();
	if( ntq > 0 && inuniv )
  {
		const_cast<TickSeries<QuoteInfo>*>(ptsQ)->StartRead();
		QuoteInfo quote;
		for( int n = 0; n < ntq; ++n )
		{
		  const_cast<TickSeries<QuoteInfo>*>(ptsQ)->Read(&quote);
		  add(quote);
		}
  }
  endTicker(ticker);
}

void OKDiscontinuousSymbols::endTicker(string ticker)
{
	if( !vGap_.empty() )
		vGap_.push_back( msecClose_ - last_quote_.msecs );
	if( !vGapBid_.empty() )
		vGapBid_.push_back( msecClose_ - last_quote_bid_.msecs );
	if( !vGapAsk_.empty() )
		vGapAsk_.push_back( msecClose_ - last_quote_ask_.msecs );

	if( vGap_.size() > minNquotes_ )
	{
		int isGoodTicker = 1;
		if( !vGap_.empty() && !vGapBid_.empty() && !vGapAsk_.empty() )
		{
			if( vGapBid_.size() < 0.1 * vGap_.size() || vGapAsk_.size() < 0.1 * vGap_.size() )
				isGoodTicker = 0;
			else
				isGoodTicker = goodTicker(ticker, vGap_) * goodTicker(ticker, vGapBid_) * goodTicker(ticker, vGapAsk_);
		}
		mTickerGood_[ticker] = isGoodTicker;
	}

	last_quote_ = QuoteInfo();
	last_quote_bid_ = QuoteInfo();
	last_quote_ask_ = QuoteInfo();

	vGap_.clear();
	vGapBid_.clear();
	vGapAsk_.clear();

	return;
}

int OKDiscontinuousSymbols::goodTicker(string ticker, vector<int>& v)
{
	int good = 1;
	int N = v.size();
	{
		sort(v.begin(), v.end());
		for( int i = 1; i <= 3 && i < N; ++i )
		{
			if( v[N - i] > 4 * v[N - i - 1] )
			{
				good = 0;
				break;
			}
		}
	}

	return good;
}

bool OKDiscontinuousSymbols::isGood(string& message, int max_discontinuous_tickers, double max_discontinuous_tickers_rat)
{
	bool good = true;

	int nBadTickers = 0;
	int nTickers = 0;
	set<string> sBadTickers;
	for( map<string, int>::iterator it = mTickerGood_.begin(); it != mTickerGood_.end(); ++it )
	{
		if( it->second == 0 )
		{
			++nBadTickers;
			sBadTickers.insert(it->first);
		}
		++nTickers;
	}

	double badRat = (double)nBadTickers/nTickers;
	if( nBadTickers > max_discontinuous_tickers && badRat > max_discontinuous_tickers_rat )
	{
		good = false;
		message = itos(nBadTickers) + " tickers discont.";
	}

	// Print.
	char buf[200];
	sprintf(buf, "> %d out of %4d tickers are discontinuous.", nBadTickers, nTickers);
	cout << buf;
	if( sBadTickers.empty() )
		cout << "\n";
	else
	{
		set<string>::iterator itTo = sBadTickers.begin();
		set<string>::iterator itE = sBadTickers.end();
		int n = 0;
		while( itTo != itE && n++ < 20 )
			advance(itTo, 1);

		string dotdotdot = "";
		if( itTo != itE )
			dotdotdot = "...";

		cout << " (";
		copy(sBadTickers.begin(), itTo, ostream_iterator<string>(cout, " "));
		cout << dotdotdot;
		cout << ")\n";
	}

	return good;
}