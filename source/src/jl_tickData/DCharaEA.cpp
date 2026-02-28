#include <jl_tickData/DCharaEA.h>
#include <jl_tickData/OCharaEAbase.h>
#include <jl_tickData/OCharaEAsedol.h>
#include <jl_tickData/OCharaEAticker.h>
#include <jl_tickData/OCharaHKW.h>
#include <jl_tickData/OCharaEAVolat.h>
#include "optionlibs/TickData.h"
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <jl_lib/GEX.h>
#include <jl_lib/GTH.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <vector>
using namespace std;

DCharaEA::DCharaEA(string market)
:write_chara_(false),
write_med_(false),
write_inUniv_(false),
write_qai_(false),
qualifier_(""),
market_(market)
{
	GTH::Instance()->init(market_);
}

DCharaEA::~DCharaEA()
{}

void DCharaEA::set_qualifier( string q )
{
	qualifier_ = q;
	return;
}

void DCharaEA::write_chara( bool tf )
{
	write_chara_ = tf;
	return;
}

void DCharaEA::write_med( bool tf )
{
	write_med_ = tf;
	return;
}

void DCharaEA::write_inUniv( bool tf )
{
	write_inUniv_ = tf;
	return;
}

void DCharaEA::write_qai( bool tf )
{
	write_qai_ = tf;
	return;
}

int DCharaEA::find_40OKdays(int idate)
{
	const int Ndays = 40;
	string code = mto::code(market_);
	vector<vector<string> > vvIdateOK;
 
	string cmdOK = (string)"SELECT idate, dataok "
		+ " FROM tickdataok "
		+ " WHERE market = " + quoteN(code)
		+ " AND idate < " + itos(idate)
		+ " ORDER by idate desc";

	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdOK, &vvIdateOK);
	int count = 0;
	int dayOK_p40 = idate;
	for (vector<vector<string> >::const_iterator cit = vvIdateOK.begin(); cit != vvIdateOK.end(); ++cit)
	{
		if ((*cit)[1] == "1") count++;
		if (count == Ndays) 
		{
			dayOK_p40 = atoi((*cit)[0].c_str());
			break;
		}
	}
	return dayOK_p40;
}


void DCharaEA::day_loop(int startDay, int lastDay)
{
	bool longTicker = mto::longTicker(market_);

	QuoteTime today(startDay, 040000, mto::tz(market_));
	int idate = (int)GEX::Instance()->get(market_)->NextOpen(today).Date();
	for(; idate <= lastDay; idate = (int)GEX::Instance()->get(market_)->NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		cout << " stockCharacteristics " << market_ << " " << idate << endl;

		QuoteTime today(idate, 040000, mto::tz(market_));
		int idate_p1 = (int)GEX::Instance()->get(market_)->PrevClose(today).Date();
		int idate_p40_trade = (int)GEX::Instance()->get(market_)->AddTradeTime(today, -40.0).Date();
		int idate_p40_ok = find_40OKdays(idate); // the beginning day of prior period that has 40 good days
		int idate_p40 = (idate_p40_trade < idate_p40_ok)? idate_p40_trade: idate_p40_ok;

		OCharaEAbase* ochara = 0;
		if( "update_volat" == qualifier_ )
			ochara = new OCharaEAVolat(market_, idate, idate_p1, idate_p40);
		else if( "sedol" == qualifier_ )
			ochara = new OCharaEAsedol(market_, idate, idate_p1, idate_p40);
		else if( "ticker" == qualifier_ )
			ochara = new OCharaEAticker(market_, idate, idate_p1, idate_p40);
		else if( "HKW" == qualifier_ )
			ochara = new OCharaHKW(market_, idate, idate_p1, idate_p40);
		else
			exit(1);

		if( write_chara_ )
		{
			read_binary( mto::bindir(market_, idate), idate, ochara, longTicker, 10 );
			ochara->write_chara();
		}
		if( write_med_ )
			ochara->write_med();
		if( write_qai_ )
			ochara->write_qai();
		if( write_inUniv_ )
			ochara->write_inUniv();

		delete ochara;
	}

	return;
}

void DCharaEA::finish()
{
	return;
}