#include <jl_tickData/DtickerHistoryEA.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GTH.h>
#include <jl_lib/GEX.h>
#include <jl_lib/jlutil.h>
#include <set>
#include <algorithm>
#include <vector>
#include <string>
using namespace std;

DtickerHistoryEA::DtickerHistoryEA(string market)
:update_db_(false),
process_new_ticker_(false),
process_dead_uid_(false),
tickerIsSedol_(false),
source_(""),
market_(market),
uidHead_(mto::uidHead(market)),
longTicker_(mto::longTicker(market))
{}

DtickerHistoryEA::~DtickerHistoryEA()
{}

void DtickerHistoryEA::update_db()
{
	update_db_ = true;
	return;
}

void DtickerHistoryEA::set_source(string source)
{
	source_ = source;
	return;
}

void DtickerHistoryEA::process_new_ticker()
{
	process_new_ticker_ = true;
	return;
}

void DtickerHistoryEA::process_dead_uid()
{
	process_dead_uid_ = true;
	return;
}

void DtickerHistoryEA::tickerIsSedol()
{
	tickerIsSedol_ = true;
	return;
}

void DtickerHistoryEA::day_loop(int startDay, int lastDay)
{
	int idate = (int)GEX::Instance()->get(market_)->NextOpen( QuoteTime(startDay, 040000, mto::tz(market_)) ).Date();
	for( ; idate <= lastDay; idate = (int)GEX::Instance()->get(market_)->NextOpen( QuoteTime(idate, 200000, mto::tz(market_))).Date() )
	{
		cout << " TickerHistory for " << market_ << " " << idate << endl;
		string sdate = itos(idate);

		vector<string> vect_trade_names;
		string bin_dir = mto::bindir( market_, idate );
		TickAccess<TradeInfo> taT( bin_dir.c_str(), longTicker_ );
		taT.GetNames( idate, &vect_trade_names );

		//  Part I. New Tickers.
		if( process_new_ticker_ )
		{
			if( source_ == "chara" )
				process_new_ticker_chara( idate, taT );
			else if( source_ == "bin" )
				process_new_ticker_bin( idate );
			else if( source_ == "HKW" )
				process_new_ticker_HKW( idate );
		}

		//  Part II. Dead uniqueID.
		if( process_dead_uid_ )
		{
			cout << " checking for dead uids. " << endl;
			process_dead_uid( idate );
		}
	}

	return;
}

void DtickerHistoryEA::process_new_ticker_chara( int idate, TickAccess<TradeInfo>& taT )
{
	// initialize ticker history
	GTH::Instance()->renew(market_);

	// Get the ticker-sedols from the stockCharacteristics table
	vector<vector<string> > vv;
	string cmd = (string)" select symbol, sedol, isin "
		+ " from stockCharacteristics "
		+ " where " + mto::selChara(market_, idate);
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
	if( !vv.empty() )
	{
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string ticker = trim( (*it)[0] );
			if( !ticker.empty() )
			{
				string uniqueID = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate);
				if( uniqueID.empty() )
				{
					string sedol7 = trim( (*it)[1] );
					string isin = trim( (*it)[2] );
					string issueCntry = "";
					
					// Starting 20130211, there is no updates of sedol in stockcharacteristics table.
					// Alex write sedol in stockcharacteristics daily using the last frozen snapshot of sedol in some markets (eu, asia, ma and sa). 
					if( idate <= 20130211 )
					{
						if( sedol7.size() == 7 )
						{
							string sedol = sedol7.substr(0,6);
							get_uid_from_QAI( sedol, "sedol", idate, ticker, uniqueID, issueCntry, taT );
						}
						else if( isin.size() == 12 )
						{
							get_uid_from_QAI( isin, "isin", idate, ticker, uniqueID, issueCntry, taT );
						}
					}
					else
					{
						if( isin.size() == 12 )
							get_uid_from_QAI( isin, "isin", idate, ticker, uniqueID, issueCntry, taT );
					}

					if( !uniqueID.empty() )
						add_new_ticker(ticker, uniqueID, issueCntry, idate);
				}
			}
		}
	}
	return;
}

