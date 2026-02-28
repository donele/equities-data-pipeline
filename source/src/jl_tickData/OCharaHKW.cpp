#include <jl_tickData/OCharaHKW.h>
#include <jl_tickData/TwentyDays.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <string>
#define WRITE_DB
using namespace std;

OCharaHKW::OCharaHKW(string market, int idate, int idate1, int idate40)
:OCharaEAbase(market, idate, idate1, idate40)
{
	if( "H" != market && "AH" != market )
		exit(1);
	med_identifier_ = "symbol";
}

OCharaHKW::~OCharaHKW()
{}

void OCharaHKW::write_chara()
{
	// do nothing
	return;
}

/*
void OCharaHKW::write_med()
{
	// 14 days before the idate.
	QuoteTime today(idate_, 120000, "ET");
	int idate_prev14 = (int)(today - RealTime(14)).Date();

	// List of tickers

	return;
}*/


void OCharaHKW::write_med()
{
	// Write the medians.
	// 1. Read 40 trading days from the stockCharacteristics.
	// 2. Fill map<string, TwentyDayMedian> m_id_20.

	map<string, TwentyDays> m_id_20;

	string sdate40 = itos(idate_prev40_);

	// read stockCharacteristics table
	vector<vector<string> > vv40;
	string cmd = (string)"SELECT symbol, volume, volatility, nTrades, nQuotes, medSprd, idate "
		+ " FROM stockCharacteristics "
		+ " WHERE idate > " + sdate40
		+ " and idate <= " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_))
		+ " and (uniqueID is null or uniqueID like 'HKW%%')"
		+ " order by idate "; // order by date.
	GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd.c_str(), &vv40 );

	if( !vv40.empty() )
	{
		// Loop over the uid's from the stockCharacteristics
		struct OneDayChara chara;

		// fill the map (vv40 is ordered by date.)
		for( vector<vector<string> >::iterator it_row = vv40.begin(); it_row != vv40.end(); ++it_row )
		{
			string uid = trim( (*it_row)[0] );
			if( !uid.empty() )
			{
				chara.volume = atoi( (*it_row)[1].c_str() );
				chara.volatility = atof( (*it_row)[2].c_str() );
				chara.nTrades = atoi( (*it_row)[3].c_str() );
				chara.nQuotes = atoi( (*it_row)[4].c_str() );
				chara.medSprd = atof( (*it_row)[5].c_str() );
				chara.idate = atoi( (*it_row)[6].c_str() );

				m_id_20[uid].add( chara );
			}
		}

		// Write DB.
		for( map<string, TwentyDays>::iterator it = m_id_20.begin(); it != m_id_20.end(); ++it )
		{
			if( !it->first.empty() )
				it->second.write_med(med_identifier_, it->first, idate_, market_);
		}
	}
	return;
}

void OCharaHKW::write_qai()
{
	// do nothing
	return;
}

void OCharaHKW::write_inUniv()
{
	// do nothing
	return;
}