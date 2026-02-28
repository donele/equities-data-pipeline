#include <HModDataOK/OKBadQuotes.h>
#include <jl_lib.h>
using namespace std;

OKBadQuotes::OKBadQuotes()
{}

OKBadQuotes::OKBadQuotes(string market, int idate)
:interval_(60)
{
	int delayOpen = 5 * 60; // Don't use first five minutes.
	int delayClose = 0;
	if( "CL" == market )
		delayClose = 15 * 60; // Montreal futures markets closes 15 minutes earlier than TSX.
	else if( "EM" == market ) // Standard segment opens later and close earlier.
	{
		delayOpen = 125 * 60;
		delayClose = 60 * 60;
	}
	//sessions_ = Sessions(market, delayOpen, delayClose, 0, idate);
	sessions_ = Sessions(market, idate, delayOpen, delayClose);

	msecOpen_ = mto::msecOpen(market, idate);
	msecClose_ = mto::msecClose(market, idate);
	if( "CL" == market )
		msecClose_ -= delayClose * 1000;

	N_ = (msecClose_ - msecOpen_) / (interval_*1000);
	vnQuote_ = vector<int>(N_);
	vnGoodQuote_ = vector<int>(N_);
}

void OKBadQuotes::add(QuoteInfo& quote, string symbol)
{
	bool in_session = sessions_.inSession(quote.msecs);
	if( in_session )
	{
		int n = (quote.msecs - msecOpen_) / 1000 / interval_;
		if( n >= 0 && n < N_ )
		{
			++vnQuote_[n];

			if( valid_price(last_quote_, quote) )
				++vnGoodQuote_[n];
			else
				++mTickerBadCnt_[symbol];
		}
	}
	last_quote_ = quote;
	return;
}

void OKBadQuotes::processTicker(const TickSeries<QuoteInfo>* ptsQ, string ticker, bool inuniv)
{
  int ntq = ptsQ->NTicks();
	if( ntq > 0 && inuniv)
  {
    const_cast<TickSeries<QuoteInfo>*>(ptsQ)->StartRead();
		QuoteInfo quote;
		for( int n=0; n<ntq; ++n )
		{
			const_cast<TickSeries<QuoteInfo>*>(ptsQ)->Read(&quote);
			add(quote, ticker);
		}
  }
  endTicker();
}

bool OKBadQuotes::valid_price(const QuoteInfo& lastQuote, const QuoteInfo& quote)
{
	bool ret = false;
	bool goodBasic = quote.ask - quote.bid > ltmb_ && last_quote_.ask > ltmb_ && last_quote_.bid > ltmb_;

	if( goodBasic )
	{
		double ratAsk = fabs(quote.ask) / fabs(last_quote_.ask);
		double ratBid = fabs(quote.bid) / fabs(last_quote_.bid);
		bool goodRat = 0.99 < ratAsk && ratAsk < 1.01 && 0.99 < ratBid && ratBid < 1.01;

		bool goodSprd = 2.0 * (quote.ask - quote.bid) / (quote.ask + quote.bid) < 0.1;

		if( goodRat && goodSprd )
		{
			ret = true;
			/*
			double absSprd = (lastQuote.ask - lastQuote.bid) / 2.0;
			double relRatAsk = fabs(quote.ask - last_quote_.ask) / fabs(absSprd);
			double relRatBid = fabs(quote.bid - last_quote_.bid) / fabs(absSprd);
			bool goodRelRat = relRatAsk < 3 && relRatBid < 3;

			if( goodRelRat )
				ret = true;
			*/
		}
	}

	return ret;
}

void OKBadQuotes::endTicker()
{
	last_quote_ = QuoteInfo();
	return;
}

bool OKBadQuotes::isGood(string& message, int max_badQuote_length, double max_badQuote_rat)
{
	bool goodQuotes = true;
	int nBadBins = 0;
	int imin = 0;
	int imax = N_ - imin - 1;
	vector<int> vBadBins;
	for( int i = imin; i < imax; ++i )
	{
		double nAll = vnQuote_[i];
		double nGood = vnGoodQuote_[i];
		double goodQuoteRat = nGood / nAll;
		bool data_exist = nAll > 100 && nGood >100;
		//cout << i << "\t" << nAll << "\t" << nGood << "\t" << goodQuoteRat << endl;
		int msecs = msecOpen_ + i*interval_*1000;
		bool in_session = sessions_.inSession(msecs);

		if( in_session && data_exist )
		{
			if( goodQuoteRat < max_badQuote_rat )
			{
				++nBadBins;
				vBadBins.push_back(i);
			}
		}
	}

	if( nBadBins * interval_ > max_badQuote_length )
	{
		goodQuotes = false;
		message = "excessive bad quotes";
	}

	// Print.
	printf("> bad quote %d seconds.\n", nBadBins * interval_);
	if( nBadBins > 0 )
	{
		printf(" %d bad bins: ", nBadBins);
		int nPrintedBin = 0;
		int maxPrintBin = 20;
		for( vector<int>::iterator it = vBadBins.begin(); it != vBadBins.end() && nPrintedBin < maxPrintBin; ++it, ++nPrintedBin )
			printf("%d ", *it);
		if( nBadBins > maxPrintBin )
			printf("...");
		printf("\n");

		multimap<int, string> m;
		for( map<string, int>::iterator it = mTickerBadCnt_.begin(); it != mTickerBadCnt_.end(); ++it )
			m.insert( make_pair(it->second, it->first) );

		printf(" due to %d tickers: ", mTickerBadCnt_.size());
		int nPrintedTicker = 0;
		int maxPrintTicker = 8;
		for( multimap<int, string>::reverse_iterator it = m.rbegin(); it != m.rend() && nPrintedTicker < maxPrintTicker; ++it, ++nPrintedTicker )
			printf("(%s:%d) ", it->second.c_str(), it->first);
		if( m.size() > maxPrintTicker )
			printf("...");
		printf("\n");
	}

	return goodQuotes;
}