void DtickerHistoryEA::process_new_ticker_bin( int idate )
{
	// initialize ticker history
	GTH::Instance()->renew(market_);

	// Get the tickers
	string bin_dir = "";
	vector<string> tickers;
	{
		{
			vector<vector<string> > vvd;
			string cmd = (string)"select stocksDirectory "
				+ " from tickDataSources "
				+ " where switchDate <= " + itos(idate)
				+ mto::andMarketSel(market_)
				+ " order by switchDate desc ";
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vvd);

			if( !vvd.empty() )
				bin_dir = trim(vvd[0][0]);
		}
		TickAccess<QuoteInfo> taQ(bin_dir.c_str(), longTicker_);
		taQ.GetNames(idate, &tickers);		
	}
	TickAccess<TradeInfo> taT(bin_dir.c_str(), longTicker_);
	if( !tickers.empty() )
	{
		for( vector<string>::iterator it = tickers.begin(); it != tickers.end(); ++it )
		{
			string ticker = *it;
			if( !ticker.empty() )
			{
				string uniqueID = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate);
				if( uniqueID.empty() )
				{
					string issueCntry = "";
					if( tickerIsSedol_ )
					{
						string sedol = ticker.substr(0,6);
						get_uid_from_QAI( sedol, "sedol", idate, ticker, uniqueID, issueCntry, taT );
					}
					else
						get_uid_from_QAI( ticker, "ticker", idate, ticker, uniqueID, issueCntry, taT );

					if( !uniqueID.empty() )
						add_new_ticker(ticker, uniqueID, issueCntry, idate);
				}
			}
		}
	}
	return;
}

void DtickerHistoryEA::process_new_ticker_HKW( int idate )
{
	// initialize ticker history
	GTH::Instance()->renew(market_);
	string issueCntry = "";

	// Get the ticker-sedols from the stockCharacteristics table
	vector<vector<string> > vv;
	string cmd = (string)" select symbol "
		+ " from stockCharacteristics "
		+ " where " + mto::selChara(market_, idate)
		+ " and uniqueID like 'HKW%' ";
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
	if( !vv.empty() )
	{
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string ticker = trim( (*it)[0] );
			if( !ticker.empty() )
			{
				string uniqueID = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate);
				if( uniqueID.empty() )
				{
					uniqueID = "HKW" + ticker;

					if( !uniqueID.empty() )
						add_new_ticker(ticker, uniqueID, issueCntry, idate);
				}
			}
		}
	}
	return;
}

