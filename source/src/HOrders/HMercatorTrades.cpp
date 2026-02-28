#include <HOrders.h>
#include <HLib/HEvent.h>
#include <HLib/HEnv.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <map>
#include <list>
#include <string>
using namespace std;

HMercatorTrades::HMercatorTrades(string moduleName, multimap<string, string>& conf)
:HModule(moduleName),
execType_("MT"),
source_(""),
source_ext_(""),
min_price_(0.),
max_price_(max_double_),
min_msso_(0),
max_msso_(0),
news_not_neutral_(false),
intraday_news_(false),
overnight_news_(false),
use_global_news_(false),
use_dj_news_(false),
news_thres_(50),
news_rel_min_(100),
news_nov_min_(100),
post_news_min_(0),
post_news_max_(0)
{
	if( conf.count("execType") )
		execType_ = conf.find("execType")->second;

	if( conf.count("source") )
		source_ = conf.find("source")->second;

	if( !source_.empty() )
		source_ext_ = (string)"_" + source_;

	if( conf.count("minPrice") )
		min_price_ = atof(conf.find("minPrice")->second.c_str());
	if( conf.count("maxPrice") )
		max_price_ = atof(conf.find("maxPrice")->second.c_str());

	if( conf.count("minMsso") )
		min_msso_ = atof(conf.find("minMsso")->second.c_str());
	if( conf.count("maxMsso") )
		max_msso_ = atof(conf.find("maxMsso")->second.c_str());

	if( conf.count("newsNotNeutral") )
		news_not_neutral_ = conf.find("newsNotNeutral")->second == "true";
	if( conf.count("intradayNews") )
		intraday_news_ = conf.find("intradayNews")->second == "true";
	if( conf.count("overnightNews") )
		overnight_news_ = conf.find("overnightNews")->second == "true";
	if( conf.count("useGlobalNews") )
		use_global_news_ = conf.find("useGlobalNews")->second == "true";
	if( conf.count("useDJNews") )
		use_dj_news_ = conf.find("useDJNews")->second == "true";
	if( intraday_news_ && overnight_news_ )
		exit(7);

	typedef multimap<string, string>::iterator mmit;
	if( conf.count("newsGroup") )
	{
		pair<mmit, mmit> ngrps = conf.equal_range("newsGroup");
		for( mmit mi = ngrps.first; mi != ngrps.second; ++mi )
		{
			string m = mi->second;
			vector<string> vm = split(m);
			for( vector<string>::iterator it = vm.begin(); it != vm.end(); ++it )
			{
				int group = atoi((*it).c_str());
				if( group >= 0 )
					news_groups_.insert(group);
			}
		}
		for( set<int>::iterator it = news_groups_.begin(); it != news_groups_.end(); ++it )
			news_ext_ += (string)"_g" + itos(*it);
	}

	if( conf.count("newsThres") )
		news_thres_ = atoi(conf.find("newsThres")->second.c_str());
	if( conf.count("newsRelMin") )
		news_rel_min_ = atoi(conf.find("newsRelMin")->second.c_str());
	if( conf.count("newsNovMin") )
		news_nov_min_ = atoi(conf.find("newsNovMin")->second.c_str());
	if( conf.count("postNewsMin") )
		post_news_min_ = atoi(conf.find("postNewsMin")->second.c_str());
	if( conf.count("postNewsMax") )
		post_news_max_ = atoi(conf.find("postNewsMax")->second.c_str());
	if( post_news_max_ > 0 || post_news_min_ > 0 )
		news_ext_ += (string)"_n" + itos(post_news_min_) + "_" + itos(post_news_max_);

	if( conf.count("univ") )
	{
		pair<mmit, mmit> univs = conf.equal_range("univ");
		for( mmit mi = univs.first; mi != univs.second; ++mi )
		{
			string m = mi->second;
			vector<string> vm = split(m);
			for( vector<string>::iterator it = vm.begin(); it != vm.end(); ++it )
				vUniv_.push_back(*it);
		}
	}
}

