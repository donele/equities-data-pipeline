#include <jl_tickData/ODayTSXChara.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GEX.h>
#include <jl_lib/GTH.h>
#include <jl_tickData/TwentyDays.h>
#include "optionlibs/TickData.h"
#include <algorithm>
#include <string>
#include <map>
#define WRITE_DB
using namespace std;

//#define PRICE_LIMIT_LOOSE 1.1
//#define PRICE_LIMIT_TIGHT 1.3
#define PRICE_LIMIT_LOOSE 0.25
#define PRICE_LIMIT_TIGHT 0.25
#define SHARE_LIMIT_LOOSE 18000.
#define SHARE_LIMIT_TIGHT 22000.
#define N_TRADES_LIMIT_LOOSE 35.
#define N_TRADES_LIMIT_TIGHT 65.
#define MIN_MED_SPRD 0.00008
#define MAX_MED_SPRD 0.02

ODayTSXChara::ODayTSXChara()
{}

ODayTSXChara::ODayTSXChara(int idate)
:idate_(idate),
dataok_(false),
volume_(0),
nTrades_(0),
open_(0),
close_(0),
high_(0),
low_(0),
market_("CJ"),
nQuotes_(0),
medSprd_(0)
{
	double hour_open = 9.5;
	double hour_close = 16;

	msecOpen_ = hour_open*60.0*60.0*1000.0;
	msecClose_ = hour_close*60.0*60.0*1000.0;
	msec_15min_ = 15.0*60.0*1000.0;

	// Today
	char temp_sdate[10];
	sprintf( temp_sdate, "%d", idate_ );
	sdate_ = temp_sdate;
	qdate_ = sdate_.substr(4,2) + "/" + sdate_.substr(6,2) + "/" + sdate_.substr(2,2);

	// Get the last trading day
	QuoteTime today(idate_,120000,"ET");
	idate_prev_ = (int)GEX::Instance()->get(market_)->PrevClose(today).Date();
	char temp_sdate_prev[10];
	sprintf( temp_sdate_prev, "%d", idate_prev_ );
	sdate_prev_ = temp_sdate_prev;
	qdate_prev_ = sdate_prev_.substr(4,2) + "/" + sdate_prev_.substr(6,2) + "/" + sdate_prev_.substr(2,2);

	include_list_.push_back("ACE.A");
	include_list_.push_back("AEU.UN");
	include_list_.push_back("AG.UN");
	include_list_.push_back("CHB");
	include_list_.push_back("CM.PR.I");
	include_list_.push_back("DFE");
	include_list_.push_back("HSL");
	include_list_.push_back("LFE");
	include_list_.push_back("NWH.UN");
	include_list_.push_back("PGM");
	include_list_.push_back("RTL");
	include_list_.push_back("RV");
	include_list_.push_back("SES");
	include_list_.push_back("ST");

	exclude_list_.push_back("XIU");
	exclude_list_.push_back("WJA"); // Westjet is restricted.
	//exclude_list_.push_back("FCE.UN"); // removed from the exclude list 20140429.
	exclude_list_.push_back("TRZ.B");
	exclude_list_.push_back("T");
	exclude_list_.push_back("ABC");
	//exclude_list_.push_back("CGG"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("GLG"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("HF"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("MGO"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("MMM"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("MSV"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("SVM"); // removed from the exclude list 20140429.
	//exclude_list_.push_back("TRE"); // removed from the exclude list 20140429.
	exclude_list_.push_back("AC.B"); // added to the exclude list 20140429.
	exclude_list_.push_back("EIF"); // added to the exclude list 20140429.

	exclude_extension_list_.push_back(".S");
}

ODayTSXChara::~ODayTSXChara()
{}

void ODayTSXChara::fill_trade(string& symbol, TradeInfo& trade)
{
	int msecs = trade.msecs;
	double price = trade.price;
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		volume_ += trade.qty;
		++nTrades_;
		if ( nTrades_ == 1 )
		{
			high_ = price;
			low_ = price;
		}
		else
		{
			if (price > high_)
				high_ = price;
			else if (price < low_)
				low_ = price;
		}
	}

	return;
}

