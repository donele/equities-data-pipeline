#include <jl_tickData/DLoopTSXtickerHistory.h>
#include "optionlibs/TickData.h"
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <set>
#include <algorithm>
#define DEBUG_DEAD
using namespace std;

DLoopTSXtickerHistory::DLoopTSXtickerHistory()
:update_db_(0),
market_("CJ")
{}

DLoopTSXtickerHistory::~DLoopTSXtickerHistory()
{}

void DLoopTSXtickerHistory::update_db()
{
	update_db_ = 1;
	return;
}
void DLoopTSXtickerHistory::day_loop(int startDay, int lastDay)
{
	Exchange ex(mto::ex(market_));

	QuoteTime today(startDay, 40000, "ET");
	int idate = (int)ex.NextOpen(today).Date();
	while( idate <= lastDay )
	{
		char buf[10];
		sprintf( buf, "%d", idate );
		string sdate = buf;
		string qdate = sdate.substr(4,2) + "/" + sdate.substr(6,2) + "/" + sdate.substr(0,4);

//
//  Part I. New Tickers.
//
		{
			TickerHistory th("tickerHistoryTsx"); // initialize Canadian ticker history
			vector<string> names;
			string bin_dir = mto::bindir(market_, idate);

			TradeInfo trade;
			TickAccess<TradeInfo> taT(bin_dir.c_str());
			TickSeries<TradeInfo> tsT;
			taT.GetNames(idate,&names);
			int nsize = names.size();
			cout << idate << " " << nsize << endl;

			//ofstream ofs( ((string)"tsx_tickerHistr_" + sdate+".txt").c_str() );
			for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
			{
				string symbol = (*it);
				string uniqueID = th.TickerToUnique(symbol,idate);

				if( uniqueID.empty() ) // Process new tickers
				{
					string guess = guess_uid( symbol );
					if( guess.empty() )
						continue;

					// Read QAI DB
					double open = -1;
					double close = -1;
					int volume = -1;
					vector<vector<string> > qaiRecords;
					string cmd = (string)"select open_, close_, volume "
						+ " from cprcinfo i inner join cprcdly d "
						+ " on d.code = i.code "
						+ " where d.Date_ = '" + sdate + "' "
						+ " and i.code = " + guess;
					GODBC::Instance()->get("qai")->ReadTable(cmd, &qaiRecords);
					if( !qaiRecords.empty() )
					{
						open = atof(qaiRecords[0][0].c_str());
						close = atof(qaiRecords[0][1].c_str());
						volume = atoi(qaiRecords[0][2].c_str());
					}

					// Read Trade binary
					double topen = -1;
					double tclose = -1;
					int tvolume = 0;
					taT.GetTickSeries( symbol.c_str(), idate, &tsT );
					int nTticks = tsT.NTicks();
					tsT.StartRead();
					for( int u=0; u<nTticks; ++u )
					{
						tsT.Read(&trade);
						tvolume += trade.qty;
						if( 0 == u )
							topen = trade.price;
						if( u == nTticks-1 )
							tclose = trade.price;
					}

					bool matched = fabs( open-topen ) < 1e-4 &&
						fabs( close-tclose ) < 1e-4 &&
						( fabs( (double)volume - (double)tvolume )/(double)tvolume < 0.1
						|| abs( volume - tvolume ) < 1000 );

					cout << symbol << "\t" << guess << "\t\t"
						<< topen << "\t" << tclose << "\t" << tvolume << "\t\t"
						<< open << "\t" << close << "\t" << volume << "\t\t"
						<< matched << endl;

					// Test match binary vs QAI
					if( matched )
					{
						// See if underInfo entry exists.
						vector<vector<string> > vvInfo;
						string cmd = (string)"select died from underInfo "
							+ " where uniqueID = '" + mto::uidHead(market_) + guess + "'";
						GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvInfo);
						if( !vvInfo.empty() ) // underInfo entry exists.
						{
							if( !trim(vvInfo[0][0]).empty() ) // UID is mistakenly set to dead. Resurrect.
							{
								string cmd = (string)"update underInfo "
									+ " set died = NULL "
									+ " where uniqueID = '" + mto::uidHead(market_) + guess + "'";
								if( 1 == update_db_ )
									GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
							}

							// Update tickerHistoryTsx if necessary.
							// Read underInfo
							string secID = "";
							{
								vector<vector<string> > vvUnder;
								string cmd = (string)"select secID "
									+ " from underInfo "
									+ " where uniqueID = '" + mto::uidHead(market_) + guess + "' ";
								GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvUnder);
								if( vvUnder.empty() )
									cerr << " uniqueID " << mto::uidHead(market_) << guess << " is not found. " << endl;
								else if( vvUnder.size() == 1 )
									secID = trim(vvUnder[0][0]);
								else
									cerr << " Error: Found multiple underInfo entries with id " << guess << endl;
							}
							// Write tickerHistroyTSX
							if( !secID.empty() )
							{
								// Check if the entry exists.
								string cmdChk = (string)"select ticker, since from tickerHistoryTsx "
									+ " where secID = " + secID
									+ " and since <= " + quoteN(qdate)
									+ " order by since desc";
								vector<vector<string> > vvChk;
								GODBC::Instance()->get("equitydata")->ReadTable(cmdChk, &vvChk);
								if( vvChk.empty() || trim(vvChk[0][0]) != symbol )
								{
									string cmd = (string)"insert into tickerHistoryTsx "
										+ " (ticker, since, secID) "
										+ " values ('" + symbol + "', "
										+ " '" + qdate + "', "
										+ secID + ")";
									if( 1 == update_db_ )
										GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
								}
							}
						}
						else // Create underInfo and tickerHistoryTsx entries
						{
							// Write underInfo
							{
								string cmd = (string)"insert into underInfo "
									+ " (uniqueID, country, type) "
									+ " values "
									+ " ('" + mto::uidHead(market_) + guess + "', "
									+ " 'CA', "
									+ " 'EQ')";
								if( 1 == update_db_ )
									GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
							}
							// Read underInfo
							string secID = "";
							{
								vector<vector<string> > vvUnder;
								string cmd = (string)"select secID "
									+ " from underInfo "
									+ " where uniqueID = '" + mto::uidHead(market_) + guess + "' ";
								GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvUnder);
								if( vvUnder.empty() )
									cerr << " uniqueID " << mto::uidHead(market_) + guess << " is not found. " << endl;
								else
									secID = trim(vvUnder[0][0]);
							}
							// Write tickerHistroyTSX
							{
								if( !secID.empty() )
								{
									// Check if the entry exists.
									string cmdChk = (string)"select ticker, since from tickerHistoryTsx "
										+ " where secID = " + quoteN(secID);
									vector<vector<string> > vvChk;
									GODBC::Instance()->get("equitydata")->ReadTable(cmdChk, &vvChk);
									if( vvChk.empty() )
									{
										string cmd = (string)"insert into tickerHistoryTsx "
											+ " (ticker, since, secID) "
											+ " values ('" + symbol + "', "
											+ " '" + qdate + "', "
											+ secID + ")";
										if( 1 == update_db_ )
											GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
									}
								}
							}
						}
					}
				}
			}
		}

