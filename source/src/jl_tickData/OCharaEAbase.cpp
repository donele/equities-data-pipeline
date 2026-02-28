#include <jl_tickData/OCharaEAbase.h>
#include <jl_lib.h>
#include <jl_tickData/TwentyDays.h>
#include "optionlibs/TickData.h"
#include <algorithm>
#include <vector>
#include <map>
#include <string>
#include <functional>
#define WRITE_DB
using namespace std;

OCharaEAbase::OCharaEAbase(string market, int idate, int idate_p1, int idate_p40)
:idate_(idate),
idate_prev_(idate_p1),
idate_prev40_(idate_p40),
volume_(0),
nTrades_(0),
open_(0),
close_(0),
high_(0),
low_(0),
nQuotes_(0),
medSprd_(0),
last_crossed_(false),
last_msecs_(0),
len_cross_(0),
maxCross_(0),
sumCross_(0),
market_(market),
uidHead_(mto::uidHead(market)),
max_msecs_single_cross_(1000),
max_msecs_ticker_cross_(10000),
med_identifier_("uniqueID")
{ 
	GTH::Instance()->get(market);
	mec_open_price_ = 15*60*1000;

	// Define the tickers to exclude from the universe, for example,
	if( market_ == "AH" && idate_ >= 20140129 )
		excludeMap_["AH"].insert("1633");

	if( "EA" == market || "EB" == market || "EI" == market || "EP" == market || "EF" == market
     || "ED" == market || "EM" == market || "EZ" == market || "EX" == market || "EY" == market )
	{
		price_limit_loose_ = .5;
		price_limit_tight_ = .5;
		volume_limit_loose_ = 5.0E4;
		volume_limit_tight_ = 5.0E4;
		n_trades_limit_loose_ = 20.;
		n_trades_limit_tight_ = 20.;
		max_med_sprd_ = 0.03;
	}
	else if( "L" == market || "EL" == market )
	{
		price_limit_loose_ = 50.;
		price_limit_tight_ = 50.;
		volume_limit_loose_ = 5.0E6;
		volume_limit_tight_ = 5.0E6;
		n_trades_limit_loose_ = 20.;
		n_trades_limit_tight_ = 20.;
		max_med_sprd_ = 0.03;
	}
	else if( "EO" == market || "EC" == market || "EW" == market )
	{
		price_limit_loose_ = .5;
		price_limit_tight_ = .5;
		volume_limit_loose_ = 5.0E4;
		volume_limit_tight_ = 5.0E4;
		n_trades_limit_loose_ = 20.;
		n_trades_limit_tight_ = 20.;
		max_med_sprd_ = 0.03;
	}
	else if( "T" == market || "AT" == market )
	{
		//currency_ = "100YEN";
		//currCode_ = "1091";
/*
		price_limit_loose_ = 30;
		price_limit_tight_ = 50;
		volume_limit_loose_ = 1800000;
		volume_limit_tight_ = 2000000;
*/
		price_limit_loose_ = 0.3;
		price_limit_tight_ = 0.5;
		volume_limit_loose_ = 18000;
		volume_limit_tight_ = 20000;
		n_trades_limit_loose_ = 35;
		n_trades_limit_tight_ = 35;
		max_med_sprd_ = 0.03;

		max_msecs_single_cross_ = 300000;
		max_msecs_ticker_cross_ = 600000;
		mec_open_price_ = 20*60*1000;
	}
	else if( "AH" == market )
	{
		price_limit_loose_ = 0.1;
		price_limit_tight_ = 0.1;
		volume_limit_loose_ = 5.0E4;
		volume_limit_tight_ = 5.0E4;
		n_trades_limit_loose_ = 20;
		n_trades_limit_tight_ = 20;
		max_med_sprd_ = 0.03;
	}
	else if( "AS" == market )
	{
		price_limit_loose_ = 0.25;
		price_limit_tight_ = 0.25;
		volume_limit_loose_ = 3.0E4;
		volume_limit_tight_ = 3.0E4;
		n_trades_limit_loose_ = 20;
		n_trades_limit_tight_ = 20;
		max_med_sprd_ = 0.03;
	}
	else if( "AG" == market )
	{
		price_limit_loose_ = 0.5;
		price_limit_tight_ = 0.5;
		volume_limit_loose_ = 3.0E4;
		volume_limit_tight_ = 3.0E4;
		n_trades_limit_loose_ = 20;
		n_trades_limit_tight_ = 20;
		max_med_sprd_ = 0.03;
	}
	else if( "AK" == market || "AQ" == market )
	{
		//price_limit_loose_ = 150;
		//price_limit_tight_ = 150;
		//volume_limit_loose_ = 4.0E7;
		//volume_limit_tight_ = 4.0E7;
		price_limit_loose_ = 1.5; // price in 100KRW
		price_limit_tight_ = 1.5;
		volume_limit_loose_ = 4.0E5;
		volume_limit_tight_ = 4.0E5;
		n_trades_limit_loose_ = 20;
		n_trades_limit_tight_ = 20;
		max_med_sprd_ = 0.03;
	}
  else if( "AW" == market )
	{
		price_limit_loose_ = 0.33;
		price_limit_tight_ = 0.33;
		volume_limit_loose_ = 8.0E5;
		volume_limit_tight_ = 8.0E5;
		n_trades_limit_loose_ = 20.;
		n_trades_limit_tight_ = 20.;
		max_med_sprd_ = 0.03;
	}
	else if( "MJ" == market )
	{
		price_limit_loose_ = 50.;
		price_limit_tight_ = 50.;
		volume_limit_loose_ = 5.0E5;
		volume_limit_tight_ = 5.0E5;
		n_trades_limit_loose_ = 20.;
		n_trades_limit_tight_ = 20.;
		max_med_sprd_ = 0.03;
	}

	else if( "SS" == market )
	{
		price_limit_loose_ = 0.5;
		price_limit_tight_ = 0.5;
		volume_limit_loose_ = 5.0E4;
		volume_limit_tight_ = 5.0E4;
		n_trades_limit_loose_ = 20.;
		n_trades_limit_tight_ = 20.;
		max_med_sprd_ = 0.03;
	}

	msecOpen_ = mto::msecOpen(market_, idate_);
	msecClose_ = mto::msecClose(market_, idate_);

	cs_.reset(market_, idate_, true);
}