void ODayTSXChara::fill_quote(string& symbol, QuoteInfo& quote)
{
	int msecs = quote.msecs;
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		double bid = quote.bid;
		double ask = quote.ask;
		double mid = get_mid( bid, ask );

		if( mid > 0 )
		{
			double sprd = (ask - bid)/mid;
			if ( sprd < 0.1 )
			{
				++nQuotes_;
				vSprd_.push_back(sprd);
				if( msecs < msecOpen_ + msec_15min_ )
					open_ = mid;
				close_ = mid;
				vMsec_.push_back(msecs);
				vAsk_.push_back(ask);
				vBid_.push_back(bid);
			}
		}
	}

	return;
}

void ODayTSXChara::start_name( string& symbol )
{
	clear();
	return;
}

void ODayTSXChara::finish_name( string& symbol )
{
	//if( volume_ > 0 && nTrades_ > 0 )
	{
		double volat = volatility_n( vMsec_, vBid_, vAsk_, market_ );
		sort( vSprd_.begin(), vSprd_.end() );
		int vSprdSize = vSprd_.size();
		if( vSprdSize > 0 )
		{
			if( vSprdSize != vSprdSize/2*2 )
				medSprd_ = vSprd_[vSprdSize/2];
			else
				medSprd_ = (vSprd_[vSprdSize/2-1] + vSprd_[vSprdSize/2])/2.0;
		}

		vTicker_.push_back( symbol );
		vVolume_.push_back( volume_ );
		vVolatility_.push_back( volat );
		vNTrades_.push_back( nTrades_ );
		vOpen_.push_back( open_ );
		vClose_.push_back( close_ );
		vHigh_.push_back(high_);
		vLow_.push_back(low_);
		vNQuotes_.push_back( nQuotes_ );
		vMedSprd_.push_back( medSprd_ );
	}

	clear();

	return;
}

void ODayTSXChara::clear()
{
	vMsec_.clear();
	vBid_.clear();
	vAsk_.clear();
	vSprd_.clear();
	volume_ = 0;
	nTrades_ = 0;
	open_ = -1;
	close_ = -1;
	high_ = -1;
	low_ = -1;
	nQuotes_ = 0;
	medSprd_ = -1;

	return;
}

void ODayTSXChara::finish_day()
{
	return;
}

//
// Part I. Delete the existing entry if any. Create the entries for the day.
//

