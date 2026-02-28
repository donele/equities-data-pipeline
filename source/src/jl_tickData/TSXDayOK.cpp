#include "optionlibs/TickData.h"
#include <jl_tickData/TSXDayOK.h>
#include <jl_tickData/DayCounter.h>
#include <jl_tickData/ODayOKTSX.h>
#include <jl_tickData/ODayOKMNX.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <jl_lib/GODBC.h>
#include <string>
#include <vector>
#include <set>
#include <iterator>
#include <algorithm>
using namespace std;

TSXDayOK::TSXDayOK()
:market_("CJ")
{}

TSXDayOK::~TSXDayOK()
{}

void TSXDayOK::process_days( int startDay, int lastDay )
{
	int tsx_min_symbol_trade = 0;
	int tsx_min_symbol_quote = 0;
	int tsx_nsymbol_xtrade = 0;
	int tsx_nsymbol_xquote = 0;
	int tsx_xtrade = 0;
	int tsx_xquote = 0;
	int tsx_interval = 0;
	int mnx_interval = 0;

	for( DayCounter dc(startDay, lastDay); dc.is_valid(); dc.next() )
	{
		int idate = dc.yyyymmdd();

		// TSX
		if( idate >= 20050401 && idate <= 20060431 ) // historical data
		{
			tsx_min_symbol_trade = 1400;
			tsx_min_symbol_quote = 1700;
			tsx_nsymbol_xtrade = 200;
			tsx_nsymbol_xquote = 200;
			tsx_xtrade = 50;
			tsx_xquote = 500;
			tsx_interval = 10;
		}
		else if( idate >= 20060501 && idate <= 20061131 ) // gap data
		{
			tsx_min_symbol_trade = 2800;
			tsx_min_symbol_quote = 3300;
			tsx_nsymbol_xtrade = 300;
			tsx_nsymbol_xquote = 300;
			tsx_xtrade = 50;
			tsx_xquote = 500;
			tsx_interval = 10;
		}	
		else if( idate >= 20061200 && idate < 20080611 ) // Level-1 data
		{
			tsx_min_symbol_trade = 2800;
			tsx_min_symbol_quote = 3300;
			tsx_nsymbol_xtrade = 300;
			tsx_nsymbol_xquote = 300;
			tsx_xtrade = 50;
			tsx_xquote = 500;
			tsx_interval = 10;
		}
		else if( idate >= 20080611 ) // Level-2 data
		{
			tsx_min_symbol_trade = 2000;
			tsx_min_symbol_quote = 2000;
			tsx_nsymbol_xtrade = 500;
			tsx_nsymbol_xquote = 600;
			tsx_xtrade = 20;
			tsx_xquote = 200;
			tsx_interval = 10;
		}
		else
			exit(1);

		//MNX
		if( idate >= 20050401 && idate <= 20060531 ) // historical data
			mnx_interval = 400;
		else if( idate >= 20060601 && idate <= 20061131 ) // gap data
			mnx_interval = 400;
		else if( idate >= 20061200 ) // realtime data
			mnx_interval = 90;
		else
			exit(1);

		ODayOKTSX* ods_tsx = new ODayOKTSX(tsx_interval);
		ods_tsx->require_nsymbol_trade( tsx_min_symbol_trade );
		ods_tsx->require_nsymbol_quote( tsx_min_symbol_quote );
		ods_tsx->require_nsymbol_xtrade( tsx_nsymbol_xtrade, tsx_xtrade );
		ods_tsx->require_nsymbol_xquote( tsx_nsymbol_xquote, tsx_xquote );
		ODayOKMNX* ods_mnx = new ODayOKMNX(mnx_interval);

		string bin_dir_mnx = mto::bindirFuture(market_, idate);
		string bin_dir_tsx = mto::bindir(market_, idate);
		bool mnx_data = loop( "mnx", ods_mnx, bin_dir_mnx, idate );
		bool tsx_data = loop( "tsx", ods_tsx, bin_dir_tsx, idate );
		if( tsx_data || mnx_data )
		{
			//read from table
			char sdate[10];
			sprintf( sdate, "%8d", idate );
			vector<vector<string> > records;
			string cmd0 = (string)"select idate from tickDataOK where idate = '"
				+ sdate + "' and market = 'J'";
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

			int qc = ods_tsx->get_quoteContinuous();
			int es = ods_tsx->get_enoughStock();
			int fc = ods_mnx->get_futureContinuous();
			int dataOK = 0;
			string message = "";
			if( 1 == qc && 1 == es && 1 == fc )
				dataOK = 1;
			else
				message = ods_tsx->get_message() + ods_mnx->get_message();

			if( 0 == records.size() )
			{
				//execute an insert command
				string cmd0 = "insert into tickDataOK (idate,market,quoteContinuous,enoughStock,futureContinuous,dataOK,remark) VALUES (";
				char cmd1[100];
				sprintf( cmd1, "%8d,'J',%1d,%1d,%1d,%1d,'%s')", idate, qc, es, fc, dataOK, message.c_str() );
				string cmd = cmd0 + cmd1;
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
			else if( 1 == records.size() )
			{
				//execute an update command
				string cmd = (string)"update tickDataOK "
					+ " set quoteContinuous = " + itos(qc) + ", "
					+ " enoughStock = " + itos(es) + ", "
					+ " futureContinuous = " + itos(fc) + ", "
					+ " dataOK = " + itos(dataOK) + ", "
					+ " remark = " + quoteN(message)
					+ " where idate = " + itos(idate)
					+ " and market = 'J'";
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}

			if( idate >= 20080611 )
			{
				string cmd = (string)"update tickDataOK "
					+ " set bookDataOK = " + itos(dataOK)
					+ " where idate = " + itos(idate)
					+ " and market = 'J'";
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
		}
		delete ods_mnx;
		delete ods_tsx;
	}
}

bool TSXDayOK::loop( string exchange, OneDayStat* ods, string bin_dir, int idate )
{
	int nTickerMin = 0;
	if( exchange == "mnx" )
		nTickerMin = 1;
	else if( exchange == "tsx" )
		nTickerMin = 100;

	int symbolSizeMax = 9;
	if( exchange == "mnx" )
		symbolSizeMax = 6;

	vector<string> names;

	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir.c_str());
	TickSeries<QuoteInfo> tsQ;
	set<string> names_quote;
	taQ.GetNames(idate,&names);
	for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
		names_quote.insert(*it);

	TradeInfo trade;
	TickAccess<TradeInfo> taT(bin_dir.c_str());
	TickSeries<TradeInfo> tsT;
	set<string> names_trade;
	taT.GetNames(idate,&names);
	for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
		names_trade.insert(*it);

	set<string> names_all;
	set_union(names_quote.begin(), names_quote.end(), names_trade.begin(), names_trade.end(), inserter(names_all, names_all.begin()) );
	int nsize = names_all.size();

	cout << idate << " " << names_quote.size() << " " << names_trade.size() << " " << nsize << endl;

	if( nsize < nTickerMin )
		return false; // Not a trading day. Go to the next day.

	for( set<string>::const_iterator it = names_all.begin(); it != names_all.end(); ++it )
	{
		string symbol = (*it);
		if( symbol.size() > symbolSizeMax )
			continue; // this is an option, not a future.
		string new_symbol = symbol;
		if( exchange == "tsx" || exchange == "mnx" )
			new_symbol = BloombergToTSX( symbol );

		taT.GetTickSeries( symbol.c_str(), idate, &tsT );
		int nTticks = tsT.NTicks();
		// Read Trade binary
		tsT.StartRead();
		for( int u=0; u<nTticks; ++u )
		{
			tsT.Read(&trade);
			ods->fill_trade( new_symbol, trade );
		}

		taQ.GetTickSeries( symbol.c_str(), idate, &tsQ );
		int nQticks = tsQ.NTicks();
		// Read Quote binary
		tsQ.StartRead();
		for( int u=0; u<nQticks; ++u )
		{
			tsQ.Read(&quote);
			ods->fill_quote( new_symbol, quote );
		}
	}

	ods->finish_day();

	return true;
}

string TSXDayOK::BloombergToTSX( string old_symbol )
{
	static string oldpart[8] = {"d", "o", "p", "r", "t", "u", "w", "/"};
	static string newpart[8] = {".DB.", ".NO.", ".PR.", ".RT.", ".NT.", ".UN.", ".WT.", "."};
	string newTicker = "";
	for( int i=0; i<old_symbol.size(); ++i )
	{
		string aChar = old_symbol.substr(i,1);
		for( int n=0; n<8; ++n )
		{
			if( aChar == oldpart[n] )
			{
				if( i == old_symbol.size() - 1 )
					aChar = newpart[n].substr(0,newpart[n].size()-1);
				else
					aChar = newpart[n];
				break;
			}
		}
		newTicker += aChar;
	}

	return newTicker;
}