OCharaEAbase::~OCharaEAbase()
{}

void OCharaEAbase::fill_trade(string& symbol, TradeInfo& trade)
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

void OCharaEAbase::fill_quote(string& symbol, QuoteInfo& quote)
{
	int msecs = quote.msecs;
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		double bid = quote.bid;
		double ask = quote.ask;
		double mid = get_mid( bid, ask );

		// cross
		cs_.add_quote(quote);

		// valid quotes
		if( mid > 0 )
		{
			double sprd = (ask - bid)/mid;
			if( sprd < 0.1 )
			{
				++nQuotes_;
				vSprd_.push_back(sprd);
				if( msecs < msecOpen_ + mec_open_price_ )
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

void OCharaEAbase::start_name( string& symbol )
{
	clear();
	cs_.beginTicker(true);
	return;
}

void OCharaEAbase::finish_name( string& symbol )
{
	cs_.endTicker(true);

	if( volume_ > 0 && nTrades_ > 0 )
	{
		double volat = volatility_n(vMsec_, vBid_, vAsk_, market_);
		sort( vSprd_.begin(), vSprd_.end() );
		int vSprdSize = vSprd_.size();
		if( vSprdSize > 0 )
		{
			if( vSprdSize != vSprdSize/2*2 )
				medSprd_ = vSprd_[vSprdSize/2];
			else
				medSprd_ = (vSprd_[vSprdSize/2-1] + vSprd_[vSprdSize/2])/2.0;
		}

		vTicker_.push_back( base_name(symbol) );
		vVolume_.push_back( volume_ );
		vVolatility_.push_back( volat );
		vNTrades_.push_back( nTrades_ );
		vOpen_.push_back( open_ );
		vClose_.push_back( close_ );
		vHigh_.push_back(high_);
		vLow_.push_back(low_);
		vNQuotes_.push_back( nQuotes_ );
		vMedSprd_.push_back( medSprd_ );
		vMaxCross_.push_back( cs_.get_max_cross() );
		vSumCross_.push_back( cs_.get_sum_cross() );
	}
	clear();
	cs_.beginTicker(true);

	return;
}

void OCharaEAbase::clear()
{
	vMsec_.clear();
	vBid_.clear();
	vAsk_.clear();
	vSprd_.clear();

	last_crossed_ = false;
	last_msecs_ = 0;
	len_cross_ = 0;
	maxCross_ = 0;
	sumCross_ = 0;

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

void OCharaEAbase::finish_day()
{
	cs_.endDay();
	return;
}

//
// Part I.
//

bool OCharaEAbase::wc_get_dataOK()
{
	vector<vector<string> > vvOK;
	string cmdOK = (string)"SELECT dataOK "
		+ " FROM tickDataOK "
		+ " WHERE idate = " + itos( idate_ )
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdOK, &vvOK);
	bool dataok = !vvOK.empty() && atoi( vvOK[0][0].c_str() ) == 1;
	return dataok;
}

double OCharaEAbase::wc_get_open_QAI( string& uid )
{
	if( uid.size() > 3 )
	{
		string curr = mto::currQAI(market_);

		string code = uid.substr( 2,uid.size()-2 );
		vector<vector<string> > vvOpen;
		string cmdQAI = (string)"SELECT Open_ "
			+ " from GPrcval "
			+ " where Date_ = " + quote(itoq(idate_))
			+ " and code = " + code
			+ " and currency_ = " + quote(curr);
		GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvOpen);

		if( !vvOpen.empty() )
		{
			double open = atof( vvOpen[0][0].c_str() );
			if( open > 0 )
			{
				open = mto::convertPriceQAItoChara( open, curr );
				return open;
			}
		}
	}

	return 0;
}

void OCharaEAbase::wc_fillup_QAI()
{
	// Today's UIDs with null open and close
	vector<string> uidsNull;
	{
		vector<vector<string> > vvUID;
		string cmd = (string)"select uniqueID "
			+ " from stockCharacteristics "
			+ " where open_ is null "
			+ " and close_ is null "
			+ " and idate = " + itos(idate_)
			+ " and market = " + quoteN(mto::code(market_));
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUID);
		for( vector<vector<string> >::iterator it = vvUID.begin(); it != vvUID.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uidsNull.push_back( uid );
		}
	}
	sort(uidsNull.begin(), uidsNull.end());

	if( !uidsNull.empty() )
	{
		// Read QAI table for open and close
		vector<vector<string> > vvQAI;
		string cmdQAI = (string)"SELECT i.Code, v.Open_, v.Close_, v.volume, v.Currency_ "
			+ " FROM GPrcInfo2 i inner join GPrcval v on v.Code = i.Code "
			+ " where v.Date_ = " + quote(itoq(idate_))
			+ " and " + mto::selVal(market_);
		GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);

		vector<string> vect_uid;
		vector<string> vect_open;
		vector<string> vect_close;
		vector<string> vect_volume;
		int size = vvQAI.size();
		for( int i=0; i<size; ++i )
		{
			// Write
			string code = trim(vvQAI[i][0]);
			if( !code.empty() )
			{
				string uid = uidHead_ + code;
				//if( uidsNull.binary_search( uid ) )
				if( binary_search(uidsNull.begin(), uidsNull.end(), uid ) )
				{
					double open = atof( vvQAI[i][1].c_str() );
					double close = atof( vvQAI[i][2].c_str() );
					int volume = atoi( vvQAI[i][3].c_str() );
					string curr = trim( vvQAI[i][4] );

					open = mto::convertPriceQAItoChara( open, curr );
					close = mto::convertPriceQAItoChara( close, curr );
					string cmd = (string)"update stockCharacteristics "
						+ " set "
						+ " open_ = " + dtosN0n( open, 6 ) + ", "
						+ " close_ = " + dtosN0n( close, 6 ) + ", "
						+ " volume = " + itos(volume)
						+ " where idate = " + itos(idate_)
						+ " and uniqueID = " + quoteN(uid)
						+ " and market = " + quoteN(mto::code(market_));
					GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
				}
			}
		}
	}

	return;
}

