#include "optionlibs/TickData.h"
#include <jl_tickData/LSESecRet.h>
#include <jl_tickData/ORet.h>
#include <jl_tickData/ORetLSE.h>
#include <jl_tickData/ORetLiffe.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GEX.h>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

LSESecRet::LSESecRet()
:market_("EL")
{}

LSESecRet::LSESecRet( string dir_lse, string dir_liffe, int startDay, int lastDay )
:market_("EL")
{
	QuoteTime today(startDay, 040000, "GMT");
	int idate = (int)GEX::Instance()->get(market_)->NextOpen(today).Date();
	while( idate <= lastDay )
	{
		idate_ = idate;
		char sdate[10];
		sprintf( sdate, "%8d", idate_ );
		sdate_ = sdate;

		QuoteTime today(idate_, 120000, "GMT");
		int idate_prev = (int)GEX::Instance()->get(market_)->PrevClose(today).Date();
		char sdate_prev[10];
		sprintf( sdate_prev, "%d", idate_prev );
		sdate_prev_ = sdate_prev;

		ORetLSE* or_lse = new ORetLSE();
		ORetLiffe* or_liffe = new ORetLiffe();

		bool liffe_data = loop_liffe( "liffe", or_liffe, dir_liffe );
		bool lse_data = loop_lse( "lse", or_lse, dir_lse );
		if( lse_data || liffe_data )
		{
			// Write 1-sec ret binary of lse and liffe
			TickStorage<ReturnData> tsR;

			if( lse_data )
				or_lse->insert_return( tsR );
			if( liffe_data )
				or_liffe->insert_return( tsR );

			tsR.WriteBIN(idate_,dir_lse.c_str(), true);

			// readback
			or_lse->read_back( dir_lse, idate_ );
			or_liffe->read_back( dir_lse, idate_ );
		}
		if( lse_data && !liffe_data )
			cout << " WARNING: " << sdate_ << " LSE data exist. Liffe data doesn't." << endl;
		else if( !lse_data && liffe_data )
			cout << " ERROR: " << sdate_ << " Liffe data exist. LSE data doesn't." << endl;
		delete or_lse;
		delete or_liffe;

		idate = (int)GEX::Instance()->get(market_)->NextOpen(today).Date();
	}
}

LSESecRet::~LSESecRet()
{}

bool LSESecRet::loop_liffe( string exchange, ORet* oret, string bin_dir )
{
	int nTickerMin = 1;

	// Get names
	vector<string> temp_names;
	vector<string> names;
	int nsize = 0;
	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir.c_str());
	TickSeries<QuoteInfo> tsQ;

	taQ.GetNames(idate_,&temp_names);
	names = get_liffe_names( temp_names );
	nsize = names.size();
	cout << idate_ << " " << names.size() << endl;
	if( nsize < nTickerMin )
		return false; // Not a trading day. Go to the next day.

	for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
	{
		string symbol = (*it);

		taQ.GetTickSeries( symbol.c_str(), idate_, &tsQ );
		int nQticks = tsQ.NTicks();
		tsQ.StartRead();
		for( int u=0; u<nQticks; ++u )
		{
			tsQ.Read(&quote);
			oret->fill_quote( symbol, quote );
		}
	}

	oret->calculate_return(false);

	return true;
}

bool LSESecRet::loop_lse( string exchange, ORet* oret, string bin_dir )
{
	int nTickerMin = 100;

	// Get names
	vector<string> temp_names;
	vector<string> names;
	int nsize = 0;
	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir.c_str(), true);
	TickSeries<QuoteInfo> tsQ;
	taQ.GetNames(idate_,&temp_names);
	nsize = temp_names.size();

	// Read the universe from the previous day.
	vector<vector<string> > records;
	string cmd = (string)"SELECT isin FROM stockCharacteristics WHERE (inUniverse = 1) "
		+ "AND (idate = " + sdate_prev_ + ")"
		+ " and market = 'L'";
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &records);
	for( vector<vector<string> >::iterator it = records.begin(); it != records.end(); ++it )
	{
		string isin = trim( (*it)[0] );
		if( isin.size() == 12 )
			names.push_back(isin);
	}

	cout << idate_ << " " << names.size() << endl;
	if( nsize < nTickerMin )
		return false; // Not a trading day. Go to the next day.

	for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
	{
		string symbol = (*it);

		taQ.GetTickSeries( symbol.c_str(), idate_, &tsQ );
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

vector<string> LSESecRet::get_liffe_names( vector<string>& temp_names )
{
	map<string, vector<string> > m_base_full;
	for( vector<string>::const_iterator it = temp_names.begin(); it != temp_names.end(); ++it )
	{
		string tickerFull = (*it);
		string tickerBase = "";
		for( int i=0; i<9; ++i )
		{
			char n[10];
			sprintf( n, "%d", i );
			string digit = n;
			int pos = tickerFull.find(digit,0);
			if( pos != string::npos )
			{
				tickerBase = tickerFull.substr(0,pos);
				break;
			}
		}
		m_base_full[tickerBase].push_back(tickerFull);
	}

	QuoteTime nextExp = idate_;
	int switchDate = 0;
	while( idate_ >= switchDate || ( ((int)nextExp.Date())/100%100%3 != 0 ) ) // Mar,Jun,Sep,Dec. (FTSE 100)
	{
		nextExp = GEX::Instance()->get(market_)->NextExpiration(nextExp+1);
		switchDate = (int)GEX::Instance()->get(market_)->AddTradeTime(nextExp,-3.).Date();
	}

	int exp_mo = (int)nextExp.Date()/100%100;

	vector<string> names;
	int exp_yy = (int)nextExp.Date()/10000%100;
	char yy[10];
	sprintf( yy, "%02d", exp_yy );
	char mm[10];
	sprintf( mm, "%02d", exp_mo );
	for( map<string, vector<string> >::const_iterator it = m_base_full.begin(); it != m_base_full.end(); ++it )
	{
		string tickerBase = it->first;
		string tickerFull = tickerBase + yy + mm;

		int nFound = 0;
		for( vector<string>::const_iterator it2 = it->second.begin(); it2 != it->second.end(); ++it2 )
		{
			if( tickerFull == (*it2) )
			{
				names.push_back(tickerFull);
				++nFound;
			}
		}
		if( nFound != 1 )
		{
			cerr << " ERROR: " << nFound << " tickers found." << endl;
			exit(1);
		}
	}

	return names;
}