void ODayTSXChara::write_chara()
{
	vector<vector<string> > records;
	string cmd0 = (string)"select * from stockCharacteristics "
		+ " where idate = " + itos(idate_);
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

	if( records.size() != 0 )
	{
		string cmdDel = (string)"update stockCharacteristics set uniqueID = null, "
			+ " volume = null, volatility = null, ntrades = null, medvolume = null, medvolatility = null, "
			+ " medntrades = null, open_ = null, high = null, low = null, close_ = null, adjust = null, "
			+ " cumadjust = null, market = ' ', sectype = null, ustraded = null, inuniverse = null, "
			+ " nquotes = null, mednquotes = null, medsprd = null, medmedsprd = null "
			+ " where idate = " + itos( idate_ );
		GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmdDel.c_str());
	}
	// Check tickDataOK
	vector<vector<string> > vvOK;
	string cmdOK = (string)"SELECT quoteContinuous, enoughStock "
		+ " FROM tickDataOK "
		+ " WHERE (idate = " + sdate_ + ")" + mto::andMarketSel(market_);
	GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmdOK.c_str(), &vvOK );
	if( !vvOK.empty() )
		if( atoi( vvOK[0][0].c_str() ) == 1 && atoi( vvOK[0][1].c_str() ) == 1 )
			dataok_ = 1;

	if( dataok_ )
	{
		// Write the binary file information.
		int size = vTicker_.size();

		for( int i=0; i<size; ++i ) // Ticker loop.
		{
			// Write
			string uid = get_uid( vTicker_[i] );

			double open = vOpen_[i]; // Get open from the tick data
			if( open <= 0 && !uid.empty() && uid.size() > 2 ) // Get open from QAI
			{
				string code = uid.substr( 2,uid.size()-2 );
				vector<vector<string> > vvOpen;
				string cmdQAI = (string)"SELECT d.Open_ "
					+ " FROM CPrcInfo i inner join CPrcDly d on d.Code = i.Code "
					+ " where d.Date_ = '" + qdate_ + "' "
					+ " and i.Code = " + code;
				GODBC::Instance()->get("qai")->ReadTable( cmdQAI, &vvOpen );

				if( !vvOpen.empty() )
				{
					double temp_open = atof( vvOpen[0][0].c_str() );
					if( temp_open > 0 )
						open = temp_open;
				}
			}

			// read from table
			string ticker = vTicker_[i];
			vector<vector<string> > records;
			string cmd0 = (string)"select * from stockCharacteristics "
				+ " where idate = " + itos(idate_)
				+ " and ticker = " + quoteN(ticker);
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

			if( 0 == records.size() )
			{
				string cmd = (string)"insert into stockCharacteristics "
					+ "(idate, ticker, uniqueID, volume, volatility, "
					+ "nTrades, open_, close_, market, high, low, nQuotes, medSprd) "
					+ "values ( "
					+ itos( idate_ ) + ", "
					+ "'" + vTicker_[i] + "', "
					+ quoteN(uid) + ", "
					+ itos( vVolume_[i] ) + ", "
					+ dtosN0n( vVolatility_[i], 6 ) + ", "
					+ itos( vNTrades_[i] ) + ", "
					+ dtosN0n( open, 10 ) + ", "
					+ dtosN0n( vClose_[i], 6 ) + ", "
					+ "' ', "
					+ dtosN0n( vHigh_[i], 6 ) + ", "
					+ dtosN0n( vLow_[i], 6 ) + ", "
					+ itos( vNQuotes_[i] ) + ", "
					+ dtosN0n( vMedSprd_[i], 6 )
					+ ")";
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
			}
			else
			{
				// update tickDataOK
				string cmd = (string)"update stockCharacteristics "
					+ " set uniqueID = " + quoteN(uid) + ", "
					+ " volume = " + itos( vVolume_[i] ) + ", "
					+ " volatility = " + dtosN0n( vVolatility_[i], 6 ) + ", "
					+ " nTrades = " + itos( vNTrades_[i] ) + ", "
					+ " open_ = " + dtosN0n( open, 10 ) + ", "
					+ " close_ = " + dtosN0n( vClose_[i], 6 ) + ", "
					+ " market = ' ', "
					+ " high = " + dtosN0n( vHigh_[i], 6 ) + ", "
					+ " low = " + dtosN0n( vLow_[i], 6 ) + ", "
					+ " nQuotes = " + itos( vNQuotes_[i] ) + ", "
					+ " medSprd = " + dtosN0n( vMedSprd_[i], 6 )
					+ " where idate = " + itos(idate_)
					+ " and ticker = " + quoteN(vTicker_[i]);
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
		}
	}
	else
	{
		// tickData is bad. Write some variables from QAI.

		// Read QAI table for volume, open and close
		vector<vector<string> > vvQAI;
		string cmdQAI = (string)"SELECT i.Code, d.Volume, d.Open_, d.Close_, i.CurrEx "
			+ " FROM CPrcInfo i inner join CPrcDly d on d.Code = i.Code "
			+ " where d.Date_ = '" + qdate_ + "' ";
		GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);

		if( !vvQAI.empty() )
		{
			int size = vvQAI.size();
			for( int i=0; i<size; ++i )
			{
				// Write
				string uid = mto::uidHead(market_) + trim(vvQAI[i][0]);
				string ticker = GTH::Instance()->get(market_)->UniqueToTicker(uid, idate_);
				if( !ticker.empty() )
				{
					// Read market from stockCharacteristics table
					vector<vector<string> > vvMarket;
					string cmdMarket = (string)"SELECT market "
						+ " FROM stockCharacteristics "
						+ " WHERE uniqueID = '" + uid + "' "
						+ " order by idate desc"; // order by date.
					GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmdMarket, &vvMarket );
					string market = vvQAI[i][4];
					if( !vvMarket.empty() )
						market = trim(vvMarket[0][0]);
					if( market.empty() ) // Market cannot be NULL. Feb 2013.
						market = " ";

					// read from table
					vector<vector<string> > records;
					string cmd0 = (string)"select * from stockCharacteristics "
						+ " where idate = " + itos(idate_)
						+ " and ticker = " + quoteN(ticker);
					GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

					if( 0 == records.size() )
					{
						/*
						string volume = vvQAI[i][1];
						string open = vvQAI[i][2];
						string close = vvQAI[i][3];
						*/
						string volume = vvQAI[i][1].empty() ? "NULL" : vvQAI[i][1];
						string open = vvQAI[i][2].empty() ? "NULL" : vvQAI[i][2];
						string close = vvQAI[i][3].empty() ? "NULL" : vvQAI[i][3];
						string cmd = (string)"insert into stockCharacteristics "
							+ "(idate, ticker, uniqueID, volume, open_, close_, market) "
							+ "values ( "
							+ itos( idate_ ) + ", "
							+ quoteN( ticker ) + ", "
							+ quoteN( uid ) + ", "
							+ volume + ", "
							+ open + ", "
							+ close + ", "
							+ quoteN( market ) + ")";
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
					}
					else
					{
						/*
						string volume = vvQAI[i][1];
						string open = vvQAI[i][2];
						string close = vvQAI[i][3];
						*/
						string volume = vvQAI[i][1].empty() ? "NULL" : vvQAI[i][1];
						string open = vvQAI[i][2].empty() ? "NULL" : vvQAI[i][2];
						string close = vvQAI[i][3].empty() ? "NULL" : vvQAI[i][3];
						string cmd = (string)"update stockCharacteristics "
							+ " set uniqueID = " + quoteN(uid) + ", "
							+ " volume = " + volume + ", "
							+ " open_ = " + open + ", "
							+ " close_ = " + close + ", "
							+ " market = " + quoteN( market )
							+ " where idate = " + itos(idate_)
							+ " and ticker = " + quoteN(ticker);
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
					}
				}
			}
		}
		else // Neither QAI nor tick data is available.
		{
			// Read last available date from stockCharacteristics table
			vector<vector<string> > vvChara;
			string cmdChara = (string)"SELECT ticker, uniqueID, close_, market "
				+ " FROM stockCharacteristics "
				+ " WHERE idate = ( select max(idate) from stockCharacteristics where idate < " + sdate_ + ")";
			GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmdChara, &vvChara );

			if( !vvChara.empty() )
			{
				int size = vvChara.size();
				for( int i=0; i<size; ++i )
				{
					string ticker = trim( vvChara[i][0] );
					string uid = trim( vvChara[i][1] );
					// Set open and close as the last available close.
					double last_close = atof( vvChara[i][2].c_str() );
					double open = last_close;
					double close = last_close;
					string market = trim( vvChara[i][3] );
					if( market.empty() ) // market cannot be NULL. Feb 2013.
						market = " ";

					// read from table
					vector<vector<string> > records;
					string cmd0 = (string)"select * from stockCharacteristics "
						+ " where idate = " + itos(idate_)
						+ " and ticker = " + quoteN(ticker);
					GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

					if( 0 == records.size() )
					{
						string cmd = (string)"insert into stockCharacteristics "
							+ "(idate, ticker, uniqueID, "
							+ " open_, close_, market ) "
							+ "values ( "
							+ itos( idate_ ) + ", "
							+ "'" + ticker + "', "
							+ quoteN(uid) + ", "
							+ dtosN0n( open, 6 ) + ", "
							+ dtosN0n( close, 6 ) + ", "
							+ "'" + market + "')";
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
					}
					else
					{
						string cmd = (string)"update stockCharacteristics "
							+ " set uniqueID = " + quoteN(uid) + ", "
							+ " open_ = " + dtosN0n( open, 6 ) + ", "
							+ " close_ = " + dtosN0n( close, 6 ) + ", "
							+ " market = " + quoteN(market)
							+ " where idate = " + itos(idate_)
							+ " and ticker = " + quoteN(ticker);
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
					}
				}
			}
		}
	}

	return;
}