void OCharaEAbase::wc_fillup_QAI_only()
{
	// Today's UIDs with null open and close
	vector<string> uidsNull;
	{
		vector<vector<string> > vvUID;
		string cmd = (string)"select uniqueID "
			+ " from stockCharacteristics "
			+ " where open_ is null "
			+ " and close_ is null "
			+ " and idate = " + itos(idate_)
			+ " and market = " + quoteN(mto::code(market_));
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUID);
		for( vector<vector<string> >::iterator it = vvUID.begin(); it != vvUID.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uidsNull.push_back( uid );
		}
	}
	sort(uidsNull.begin(), uidsNull.end());

	if( !uidsNull.empty() )
	{
		// Read QAI table for open and close
		vector<vector<string> > vvQAI;
		string cmdQAI = (string)"SELECT i.Code, v.Open_, v.Close_, v.volume, v.Currency_ "
			+ " FROM GPrcInfo2 i inner join GPrcval v on v.Code = i.Code "
			+ " where v.Date_ = " + quote(itoq(idate_))
			+ " and " + mto::selVal(market_);
		GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);

		vector<string> vect_uid;
		vector<string> vect_open;
		vector<string> vect_close;
		vector<string> vect_volume;
		int size = vvQAI.size();
		for( int i=0; i<size; ++i )
		{
			// Write
			string code = trim(vvQAI[i][0]);
			if( !code.empty() )
			{
				string uid = uidHead_ + code;
				//if( uidsNull.binary_search( uid ) )
				if( binary_search(uidsNull.begin(), uidsNull.end(), uid ) )
				{
					double open = atof( vvQAI[i][1].c_str() );
					double close = atof( vvQAI[i][2].c_str() );
					int volume = atoi( vvQAI[i][3].c_str() );
					string curr = trim( vvQAI[i][4] );
					
					open = mto::convertPriceQAItoChara( open, curr );
					close = mto::convertPriceQAItoChara( close, curr );
	
					vect_uid.push_back( uid );
					vect_open.push_back( dtosN0n(open, 6) );
					vect_close.push_back( dtosN0n(close, 6) );
					vect_volume.push_back( itos(volume) );			
				}
			}
		}
		update_chara_table_column( "open_", vect_uid, vect_open, "uniqueID", "numeric" );
		update_chara_table_column( "close_", vect_uid, vect_close, "uniqueID", "numeric" );
		update_chara_table_column( "volume", vect_uid, vect_volume, "uniqueID", "numeric");
	}

	return;
}

void OCharaEAbase::wc_fillup_prevChara()
{
	// Today's UID's with null open and close
	vector<string> uids;
	{
		vector<vector<string> > vvUID;
		string cmd = (string)"select uniqueID "
			+ " from stockCharacteristics "
			+ " where open_ is null "
			+ " and close_ is null "
			+ " and idate = " + itos(idate_)
			+ " and market = " + quoteN(mto::code(market_));
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUID);
		for( vector<vector<string> >::iterator it = vvUID.begin(); it != vvUID.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.push_back( uid );
		}
	}
	sort(uids.begin(), uids.end());

	if( !uids.empty() )
	{
		// Read the last available date from stockCharacteristics table
		vector<vector<string> > vvChara;
		{
			string cmdChara = (string)"SELECT uniqueID, close_ "
				+ " FROM stockCharacteristics "
				+ " where " + mto::selChara(market_, idate_prev_);
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdChara, &vvChara);
			for( vector<vector<string> >::iterator it = vvChara.begin(); it != vvChara.end(); ++it )
			{
				string uid = trim( (*it)[0] );
				double last_close = atof( (*it)[1].c_str() );
				if( !uid.empty() && last_close > 0 && binary_search(uids.begin(), uids.end(), uid) )
				{
					double open = last_close;
					double close = last_close;

					string cmd = (string)"update stockCharacteristics "
						+ " set open_ = " + dtosN0n(open, 6) + ", "
						+ " close_ = " + dtosN0n(close, 6)
						+ " where uniqueID = " + quoteN(uid)
						+ " and " + mto::selChara(market_, idate_);
					GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
				}
			}
		}
	}
	return;
}