//
//  Part II. Dead Tickers.
//
		{
			QuoteTime currday(idate, 120000, "ET");
			int minus20 = (int)ex.AddTradeTime(currday, -20.).Date();

			vector<vector<string> > vvCurrUid;
			{
				string cmd = (string)" select uniqueID from underInfo "
					+ " where uniqueID like '" + mto::uidHead(market_) + "%' and country = 'CA' and died is null ";
				GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvCurrUid);
			}
			vector<string> currCode;
			for( vector<vector<string> >::iterator it = vvCurrUid.begin(); it != vvCurrUid.end(); ++it )
			{
				string uid = trim((*it)[0]);
				int uid_size = uid.size();
				if( uid_size > 3 )
				{
					string code = uid.substr(2, uid_size - 2);
					currCode.push_back(code);
				}
			}

			vector<vector<string> > vv0020;
			{
				string cmd0020 = (string)"select distinct Code "
					+ " from cprcdly "
					+ " where Date_ >= '" + itoq(minus20) + "' "
					+ " and Date_ <= '" + itoq(idate) + "' ";
				GODBC::Instance()->get("qai")->ReadTable(cmd0020, &vv0020);
			}
			vector<string> code0020;
			for( vector<vector<string> >::iterator it = vv0020.begin(); it != vv0020.end(); ++it )
			{
				string code = trim((*it)[0]);
				if( !code.empty() )
					code0020.push_back(code);
			}

			if( currCode.size() > 1000 && code0020.size() > 1000 )
			{
				sort(code0020.begin(), code0020.end());
				for( vector<string>::iterator it = currCode.begin(); it != currCode.end(); ++it )
				{
					string code = *it;
					if( !binary_search(code0020.begin(), code0020.end(), code) ) // dead
					{
						// Find the last date traded. Check CprcInfo.Status. If '0' or ' ', it's not dead.
						vector<vector<string> > vvLast;
						string cmdLast = (string)"select d.Date_, i.Status "
							+ " from CPrcDly d inner join CPrcInfo i on d.Code = i.Code "
							+ " where d.Code = " + code
							+ " and Date_ < '" + itoq(minus20) + "' "
							+ " order by Date_ desc";
						GODBC::Instance()->get("qai")->ReadTable(cmdLast, &vvLast);
						string status = "";
						string lastDate = itoq(idate);
						if( !vvLast.empty() )
						{
							string temp = trim(vvLast[0][0]);
							string lastDate = temp.substr(5,2) + "/" + temp.substr(8,2) + "/" + temp.substr(0,4);
							status = trim(vvLast[0][1]);
						}

						if( status != " " && status != "0" )
						{
							// Update tickerHistory.died
							vector<vector<string> > vvFind;
							string cmdFind = (string)"select secID "
								+ " from underInfo "
								+ " where uniqueID = '" + mto::uidHead(market_) + code + "' "
								+ " and died is NULL";
							GODBC::Instance()->get("equitydata")->ReadTable(cmdFind, &vvFind);
							if( !vvFind.empty() )
							{
								string cmd = (string)"update underInfo "
									+ " set died = '" + lastDate + "' "
									+ " where uniqueID = '" + mto::uidHead(market_) + code + "' ";
								if( 1 == update_db_ )
									GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
							}
						}
					}
				}
			}
		}

		QuoteTime today(idate, 200000, "ET");
		idate = (int)ex.NextOpen(today).Date();
	}

	return;
}