void DtickerHistoryEA::get_uid_from_QAI( string id, string id_type, int idate, string ticker, string& uidQAI, 
																	string& issueCntry, TickAccess<TradeInfo>& taT )
{
	string extel = mto::extel(market_);
	string comp_ticker = mto::compTicker(ticker, market_);
	bool symbol_in_tickdata = true;

	if( extel.size() == 3 )
	{
		if( "ticker" == id_type && idate <= 20080404 && "FHH" == extel )
			id = HK_QAI( id );

		vector<vector<string> > vv;
		string cmd = (string)" select v.Code, i.Isin, v.Open_, v.Close_, v.Volume, i.SecType, v.Currency_ "
			+ " from Gprcinfo2 i inner join Gprcval v on v.Code = i.Code "
			+ " where v.Date_ = "  + quote(itoq(idate))
			+ " and i." + id_type + " = " + quote(id)
			+ " and i." + id_type + " is not null "
			+ " and " + mto::selVal(market_);
		GODBC::Instance()->get("qai")->ReadTable(cmd, &vv);
		int num_lines = vv.size();

		double topen = -1;
		double tclose = -1;
		int tvolume = 0;
		vector<string> names;
		taT.GetNames(idate, &names);
		if( find(names.begin(), names.end(), comp_ticker) != names.end() )
		{
			// Read trade binary data.
			symbol_in_tickdata = true;
			TradeInfo trade;
			TickSeries<TradeInfo> tsT;
			taT.GetTickSeries( comp_ticker.c_str(), idate, &tsT );
			int nTicks = tsT.NTicks();
			tsT.StartRead();
			for( int i = 0; i != nTicks; ++i )
			{
				tsT.Read( &trade );
				tvolume += trade.qty;
				if( i == 0 )
					topen = trade.price;
				if ( i == (nTicks - 1) )
					tclose = trade.price;
			}
		}
		else
			symbol_in_tickdata = false;

		if ( num_lines >= 1 && symbol_in_tickdata )
		{
			/*ISIN is not guranteed to be unique. It's possible that more than one lines correspond in QAI match one ISIN.
			   (orninary stock and preferred stock share the same isin etc...). We can use open, close price and daily 
			   volume to distinguish different enties of the same isin. For a single matched line we can do the same sanity check. */ 
			cout << "-----------------" << endl;
			vector<int> vect_matched_lines;
			if( topen > 0 && tclose > 0 && tvolume > 0 )
			{				
				cout << "[tickdata]" << "\t" << ticker << "\t" << topen << "\t" << tclose<< "\t" << tvolume << endl;
			}

			for( int i = 0; i != num_lines; ++i )
			{
				string isin = trim( vv[i][1] );
				double open = atof(vv[i][2].c_str());
				double close = atof(vv[i][3].c_str());
				int volume = atoi(vv[i][4].c_str());
				string sec_type = trim( vv[i][5] );
				string curr = trim( vv[i][6] );
				open = mto::convertPriceQAItoChara( open, curr );
				close = mto::convertPriceQAItoChara( close, curr );
				cout << "[line " << i << "]\t" << isin << "\t" << open << "\t" << close << "\t" << volume << "\t" << sec_type << endl;

				bool matched = false;
				if (open > 0 && close > 0 && volume > 0 && topen > 0 && tclose > 0 && tvolume > 0 )
				{
					matched = ( (fabs((double)open - (double)topen)/(double)open < 3e-2  
										&& fabs( (double)close - (double)tclose)/(double)close < 3e-2) 
										|| (fabs((double)open - (double)topen) < 1.0 && fabs((double)close - (double)tclose) < 1.0) )
										&& ( fabs( (double)volume - (double)tvolume )/(double)volume < 0.1 || abs( volume - tvolume ) < 5000 );
				}

				if( matched )
					vect_matched_lines.push_back( i );
			}
			
			if ( vect_matched_lines.size() == 1 )
			{
				int  matched_line = vect_matched_lines[0];
				string code = trim( vv[matched_line][0] );
				if( !code.empty() )
				{
					uidQAI = uidHead_ + code;
					string isin = trim( vv[matched_line][1] );
					if( isin.size() == 12 )
						issueCntry = isin.substr(0, 2);
					else
						cout << "isin[" << id << "] is not valid." << endl;
					cout << "[line " << matched_line << "] above is matched." << endl;  
				}
				else
				{
					cout << "[line" << matched_line << "] above is matched. But No uniqueID is generated." << endl;
				}
			}
			else 
				cout << "Number of matched QAI lines : " << vect_matched_lines.size() << ". It should be 1. No uniqueID is generated." << endl;	
		}
		else if( num_lines == 0 && symbol_in_tickdata )
			cout << "Ticker " << ticker << " is in trade tickdata but cannot find isin [" << id << "] in QAI database." << endl;
	}

	return;
}