void OCharaEAbase::wc_fill_currency()
{
	// Today's UID's
	vector<string> uids;
	{
		vector<vector<string> > vvUID;
		string cmd = (string)"select uniqueID "
			+ " from stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_)
			+ " and currency is null "
			+ " and uniqueID is not null ";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUID);
		for( vector<vector<string> >::iterator it = vvUID.begin(); it != vvUID.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.push_back( trim( (*it)[0] ) );
		}
	}
	//sort(uids.begin(), uids.end());

	for( vector<string>::iterator it = uids.begin(); it != uids.end(); ++it )
	{
		string uid = *it;
		string curr = "";

		// from the previous day
		vector<vector<string> > vv;
		{
			string cmd = (string)" select currency "
				+ " from stockCharacteristics "
				+ " where " + mto::selChara(market_, idate_prev_)
				+ " and uniqueID = " + quoteN(uid);
			GODBC::Instance()->get(mto::hf(market_))->ReadTable( cmd.c_str(), &vv );
			if( !vv.empty() )
				string curr = trim( vv[0][0] );
		}

		// from QAI
		if( curr.empty() )
		{
			vector<vector<string> > vvQAI;
			int uid_size = uid.size();
			string code = "";
			if( uid_size > 2 )
				code = uid.substr(2, uid_size-2);
			string cmdQAI = (string)"SELECT Currency_ "
				+ " FROM GPrcval v "
				+ " where " + mto::selVal(market_)
				+ " and Date_ = " + quoteN(itoq(idate_))
				+ " and Code = " + quoteN(code);
			GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);
			if( !vvQAI.empty() )
			{
				string currQAI = trim( vvQAI[0][0] );
				curr = currQAItoChara(currQAI);
			}
		}

		if( !curr.empty() )
		{
			string cmd = (string)" update stockCharacteristics "
				+ " set currency = " + quoteN(curr)
				+ " where uniqueID = " + quoteN(uid)
				+ " and " + mto::selChara(market_, idate_);
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect( cmd.c_str() );
		}
	}

	return;
}

string OCharaEAbase::currQAItoChara( string currQAI )
{
	string ret = "";
	if( "1032" == currQAI )
		ret = "CAD";
	else if( "1454" == currQAI )
		ret = "EUR";
	else if( "1023" == currQAI )
		ret = "GBX";
	else if( "1092" == currQAI )
		ret = "CHF";
	else if( "1076" == currQAI )
		ret = "NOK";
	else if( "1072" == currQAI )
		ret = "DKK";
	else if( "1079" == currQAI )
		ret = "SEK";
	else if( "1091" == currQAI )
		ret = "100YEN";
	else if( "1050" == currQAI )
		ret = "HKD";
	else if( "1040" == currQAI )
		ret = "AUD";
	else if( "1100" == currQAI )
		ret = "100KRW";
	else if( "1052" == currQAI )
		ret = "SGD";
	else if( "1059" == currQAI )
		ret = "ZAC";

	return ret;
}

//
// Part II. Median values.
//
/*
void OCharaEAbase::write_med()
{
	// Write the medians.
	// 1. Read 40 trading days from the stockCharacteristics.
	// 2. Fill map<string, TwentyDayMedian> m_id_20.

	map<string, TwentyDays> m_id_20;

	string sdate40 = itos(idate_prev40_);

	// read stockCharacteristics table
	vector<vector<string> > vv40;
	string cmd = (string)"SELECT uniqueID, volume, volatility, nTrades, nQuotes, medSprd, idate "
		+ " FROM stockCharacteristics "
		+ " WHERE idate > " + sdate40 + ""
		+ " and idate <= " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_))
		+ " order by idate "; // order by date.
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv40);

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
*/

void OCharaEAbase::write_med()
{
	// Write the medians.
	// 1. Read 40 trading days from the stockCharacteristics.
	// 2. Fill map<string, TwentyDayMedian> m_id_20.

	map<string, TwentyDays> m_id_20;

	string sdate40 = itos(idate_prev40_);

	// read stockCharacteristics table
	vector<vector<string> > vv40;
	string cmd = (string)"SELECT uniqueID, volume, volatility, nTrades, nQuotes, medSprd, idate "
		+ " FROM stockCharacteristics "
		+ " WHERE idate > " + sdate40 + ""
		+ " and idate <= " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_))
		+ " order by idate "; // order by date.
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv40);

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
		vector<string> vect_key;
		vector<string> vect_volume;
		vector<string> vect_volatility;
		vector<string> vect_nTrades;
		vector<string> vect_nQuotes;
		vector<string> vect_medSprd;

		for( map<string, TwentyDays>::iterator it = m_id_20.begin(); it != m_id_20.end(); ++it )
		{
			if( !it->first.empty() )
			{
				double volume = -1;
				double volatility = -1;
				double nTrades = -1;
				double nQuotes = -1;
				double medSprd = -1;
				vect_key.push_back(it->first);
				it->second.get_median(volume, volatility, nTrades, nQuotes, medSprd);
				vect_volume.push_back( dtosN0n(volume, 6) );
				vect_volatility.push_back( dtos(volatility, 6) );
				vect_nTrades.push_back( dtosN0n(nTrades, 6) );
				vect_nQuotes.push_back( dtosN0n(nQuotes, 6) );
				vect_medSprd.push_back( dtosN0n(medSprd, 6) );
			}
		}
		update_chara_table_column( "medVolume", vect_key, vect_volume, "uniqueID", "numeric" );
		update_chara_table_column( "medVolatility", vect_key, vect_volatility, "uniqueID", "numeric" );
		update_chara_table_column( "medNTrades", vect_key, vect_nTrades, "uniqueID", "numeric" );
		update_chara_table_column( "medNQuotes", vect_key, vect_nQuotes, "uniqueID", "numeric");
		update_chara_table_column( "medMedSprd", vect_key, vect_medSprd, "uniqueID", "numeric");
	}
	return;
}

//
// Part III. Some information from QAI database.
//