//
// Part II. Median values.
//

void ODayTSXChara::write_med()
{
	// Write the medians.
	// 1. Read 40 trading days from the stockCharacteristics.
	// 2. Fill map<string, TwentyDayMedian> m_id_20.

	map<string, TwentyDays> m_id_20;

	QuoteTime today(idate_,120000,"ET");
	int idate40 = (int)GEX::Instance()->get(market_)->AddTradeTime(today,-40.0).Date();
	char temp_sdate40[10];
	sprintf( temp_sdate40, "%d", idate40 );
	string sdate40 = temp_sdate40;

	// read stockCharacteristics table
	vector<vector<string> > vv40;
	string cmd = (string)"SELECT uniqueID, volume, volatility, nTrades, nQuotes, medSprd, idate "
		+ " FROM stockCharacteristics "
		+ " WHERE idate > " + sdate40 + ""
		+ " and idate <= " + sdate_
		+ " order by idate "; // order by date.
	GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &vv40 );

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
#ifdef WRITE_DB
		for( map<string, TwentyDays>::iterator it = m_id_20.begin(); it != m_id_20.end(); ++it )
		{
			if( !it->first.empty() )
				it->second.write_med("uniqueID", it->first, idate_, market_);
		}
#endif
	}
	return;
}

//
// Part III. InUniverse field.
//

