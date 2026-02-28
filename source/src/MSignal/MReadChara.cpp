#include <MSignal/MReadChara.h>
#include <MFramework.h>
#include <map>
#include <string>
using namespace std;

MReadChara::MReadChara(string moduleName, multimap<string, string>& conf)
:MModuleBase(moduleName),
debug_(false)
{
	if( conf.count("debug") )
		debug_ = conf.find("debug")->second == "true";
}

MReadChara::~MReadChara()
{}

void MReadChara::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;
	MEvent::Instance()->add<hff::CharaContainer>("", "CharaContainer", &chara_); // "&" is to add the pointer only.
}

void MReadChara::beginDay()
{
	vector<string> markets = MEnv::Instance()->markets;
	for( auto market : markets )
	{
		//string market = *it;
		int idate = MEnv::Instance()->idate;
		int idate_p = prevClose(market, idate);
		int idate_pp = prevClose(market, idate_p);
		int idate_n = nextClose(market, idate);

		// Read.
		read_chara(market, idate_pp);
		read_chara(market, idate_p);
		read_chara(market, idate);
		read_chara(market, idate_n);

		// Delete old data.
		chara_.deleteOlder(market, idate_pp);
	}
}

void MReadChara::endDay()
{
}

void MReadChara::endJob()
{
}

void MReadChara::read_chara(string market, int idate)
{
	// If read already, return.
	if( chara_.exists(market, idate) )
		return;

	auto& mUidChara = chara_.createAndReturn(market, idate);

	char cmd[2000];
	if( market == "US" || market == "CJ" )
	{
		sprintf(cmd, "select uniqueID, %s, medVolume, medVolatility, medmedSprd, medNquotes, medNtrades, volatility, "
			" close_, open_, high, low, nTrades, nQuotes, volume, adjust, inUniverse, market, sectype "
			" from stockcharacteristics "
			" where %s and uniqueID is not null ",
			mto::ts(market).c_str(),
			mto::selChara(market, idate).c_str());
	}
	else
	{
		sprintf(cmd, "select uniqueID, %s, medVolume, medVolatility, medmedSprd, medNquotes, medNtrades, volatility, "
			" close_, open_, high, low, nTrades, nQuotes, volume, adjust, inUniverse, tickValid "
			" from stockcharacteristics "
			" where %s and uniqueID is not null ",
			mto::ts(market).c_str(),
			mto::selChara(market, idate).c_str());
	}
	vector<vector<string> > vv;
	GODBC::Instance()->read(mto::hf(market), cmd, vv);

	auto& uids = MEvent::Instance()->get<set<string> >("", "allUids");
	for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
	{
		hff::CharaInfo chara;
		string uid = trim((*it)[0]);
		if( uids.count(uid) )
		{
			chara.ticker = trim((*it)[1]);
			chara.medVolume = atof((*it)[2].c_str());
			chara.medVolatility = atof((*it)[3].c_str());
			chara.medmedSprd = atof((*it)[4].c_str());
			chara.medNquotes = atof((*it)[5].c_str());
			chara.medNtrades = atof((*it)[6].c_str());
			chara.volatility = atof((*it)[7].c_str());
			chara.close = atof((*it)[8].c_str());
			chara.open = atof((*it)[9].c_str());
			chara.high = atof((*it)[10].c_str());
			chara.low = atof((*it)[11].c_str());
			chara.nTrades = atoi((*it)[12].c_str());
			chara.nQuotes = atoi((*it)[13].c_str());
			chara.volume = atoi((*it)[14].c_str());
			chara.adjust = atof((*it)[15].c_str());
			chara.inUniv = atoi((*it)[16].c_str());
			if( market == "US" || market == "CJ" )
			{
				chara.market = trim((*it)[17]);
				chara.sectype = trim((*it)[18]);
			}
			else if( market != "US" && market != "CJ" )
				chara.tickValid = atoi((*it)[17].c_str());

			mUidChara[uid] = chara;
		}
	}
}
