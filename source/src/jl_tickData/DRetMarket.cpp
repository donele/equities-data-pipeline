#include <jl_tickData/DRetMarket.h>
#include <jl_tickData/ORetMarket.h>
#include "optionlibs/TickData.h"
#include <jl_lib/GODBC.h>
#include <jl_lib/GEX.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
using namespace std;

DRetMarket::DRetMarket(string market)
:bin_dir_(""),
market_(market),
longTicker_(mto::longTicker(market))
{
	//if( mto::region(market_) != "E" && mto::region(market_) != "A" && mto::region(market_) != "M" )
	if( !mto::isInternational(market_) )
		exit(1);
}

DRetMarket::~DRetMarket()
{}

void DRetMarket::set_bin_dir( string bin_dir )
{
	bin_dir_ = bin_dir;
	return;
}

void DRetMarket::day_loop(int startDay, int lastDay)
{
	QuoteTime today(startDay, 040000, mto::tz(market_));
	int idate = (int)GEX::Instance()->get(market_)->NextOpen(today).Date();
	for( ; idate <= lastDay; idate = (int)GEX::Instance()->get(market_)->NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		set_bin_dir( mto::bindir(market_, idate) );
		ORetMarket* oret = new ORetMarket(market_, idate);

		bool data = loop_ret( oret, idate, 10 );
		if( data )
		{
			// Write 1-sec ret binary
			TickStorage<ReturnData> tsR;

			if( data )
				oret->insert_return( tsR );

			tsR.WriteBIN(idate, bin_dir_.c_str(), longTicker_);

			// readback
			oret->read_back( bin_dir_, idate );
		}
		else
			cout << " ERROR: " << idate << " data is invalid." << endl;
		delete oret;
	}

	return;
}

bool DRetMarket::loop_ret( ORet* oret, int idate, int nTickerMin )
{
	QuoteTime today(idate, 040000, mto::tz(market_));
	int idate_prev = (int)GEX::Instance()->get(market_)->PrevClose(today).Date();

	// Read the universe from the previous day.
	vector<vector<string> > records;
	string cmd = (string)"SELECT symbol FROM stockCharacteristics "
		+ " WHERE inUniverse = 1 "
		+ " AND idate = " + itos(idate_prev)
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &records);

	vector<string> names;
	for( vector<vector<string> >::iterator it = records.begin(); it != records.end(); ++it )
	{
		string ticker = trim( (*it)[0] );
		if( !ticker.empty() )
			names.push_back(ticker);
	}
	int nTicker = names.size();

	cout << idate << " " << names.size() << endl;
	if( nTicker < nTickerMin )
		return false; // Not a trading day. Go to the next day.

	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir_.c_str(), longTicker_);
	TickSeries<QuoteInfo> tsQ;
	for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
	{
		string symbol = (*it);

		taQ.GetTickSeries( symbol.c_str(), idate, &tsQ );
		int nQticks = tsQ.NTicks();
		tsQ.StartRead();
		for( int u=0; u<nQticks; ++u )
		{
			tsQ.Read(&quote);
			oret->fill_quote( symbol, quote );
		}
	}

	oret->calculate_return();

	return true;
}