void ODayTSXChara::write_inUniv()
{
	// read stockCharacteristics table
	vector<vector<string> > vvUniv;
	string cmd = (string)"SELECT ticker, uniqueID, close_, medVolume, medNTrades, medVolatility, medMedSprd, sectype "
		+ " FROM stockCharacteristics "
		+ " WHERE (idate = " + sdate_ + ")"
		+ " and (market = 'J' or market = 'V')";
	GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &vvUniv );

	if( vvUniv.size() > 0 )
	{
		// Read the last trading day form the stockCharacteristics
		vector<vector<string> > vvLast;
		string cmd = (string)"SELECT uniqueID, inUniverse "
			+ " FROM stockCharacteristics "
			+ " WHERE (idate = " + sdate_prev_ + ")";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &vvLast );

		// Sort the last trading day information
		map<string, int> m_last_inUniv;
		if( !vvLast.empty() )
		{
			for( int il=0; il<vvLast.size(); ++il )
			{
				string uid = trim(vvLast[il][0]);
				if( !uid.empty() )
				{
					int inUniv = atoi( vvLast[il][1].c_str() );
					if( inUniv != 1 )
						inUniv = 0;
					m_last_inUniv[uid] = inUniv;
				}
			}
		}

		// Loop over the tickers from the today's stockCharacteristics
		vector<vector<string> >::iterator it_row;
		for( it_row = vvUniv.begin(); it_row != vvUniv.end(); ++it_row )
		{
			string ticker = trim( (*it_row)[0] );
			string uid = trim( (*it_row)[1] );
			double close = atof( (*it_row)[2].c_str() );
			double medVolume = atof( (*it_row)[3].c_str() );
			double medNTrades = atof( (*it_row)[4].c_str() );
			double medVolat = atof( (*it_row)[5].c_str() );
			double medMedSprd = atof( (*it_row)[6].c_str() );
			string sectype = trim((*it_row)[7]);

			int inUniv = 0;
			bool valid_sectype = "A" == sectype || "C" == sectype || "I" == sectype || "T" == sectype || 
											"U" == sectype || (idate_ < 20090320 && "F" == sectype) || (idate_ >= 20131009 && "S" == sectype);
			if( !uid.empty() && !is_excluded( ticker ) && valid_sectype )
			{
				if( medVolat > 0 && medMedSprd >= MIN_MED_SPRD && medMedSprd <= MAX_MED_SPRD )
				{
					if( m_last_inUniv[uid] == 1 ) // in Univ last day
					{
						if(close>PRICE_LIMIT_LOOSE && medVolume>=SHARE_LIMIT_LOOSE && medNTrades>=N_TRADES_LIMIT_LOOSE)
							inUniv=1;
					}
					else // not in univ last day
					{
						if(close>PRICE_LIMIT_TIGHT && medVolume>=SHARE_LIMIT_TIGHT && medNTrades>=N_TRADES_LIMIT_TIGHT)
							inUniv=1;
					}
				}

				if( inUniv == 0 && to_be_included( ticker ) )
				{
					if( medVolat > 0 && medMedSprd > 0 && medVolume > 0 && medNTrades > 0 )
						inUniv = 1;
				}
			}

			// write the DB
			if( !ticker.empty() )
			{
				string cmd = (string)"update stockCharacteristics "
					+ " set inUniverse = " + itos(inUniv)
					+ " where ticker = '" + ticker + "'"
					+ " and idate = " + sdate_;
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
			}
		}
	}

	return;
}

//
// Part IV. Some information from QAI database.
//