/*
void OCharaEAbase::write_qai()
{
	// Write isin, high, low, adjust, cumAdjust and secType.

	// read stockCharacteristics table
	set<string> uids;
	{
		vector<vector<string> > records;
		string cmd = (string)"SELECT uniqueID "
			+ " FROM stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &records);

		for( vector<vector<string> >::iterator it = records.begin(); it != records.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.insert( uid );
		}
	}

	// Read secType, high and low
	map<string, string> m_uid_isin;
	map<string, string> m_uid_secType;
	map<string, double> m_uid_high;
	map<string, double> m_uid_low;
	wq_get_QAIvars( uids, m_uid_isin, m_uid_secType, m_uid_high, m_uid_low );

	// Close
	map<string, double> m_uid_closeRet;
	{
		map<string, double> m_uid_close_today;
		map<string, double> m_uid_close_prev;
		wq_get_close( m_uid_close_today, uids, idate_ );
		wq_get_close( m_uid_close_prev, uids, idate_prev_ );

		if( !m_uid_close_today.empty() && !m_uid_close_prev.empty() )
		{
			for( map<string, double>::iterator it = m_uid_close_today.begin();
				it != m_uid_close_today.end(); ++it )
			{
				string uid = it->first;
				map<string, double>::iterator it_prev = m_uid_close_prev.find(uid);
				if( it_prev != m_uid_close_prev.end() )
				{
					double cr_today = it->second;
					double cr_prev = it_prev->second;
					if( cr_prev != 0 )
						m_uid_closeRet[uid] = cr_today/cr_prev;
				}
			}
		}
	}

	// Total return
	map<string, double> m_uid_totRetRet;
	{
		map<string, double> m_uid_totRet_today;
		map<string, double> m_uid_totRet_prev;
		wq_get_totRet( m_uid_totRet_today, uids, idate_ );
		wq_get_totRet( m_uid_totRet_prev, uids, idate_prev_ );

		if( !m_uid_totRet_today.empty() && !m_uid_totRet_prev.empty() )
		{
			for( map<string, double>::iterator it = m_uid_totRet_today.begin();
				it != m_uid_totRet_today.end(); ++it )
			{
				string uid = it->first;
				map<string, double>::iterator it_prev = m_uid_totRet_prev.find(uid);
				if( it_prev != m_uid_totRet_prev.end() )
				{
					double tr_today = it->second;
					double tr_prev = it_prev->second;
					if( tr_prev != 0 )
						m_uid_totRetRet[uid] = tr_today/tr_prev;
				}
			}
		}
	}

	// Last cumAdjust
	map<string, double> m_last_cumAdjust;
	{
		string cmd = (string)" select uniqueID, cumAdjust "
			+ " from stockCharacteristics "
			+ " where market = " + quoteN(mto::code(market_))
			+ " and idate = " + itos(idate_prev_);
		vector<vector<string> > vvLast;
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvLast);
		for( vector<vector<string> >::iterator it = vvLast.begin(); it != vvLast.end(); ++it )
		{
			string uid = trim((*it)[0]);
			double cumAdjust = atof((*it)[1].c_str());
			if( !uid.empty() && cumAdjust > 1e-20 )
				m_last_cumAdjust[uid] = cumAdjust;
		}
	}

	// Loop over the uid's from the stockCharacteristics
	for( set<string>::iterator it = uids.begin(); it != uids.end(); ++it )
	{
		string uid = *it;

		if( !uid.empty() )
		{
			string isin = m_uid_isin[uid];
			string secType = m_uid_secType[uid];
			double high = m_uid_high[uid];
			double low = m_uid_low[uid];

			// Adjust
			double adjust = 1.0;
			map<string, double>::iterator it_closeRet = m_uid_closeRet.find(uid);
			map<string, double>::iterator it_totRetRet = m_uid_totRetRet.find(uid);
			if( it_closeRet != m_uid_closeRet.end() && it_totRetRet != m_uid_totRetRet.end() )
			{
				double closeRet = it_closeRet->second;
				double totRetRet = it_totRetRet->second;
				if( totRetRet != 0 )
					//adjust = closeRet / totRetRet;
					adjust = totRetRet / closeRet;
			}

			// cumAdjust
			double last_cumAdjust = 1.0;
			if( m_last_cumAdjust.find(uid) != m_last_cumAdjust.end() )
				last_cumAdjust = m_last_cumAdjust[uid];
			double cumAdjust = adjust * last_cumAdjust;

			// Write DB.
			string cmd;
			if ( high > 0. && low > 0. ) 
			{
				// only update high and low when QAI has non empty values
				cmd = (string)"update stockCharacteristics"
				+ " set secType = " + quoteN(secType) + ", "
				+ " adjust = " + dtosN0n(adjust, 6) + ", "
				+ " cumAdjust = " + dtosN0n(cumAdjust, 6) + ", "
				+ " high = " + dtosN0n(high, 6) + ", "
				+ " low = " + dtosN0n(low, 6)
				+ " where uniqueID = '" + uid + "'"
				+ " and market = " + quoteN(mto::code(market_))
				+ " and idate = " + itos(idate_);
			}
			else 
			{
				// otherwise keep the high and low values from tickdata
				cmd = (string)"update stockCharacteristics"
				+ " set secType = " + quoteN(secType) + ", "
				+ " adjust = " + dtosN0n(adjust, 6) + ", "
				+ " cumAdjust = " + dtosN0n(cumAdjust, 6)
				+ " where uniqueID = '" + uid + "'"
				+ " and market = " + quoteN(mto::code(market_))
				+ " and idate = " + itos(idate_);
			}
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
		}
	}

	// sectype is needed for inuniverse calculation. Get it from previous day if necessary.
	wq_fill_sectype_prev();

	return;
}
*/

