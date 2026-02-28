#include <jl_tickData/DLoopTSXChara.h>
#include <jl_tickData/BReadTSXChara.h>
#include <jl_tickData/ODayTSXChara.h>
#include "optionlibs/TickData.h"
#include <jl_lib.h>
#include <string>
using namespace std;

DLoopTSXChara::DLoopTSXChara(bool do_chara, bool do_med, bool do_qai, bool do_univ)
:market_("CJ"),
do_chara_(do_chara),
do_med_(do_med),
do_qai_(do_qai),
do_univ_(do_univ)
{
	GTH::Instance()->init(market_);
}

DLoopTSXChara::~DLoopTSXChara()
{}

void DLoopTSXChara::day_loop(int startDay, int lastDay)
{
	QuoteTime today(startDay, 040000, "ET");
	int idate = (int)GEX::Instance()->get(market_)->NextOpen(today).Date();
	while( idate <= lastDay )
	{
		// Binary directory.
		string bin_dir = mto::bindir(market_, idate);

		ODayTSXChara otc(idate);
		BReadTSXChara btc( bin_dir, idate );

		// Check dataOK.
		/*
		vector<vector<string> > vvOK;
		string cmdOK = (string)"SELECT dataOK "
		+ " FROM tickDataOK "
		+ " WHERE idate = " + itos( idate )
		+ " and market = " + quoteN(mto::code(market_));
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdOK, &vvOK);
		bool dataok = !vvOK.empty() && atoi( vvOK[0][0].c_str() ) == 1;
		*/
		// Check tickDataOK
		bool dataok = 0;
		vector<vector<string> > vvOK;
		string cmdOK = (string)"SELECT quoteContinuous, enoughStock "
			+ " FROM tickDataOK "
			+ " WHERE (idate = " + itos(idate) + ")" + mto::andMarketSel(market_);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmdOK.c_str(), &vvOK );
		if( !vvOK.empty() )
			if( atoi( vvOK[0][0].c_str() ) == 1 && atoi( vvOK[0][1].c_str() ) == 1 )
				dataok = 1;

		cout << idate << endl;
		if( do_chara_ )
		{
			if( dataok )
				btc.read_bin( otc );
			otc.write_chara();
		}
		if( do_med_ )
			otc.write_med();
		if( do_qai_ )
			otc.write_qai();
		if( do_univ_ )
			otc.write_inUniv();

		QuoteTime today(idate, 200000, "ET");
		idate = (int)GEX::Instance()->get(market_)->NextOpen(today).Date();
	}

	return;
}

void DLoopTSXChara::finish()
{
	return;
}