void ODayTSXChara::write_qai()
{
	// Write adjust, market and secType.

	// read stockCharacteristics table
	vector<vector<string> > records;
	{
		string cmd = (string)"SELECT uniqueID, adjust "
			+ " FROM stockCharacteristics "
			+ " WHERE (idate = " + sdate_ + ")"
			+ " and uniqueID is not null ";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &records );
	}

	// Previous cumAdjust
	map<string, double> m_last_cumAdjust;
	{
		vector<vector<string> > vvCumAdj;
		string cmd = (string)" select uniqueID, cumAdjust "
			+ " from stockcharacteristics "
			+ " where idate = " + sdate_prev_
			+ " and uniqueID is not null";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &vvCumAdj );

		for( vector<vector<string> >::iterator it = vvCumAdj.begin(); it != vvCumAdj.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
			{
				double cumAdjPrev = atof( (*it)[1].c_str() );
				m_last_cumAdjust.insert( make_pair(uid, cumAdjPrev) );
			}
		}
	}

	// Read QAI table for today and the last trading day, for secType, market and adjust,
	vector<vector<string> > vvQAI;
	{
		string cmdQAI = (string)"SELECT i.Code, d.Date_, i.secType, d.Close_, d.TotRet, d.CCFactor, i.CurrEx "
			+ " FROM CPrcInfo i inner join CPrcDly d on d.Code = i.Code "
			+ " where d.Date_ = '" + qdate_ + "' or d.Date_ = '" + qdate_prev_ + "' "
			+ " order by d.Date_";
		GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);
	}

	// Sort the QAI information
	map<string, int> m_uid_index_prev;
	map<string, int> m_uid_index_today;
	if( !vvQAI.empty() )
	{
		for( int q1=0; q1<vvQAI.size(); ++q1 )
		{
			string uid = mto::uidHead(market_) + trim( vvQAI[q1][0] );
			string qai_date = trim( vvQAI[q1][1] );
			int pos1 = qai_date.find("-",0);
			int pos2 = qai_date.find("-",pos1+1);
			int qai_yyyy = atoi( qai_date.substr(0, 4).c_str() );
			int qai_mm = atoi( qai_date.substr(pos1+1, pos2-pos1-1).c_str() );
			int qai_dd = atoi( qai_date.substr(pos2+1,2).c_str() );
			int qai_idate = qai_yyyy*10000 + qai_mm*100 + qai_dd;
			if( qai_idate == idate_prev_ )
				m_uid_index_prev[uid] = q1;
			else if( qai_idate == idate_ )
				m_uid_index_today[uid] = q1;
		}
	}

	// high and low from QAI
	map<string, pair<double, double> > m_uid_high_low;
	{
		vector<vector<string> > vvQAI;
		string cmd = (string)" select code, high, low "
			+ " from cprcdly "
			+ " where date_ = " + quoteN(itoq(idate_));
		GODBC::Instance()->get("qai")->ReadTable(cmd, &vvQAI);
		for( vector<vector<string> >::iterator it = vvQAI.begin(); it != vvQAI.end(); ++it )
		{
			string uid = mto::uidHead(market_) + trim( (*it)[0] );
			string high_str = (*it)[1];
			string low_str = (*it)[2];
			if( !uid.empty() && !high_str.empty() && !low_str.empty() )
			{
				double high = atof( (*it)[1].c_str() );
				double low = atof( (*it)[2].c_str() );
				m_uid_high_low[uid] = pair<double, double>(high, low);
			}
			else
			{
				double high = -1.0;
				double low = -1.0;
				m_uid_high_low[uid] = pair<double, double>(high, low);
			}
		}
	}

	// Loop over the uid's from the stockCharacteristics
	vector<vector<string> >::iterator it_row;
	for( it_row = records.begin(); it_row != records.end(); ++it_row )
	{
		string uid = trim( (*it_row)[0] );
		string sAdj = trim( (*it_row)[1] );
		double adjust = 1.0;
		string secType = "";
		double high = 0;
		double low = 0;
		string market = " ";

		if( !uid.empty() )
		{
			// check if today's QAI is valid
			if( m_uid_index_today.find(uid) != m_uid_index_today.end() )
			{
				// get some QAI info
				int i_today = m_uid_index_today[uid];
				secType = trim( vvQAI[i_today][2] );
				adjust = get_adjust( m_uid_index_today, m_uid_index_prev, uid, vvQAI );
				market = trim( vvQAI[i_today][6] );
			}
			else if( m_uid_index_prev.find(uid) != m_uid_index_prev.end() )
			{
				int i_prev = m_uid_index_prev[uid];
				secType = trim( vvQAI[i_prev][2] );
				market = trim( vvQAI[i_prev][6] );
			}
			if( market.empty() ) // Market cannot be NULL. Feb 2013.
				market = " ";

			// cumAdjust.
			double cumAdjust = 1.0;
			if( m_last_cumAdjust.find(uid) != m_last_cumAdjust.end() )
			{
				double last_cumAdjust = 1.0;
				last_cumAdjust = m_last_cumAdjust[uid];
				cumAdjust = adjust * last_cumAdjust;
			}
			else
				cumAdjust = find_cumAdjust(uid, sAdj);

			// high and low.
			pair<double, double>& phl = m_uid_high_low[uid];
			high = phl.first;
			low = phl.second;

			// write the DB
			string cmd;
			if ( high > 0 && low > 0 )
			{
				// only fill non empty high and low from QAI
				cmd = (string)"update stockCharacteristics"
				+ " set secType = '" + secType + "',"
				+ " adjust = " + dtosN0n(adjust, 6) + ", "
				+ " high = " + dtosN0n(high, 6) + ", "
				+ " low = " + dtosN0n(low, 6) + ", "
				+ " cumAdjust = " + dtosN0n(cumAdjust, 6) + ", "
				+ " market = " + quoteN(market)
				+ " where uniqueID = '" + uid + "'"
				+ " and idate = " + itos(idate_);
			}
			else 
			{
				cmd = (string)"update stockCharacteristics"
				+ " set secType = '" + secType + "',"
				+ " adjust = " + dtosN0n(adjust, 6) + ", "
				+ " cumAdjust = " + dtosN0n(cumAdjust, 6) + ", "
				+ " market = " + quoteN(market)
				+ " where uniqueID = '" + uid + "'"
				+ " and idate = " + itos(idate_);
			}
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
		}
	}

	// Fill in the market field, if empty.
	{
		vector<vector<string> > vvEmptyMarket;
		string cmd = (string)"SELECT uniqueID "
			+ " FROM stockCharacteristics "
			+ " WHERE (idate = " + sdate_ + ")"
			+ " and (market is null or market = ' ') "
			+ " and uniqueID is not null ";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &vvEmptyMarket );

		if( !vvEmptyMarket.empty() )
		{
			for( vector<vector<string> >::iterator it = vvEmptyMarket.begin(); it != vvEmptyMarket.end(); ++it )
			{
				string uid = trim((*it)[0]);
				if( !uid.empty() )
				{
					// Read market from stockCharacteristics table
					vector<vector<string> > vvMarket;
					string cmdMarket = (string)"SELECT market "
						+ " FROM stockCharacteristics "
						+ " WHERE uniqueID = '" + uid + "' "
						+ " and market is not null "
						+ " and idate = (select max(idate) from stockcharacteristics where idate < " + itos(idate_) + " and uniqueID = '" + uid + "')";
					GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmdMarket, &vvMarket );
					if( !vvMarket.empty() )
					{
						string market = trim(vvMarket[0][0]);
						if( market.empty() ) // Market cannot be NULL. Feb 2013.
							market = " ";

						char cmd[1000];
						sprintf(cmd, "update stockcharacteristics "
							" set market = '%c' "
							" where uniqueID = '%s' "
							" and idate = %d",
							market[0],
							uid.c_str(),
							idate_
							);
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd);
					}
				}
			}
		}
	}

	return;
}