void OCharaEAbase::write_qai()
{
	// Write isin, high, low, adjust, cumAdjust and secType.

	// read stockCharacteristics table
	set<string> uids;
	{
		vector<vector<string> > records;
		string cmd = (string)"SELECT uniqueID "
			+ " FROM stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &records);

		for( vector<vector<string> >::iterator it = records.begin(); it != records.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.insert( uid );
		}
	}

	// Read secType, high and low
	map<string, string> m_uid_isin;
	map<string, string> m_uid_secType;
	map<string, double> m_uid_high;
	map<string, double> m_uid_low;
	wq_get_QAIvars( uids, m_uid_isin, m_uid_secType, m_uid_high, m_uid_low );

	// Close
	map<string, double> m_uid_closeRet;
	{
		map<string, double> m_uid_close_today;
		map<string, double> m_uid_close_prev;
		wq_get_close( m_uid_close_today, uids, idate_ );
		wq_get_close( m_uid_close_prev, uids, idate_prev_ );

		if( !m_uid_close_today.empty() && !m_uid_close_prev.empty() )
		{
			for( map<string, double>::iterator it = m_uid_close_today.begin();
				it != m_uid_close_today.end(); ++it )
			{
				string uid = it->first;
				map<string, double>::iterator it_prev = m_uid_close_prev.find(uid);
				if( it_prev != m_uid_close_prev.end() )
				{
					double cr_today = it->second;
					double cr_prev = it_prev->second;
					if( cr_prev != 0 )
						m_uid_closeRet[uid] = cr_today/cr_prev;
				}
			}
		}
	}

	// Total return
	map<string, double> m_uid_totRetRet;
	{
		map<string, double> m_uid_totRet_today;
		map<string, double> m_uid_totRet_prev;
		wq_get_totRet( m_uid_totRet_today, uids, idate_ );
		wq_get_totRet( m_uid_totRet_prev, uids, idate_prev_ );

		if( !m_uid_totRet_today.empty() && !m_uid_totRet_prev.empty() )
		{
			for( map<string, double>::iterator it = m_uid_totRet_today.begin();
				it != m_uid_totRet_today.end(); ++it )
			{
				string uid = it->first;
				map<string, double>::iterator it_prev = m_uid_totRet_prev.find(uid);
				if( it_prev != m_uid_totRet_prev.end() )
				{
					double tr_today = it->second;
					double tr_prev = it_prev->second;
					if( tr_prev != 0 )
						m_uid_totRetRet[uid] = tr_today/tr_prev;
				}
			}
		}
	}

	// Last cumAdjust
	map<string, double> m_last_cumAdjust;
	{
		string cmd = (string)" select uniqueID, cumAdjust "
			+ " from stockCharacteristics "
			+ " where market = " + quoteN(mto::code(market_))
			+ " and idate = " + itos(idate_prev_);
		vector<vector<string> > vvLast;
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvLast);
		for( vector<vector<string> >::iterator it = vvLast.begin(); it != vvLast.end(); ++it )
		{
			string uid = trim((*it)[0]);
			double cumAdjust = atof((*it)[1].c_str());
			if( !uid.empty() && cumAdjust > 1e-20 )
				m_last_cumAdjust[uid] = cumAdjust;
		}
	}

	vector<string> vect_key;
	vector<string> vect_secType;
	vector<string> vect_adjust;
	vector<string> vect_cumAdjust;
	vector<string> vect_high;
	vector<string> vect_low;
	// Loop over the uid's from the stockCharacteristics
	for( set<string>::iterator it = uids.begin(); it != uids.end(); ++it )
	{
		string uid = *it;

		if( !uid.empty() )
		{
			string isin = m_uid_isin[uid];
			string secType = m_uid_secType[uid];
			double high = m_uid_high[uid];
			double low = m_uid_low[uid];

			// Adjust
			double adjust = 1.0;
			map<string, double>::iterator it_closeRet = m_uid_closeRet.find(uid);
			map<string, double>::iterator it_totRetRet = m_uid_totRetRet.find(uid);
			if( it_closeRet != m_uid_closeRet.end() && it_totRetRet != m_uid_totRetRet.end() )
			{
				double closeRet = it_closeRet->second;
				double totRetRet = it_totRetRet->second;
				if( totRetRet != 0 )
					//adjust = closeRet / totRetRet;
					adjust = totRetRet / closeRet;
			}

			// cumAdjust
			double last_cumAdjust = 1.0;
			if( m_last_cumAdjust.find(uid) != m_last_cumAdjust.end() )
				last_cumAdjust = m_last_cumAdjust[uid];
			double cumAdjust = adjust * last_cumAdjust;

			vect_key.push_back( uid );
			vect_secType.push_back( secType );
			vect_adjust.push_back( dtosN0n(adjust, 6) );
			vect_cumAdjust.push_back( dtosN0n(cumAdjust, 6) );
			if ( high > 0. && low > 0. )
			{
				vect_high.push_back( dtosN0n(high, 6) );
				vect_low.push_back( dtosN0n(low, 6) );
			}
			else 
			{
				vect_high.push_back( "NULL" );
				vect_low.push_back( "NULL" );
			}
		}
	}
	// Write DB.
	update_chara_table_column( "secType", vect_key, vect_secType, "uniqueID", "string" );
	update_chara_table_column( "adjust", vect_key, vect_adjust, "uniqueID", "numeric" );
	update_chara_table_column( "cumAdjust", vect_key, vect_cumAdjust, "uniqueID", "numeric" );
	update_chara_table_column( "high", vect_key, vect_high, "uniqueID", "numeric" );
	update_chara_table_column( "low", vect_key, vect_low, "uniqueID", "numeric");

	// sectype is needed for inuniverse calculation. Get it from previous day if necessary.
	wq_fill_sectype_prev();

	return;
}

