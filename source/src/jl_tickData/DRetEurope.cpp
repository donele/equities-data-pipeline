#include <jl_tickData/DRetEurope.h>
#include <jl_tickData/ORetMarket.h>
#include <jl_tickData/ORetPanEU.h>
#include "optionlibs/TickData.h"
#include <jl_lib/GTH.h>
#include <jl_lib/GEX.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
using namespace std;

DRetEurope::DRetEurope(vector<string> markets)
:markets_(markets)
{
	paneu_markets_.push_back("EA");
	paneu_markets_.push_back("EP");
	paneu_markets_.push_back("EF");
	paneu_markets_.push_back("EL");
	for( vector<string>::iterator it = markets_.begin(); it != markets_.end(); ++it )
		GTH::Instance()->init(*it);
}

DRetEurope::~DRetEurope()
{}

int DRetEurope::get_next_idate(int idate, int delay)
{
	int hhmmss = 200000;
	if( 0 == delay )
		hhmmss = 040000;

	QuoteTime today(idate, hhmmss, "GMT");
	int date_min = 99999999;
	for( vector<string>::iterator it = markets_.begin(); it != markets_.end(); ++it )
	{
		string m = *it;
		int date = GEX::Instance()->get(m)->NextOpen(today).Date();
		if( date < date_min )
			date_min = date;
	}
	return date_min;
}

void DRetEurope::day_loop(int startDay, int lastDay)
{
	for( int idate = get_next_idate(startDay, 0); idate <= lastDay; idate = get_next_idate(idate, 1) )
	{
		ORetPanEU or_paneu;

		// pan EU
		for( vector<string>::iterator it = paneu_markets_.begin(); it != paneu_markets_.end(); ++it )
		{
			string m = *it;
			bool paneu = true;
			if( mto::dataOK(m, idate) )
			{
				or_paneu.set_market(m);
				loop_europe( m, or_paneu, idate, 5, paneu );
			}
		}
		or_paneu.calculate_return();

		// each market
		for( vector<string>::iterator it = markets_.begin(); it != markets_.end(); ++it )
		{
			// read the tick data
			string m = *it;
			bool paneu = false;
			int isGood = 0;
			ORetMarket ret(m, idate);
			if( mto::dataOK(m, idate) )
				isGood = loop_europe( m, ret, idate, 5, paneu );
			else
				cout << m << " tick data bad." << endl;

			// write the return binary.
			TickStorage<ReturnData> tsR;
			if( isGood )
				ret.insert_return( tsR );
			or_paneu.insert_return( tsR );

			string bin_dir = mto::bindir( m, idate );
			cout << " Writing in the directory " << bin_dir << endl;
			tsR.WriteBIN(idate, bin_dir.c_str(), true);
		}
	}

	return;
}

bool DRetEurope::loop_europe( string market, ORet& or, int idate, int nTickerMin, bool paneu )
{
	QuoteTime today(idate, 120000, mto::tz(market));
	int idate_prev = GEX::Instance()->get(market)->PrevClose(today).Date();

	// Read the universe from the previous day.
	set<string> uids;
	{
		vector<vector<string> > records;
		string cmd = (string)"SELECT uniqueID FROM stockCharacteristics "
			+ " WHERE inUniverse = 1 "
			+ " AND idate = " + itos(idate_prev)
			+ " and market = " + quoteN(mto::code(market));
		GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &records);

		for( vector<vector<string> >::iterator it = records.begin(); it != records.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.insert(uid);
		}
	}
	int nTicker = uids.size();

	if( nTicker < nTickerMin )
		return false;

	QuoteInfo quote;
	string bin_dir = mto::bindir( market, idate );
	TickAccess<QuoteInfo> taQ(bin_dir.c_str(), true);
	vector<string> bin_names;
	taQ.GetNames(idate, &bin_names);
	cout << idate << " " << market << " " << bin_names.size() << endl;
	if( bin_names.size() < nTickerMin )
		return false;

	TickSeries<QuoteInfo> tsQ;
	for( set<string>::iterator it = uids.begin(); it != uids.end(); ++it )
	{
		string uid = (*it);
		string ticker = GTH::Instance()->get(market)->UniqueToTicker(uid, idate);

		taQ.GetTickSeries( ticker.c_str(), idate, &tsQ );
		int nQticks = tsQ.NTicks();
		tsQ.StartRead();
		for( int u=0; u<nQticks; ++u )
		{
			tsQ.Read(&quote);
			or.fill_quote( uid, quote );
		}
	}

	if( !paneu )
		or.calculate_return();

	return true;
}