//
// Misc.
//

string ODayTSXChara::get_uid( string ticker )
{
	string uid = GTH::Instance()->get(market_)->TickerToUnique(ticker,idate_);
	return uid;
}

bool ODayTSXChara::is_excluded( const string& ticker )
{
	bool excluded = false;

	if( find(exclude_list_.begin(), exclude_list_.end(), ticker) != exclude_list_.end() )
		excluded = true;
	else
	{
		int size0 = ticker.size();
		for( vector<string>::iterator it = exclude_extension_list_.begin(); it != exclude_extension_list_.end(); ++it )
		{
			string extension = *it;
			int extension_size = extension.size();
			if( extension_size < size0 )
			{
				if( extension == ticker.substr(size0 - extension_size, extension_size) )
				{
					excluded = true;
					break;
				}
			}
		}
	}

	return excluded;
}

bool ODayTSXChara::to_be_included( const string& ticker )
{
	bool ret = false;

	if( find(include_list_.begin(), include_list_.end(), ticker) != include_list_.end() )
		ret = true;

	return ret;
}

double ODayTSXChara::get_adjust( map<string, int>& m_uid_index_today,
				  map<string, int>& m_uid_index_prev, string uid, vector<vector<string> >& vvQAI )
{
	double adjust = 1.0;
	int i_today = m_uid_index_today[uid];

	// check if previous trading day's QAI is valid
	if( m_uid_index_prev.find(uid) != m_uid_index_prev.end() )
	{
		// calculate adjust
		int i_prev = m_uid_index_prev[uid];

		double close_today = atof(vvQAI[i_today][3].c_str());
		double close_prev = atof(vvQAI[i_prev][3].c_str());

		double totRet_today = atof(vvQAI[i_today][4].c_str());
		double totRet_prev = atof(vvQAI[i_prev][4].c_str());

		double cc_today = atof(vvQAI[i_today][5].c_str());
		double cc_prev = atof(vvQAI[i_prev][5].c_str());

		if( close_prev != 0 && totRet_prev != 0 && cc_prev != 0 )
		{
			double closeRet = close_today/close_prev;
			double totRetRet = totRet_today/totRet_prev;
			double ccRet = 1.0;
			if( totRetRet != 0 )
				adjust = totRetRet / (ccRet * closeRet);
		}
	}
	else // Get the last available day for the uid from QAI table.
	{
		int size = uid.size();
		string code = uid.substr(2,size-2);
		vector<vector<string> > vvQAI_last;
		string cmd = (string)"SELECT Close_, TotRet, CCFactor "
			+ " FROM CPrcDly "
			+ " where Date_ < '" + sdate_ + "'"
			+ " and Code = " + code
			+ " order by Date_ DESC";
		GODBC::Instance()->get("qai")->ReadTable(cmd, &vvQAI_last);

		if( !vvQAI_last.empty() )
		{
			double close_today = atof(vvQAI[i_today][3].c_str());
			double close_prev = atof(vvQAI_last[0][0].c_str());

			double totRet_today = atof(vvQAI[i_today][4].c_str());
			double totRet_prev = atof(vvQAI_last[0][1].c_str());

			double cc_today = atof(vvQAI[i_today][5].c_str());
			double cc_prev = atof(vvQAI_last[0][2].c_str());

			if( close_prev != 0 && totRet_prev != 0 && cc_prev != 0 )
			{
				double closeRet = close_today/close_prev;
				double totRetRet = totRet_today/totRet_prev;
				double ccRet = 1.0;
				if( totRetRet != 0 )
					adjust = totRetRet / (ccRet * closeRet);
			}
		}
	}

	return adjust;
}

