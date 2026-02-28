#include <jl_tickData/OCharaEAsedol.h>
#include <jl_lib/mto.h>
#include <jl_lib/GTH.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <algorithm>
#define WRITE_DB
using namespace std;

OCharaEAsedol::OCharaEAsedol(string market, int idate, int idate1, int idate40)
:OCharaEAbase(market, idate, idate1, idate40)
{}

OCharaEAsedol::~OCharaEAsedol()
{}

void OCharaEAsedol::write_chara()
{
	wc_clear_day();

	/* This function needs to be modified to avoid looping symbols. */
	wc_create_rows(); // in case Bloomberg failed.
	wc_fill_uid();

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
		wc_fillup_QAI_only();
		wc_fillup_prevChara();	// Fill open and close from last day's close, if still null.
	}
	wc_fill_currency();
	
	return;
}

void OCharaEAsedol::wc_clear_day()
{
	//string cmdDel = (string)"update stockCharacteristics set isin = null, uniqueID = null, "
	string cmdDel = (string)"update stockCharacteristics set uniqueID = null, "
		+ " secType = null, open_ = null, high = null, low = null, "
		+ " close_ = null, adjust = null, cumAdjust = null, nTrades = null, nQuotes = null, volume = null, "
		+ " volatility = null, medSprd = null, medNTrades = null, medNQuotes = null, medVolume = null, "
		+ " medVolatility = null, medMedSprd = null, tickValid = null, inUniverse = null "
		+ " where idate = " + itos( idate_ )
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmdDel.c_str());

	return;
}


/*
void OCharaEAsedol::wc_fill_uid()
{
	vector<vector<string> > vvToday;
	string cmdT = (string)" select symbol "
		+ " from stockCharacteristics "
		+ " where idate = " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdT, &vvToday);

	set<string> tickers;
	for( vector<vector<string> >::iterator it = vvToday.begin(); it != vvToday.end(); ++it )
	{
		string ticker = trim( (*it)[0] );
		if( !ticker.empty() )
			tickers.insert( ticker );
	}

	for( set<string>::iterator it = tickers.begin(); it != tickers.end(); ++it )
	{
		string ticker = *it;
		string uid = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate_);
		if( !uid.empty() )
		{
			string cmd = (string)"update stockCharacteristics "
				+ " set "
				+ " uniqueID = " + quoteN(uid)
				+ " where idate = " + itos(idate_)
				+ " and symbol = " + quoteN(ticker)
				+ " and market = " + quoteN(mto::code(market_));
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
		}
	}

	return;
}
*/

void OCharaEAsedol::wc_fill_uid()
{
	vector<vector<string> > vvToday;
	string cmdT = (string)" select symbol "
		+ " from stockCharacteristics "
		+ " where idate = " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdT, &vvToday);

	vector<string> tickers;
	for( vector<vector<string> >::iterator it = vvToday.begin(); it != vvToday.end(); ++it )
	{
		string ticker = trim( (*it)[0] );
		if( !ticker.empty() )
			tickers.push_back( ticker );
	}

	/* Make tickers unique. */
	std::sort( tickers.begin(), tickers.end() );
	vector<string>::iterator end = std::unique( tickers.begin(), tickers.end() );
	tickers.erase( end, tickers.end() );
	vector<string> uids;
	for( vector<string>::iterator it = tickers.begin(); it != tickers.end(); ++it )
	{
		string ticker = *it;
		string uid = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate_);
		if( uid.empty() )
			uids.push_back( "NULL" );
		else
			uids.push_back(uid);
	}

	update_chara_table_column("uniqueID", tickers, uids, "symbol", "string");

	return;
}

/*
void OCharaEAsedol::wc_write_from_bin()
{
	vector<vector<string> > vvToday;
	string cmdT = (string)" select symbol "
		+ " from stockCharacteristics "
		+ " where idate = " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdT, &vvToday);

	set<string> tickers;
	for( vector<vector<string> >::iterator it = vvToday.begin(); it != vvToday.end(); ++it )
	{
		string ticker = trim( (*it)[0] );
		if( !ticker.empty() )
			tickers.insert( ticker );
	}

	// Write the binary file information.
	int size = vTicker_.size();
	for( int i=0; i<size; ++i )
	{ 
		// Write
		string ticker = vTicker_[i];
		if( tickers.count(ticker) )
		{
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

				string cmd = (string)"update stockCharacteristics "
					+ " set "
					+ " open_ = " + dtosN0n( open, 6 ) + ", "
					+ " close_ = " + dtosN0n( vClose_[i], 6 ) + ", "
					+ " high = " + dtosN0n( vHigh_[i], 6 ) + ", "
					+ " low = " + dtosN0n( vLow_[i], 6 ) + ", "
					+ " nTrades = " + itos( vNTrades_[i] ) + ", "
					+ " nQuotes = " + itos( vNQuotes_[i] ) + ", "
					+ " volume = " + itos( vVolume_[i] ) + ", "
					+ " volatility = " + dtosN0n( vVolatility_[i], 6 ) + ", "
					+ " medSprd = " + dtosN0n( vMedSprd_[i], 6 ) + ", "
					+ " tickValid = " + itos( tickValid )
					+ " where idate = " + itos(idate_)
					+ " and symbol = " + quoteN(ticker)
					+ " and market = " + quoteN(mto::code(market_));
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
		}
	}
	
	return;
}
*/