HMercatorTrades::~HMercatorTrades()
{}

void HMercatorTrades::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	return;
}

void HMercatorTrades::beginMarket()
{
	return;
}

void HMercatorTrades::beginDay()
{
	string market = HEnv::Instance()->market();
	int idate = HEnv::Instance()->idate();

	string selMarket = "";
	if( mto::isInternational(market) )
		selMarket = (string)" and e.exchange = " + quote(mto::code(market));

	string selSource = "";
	if( mto::region(market) == "U" && !source_.empty() )
		selSource = (string)" and o.dest = " + itos(static_cast<int>(source_[0]));

	string dbSymbol = "o.symbol";
	if( mto::isInternational(market) )
		dbSymbol = "o.exchange + ':' + o.symbol";
	string cmd = (string)" select e.eventMsecs, " + dbSymbol + ", e.side, e.qty, e.price, o.exectype, o.orderschedtype "
		+ " from hfOrderEvents e inner join hfOrders o on e.orderID = o.orderID "
		+ " where eventType = 2 "
		+ " and o.idate = " + itos(idate)
		+ " and e.idate = " + itos(idate)
		+ selSource
		+ selMarket
		+ " order by eventMsecs ";
	orders_.clear();
	//GODBC::Instance()->get(mto::hfo(market, idate))->ReadTable(cmd, &orders_);
	GODBC::Instance()->read(mto::hfo(market, idate), cmd, orders_);

	return;
}

void HMercatorTrades::beginMarketDay()
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();
	open_msecs_ = mto::msecOpen(market, idate);

	if( !vUniv_.empty() )
	{
		string sExch = mto::code(market);

		string selMarket = "";
		if( mto::isInternational(market) && !isECN(market) )
			selMarket = " and exchange = '" + sExch + "' ";

		string dbSymbol = "symbol";
		if( mto::isInternational(market) )
			dbSymbol = "exchange + ':' + symbol";

		vector<string> selectedTickers;
		string univs = (string)"(" + vUniv_[0];
		int nUniv = vUniv_.size();
		for( int i = 1; i < nUniv; ++i )
		{
			univs += (string)"," + vUniv_[i];
		}
		univs += ")";

		char cmd[400];
		sprintf(cmd, "select %s from hfuniverse where idate = (select max(idate) from hfuniverse where idate <= %d %s) and inuniverse in %s %s ",
			dbSymbol.c_str(), idate, selMarket.c_str(), univs.c_str(), selMarket.c_str());

		vector<vector<string> > vv;
		//GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
		GODBC::Instance()->read(mto::hf(market), cmd, vv);
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			selectedTickers.push_back(trim((*it)[0]));

		sort(selectedTickers.begin(), selectedTickers.end());

		{
			string cmd = (string)" select distinct (" + dbSymbol + ") "
				+ " from hfOrders o "
				+ " where idate = " + itos(idate)
				+ selMarket;
			vector<vector<string> > vvs;
			//GODBC::Instance()->get(mto::hfo(market, idate))->ReadTable(cmd, &vvs);
			GODBC::Instance()->read(mto::hfo(market, idate), cmd, vvs);

			tickers_.clear();
			int cnt = 0;
			for( vector<vector<string> >::iterator it = vvs.begin(); it != vvs.end(); ++it )
			{
				string symbol = trim((*it)[0]);
				if( !symbol.empty() )
				{
					if( vUniv_.empty() || binary_search(selectedTickers.begin(), selectedTickers.end(), symbol) )
					{
						tickers_.push_back(symbol);
						//if( nticker_ > 0 && ++cnt >= nticker_ )
							//break;
					}
				}
			}
			sort(tickers_.begin(), tickers_.end());
			HEnv::Instance()->tickers(tickers_);
		}
	}
}