void DtickerHistoryEA::add_new_ticker(string ticker, string uidQAI, string issueCntry, int idate)
{
	// See if underInfo entry exists.
	vector<vector<string> > vvInfo;
	{
		string cmd = (string)"select died from underInfo "
			+ " where uniqueID = " + quoteN(uidQAI);
		GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvInfo);
	}
	if( !vvInfo.empty() ) // underInfo entry exists.
	{
		if( !vvInfo[0][0].empty() ) // UID is set to dead. Resurrect.
		{
			string cmd = (string)"update underInfo "
				+ " set died = NULL "
				+ " where uniqueID = " + quoteN(uidQAI);
			if( update_db_ )
				GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
		}

		// Update tickerHistory table if necessary.
		// Get secID from underInfo
		string secID = "";
		{
			vector<vector<string> > vvUnder;
			string cmd = (string)"select secID "
				+ " from underInfo "
				+ " where uniqueID = " + quoteN(uidQAI);
			GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvUnder);
			if( vvUnder.empty() )
				cerr << " uniqueID " << uidQAI << " is not found. " << endl;
			else if( vvUnder.size() == 1 )
				secID = trim(vvUnder[0][0]);
			else
				cerr << " Error: Found multiple underInfo entries with id " << uidQAI << endl;
		}

		// Write tickerHistroyHF
		if( !secID.empty() )
		{
			// Check if the entry exists.
			string cmdChk = (string)"select ticker, since from " + mto::th(market_)
				+ " where secID = " + secID
				+ " and since < " + quoteN(itoq(idate))
				+ " order by since desc";
			vector<vector<string> > vvChk;
			GODBC::Instance()->get("equitydata")->ReadTable(cmdChk, &vvChk);
			if( vvChk.empty() || trim(vvChk[0][0]) != ticker ) // ticker has changed.
			{
				string cmdChkChk = (string)"select ticker, since from " + mto::th(market_)
					+ " where secID = " + secID
					+ " and since = " + quoteN(itoq(idate))
					+ " order by since desc";
				vector<vector<string> > vvChkChk;
				GODBC::Instance()->get("equitydata")->ReadTable(cmdChkChk, &vvChkChk);
				if( vvChkChk.empty() ) // create if an entry doesn't exist.
				{
					string cmd = (string)"insert into " + mto::th(market_)
						+ " (ticker, market, since, secID) "
						+ " values (" + quoteN(ticker) + ", "
						+ quoteN(mto::code(market_)) + ", "
						+ quoteN(itoq(idate)) + ", "
						+ secID + ")";
					cout << idate << " New ticker " << ticker << " at market " << market_ << ". uniqueID is " << uidQAI << endl;
					if( update_db_ )
						GODBC::Instance()->get("equitydata")->ExecDirect( cmd.c_str() );
				}
				else // update if an entry exists.
				{
					string cmd = (string)" update " + mto::th(market_)
						+ " set ticker = " + quoteN(ticker)
						+ " where market = " + quoteN(mto::code(market_))
						+ " and since = " + quoteN(itoq(idate))
						+ " and secID = " + secID;
					cout << idate << " New ticker " << ticker << " at market " << market_ << ". uniqueID is " << uidQAI << endl;
					if( update_db_ )
						GODBC::Instance()->get("equitydata")->ExecDirect( cmd.c_str() );
				}
			}
		}
	}
	else // Create underInfo and tickerHistory entries
	{
		// Create an underInfo entry
		{
			string cmd = (string)"insert into underInfo "
				+ " (uniqueID, country, type) "
				+ " values "
				+ " (" + quoteN(uidQAI) + ", "
				+ quote(issueCntry) + ", "
				+ " 'EQ')";
			if( update_db_ )
				GODBC::Instance()->get("equitydata")->ExecDirect( cmd.c_str() );
		}

		// Read underInfo
		string secID = "";
		{
			vector<vector<string> > vvUnder;
			string cmd = (string)"select secID "
				+ " from underInfo "
				+ " where uniqueID = " + quoteN(uidQAI) + " ";
			GODBC::Instance()->get("equitydata")->ReadTable( cmd, &vvUnder );
			if( vvUnder.empty() )
				cerr << " uniqueID " << uidQAI << " is not found. " << endl;
			else
				secID = trim(vvUnder[0][0]);
		}

		// Write tickerHistroy
		if( !secID.empty() )
		{
			string cmd = (string)"insert into " + mto::th(market_)
				+ " (ticker, market, since, secID) "
				+ " values (" + quoteN(ticker) + ", "
				+ quoteN(mto::code(market_)) + ", "
				+ " " + quoteN(itoq(idate)) + ", "
				+ secID + ")";
			cout << idate << " New ticker " << ticker << " at market " << market_ << ". uniqueID is " << uidQAI << endl;
			if( update_db_ )
				GODBC::Instance()->get("equitydata")->ExecDirect( cmd.c_str() );
		}
	}

	return;
}