void OCharaEAsedol::wc_write_from_bin()
{
	vector<vector<string> > vvToday;
	string cmdT = (string)" select symbol "
		+ " from stockCharacteristics "
		+ " where idate = " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdT, &vvToday);

	set<string> tickers;
	for( vector<vector<string> >::iterator it = vvToday.begin(); it != vvToday.end(); ++it )
	{
		string ticker = trim( (*it)[0] );
		if( !ticker.empty() )
			tickers.insert( ticker );
	}

	// Write the binary file information.
	int size = vTicker_.size();
	vector<string> vect_open(size);
	vector<string> vect_close(size);
	vector<string> vect_high(size);
	vector<string> vect_low(size);
	vector<string> vect_nTrades(size);
	vector<string> vect_nQuotes(size);
	vector<string> vect_volume(size);
	vector<string> vect_volatility(size);
	vector<string> vect_medSprd(size);
	vector<string> vect_tickValid(size);
	
	for( int i=0; i<size; ++i )
	{ 
		string ticker = vTicker_[i];
		if( tickers.count(ticker) )
		{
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

				vect_open[i] = dtosN0n( open, 6 );
				vect_close[i] = dtosN0n( vClose_[i], 6 );
				vect_high[i] = dtosN0n( vHigh_[i], 6 );
				vect_low[i] = dtosN0n( vLow_[i], 6 );
				vect_nTrades[i] = itos( vNTrades_[i] );
				vect_nQuotes[i] = itos( vNQuotes_[i] );
				vect_volume[i] = itos( vVolume_[i] );
				vect_volatility[i] = dtos( vVolatility_[i], 6 );
				vect_medSprd[i] = dtosN0n( vMedSprd_[i], 6 );
				vect_tickValid[i] = itos( tickValid );
			}
			else
			{
				vect_open[i] = "NULL";
				vect_close[i] = "NULL";
				vect_high[i] = "NULL";
				vect_low[i] = "NULL";
				vect_nTrades[i] = "NULL";
				vect_nQuotes[i] = "NULL";
				vect_volume[i] = "NULL";
				vect_volatility[i] = "NULL";
				vect_medSprd[i] = "NULL";
				vect_tickValid[i] = "NULL";
			}
		}
		else
		{
			vect_open[i] = "NULL";
			vect_close[i] = "NULL";
			vect_high[i] = "NULL";
			vect_low[i] = "NULL";
			vect_nTrades[i] = "NULL";
			vect_nQuotes[i] = "NULL";
			vect_volume[i] = "NULL";
			vect_volatility[i] = "NULL";
			vect_medSprd[i] = "NULL";
			vect_tickValid[i] = "NULL";
		}
	}
	update_chara_table_column( "open_", vTicker_, vect_open, "symbol", "numeric" );
	update_chara_table_column( "close_", vTicker_, vect_close, "symbol", "numeric" );
	update_chara_table_column( "high", vTicker_, vect_high, "symbol", "numeric");
	update_chara_table_column( "low", vTicker_, vect_low, "symbol", "numeric");
	update_chara_table_column( "nTrades", vTicker_, vect_nTrades, "symbol", "numeric");
	update_chara_table_column( "nQuotes", vTicker_, vect_nQuotes, "symbol", "numeric");
	update_chara_table_column( "volume", vTicker_, vect_volume, "symbol", "numeric");
	update_chara_table_column( "volatility", vTicker_, vect_volatility, "symbol", "numeric");
	update_chara_table_column( "medSprd", vTicker_, vect_medSprd, "symbol", "numeric");
	update_chara_table_column( "tickValid", vTicker_, vect_tickValid, "symbol", "numeric");
	return;
}

void OCharaEAsedol::wc_create_rows()
{
	double rat = 0;
	int nToday = 0;
	set<string> symbols;
	{
		// # of rows today.
		vector<vector<string> > vvToday;
		string cmdT = (string)" select symbol "
			+ " from stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdT, &vvToday);
		for( vector<vector<string> >::iterator it = vvToday.begin(); it != vvToday.end(); ++it )
			symbols.insert( trim( (*it)[0] ) );

		// # of rows yesterday.
		vector<vector<string> > vvPrev;
		string cmdP = (string)" select count(*) "
			+ " from stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_prev_);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdP, &vvPrev);

		if( !vvToday.empty() && !vvPrev.empty() )
		{
			nToday = vvToday.size();
			int nPrev = atoi( vvPrev[0][0].c_str() );
			if( nPrev > 1e-6 )
				rat = (double)nToday/nPrev;
			else
				rat = 1;
		}
	}

	// if there are too few rows, create rows from last trading day.
	if( nToday < 10 )
	{
		vector<vector<string> > vvPrev;
		string cmd = (string)" select symbol, sedol, currency "
			+ " from stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_prev_);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvPrev);
		for( vector<vector<string> >::iterator it = vvPrev.begin(); it != vvPrev.end(); ++it )
		{
			string symbol = trim( (*it)[0] );
			if( !symbols.count( symbol ) )
			{
				string uid = GTH::Instance()->get(market_)->TickerToUnique(symbol, idate_);
				string sedol = trim( (*it)[1] );
				string currency = trim( (*it)[2] );

				string cmd = (string)" insert into stockCharacteristics "
					+ " (idate, symbol, uniqueID, sedol, currency, market ) "
					+ " values (" 
					+ itos(idate_) + ", "
					+ quoteN(symbol) + ", "
					+ quoteN(uid) + ", "
					+ quoteN(sedol) + ", "
					+ quoteN(currency) + ", "
					+ quoteN(mto::code(market_)) + ") ";
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
		}
	}
	else if( "AK" == market_ || "AQ" == market_ ) // if there are enough rows, change KRW to 100KRW
	{
		string cmd = (string)" update stockcharacteristics "
			+ " set currency = '100KRW' "
			+ " where " + mto::selChara(market_, idate_);
		GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
	}

	return;
}