#include <MFramework/MSelectTickers.h>
#include <MFramework/MEnv.h>
#include <jl_lib.h>
#include <vector>
#include <string>
#include <map>
using namespace std;

MSelectTickers::MSelectTickers(string moduleName, multimap<string, string>& conf)
:MModuleBase(moduleName),
verbose_(0),
ticker_choice_("univ")
{
	if( conf.count("verbose") )
		verbose_ = atoi( conf.find("verbose")->second.c_str() );

	// ticker_choice.
	if( conf.count("tickerChoice") )
		ticker_choice_ = conf.find("tickerChoice")->second;

	// Tickers debug.
	vector<string> vticker;
	if( conf.count("ticker") )
	{
		pair<mmit, mmit> tickers = conf.equal_range("ticker");
		for( mmit mi = tickers.first; mi != tickers.second; ++mi )
		{
			vector<string> vs = split(mi->second);
			if( vs.size() == 1 )
				vticker.push_back(vs[0]);
		}
		MEnv::Instance()->tickersDebug = vticker;
	}

	if( conf.count("nTickerMax") )
		MEnv::Instance()->nTickerMax = atoi(conf.find("nTickerMax")->second.c_str());
}

MSelectTickers::~MSelectTickers()
{
}

void MSelectTickers::beginJob()
{
	if( ticker_choice_ == "univ" )
	{
		set_ticker_list();
		set_uid_list();
	}

	return;
}

void MSelectTickers::beginMarket()
{
	string market = MEnv::Instance()->market;
	vector<string> tickers;
	if( marketTickers_.count(market) )
		MEnv::Instance()->tickers = marketTickers_[market];

	if( verbose_ > 2 )
	{
		int nT = tickers.size();
		printf("MSelectTickers::beginMarket() %s", market.c_str());
		if( nT > 0 )
		{
			printf(", %d tickers:", nT);
			int n = (nT > 3)? 3: nT;
			for( int i = 0; i < n; ++i )
				printf(" %s", tickers[i].c_str());
			if( nT > 3 )
				printf(", ...");
		}
		cout << endl;
	}
}

void MSelectTickers::endMarket()
{
}

void MSelectTickers::endJob()
{
	MEvent::Instance()->remove<map<string, vector<string> > >("", "marketTickers");
}

void MSelectTickers::set_ticker_list()
{
	const vector<int>& idates = MEnv::Instance()->idates;
	int nDates = idates.size();
	string model2 = MEnv::Instance()->model.substr(0, 2);
	const vector<string>& markets = MEnv::Instance()->markets;

	vector<string> tickers;
	if( !idates.empty() )
	{
		char cmd[1000];
		if( "US" == model2 || "CA" == model2 )
		{
			string market = markets[0];
			int idateFrom = get_idate_from(market, idates[0]);
			int idateTo = get_idate_to(market, idates[nDates - 1]);

			sprintf( cmd, "select distinct %s from stockcharacteristics "
				" where idate >= %d and idate <= %d "
				" %s "
				" and sectype >= 'A' and sectype <= 'Z' and sectype != 'P' and sectype != 'F' and sectype != 'X' "
				" and uniqueID is not null ",
				mto::compTicker(market).c_str(),
				idateFrom,
				idateTo,
				sel_univ().c_str() );
			vector<vector<string> > vv;
			GODBC::Instance()->read(mto::hf(market), cmd, vv);

			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string ticker = trim((*it)[0]);
				if( !ticker.empty() )
					tickers.push_back(ticker);
			}

			tickers = comp_ticker(tickers, market);
			sort(tickers.begin(), tickers.end());
			marketTickers_[market] = tickers;
		}
		else if( "UF" == model2 )
		{
			string market = markets[0];
			int idateFrom = get_idate_from(market, idates[0]);
			int idateTo = get_idate_to(market, idates[nDates - 1]);

			sprintf( cmd, "select distinct %s from stockcharacteristics "
				" where idate >= %d and idate <= %d "
				" %s "
				" and sectype >= 'A' and sectype <= 'Z' and sectype = 'F' "
				" and uniqueID is not null ",
				mto::compTicker(market).c_str(),
				idateFrom,
				idateTo,
				sel_univ().c_str());
			vector<vector<string> > vv;
			GODBC::Instance()->read(mto::hf(market), cmd, vv);

			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string ticker = trim((*it)[0]);
				if( !ticker.empty() )
					tickers.push_back(ticker);
			}

			tickers = comp_ticker(tickers, market);
			sort(tickers.begin(), tickers.end());
			marketTickers_[market] = tickers;
		}
		else
		{
			for( vector<string>::const_iterator it = markets.begin(); it != markets.end(); ++it )
			{
				string market = *it;
				int idateFrom = get_idate_from(market, idates[0]);
				int idateTo = get_idate_to(market, idates[nDates - 1]);

				sprintf( cmd, "select distinct %s from stockcharacteristics "
					" where market = '%s' and idate >= %d and idate <= %d %s "
					" and uniqueID is not null ",
					mto::compTicker(market).c_str(),
					mto::code(market).c_str(),
					idateFrom,
					idateTo,
					sel_univ().c_str() );
				vector<vector<string> > vv;
				GODBC::Instance()->read(mto::hf(market), cmd, vv);

				for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
				{
					string ticker = trim((*it)[0]);
					if( !ticker.empty() )
						tickers.push_back(ticker);
				}

				tickers = comp_ticker(tickers, market);
				sort(tickers.begin(), tickers.end());
				marketTickers_[market] = tickers;
			}
		}
	}
	MEvent::Instance()->add<map<string, vector<string> > >("", "marketTickers", marketTickers_);
}

