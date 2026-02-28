#include <jl_tickData/BReadTSXChara.h>
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <vector>
#include <string>
#include <set>
#include <algorithm>
using namespace std;

BReadTSXChara::BReadTSXChara()
{}

BReadTSXChara::BReadTSXChara(string bin_dir, int idate)
:BinRead(bin_dir, idate)
{}

BReadTSXChara::~BReadTSXChara()
{}

void BReadTSXChara::read_bin(OneDayStat& ods)
{
	int nTickerMin = 100;
	vector<string> temp_names;

	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir_.c_str());
	TickSeries<QuoteInfo> tsQ;
	set<string> names_quote;
	taQ.GetNames(idate_,&temp_names);
	for( vector<string>::const_iterator it = temp_names.begin(); it != temp_names.end(); ++it )
		names_quote.insert(*it);

	TradeInfo trade;
	TickAccess<TradeInfo> taT(bin_dir_.c_str());
	TickSeries<TradeInfo> tsT;
	set<string> names_trade;
	taT.GetNames(idate_,&temp_names);
	for( vector<string>::const_iterator it = temp_names.begin(); it != temp_names.end(); ++it )
		names_trade.insert(*it);

	set<string> names_all;
	set_union(names_quote.begin(), names_quote.end(), names_trade.begin(), names_trade.end(), inserter(names_all, names_all.begin()) );
	int nsize = names_all.size();

	cout << idate_ << " " << names_quote.size() << " " << names_trade.size() << " " << nsize << endl;

	// Below should be commented out. Use dataOK instead.
	/*
	if( nsize < nTickerMin )
		return; // Not a trading day.
	*/

	// Read binary.
	for( set<string>::const_iterator it = names_all.begin(); it != names_all.end(); ++it )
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