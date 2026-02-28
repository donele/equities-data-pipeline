#include "optionlibs/TickData.h"
#include <jl_tickData/TSXSecRet.h>
#include <jl_tickData/DayCounter.h>
#include <jl_lib/mto.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GEX.h>
#include <jl_tickData/ORet.h>
#include <jl_tickData/ORetTSX.h>
#include <jl_tickData/ORetMNX.h>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

TSXSecRet::TSXSecRet()
:market_("CJ")
{}

TSXSecRet::TSXSecRet( int startDay, int lastDay, string dirTSX )
:market_("CJ")
{
	for( DayCounter dc(startDay, lastDay); dc.is_valid(); dc.next() )
	{
		idate_ = dc.yyyymmdd();
		char sdate[10];
		sprintf( sdate, "%8d", idate_ );
		sdate_ = sdate;

		QuoteTime today(idate_, 120000, "ET");
		int idate_prev = (int)GEX::Instance()->get(market_)->PrevClose(today).Date();
		char sdate_prev[10];
		sprintf( sdate_prev, "%d", idate_prev );
		sdate_prev_ = sdate_prev;

		ORetTSX* or_TSX = new ORetTSX();
		ORetMNX* or_MNX = new ORetMNX();

		string dir_TSX = dirTSX;
		if( dirTSX.empty() )
			dir_TSX = mto::bindir(market_, idate_);
			
		string dir_MNX = mto::bindirFuture(market_, idate_);

		bool TSX_data = loop( "TSX", or_TSX, dir_TSX );
		bool MNX_data = loop( "MNX", or_MNX, dir_MNX );
		if( TSX_data || MNX_data )
		{
			// Write 1-sec ret binary of TSX and MNX
			TickStorage<ReturnData> tsR;

			if( TSX_data )
				or_TSX->insert_return( tsR );
			if( MNX_data )
				or_MNX->insert_return( tsR );

			tsR.WriteBIN(idate_,dir_TSX.c_str());

			// readback
			or_TSX->read_back( dir_TSX, idate_ );
			or_MNX->read_back( dir_TSX, idate_ );
		}
		else if( TSX_data && !MNX_data )
			cout << " WARNING: " << sdate_ << " TSX data exist. MNX data not found." << endl;
		else if( !TSX_data && MNX_data )
			cout << " ERROR: " << sdate_ << " MNX data exist. TSX data not found." << endl;
		delete or_TSX;
		delete or_MNX;
	}
}

TSXSecRet::~TSXSecRet()
{}

bool TSXSecRet::loop( string exchange, ORet* oret, string bin_dir )
{
	int nTickerMin = 0;
	if( exchange == "MNX" )
		nTickerMin = 1;
	else if( exchange == "TSX" )
		nTickerMin = 100;

	// Get names
	vector<string> temp_names;
	vector<string> names;
	int nsize = 0;
	QuoteInfo quote;
	TickAccess<QuoteInfo> taQ(bin_dir.c_str());
	TickSeries<QuoteInfo> tsQ;
	if( exchange == "TSX" )
	{
		taQ.GetNames(idate_,&temp_names);
		nsize = temp_names.size();

		// Read the universe from yesterday, because stockCharacteristics is not available until next morning.
		vector<vector<string> > records;
		string cmd = (string)"SELECT ticker FROM stockCharacteristics WHERE (inUniverse = 1) AND (idate = " + sdate_prev_ + ")";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd,&records);
		for( vector<vector<string> >::const_iterator it = records.begin(); it != records.end(); ++it )
		{
			string temp_symbol = (*it)[0];
			int pos = temp_symbol.find(" ",0);
			string symbol = temp_symbol.substr(0,pos);
			names.push_back(symbol);
		}
	}
	else if( exchange == "MNX" )
	{
		taQ.GetNames(idate_,&temp_names);
		names = get_MNX_names( temp_names );
		nsize = names.size();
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

	string debug_output = (string)"sec_ret_" + sdate_ + ".txt";
	if( exchange == "MNX" )
		oret->calculate_return(false);
	else
		oret->calculate_return();

	return true;
}

vector<string> TSXSecRet::get_MNX_names( vector<string>& temp_names )
{
	map<string, vector<string> > m_base_full;
	for( vector<string>::const_iterator it = temp_names.begin(); it != temp_names.end(); ++it )
	{
		string tickerFull = (*it);
		if( tickerFull.size() > 6 ) // Ignore the options. Only for MNX.
			continue;
		string tickerBase = tickerFull.substr(0,3);
		m_base_full[tickerBase].push_back(tickerFull);
	}

	QuoteTime nextExp = idate_;
	int switchDate = 0;
	while( idate_ >= switchDate || ( ((int)nextExp.Date())/100%100%3 != 0 ) ) // Mar,Jun,Sep,Dec. (SXF)
	{
		nextExp = GEX::Instance()->get(market_)->NextExpiration(nextExp+1);
		switchDate = (int)GEX::Instance()->get(market_)->AddTradeTime(nextExp,-3.).Date();
	}

	int exp_mo = (int)nextExp.Date()/100%100;
	string mo_code = "";
	switch( exp_mo )
	{
		case 3 : mo_code = "H";
			break;
		case 6 : mo_code = "M";
			break;
		case 9 : mo_code = "U";
			break;
		case 12 : mo_code = "Z";
			break;
		default : mo_code = "";
			break;
	}

	vector<string> names;
	int exp_yy = (int)nextExp.Date()/10000%100;
	int exp_y = (int)nextExp.Date()/10000%10;
	char yy[10];
	sprintf( yy, "%02d", exp_yy );
	char y[10];
	sprintf( y, "%1d", exp_y );

	/*
	for( map<string, vector<string> >::const_iterator it = m_base_full.begin(); it != m_base_full.end(); ++it )
	{
		string tickerBase = it->first;

		// There are two conventions for the Montreal tickers.
		string tickerFull1 = tickerBase + mo_code + yy;
		string tickerFull2 = tickerBase + "/" + y + mo_code;

		int nFound = 0;
		for( vector<string>::const_iterator it2 = it->second.begin(); it2 != it->second.end(); ++it2 )
		{
			if( tickerFull1 == (*it2) )
			{
				names.push_back(tickerFull1);
				++nFound;
			}
			else if( tickerFull2 == (*it2) )
			{
				names.push_back(tickerFull2);
				++nFound;
			}
		}
		if( nFound != 1 )
		{
			cerr << " ERROR: " << nFound << " tickers found." << endl;
			exit(1);
		}
	}
	*/

	string tickerBase = "SXF";
	string tickerFull1 = tickerBase + mo_code + yy;
	string tickerFull2 = tickerBase + "/" + y + mo_code;
	vector<string> vect_tickerFull = m_base_full[tickerBase];

	bool find1 = find( vect_tickerFull.begin(), vect_tickerFull.end(), tickerFull1 ) != vect_tickerFull.end();
	bool find2 = find( vect_tickerFull.begin(), vect_tickerFull.end(), tickerFull2 ) != vect_tickerFull.end();
	if( find1 || find2 )
		names. push_back( find1 ? tickerFull1 : tickerFull2 );
	else
	{
		cerr << " ERROR: neither ticker " << tickerFull1 << " or " << tickerFull2 << " are not found." << endl;
		exit(1);
	}
	return names;
}