void HMercatorTrades::beginTicker(string ticker)
{
	int idate = HEnv::Instance()->idate();

	vector<double> msecM;
	vector<double> signM;
	vector<double> prcM;
	vector<double> volM;
	vector<int> schedM;

	getMtrades(msecM, prcM, volM, signM, schedM, ticker);

	// Add to the event
	HEvent::Instance()->add<vector<double> >(ticker, (string)"msecM" + source_ext_ + news_ext_, msecM);
	HEvent::Instance()->add<vector<double> >(ticker, (string)"signM" + source_ext_ + news_ext_, signM);
	HEvent::Instance()->add<vector<double> >(ticker, (string)"prcM" + source_ext_ + news_ext_, prcM);
	HEvent::Instance()->add<vector<double> >(ticker, (string)"volM" + source_ext_ + news_ext_, volM);
	HEvent::Instance()->add<vector<int> >(ticker, (string)"schedM" + source_ext_ + news_ext_, schedM);

	// Get midM if possible.
	vector<double> midM;
	const vector<double>* msecQ = static_cast<const vector<double>*>(HEvent::Instance()->get(ticker, "msecQ"));
	const vector<double>* midQ = static_cast<const vector<double>*>(HEvent::Instance()->get(ticker, "midQ"));
	get_mid_series(midM, msecM, msecQ, midQ);
	HEvent::Instance()->add<vector<double> >(ticker, (string)"midM" + source_ext_ + news_ext_, midM);

	return;
}

void HMercatorTrades::endTicker(string ticker)
{
	HEvent::Instance()->remove<vector<double> >(ticker, (string)"msecM" + source_ext_ + news_ext_);
	HEvent::Instance()->remove<vector<double> >(ticker, (string)"signM" + source_ext_ + news_ext_);
	HEvent::Instance()->remove<vector<double> >(ticker, (string)"prcM" + source_ext_ + news_ext_);
	HEvent::Instance()->remove<vector<double> >(ticker, (string)"volM" + source_ext_ + news_ext_);
	HEvent::Instance()->remove<vector<int> >(ticker, (string)"schedM" + source_ext_ + news_ext_);
	HEvent::Instance()->remove<vector<double> >(ticker, (string)"midM" + source_ext_ + news_ext_);
	return;
}

void HMercatorTrades::endDay()
{
	return;
}

void HMercatorTrades::endMarket()
{
	return;
}

void HMercatorTrades::endJob()
{
	return;
}

void HMercatorTrades::getMtrades(vector<double>& msecs, vector<double>& prcs, vector<double>& vols,
								vector<double>& signs, vector<int>& scheds, string ticker)
{
	const vector<QuoteInfo>* pnews = static_cast<const vector<QuoteInfo>*>(HEvent::Instance()->get(ticker, "newsRP"));
	const vector<QuoteInfo>* pnewsG = static_cast<const vector<QuoteInfo>*>(HEvent::Instance()->get("GLOBAL", "newsRP"));

	for( vector<vector<string> >::iterator it = orders_.begin(); it != orders_.end(); ++it )
	{
		bool isMT = (*it).size() >= 6 && (*it)[5] == "L";
		bool isMM = (*it).size() >= 6 && (*it)[5] == "A";

		if( (execType_ == "MT" && isMT) || (execType_ == "MM" && isMM) || execType_ == "MTMM" )
		{
			string dbTicker = trim( (*it)[1] );
			if( ticker == dbTicker )
			{
				double prc = atof( (*it)[4].c_str() );
				double ms = atof( (*it)[0].c_str() );
				int msso = ms - open_msecs_;
				if( min_price_ <= prc && prc <= max_price_ && (min_msso_ < msso) && (max_msso_ == 0 || msso < max_msso_) )
				{
					string side = trim( (*it)[2] );
					int sign = 0;
					if( side[0] == 'B' )
						sign = 1;
					else if( side[0] == 'S' )
						sign = -1;
					int share = atoi( (*it)[3].c_str() );
					int sched = atoi( (*it)[6].c_str() );
					if( ms > 1000000 )
					{
						bool valid_news = use_global_news_ ? news_valid(ms, pnewsG) : news_valid(ms, pnews);
						if( valid_news )
						{
							msecs.push_back(ms);
							prcs.push_back(prc);
							signs.push_back(sign);
							vols.push_back(share);
							scheds.push_back(sched);
						}
					}
				}
			}
		}
	}
	return;
}