void OCharaEAbase::wq_get_QAIvars( set<string>& uids, map<string, string>& m_uid_isin, map<string, string>& m_uid_secType,
		map<string, double>& m_uid_high, map<string, double>& m_uid_low )
{
	vector<vector<string> > vvQAI;
	string cmdQAI = (string)"SELECT i.Code, i.secType, v.high, v.low, i.isin, v.Currency_ "
		+ " FROM GPrcval v inner join Gprcinfo2 i on v.Code = i.Code "
		+ " where " + mto::selVal(market_)
		+ " and v.Date_ = " + quoteN(itoq(idate_));
	GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);

	for( vector<vector<string> >::iterator it = vvQAI.begin(); it != vvQAI.end(); ++it )
	{
		string uid = uidHead_ + trim( (*it)[0] );
		if( uids.count(uid) )
		{
			string curr = trim( (*it)[5] );
			string isin = trim( (*it)[4] );
			string sectype = trim( (*it)[1] );
			string high_str = (*it)[2];
			string low_str = (*it)[3];
			double high = -1.0;
			double low = -1.0;
			if ( !high_str.empty() )
				high = atof( (*it)[2].c_str() );
			if ( !low_str.empty() )
				low = atof( (*it)[3].c_str() );

			high = mto::convertPriceQAItoChara( high, curr );
			low = mto::convertPriceQAItoChara( low, curr );

			m_uid_isin[uid] = isin;
			m_uid_secType[uid] = sectype;
			m_uid_high[uid] = high;
			m_uid_low[uid] = low;
		}
	}

	return;
}

void OCharaEAbase::wq_fill_sectype_prev()
{
	// Today's UID's
	vector<string> uids;
	{
		vector<vector<string> > vvUID;
		string cmd = (string)"select uniqueID "
			+ " from stockCharacteristics "
			+ " where idate = " + itos(idate_)
			+ " and market = " + quoteN(mto::code(market_))
			+ " and sectype is null ";
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUID);
		for( vector<vector<string> >::iterator it = vvUID.begin(); it != vvUID.end(); ++it )
		{
			string uid = trim( (*it)[0] );
			if( !uid.empty() )
				uids.push_back( uid );
		}
	}
	sort(uids.begin(), uids.end());

	if( !uids.empty() )
	{
		/// from the last trading date
		vector<vector<string> > vvtype;
		{
			string cmd = (string)"select uniqueID, sectype "
				+ " from stockCharacteristics "
				+ " where idate = " + itos(idate_prev_)
				+ " and market = " + quoteN(mto::code(market_));
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvtype);
			for( vector<vector<string> >::iterator it = vvtype.begin(); it != vvtype.end(); ++it )
			{
				string uid = trim( (*it)[0] );
				if( !uid.empty() && binary_search(uids.begin(), uids.end(), uid) )
				{
					string sectype = trim( (*it)[1] );
					string cmd = (string)" update stockCharacteristics "
						+ " set sectype = " + quote(sectype)
						+ " where uniqueID = " + quoteN(uid)
						+ " and " + mto::selChara(market_, idate_);
					GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
				}
			}
		}
	}
	return;
}

void OCharaEAbase::wq_get_close( map<string, double>& m, set<string>& uids, int idate )
{
	vector<vector<string> > vvQAI;
	string cmdQAI = (string)"SELECT v.Code, v.Close_ "
		+ " FROM GPrcval v inner join Gprcinfo2 i on v.Code = i.Code "
		+ " where Date_ = " + quote(itoq(idate))
		+ " and " + mto::selVal(market_);
	GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAI);

	for( vector<vector<string> >::iterator it = vvQAI.begin(); it != vvQAI.end(); ++it )
	{
		string uid = uidHead_ + trim( (*it)[0] );
		if( uids.count(uid) )
		{
			double close = atof( (*it)[1].c_str() );
			m[uid] = close;
		}
	}

	return;
}

void OCharaEAbase::wq_get_totRet( map<string, double>& m, set<string>& uids, int idate )
{
	vector<vector<string> > vvQAIRet;
	string cmdQAI = (string)"SELECT r.Code, r.TotRet "
		+ " FROM GPrcret r inner join Gprcinfo2 i on i.code = r.code"
		+ " where Date_ = " + quote(itoq(idate))
		+ " and " + mto::selInfo(market_);
	GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAIRet);

	for( vector<vector<string> >::iterator it = vvQAIRet.begin(); it != vvQAIRet.end(); ++it )
	{
		string uid = uidHead_ + trim( (*it)[0] );
		if( uids.count(uid) )
		{
			double totret = atof( (*it)[1].c_str() );
			m[uid] = totret;
		}
	}

	return;
}

//
// Part IV. InUniverse.
//
/*
void OCharaEAbase::write_inUniv()
{
	// read stockCharacteristics table
	vector<vector<string> > vvUniv;
	string cmd = (string)"SELECT uniqueID, symbol, close_, medVolume, medNTrades, medVolatility, medMedSprd, secType "
		+ " FROM stockCharacteristics "
		+ " WHERE idate = " + itos( idate_ )
		+ " and market = " + quoteN(mto::code(market_))
		+ " and currency = " + quote(mto::currChara(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUniv);

	int nUniv = 0;
	set<string>& excludeList = excludeMap_[market_];
	vector<vector<string> >::iterator it_row;
	for( it_row = vvUniv.begin(); it_row != vvUniv.end(); ++it_row )
	{
		string uid = trim( (*it_row)[0] );
		string ticker = trim( (*it_row)[1] );
		string sectype = trim( (*it_row)[7] );
		if( !uid.empty() && !excludeList.count(ticker) && valid_sectype( sectype ) )
		  //(sectype == "09" || sectype == "10" || sectype == "31" || sectype == "34" ||
		   //sectype == "54" || sectype == "6C" || sectype == "6D") )
		{
			double close = atof( (*it_row)[2].c_str() );
			double medVolume = atof( (*it_row)[3].c_str() );
			double medNTrades = atof( (*it_row)[4].c_str() );
			double medVolat = atof( (*it_row)[5].c_str() );
			double medMedSprd = atof( (*it_row)[6].c_str() );

			int inUniv = 0;

			//if( medVolat > 0 && medVolat <= max_med_volat_ && medMedSprd <= max_med_sprd_ )
			if( medVolat > 0 && medMedSprd <= max_med_sprd_ )
			{
					//if( m_last_inUniv[uid] == 1 ) // in Univ last day
					//{
					if( close >= price_limit_loose_ && medVolume*close >= volume_limit_loose_ &&
						medNTrades >= n_trades_limit_loose_ )
					{
						inUniv = 1;
						++nUniv;
					}
					//}
					//else // not in univ last day
					//{
					//	if( close > price_limit_tight_ && medVolume*close >= volume_limit_tight_ &&
					//		medNTrades >= n_trades_limit_tight_ )
					//		inUniv=1;
					//}
			}
			//}

			string cmd = (string)"update stockCharacteristics "
				+ " set inUniverse = " + itos(inUniv)
				+ " where uniqueID = '" + uid + "'"
				+ " and idate = " + itos( idate_ )
				+ " and market = " + quoteN(mto::code(market_));
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
		}
	}
	cout << " " << nUniv << " tickers are in universe" << endl;

	return;
}
*/


