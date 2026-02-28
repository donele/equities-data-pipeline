#include <HModDataOK/OKTimeStamp.h>
#include <jl_lib.h>
#include <algorithm>
using namespace std;

OKTimeStamp::OKTimeStamp()
:last_msecs_(0),
bad_msecs_(0),
nTicker_(0)
{}

OKTimeStamp::OKTimeStamp(string market, int idate)
:last_msecs_(0),
bad_msecs_(0),
nTicker_(0)
{
	sessions_ = Sessions(market, idate);
}

void OKTimeStamp::add(int msecs, string symbol)
{
	bool in_session = sessions_.inSession(msecs);
	if( in_session )
	{
		if( msecs < last_msecs_ - 100)
			++bad_msecs_;
		else
			last_msecs_ = msecs;
	}
	return;
}

/*
void OKTimeStamp::processTicker(const TickSeries<OrderData>* ptsO, string ticker, bool isEquity)
{
  int nto = ptsO->NTicks();
	const_cast<TickSeries<OrderData>*>(ptsO)->StartRead();
	OrderData order;
	for( int n=0; n<nto; ++n )
	{
	  const_cast<TickSeries<OrderData>*>(ptsO)->Read(&order);
	  if( isEquity ) add(order.msecs, ticker);
	}
  endTicker(ticker);
}
*/

void OKTimeStamp::endTicker(string ticker)
{
	if( bad_msecs_ >= 1 )
		mTickerBadTS_[ticker] = bad_msecs_;
	last_msecs_ = 0;
	bad_msecs_ = 0;
	++nTicker_;
	return;
}

bool OKTimeStamp::isGood(string& message, string source)
{
	bool good = true;

	double nBadTS = 0;
	vector<int> vnBadTS;
	int nTickersBadTS = mTickerBadTS_.size();
	for( map<string, int>::iterator it = mTickerBadTS_.begin(); it != mTickerBadTS_.end(); ++it )
	{
		nBadTS += it->second;
		vnBadTS.push_back(it->second);
	}

	/* We require tighter threshold (0) for trades, evaluation use only.
	    Threshold for quotes is still kept at 10 for production use. */
	if ( source == "T" )
	{
		if( nTickersBadTS > 0 )
		{
			good = false;
			message = "Bad Timestamps";
		}
	} 
	else
	{
		if( nTickersBadTS > 10 )
		{
			good = false;
			message = "Bad Timestamps";
		}
	}

	printf( ">%s: %d out of %d tickers have bad time stamps.", source.c_str(), nTickersBadTS, nTicker_ );
	if( nTickersBadTS > 0 )
	{
		printf("(");
		int nTickerPrintMax = 50;
		//if( nTickersBadTS < 10 )
		//{
		//	for( map<string, int>::iterator it = mTickerBadTS_.begin(); it != mTickerBadTS_.end(); ++it )
		//	{
		//		printf("%s ", it->first.c_str());
		//	}
		//}
		//else
		//{
			int n = 0;
			for( map<string, int>::iterator it = mTickerBadTS_.begin(); it != mTickerBadTS_.end() && n < nTickerPrintMax; ++it, ++n )
			{
				printf("%s ", it->first.c_str());
			}
		//}
		if( nTickersBadTS > nTickerPrintMax )
			printf("...");
		printf(")\n");
	}
	else
		printf("\n");

	if( nTickersBadTS > 0 )
	{
		sort(vnBadTS.begin(), vnBadTS.end());
		double mean = (nTickersBadTS > 0) ? (nBadTS / nTickersBadTS) : 0;
		int median = vnBadTS[vnBadTS.size() / 2];

		printf( " %s mean number of bad time stamps per ticker = %.1f\n", source.c_str(), mean );
		printf( " %s median number of bad time stamps per ticker = %d\n", source.c_str(), median );
	}

	return good;
}