bool HMercatorTrades::news_valid(int ms, const vector<QuoteInfo>* pnews)
{
	if( post_news_min_ > 0 || post_news_max_ > 0 )
	{
		if( pnews != 0 ) // Pointer is valid.
		{
			int closest_news_msecs = -1;
			int closest_news_group = -1;
			int closest_news_ess = -1;
			for( vector<QuoteInfo>::const_iterator it = pnews->begin(); it != pnews->end(); ++it )
			{
				int rel = it->bidEx;
				int ens = it->askEx;
				int ess = it->askSize % 1000;
				bool isDJ = it->askSize / 1000 == 1;
				int cat = it->bidSize;
				int grp = newsCatRP_.i2iGroup(cat);
				int news_msecs = it->msecs;
				bool valid_dj = !use_dj_news_ || use_dj_news_ && isDJ;
				bool valid_thres = ess >= news_thres_ || ess <= (100 - news_thres_);
				if( valid_dj && valid_thres && rel >= news_rel_min_ && ens >= news_nov_min_ )
				{
					bool intra_pass = !intraday_news_ || news_msecs > open_msecs_;
					bool over_pass = !overnight_news_ || news_msecs < open_msecs_;
					if( intra_pass && over_pass )
						if( news_msecs < ms && news_msecs >= closest_news_msecs )
						{
							closest_news_msecs = news_msecs;
							closest_news_group = grp;
							closest_news_ess = ess;
						}
				}
				if( news_msecs >= ms )
					break;
			}

			if( closest_news_msecs == -1 ) // There was no news.
			{
				if( post_news_max_ == 0 ) // This means no upper bound.
					return true;
				else
					return false;
			}
			else
			{
				bool valid_time = closest_news_msecs + post_news_min_ < ms && (ms <= closest_news_msecs + post_news_max_ || post_news_max_ == 0);
				bool valid_group = news_groups_.empty() || news_groups_.count(closest_news_group);
				bool valid_ess = !news_not_neutral_ || (news_not_neutral_ && closest_news_ess != 50);
				if( valid_time && valid_group && valid_ess )
					return true;
				else
					return false;
			}
		}
		else // Pointer is invalid. Assume there is no news.
		{
			if( post_news_max_ == 0 ) // This means no upper bound.
				return true;
			else
				return false;
		}
	}
	else
		return true;

	return false;
}

void HMercatorTrades::get_mid_series(vector<double>& midM, vector<double>& msecM, const vector<double>* msecQ, const vector<double>* midQ)
{
	// Fill signT and midT.
	int NT = msecM.size();
	midM = vector<double>(NT, 0);
	if( msecQ != 0 )
	{
		int NQ = msecQ->size();
		if( msecQ != 0 && midQ != 0 && NT > 0 && NQ > 0 )
		{
			{
				int iQ = NQ - 1;
				for( int iT=NT-1; iT >= 0; --iT )
				{
					while( iQ > 0 && (*msecQ)[iQ] >= msecM[iT] )
						--iQ;

					if( (*msecQ)[iQ] < msecM[iT] )
					{
						midM[iT] = (*midQ)[iQ];

						// Rewind one step.
						if( iQ + 1 < NQ )
							++iQ;
					}
				}
			}
		}
		replace_zeros(midM);
	}

	return;
}

void HMercatorTrades::replace_zeros(vector<double>& series)
{
	double last = 0;
	int N = series.size();
	for( int i=0; i<N; ++i )
	{
		if( series[i] < 1e-6 )
			series[i] = last;

		if( series[i] > 1e-6 )
			last = series[i];
	}

	int izero = 0;
	for( int i=0; i<N; ++i )
	{
		double prc = series[i];
		if( prc > 1e-6 )
		{
			for( int j=0; j<izero; ++j )
				series[j] = prc;
			break;
		}
		else
			++izero;
	}

	return;
}
