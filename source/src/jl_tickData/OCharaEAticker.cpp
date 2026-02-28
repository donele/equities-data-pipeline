#include <jl_tickData/OCharaEAticker.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GTH.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
using namespace std;

OCharaEAticker::OCharaEAticker(string market, int idate, int idate1, int idate40)
:OCharaEAbase(market, idate, idate1, idate40)
{}

OCharaEAticker::~OCharaEAticker()
{}

void OCharaEAticker::write_chara()
{
	wc_clear_day();

	// Check tickDataOK
	bool dataOK = wc_get_dataOK();
	if( dataOK )
	{
		wc_write_from_bin();
		wc_fillup_QAI();	// Fill open and close from QAI, if still null.
		wc_fillup_prevChara();	// Fill open and close from last day's close, if still null.
	}
	else	// tickData is bad. Write some variables from QAI.
	{
		wc_create_rows();
		wc_fillup_QAI();
		wc_fillup_prevChara();	// Fill open and close from last day's close, if still null.
	}
	wc_fill_currency();
	wc_fill_sedol();

	return;
}

void OCharaEAticker::wc_clear_day()
{
	string cmdDel = (string)"delete from stockCharacteristics "
		+ " where " + mto::selChara(market_, idate_);
	GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmdDel.c_str());

	return;
}

void OCharaEAticker::wc_write_from_bin()
{
	// Write the binary file information.
	int size = vTicker_.size();
	for( int i=0; i<size; ++i )
	{
		// Write
		string ticker = vTicker_[i];
		int nquotes = vNQuotes_[i];
		if( nquotes > 10 )
		{
			string uid = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate_);
			double open = vOpen_[i]; // Get open from the tick data
			if( open <= 0 && uid.size() > 2 ) // Get open from QAI
				open = wc_get_open_QAI( uid );

			int tickValid = 0;
			if( vMaxCross_[i] < max_msecs_single_cross_ && vSumCross_[i] < max_msecs_ticker_cross_ )
				tickValid = 1;

			string cmd = (string)"insert into stockCharacteristics "
				+ " (idate, symbol, market, uniqueID, open_, close_, nTrades, nQuotes, "
				+ " volume, volatility, medSprd, tickValid) "
				+ " values ( "
				+ itos(idate_) + ", "
				+ quoteN(ticker) + ", "
				+ quoteN(mto::code(market_)) + ", "
				+ quoteN(uid) + ", "
				+ dtosN0n( open, 6 ) + ", "
				+ dtosN0n( vClose_[i], 6 ) + ", "
				+ itos( vNTrades_[i] ) + ", "
				+ itos( vNQuotes_[i] ) + ", "
				+ itos( vVolume_[i] ) + ", "
				+ dtosN0n( vVolatility_[i], 6 ) + ", "
				+ dtosN0n( vMedSprd_[i], 6 ) + ", "
				+ itos( tickValid ) + ")";
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
		}

	}

	// Sedol is same as ticker:
	// Small European exchanges 20070402 - 20070731
	// AS, AG, AK, AQ 20070402 - 20080102
	if( (("AS" == market_ || "AG" == market_ || "AK" == market_ || "AQ" == market_) && idate_ >= 20070402 && idate_ <= 20080102)
		|| (("ED" == market_ || "EM" == market_ || "EZ" == market_ || "EO" == market_ || "EX" == market_
			|| "C" == market_ || "W" == market_ || "Y" == market_) && idate_ >= 20070402 && idate_ <= 20080731)
		)
	{
		string cmd = (string)"update stockCharacteristics "
			+ " set sedol = symbol "
			+ " where " + mto::selChara(market_, idate_);
		GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
	}
	
	return;
}

void OCharaEAticker::wc_create_rows()
{
	vector<vector<string> > vvPrev;
	string cmd = (string)" select symbol, sedol "
		+ " from stockCharacteristics "
		+ " where " + mto::selChara(market_, idate_prev_);
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvPrev);
	for( vector<vector<string> >::iterator it = vvPrev.begin(); it != vvPrev.end(); ++it )
	{
		string symbol = trim( (*it)[0] );
		string uid = GTH::Instance()->get(market_)->TickerToUnique(symbol, idate_);
		string sedol = trim( (*it)[1] );

		string cmd = (string)" insert into stockCharacteristics "
			+ " (idate, symbol, uniqueID, sedol, market ) "
			+ " values (" 
			+ itos(idate_) + ", "
			+ quoteN(symbol) + ", "
			+ quoteN(uid) + ", "
			+ quoteN(sedol) + ", "
			+ quoteN(mto::code(market_)) + ") ";
		GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
	}
	return;
}

void OCharaEAticker::wc_fill_sedol()
{
	// Today's UID's
	set<string> uids;
	{
		vector<vector<string> > vvUID;
		string cmd = (string)"select uniqueID "
			+ " from stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_)
			+ " and uniqueID is not null ";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUID);
		for( vector<vector<string> >::iterator it = vvUID.begin(); it != vvUID.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.insert( trim( (*it)[0] ) );
		}
	}

	if( !uids.empty() )
	{
		// find Sedol.
		vector<vector<string> > vvQAI;
		string cmdQAI = (string)"SELECT i.Code, i.Sedol "
			+ " FROM GPrcInfo2 i "
			+ " where " + mto::selInfo(market_);
		GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);

		for( vector<vector<string> >::iterator it = vvQAI.begin(); it != vvQAI.end(); ++it )
		{
			string code = trim( (*it)[0] );
			string sedol6 = trim( (*it)[1] );
			if( !code.empty() && !sedol6.empty() )
			{
				string uid = uidHead_ + code;
				if( uids.count(uid) )
				{
					string sedol = sedol6to7(sedol6);

					string cmd = (string)" update stockCharacteristics "
					+ " set sedol = " + quoteN(sedol)
					+ " where idate = " + itos(idate_)
					+ " and market = " + quoteN(mto::code(market_))
					+ " and uniqueID = " + quoteN(uid);
					GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
				}
			}
		}
	}
	return;
}