double ODayTSXChara::find_cumAdjust(string uid, string sAdj)
{
	double cumAdjust = 1.0;
	double adjust = 0;
	if( sAdj.empty() )
	{
		adjust = 1.0;
		{
			string cmd = (string)" update stockCharacteristics "
				+ " set "
				+ " adjust = 1.0 "
				+ " where uniqueID = " + quoteN(uid)
				+ " and idate = " + itos(idate_);
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
		}
	}
	else
	{
		adjust = atof( sAdj.c_str() );
		if( adjust < 1e-6 ) // check for validity
		{
			adjust = 1.0;
			{
				string cmd = (string)" update stockCharacteristics "
					+ " set "
					+ " adjust = 1.0 "
					+ " where uniqueID = " + quoteN(uid)
					+ " and idate = " + itos(idate_);
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
		}
	}

	// look for the last cumAdjust
	string last_sCumAdj = "";
	vector<vector<string> > vvLast;
	{
		string cmd = (string)" select cumAdjust "
			+ " from stockCharacteristics "
			+ " where uniqueID = " + quoteN(uid)
			+ " and idate < " + itos(idate_)
			+ " order by idate desc ";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd, &vvLast );
		if( !vvLast.empty() )
			last_sCumAdj = trim( vvLast[0][0] );
	}

	// if last cumAdjust is null, cumAdjust is today's adjust
	if( last_sCumAdj.empty() )
	{
		cumAdjust = adjust;
	}

	// if not null, multiply today's adjust
	else
	{
		double last_cumAdjust = atof(last_sCumAdj.c_str());
		if( last_cumAdjust < 1e-6 )
			last_cumAdjust = 1.0;
		cumAdjust = last_cumAdjust * adjust;
	}

	return cumAdjust;
}