void OCharaEAbase::write_inUniv()
{
	// read stockCharacteristics table
	vector<vector<string> > vvUniv;
	string cmd = (string)"SELECT uniqueID, symbol, close_, medVolume, medNTrades, medVolatility, medMedSprd, secType "
		+ " FROM stockCharacteristics "
		+ " WHERE idate = " + itos( idate_ )
		+ " and market = " + quoteN(mto::code(market_))
		+ " and currency = " + quote(mto::currChara(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvUniv);

	vector<string> vect_key;
	vector<string> vect_inUniv;
	int nUniv = 0;
	set<string>& excludeList = excludeMap_[market_];
	vector<vector<string> >::iterator it_row;
	for( it_row = vvUniv.begin(); it_row != vvUniv.end(); ++it_row )
	{
		string uid = trim( (*it_row)[0] );
		string ticker = trim( (*it_row)[1] );
		string sectype = trim( (*it_row)[7] );

		
		if( !uid.empty() && !excludeList.count(ticker) && valid_sectype( sectype ) )
		  //(sectype == "09" || sectype == "10" || sectype == "31" || sectype == "34" ||
		   //sectype == "54" || sectype == "6C" || sectype == "6D") )
		{
			double close = atof( (*it_row)[2].c_str() );
			double medVolume = atof( (*it_row)[3].c_str() );
			double medNTrades = atof( (*it_row)[4].c_str() );
			double medVolat = atof( (*it_row)[5].c_str() );
			double medMedSprd = atof( (*it_row)[6].c_str() );

			int inUniv = 0;

			//if( medVolat > 0 && medVolat <= max_med_volat_ && medMedSprd <= max_med_sprd_ )
			if( medVolat > 0 && medMedSprd <= max_med_sprd_ )
			{
					//if( m_last_inUniv[uid] == 1 ) // in Univ last day
					//{
					if( close >= price_limit_loose_ && medVolume*close >= volume_limit_loose_ &&
						medNTrades >= n_trades_limit_loose_ )
					{
						inUniv = 1;
						++nUniv;
					}
					//}
					//else // not in univ last day
					//{
					//	if( close > price_limit_tight_ && medVolume*close >= volume_limit_tight_ &&
					//		medNTrades >= n_trades_limit_tight_ )
					//		inUniv=1;
					//}
			}
			//}
			// exclude symbols starting with '9' in AK and AQ from universe
			if( (market_ == "AK" || market_ == "AQ") && (idate_ >= 20140819) && (idate_ <= 20141203) && (!ticker.empty()) && (ticker[0]=='9') )
				inUniv = 0;
			vect_key.push_back( uid );
			vect_inUniv.push_back( itos(inUniv) );
		}
	}
	update_chara_table_column( "inUniverse", vect_key, vect_inUniv, "uniqueID", "numeric" );
	cout << " " << nUniv << " tickers are in universe" << endl;

	return;
}

bool OCharaEAbase::valid_sectype(string sectype)
{
	bool ret = false;
	if( idate_ < 20100201 )
	{
		ret = sectype == "09" || sectype == "10" || sectype == "31" || sectype == "34" || sectype == "54" || sectype == "6C" || sectype == "6D";
	}
	else if( idate_ >= 20100201 )
	{
		if( mto::region(market_) == "E" )
		{
			if( idate_ <= 20140116 )
				ret = sectype == "10" || sectype == "31" || sectype == "34" || sectype == "54" || sectype == "6D";
			else
				ret = sectype == "10" || sectype == "31" || sectype == "34" || sectype == "54" || sectype == "5G" || sectype == "6D";
		}
		else if( mto::region(market_) == "A" )
		{
			ret = sectype == "09" || sectype == "10" || sectype == "31" || sectype == "34" || sectype == "54" || sectype == "6D";
		}
		else
		{
			ret = sectype == "09" || sectype == "10" || sectype == "31" || sectype == "34" || sectype == "54" || sectype == "6C" || sectype == "6D";
		}
	}
	return ret;
}

void OCharaEAbase::update_chara_table_column(string col_name, const vector<string>& vect_key, 
											 const vector<string>& vect_value, string key_name, string value_type)
{
	string paste_key_value = paste_key_value_sql( vect_key, vect_value, key_name, value_type );
	if( !paste_key_value.empty() )
	{
		string cmd = (string)"update stockCharacteristics"
			+ " set "
			+ col_name
			+ " = (CASE " 
			+ paste_key_value
			+ " END)"
			+ " where idate = " + itos(idate_)
			+ " and market = " + quoteN(mto::code(market_));
		GODBC::Instance() -> get(mto::hf(market_)) -> ExecDirect(cmd.c_str());
	}
}