void DtickerHistoryEA::process_dead_uid( int idate )
{
	char buf[20];
	QuoteTime currday(idate, 120000, mto::tz(market_));
	int minus20 = (int)GEX::Instance()->get(market_)->AddTradeTime(currday, -20.).Date();
	int minus40 = (int)GEX::Instance()->get(market_)->AddTradeTime(currday, -40.).Date();
	sprintf( buf, "%d/%d/%d", minus20/100%100, minus20%100, minus20/10000 );
	string qminus20 = buf;
	sprintf( buf, "%d/%d/%d", minus40/100%100, minus40%100, minus40/10000 );
	string qminus40 = buf;

	//vector<vector<string> > vv2040;
	//{
	//	string cmd2040 = (string)"select distinct Code "
	//		+ " from Gprcval v "
	//		+ " where Date_ >= '" + qminus40 + "' "
	//		+ " and Date_ < '" + qminus20 + "' "
	//		+ " and " + mto::selVal(market_);
	//	GODBC::Instance()->get("qai")->ReadTable(cmd2040, &vv2040);
	//}

	//set<string> s2040;
	//for( int i=0; i<vv2040.size(); ++i )
	//	s2040.insert( trim(vv2040[i][0]) );

	vector<vector<string> > vv0020;
	{
		string cmd0020 = (string)"select distinct Code "
				+ " from GPrcVal v "
				+ " where Date_ >= '" + qminus20 + "' "
				+ " and Date_ <= " + quoteN(itoq(idate))
				+ " and " + mto::selVal(market_);
		GODBC::Instance()->get("qai")->ReadTable(cmd0020, &vv0020);
	}

	set<string> s0020;
	for( int i=0; i<vv0020.size(); ++i )
		s0020.insert( trim(vv0020[i][0]) );

	if( !vv0020.empty() )
	{
		// alive uid's in equityData table.
		set<string> aliveUnderinfo;
		{
			vector<vector<string> > vvED;
			string cmd = (string)"select underinfo.uniqueID "
				+ " from underinfo inner join " + mto::th(market_)
				+ " on underinfo.secid = " + mto::th(market_) + ".secid "
				+ " where market = " + quoteN(mto::code(market_))
				+ " and underInfo.died is null ";
			GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvED);
			for( vector<vector<string> >::iterator it = vvED.begin(); it != vvED.end(); ++it )
			{
				string uid = trim( (*it)[0] );
				if( uid.size() > 2 )
					aliveUnderinfo.insert( uid.substr(2, uid.size() - 2) );
			}
		}

		// dead uids are alive_equityData - alive_qai.
		set<string> dead;
		set_difference(aliveUnderinfo.begin(), aliveUnderinfo.end(), s0020.begin(), s0020.end(), inserter(dead, dead.begin()));

		// loop dead uids.
		for( set<string>::iterator it = dead.begin(); it != dead.end(); ++it )
		{
			string code = *it;
			string uidDead = uidHead_ + code;


			vector<vector<string> > vvLast;
			string cmdLast = (string)"select v.Date_, i.Status "
				+ " from GPrcVal v inner join GPrcInfo2 i on v.Code = i.Code "
				+ " where v.Code = " + code
				+ " and Date_ < '" + qminus20 + "' "
				+ " order by Date_ desc";
			GODBC::Instance()->get("qai")->ReadTable(cmdLast, &vvLast);
			string lastSeen;
			if( !vvLast.empty() && vvLast[0][0].size() > 10)
				lastSeen = (string)", last seen on qai " + vvLast[0][0].substr(0, 10);


			//vector<vector<string> > vvLastChara;
			//string cmdLastChara = (string)" select idate, tickvalid, inuniverse from stockcharacteristics "
			//	+ " where uniqueid = '" + uidDead + "' and idate = (select max(idate) from stockcharacteristics where uniqueid = '" + uidDead + "')";
			//GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdLastChara, &vvLastChara);
			//string lastChara;
			//if( !vvLastChara.empty() )
			//	lastChara = (string)" last on chara " + trim(vvLastChara[0][0]) + " valid " + trim(vvLastChara[0][1]) + " inuniv " + trim(vvLastChara[0][2]);


			cout << " uid " << uidDead << " is dead" << lastSeen << endl;

			// Update tickerHistory.died
			vector<vector<string> > vvFind;
			string cmdFind = (string)"select secID "
				+ " from underInfo "
				+ " where uniqueID = " + quoteN(uidDead) + " "
				+ " and died is NULL";
			GODBC::Instance()->get("equitydata")->ReadTable(cmdFind, &vvFind);
			if( !vvFind.empty() )
			{
				//string temp = trim(vvLast[0][0]);
				string sdate = itos(idate);
				string last = sdate.substr(4,2) + "/" + sdate.substr(6,2) + "/" + sdate.substr(0,4);
				string cmd = (string)"update underInfo "
					+ " set died = " + quoteN(last)
					+ " where uniqueID = " + quoteN(uidDead);
				if( update_db_ )
					GODBC::Instance()->get("equitydata")->ExecDirect( cmd.c_str() );
			}
		}
	}

	//if( !vv0020.empty() && !vv2040.empty() )
	//{
	//	// dead uid's according to QAI.
	//	set<string> deadQAI;
	//	set_difference( s2040.begin(), s2040.end(), s0020.begin(), s0020.end(), inserter(deadQAI, deadQAI.begin()) );

	//	// alive uid's in equityData table.
	//	set<string> aliveUnderinfo;
	//	{
	//		vector<vector<string> > vvED;
	//		string cmd = (string)"select underinfo.uniqueID "
	//			+ " from underinfo inner join " + mto::th(market_)
	//			+ " on underinfo.secid = " + mto::th(market_) + ".secid "
	//			+ " where market = " + quoteN(mto::code(market_))
	//			+ " and underInfo.died is null ";
	//		GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvED);
	//		for( vector<vector<string> >::iterator it = vvED.begin(); it != vvED.end(); ++it )
	//		{
	//			string uid = trim( (*it)[0] );
	//			if( uid.size() > 2 )
	//				aliveUnderinfo.insert( uid.substr(2, uid.size() - 2) );
	//		}
	//	}

	//	// find intersection
	//	set<string> dead;
	//	set_intersection(deadQAI.begin(), deadQAI.end(), aliveUnderinfo.begin(), aliveUnderinfo.end(),
	//		inserter(dead, dead.begin()));

	//	for( set<string>::iterator it = dead.begin(); it != dead.end(); ++it )
	//	{
	//		string code = *it;

	//		// Find the last date traded. Check GprcVal.Status. If '0' or ' ', it's not dead.
	//		vector<vector<string> > vvLast;
	//		string cmdLast = (string)"select v.Date_, i.Status "
	//			+ " from GPrcVal v inner join GPrcInfo2 i on v.Code = i.Code "
	//			+ " where v.Code = " + code
	//			+ " and Date_ < '" + qminus20 + "' "
	//			+ " order by Date_ desc";
	//		GODBC::Instance()->get("qai")->ReadTable(cmdLast, &vvLast);
	//		if( !vvLast.empty() )
	//		{
	//			string status = trim(vvLast[0][1]);
	//			if( status != " " && status != "0" ) // dead.
	//			{
	//				string uidDead = uidHead_ + code;
	//				cout << " uid " << uidDead << " is dead on " << idate << endl;

	//				// Update tickerHistory.died
	//				vector<vector<string> > vvFind;
	//				string cmdFind = (string)"select secID "
	//					+ " from underInfo "
	//					+ " where uniqueID = " + quoteN(uidDead) + " "
	//					+ " and died is NULL";
	//				GODBC::Instance()->get("equitydata")->ReadTable(cmdFind, &vvFind);
	//				if( !vvFind.empty() )
	//				{
	//					string temp = trim(vvLast[0][0]);
	//					string last = temp.substr(5,2) + "/" + temp.substr(8,2) + "/" + temp.substr(0,4);
	//					string cmd = (string)"update underInfo "
	//						+ " set died = " + quoteN(last)
	//						+ " where uniqueID = " + quoteN(uidDead);
	//					if( update_db_ )
	//						GODBC::Instance()->get("equitydata")->ExecDirect( cmd.c_str() );
	//				}
	//			}
	//		}
	//	}
	//}
	return;
}

bool DtickerHistoryEA::match_price_volume( int idate, std::string ticker, std::string market, double open, double close, int volume )
{
	return false;
}