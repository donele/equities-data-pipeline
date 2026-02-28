#include <jl_tickData/BinRead.h>
#include "optionlibs/TickData.h"
#include <jl_lib.h>
#include <vector>
#include <string>
using namespace std;

BinRead::BinRead()
{}

BinRead::BinRead(std::string bin_dir, int idate)
:idate_(idate),
long_ticker_(false),
bin_dir_(bin_dir)
{}

BinRead::~BinRead()
{}

void BinRead::set_long_ticker( bool tf )
{
	long_ticker_ = tf;
	return;
}

void BinRead::read_bin(OneDayStat& ods)
{
	int nTickerMin = 100;
	vector<string> names;

	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir_.c_str(), long_ticker_);
	TickSeries<QuoteInfo> tsQ;
	taQ.GetNames(idate_,&names);

	TradeInfo trade;
	TickAccess<TradeInfo> taT(bin_dir_.c_str(), long_ticker_);
	TickSeries<TradeInfo> tsT;

	int nsize = names.size();

	cout << idate_ << " " << nsize << endl;

	if( nsize < nTickerMin )
		return; // Not a trading day.

	// Read binary.
	for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
	{
		string symbol = (*it);
		ods.start_name( symbol );

		// Read Trade binary
		taT.GetTickSeries( symbol.c_str(), idate_, &tsT );
		int nTticks = tsT.NTicks();
		tsT.StartRead();
		for( int u=0; u<nTticks; ++u )
		{
			tsT.Read(&trade);
			ods.fill_trade( symbol, trade );
		}

		// Read Quote binary
		taQ.GetTickSeries( symbol.c_str(), idate_, &tsQ );
		int nQticks = tsQ.NTicks();
		tsQ.StartRead();
		for( int u=0; u<nQticks; ++u )
		{
			tsQ.Read(&quote);
			ods.fill_quote( symbol, quote );
		}

		ods.finish_name( symbol );
	}

	return;
}