void DLoopTSXtickerHistory::finish()
{

	return;
}

string DLoopTSXtickerHistory::guess_uid( string& tsxTicker )
{
    vector<string> pieces;
    string qaiTickerGuess;
    ChopIntoWords(tsxTicker,&pieces,".");//cut the ticker into pieces at the ‘.’s

    if(pieces.size()>=1)
        qaiTickerGuess=pieces[0];

    if(pieces.size()>=2)
    {
		if(pieces[1]=="DB") // Ignore debentures.
			return "";
		else if(pieces[1]=="UN")
            qaiTickerGuess+="U";
		else if(pieces[1]=="WT")
            qaiTickerGuess+="WS";
        else 
            qaiTickerGuess+=pieces[1];
    }

    if(pieces.size()>=3)
		qaiTickerGuess+=pieces[2];

    //use this query to find the ticker in the qai DB.
	vector<vector<string> > qaiRecords;
	char sqlCmd[400];
    sprintf(sqlCmd,"select code from cprcinfo where ticker='%s' OR ticker like '%s.%c'",qaiTickerGuess.c_str(),qaiTickerGuess.c_str(),'%');
	GODBC::Instance()->get("qai")->ReadTable(sqlCmd, &qaiRecords);

	string ret = "";
	if(qaiRecords.size()==1)//ticker found
		ret = qaiRecords[0][0];

	cout << "tsx [" << tsxTicker << "]\tQAIguess [" << qaiTickerGuess << "]\tQAIcode [" << ret << "]" << endl;

	return ret;
}