void MSelectTickers::set_uid_list()
{
	const vector<int>& idates = MEnv::Instance()->idates;
	int nDates = idates.size();
	string model2 = MEnv::Instance()->model.substr(0, 2);
	const vector<string>& markets = MEnv::Instance()->markets;

	set<string> uids;
	if( !idates.empty() )
	{
		char cmd[1000];
		if( "US" == model2 || "CA" == model2 )
		{
			string market = markets[0];
			int idateFrom = get_idate_from(market, idates[0]);
			int idateTo = get_idate_to(market, idates[nDates - 1]);

			sprintf( cmd, "select distinct uniqueID from stockcharacteristics "
				" where idate >= %d and idate <= %d "
				" %s "
				" and sectype >= 'A' and sectype <= 'Z' and sectype != 'P' and sectype != 'F' and sectype != 'X' "
				" and uniqueID is not null ",
				idateFrom,
				idateTo,
				sel_univ().c_str() );

			vector<vector<string> > vv;
			GODBC::Instance()->read(mto::hf(market), cmd, vv);

			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string uid = trim((*it)[0]);
				if( !uid.empty() )
					uids.insert(uid);
			}
		}
		else if( "UF" == model2 )
		{
			string market = markets[0];
			int idateFrom = get_idate_from(market, idates[0]);
			int idateTo = get_idate_to(market, idates[nDates - 1]);

			sprintf( cmd, "select distinct uniqueID from stockcharacteristics "
				" where idate >= %d and idate <= %d "
				" %s "
				" and sectype >= 'A' and sectype <= 'Z' and sectype = 'F' "
				" and uniqueID is not null ",
				idateFrom,
				idateTo,
				sel_univ().c_str() );

			vector<vector<string> > vv;
			GODBC::Instance()->read(mto::hf(market), cmd, vv);

			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string uid = trim((*it)[0]);
				if( !uid.empty() )
					uids.insert(uid);
			}
		}
		else
		{
			for( vector<string>::const_iterator it = markets.begin(); it != markets.end(); ++it )
			{
				string market = *it;
				int idateFrom = get_idate_from(market, idates[0]);
				int idateTo = get_idate_to(market, idates[nDates - 1]);

				sprintf( cmd, "select /*distinct*/ uniqueID from stockcharacteristics "
					" where market = '%s' and idate >= %d and idate <= %d %s and uniqueID is not null ",
					mto::code(market).c_str(),
					idateFrom,
					idateTo,
					sel_univ().c_str() );

				vector<vector<string> > vv;
				GODBC::Instance()->read(mto::hf(market), cmd, vv);

				for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
				{
					string uid = trim((*it)[0]);
					if( !uid.empty() )
						uids.insert(uid);
				}
			}
		}
	}
	MEvent::Instance()->add<set<string> >("", "allUids", uids);
}

string MSelectTickers::sel_univ()
{
	string ret = "";
	string model2 = MEnv::Instance()->model.substr(0, 2);
	if( "US" == model2 || "CA" == model2 )
		ret = " and (inuniverse = 1 or (close_ > .5 and close_ * medvolume > 60000 and medVolatility > .005 and close_ < 900 and medmedsprd >= .00008 and medmedsprd < .04))";
	else
		ret = " and inuniverse = 1 ";
	return ret;
}

int MSelectTickers::get_idate_from(string market, int idate)
{
	for( int i = 0; i < 20; ++i )
		idate = prevClose(market, idate);
	idate = prevClose(market, idate);
	return idate;
}

int MSelectTickers::get_idate_to(string market, int idate)
{
	idate = prevClose(market, idate);
	return idate;
}
