#include <MFramework/MInitModel.h>
#include <MFramework/fitPath.h>
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <vector>
#include <string>
#include <map>
using namespace std;
using namespace fitPath;

MInitModel::MInitModel(string moduleName, multimap<string, string>& conf)
:MModuleBase(moduleName),
verbose_(0),
multiThreadModule_(false),
multiThreadTicker_(false),
nMaxThreadTicker_(4),
elapsed_prev_(0),
mem_prev_(0),
requireDataOK_(true),
ndatesFront_(0),
udate_(0),
ndates_(0),
noosdates_(0),
ticker_choice_("univ")
{
	timer_.restart();

	if( conf.count("verbose") )
		verbose_ = atoi( conf.find("verbose")->second.c_str() );
	if( conf.count("debugODBC") )
		GODBC::Instance()->set_debug(true);

	// Multithreading
	if( conf.count("multiThreadModule") )
		multiThreadModule_ = conf.find("multiThreadModule")->second == "true";
	if( conf.count("multiThreadTicker") )
		multiThreadTicker_ = conf.find("multiThreadTicker")->second == "true";
	if( conf.count("nMaxThreadTicker") )
		nMaxThreadTicker_ = atoi(conf.find("nMaxThreadTicker")->second.c_str());
	MEnv::Instance()->multiThreadModule = multiThreadModule_;
	MEnv::Instance()->multiThreadTicker = multiThreadTicker_;
	MEnv::Instance()->nMaxThreadTicker = nMaxThreadTicker_;

	// Model.
	if( conf.count("model") )
		model_ = conf.find("model")->second;
	MEnv::Instance()->model = model_;

	// Markets.
	vector<string> markets;
	markets = hff::markets(model_);
	MEnv::Instance()->markets = markets;

	// Base dir.
	if( conf.count("baseDir") )
		hffit_base_dir_ = conf.find("baseDir")->second;
	MEnv::Instance()->hffit_base_dir = hffit_base_dir_;
	assert(!hffit_base_dir_.empty());

	// ticker_choice.
	if( conf.count("tickerChoice") )
		ticker_choice_ = conf.find("tickerChoice")->second;

	// Looping order.
	MEnv::Instance()->loopingOrder = "dmt";

	// source flag.
	if( conf.count("sourceFlag" ) )
		MEnv::Instance()->sourceFlag = conf.find("sourceFlag")->second;

	// requireDataOK.
	if( conf.count("requireDataOK") )
		requireDataOK_ = conf.find("requireDataOK")->second != "false";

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

	// Linear Model.
	hff::LinearModel linMod(model_);
	if( conf.count("gridInterval") )
	{
		linMod.gridInterval = atoi(conf.find("gridInterval")->second.c_str());
		linMod.om_bin_sample_freq = linMod.gridInterval;
	}
	if( conf.count("useEtfFilter") )
		if( conf.find("useEtfFilter")->second == "true" )
			linMod.use_etf_filter = true;
	if( conf.count("useIndexPrediction") )
		if( conf.find("useIndexPrediction")->second == "false" )
			linMod.use_pred_index = false;
	if( conf.count("useom") )
	{
		pair<mmit, mmit> p = conf.equal_range("useom");
		for( mmit mi = p.first; mi != p.second; ++mi )
		{
			vector<string> vs = split(mi->second);
			int vs_size = vs.size();
			if( vs_size == 2 )
			{
				int indx = atoi(vs[0].c_str());
				int val = atoi(vs[1].c_str());
				if( val == 1 || val == 0 )
					linMod.useom[indx] = val;
			}
		}
	}
	if( conf.count("useomErr") )
	{
		pair<mmit, mmit> p = conf.equal_range("useomErr");
		for( mmit mi = p.first; mi != p.second; ++mi )
		{
			vector<string> vs = split(mi->second);
			int vs_size = vs.size();
			if( vs_size == 2 )
			{
				int indx = atoi(vs[0].c_str());
				int val = atoi(vs[1].c_str());
				if( val == 1 || val == 0 )
					linMod.useomErr[indx] = val;
			}
		}
	}
	if( !linMod.use_pred_index )
	{
		for( int i = 0; i < 4; ++i )
		{
			linMod.useom[4 + i * 16] = 0;
			linMod.useom[5 + i * 16] = 0;
			linMod.useom[6 + i * 16] = 0;
			linMod.useom[7 + i * 16] = 0;
			linMod.useom[12 + i * 16] = 0;
			linMod.useom[13 + i * 16] = 0;
		}
		linMod.useomErr[4] = 0;
		linMod.useomErr[5] = 0;
		linMod.useomErr[6] = 0;
		linMod.useomErr[7] = 0;
		linMod.useomErr[12] = 0;
		linMod.useomErr[13] = 0;
	}
	if( conf.count("horizShort") )
	{
		pair<mmit, mmit> horizs = conf.equal_range("horizShort");
		for( mmit mi = horizs.first; mi != horizs.second; ++mi )
		{
			vector<string> vs = split(mi->second);
			int vs_size = vs.size();
			int horiz = 0;
			int lag = 0;
			if( vs_size >= 1 )
			{
				horiz = atoi(vs[0].c_str());
				if( vs_size >= 2 )
					lag = atoi(vs[1].c_str());
				linMod.addHorizon(horiz, lag);
			}
		}
	}
	if( conf.count("omUnivFitDays") )
	{
		linMod.om_univ_fit_days( atoi(conf.find("omUnivFitDays")->second.c_str()) );
		if( linMod.om_univ_fit_days() == 0 )
			linMod.num_time_slices = 0;
	}
	if( conf.count("omErrFitDays") )
		linMod.om_err_fit_days( atoi(conf.find("omErrFitDays")->second.c_str()) );
	if( conf.count("sampleDelay") )
		linMod.sampleDelay = atoi(conf.find("sampleDelay")->second.c_str());
	if( conf.count("omUseTmInput") )
		linMod.om_use_tm_input = conf.find("omUseTmInput")->second == "true";
	if( conf.count("useUSarcaTradeEvent") )
		linMod.use_us_arca_trade_event = conf.find("useUSarcaTradeEvent")->second == "true";
	if( conf.count("transientMsecs") )
		linMod.transientMsecs = atoi(conf.find("transientMsecs")->second.c_str());
	if( conf.count("exploratoryDelay") )
		linMod.exploratoryDelay = atoi(conf.find("exploratoryDelay")->second.c_str());
	if( conf.count("minSpreadMMS") )
		linMod.minSpreadMMS = atoi(conf.find("minSpreadMMS")->second.c_str());
	if( conf.count("maxSpreadMMS") )
		linMod.maxSpreadMMS = atoi(conf.find("maxSpreadMMS")->second.c_str());
	if( conf.count("omBinSampleFreq") )
		linMod.om_bin_sample_freq = atoi(conf.find("omBinSampleFreq")->second.c_str());
	if( conf.count("tmBinSampleFreq") )
		linMod.tm_bin_sample_freq = atoi(conf.find("tmBinSampleFreq")->second.c_str());
	MEnv::Instance()->linearModel = linMod;

	// NonLinear Model.
	hff::NonLinearModel nonLinMod(model_, MEnv::Instance()->linearModel);
	if( conf.count("horizLong") )
	{
		pair<mmit, mmit> horizs = conf.equal_range("horizLong");
		for( mmit mi = horizs.first; mi != horizs.second; ++mi )
		{
			vector<string> vs = split(mi->second);
			int vs_size = vs.size();
			int horiz = 0;
			int lag = 0;
			if( vs_size >= 1 )
			{
				horiz = atoi(vs[0].c_str());
				if( vs_size >= 2 )
					lag = atoi(vs[1].c_str());
				nonLinMod.addHorizon(horiz, lag);
			}
		}
	}
	MEnv::Instance()->nonLinearModel = nonLinMod;

	// Filters.
	hff::IndexFilters filters(model_, linMod.use_etf_filter);
	if( conf.count("horizShort") )
	{
		pair<mmit, mmit> horizs = conf.equal_range("horizShort");
		for( mmit mi = horizs.first; mi != horizs.second; ++mi )
		{
			vector<string> vs = split(mi->second);
			int vs_size = vs.size();
			int horiz = 0;
			int lag = 0;
			if( vs_size >= 1 )
			{
				horiz = atoi(vs[0].c_str());
				//if( horiz != 60 )
				{
					if( vs_size >= 2 )
						lag = atoi(vs[1].c_str());
					filters.addHorizon(horiz, lag);
				}
			}
		}
	}
	MEnv::Instance()->indexFilters = filters;

	// Dates.
	if( conf.count("ndatesFront") )
		ndatesFront_ = atoi( conf.find("ndatesFront")->second.c_str() );
	if( conf.count("udate") )
		udate_ = arg_idate( conf.find("udate")->second );
	MEnv::Instance()->udate = udate_;

	if( conf.count("dateAutoDetect") )
		dateAutoDetect_ = conf.find("dateAutoDetect")->second;
	if( !dateAutoDetect_.empty() )
	{
		int idate_latest = 0;
		if( dateAutoDetect_ == "om" )
			idate_latest = get_idate_latest_sig(get_sig_dir(model_, "om", "reg", "bin"));
		else if( dateAutoDetect_ == "tm" )
			idate_latest = get_idate_latest_sig(get_sig_dir(model_, "tm", "reg", "bin"));
		else if( dateAutoDetect_ == "ome" )
			idate_latest = get_idate_latest_sig(get_sig_dir(model_, "om", "tevt", "bin"));

		d1_ = nextClose(linMod.market, idate_latest);
		d2_ = itoday();

		if( d1_ < 20000000 || d2_ > 21000000 || d2_ < d1_ )
		{
			d1_ = 0;
			d2_ = 0;
		}
	}
	else if( conf.count("dateFrom") && conf.count("dateTo") )
	{
		d1_ = arg_idate( conf.find("dateFrom")->second );
		d2_ = arg_idate( conf.find("dateTo")->second );

		if( d1_ < 20000000 || d2_ > 21000000 || d2_ < d1_ )
		{
			d1_ = 0;
			d2_ = 0;
		}

		cout << "date from " << d1_ << " to " << d2_ << endl;
	}
	else
	{
		if( conf.count("ndates") )
			ndates_ = atoi( conf.find("ndates")->second.c_str() );

		if( conf.count("noosdates") )
			noosdates_ = atoi( conf.find("noosdates")->second.c_str() );

		cout << "udate " << udate_ << " nfitdates " << ndates_ << " noosdates " << noosdates_ << endl;
	}
}

MInitModel::~MInitModel()
{
	int elapsed = timer_.elapsed();

	int hh = int(elapsed / 3600);
	elapsed -= hh * 3600;
	int mm = int(elapsed / 60);
	elapsed -= mm * 60;

	char buf[200];
	sprintf(buf, "%s %3d:%02d:%02d\n", "Elapsed:", hh, mm, elapsed);
	cout << buf;
	cout << flush;
}

void MInitModel::beginJob()
{
	if( requireDataOK_ )
		set_idate_list_ok();
	else
		set_idate_list_trade();

	set_ticker_list();
	set_uid_list();

	return;
}

void MInitModel::beginDay()
{
	int idate = MEnv::Instance()->idate;
	MEnv::Instance()->linearModel.set_idate(idate);
	if( verbose_ > 0 )
	{
		char buf[200];
		sprintf(buf, "\nMInitModel::beginDay() %d; ", idate);
		cout << buf;
		PrintMemoryInfoSimple();
		cout << flush;
	}
}

void MInitModel::beginMarket()
{
	string market = MEnv::Instance()->market;
	vector<string> tickers;
	if( marketTickers_.count(market) )
		MEnv::Instance()->tickers = marketTickers_[market];

	if( verbose_ > 2 )
	{
		int nT = tickers.size();
		printf("MInitModel::beginMarket() %s", market.c_str());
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

void MInitModel::beginTicker(string ticker)
{
}

void MInitModel::endTicker(string ticker)
{
}

void MInitModel::endMarket()
{
}

void MInitModel::endDay()
{
	int idate = MEnv::Instance()->idate;
	if( verbose_ > 1 )
	{
		// Daily elapsed time.
		int elapsed = timer_.elapsed();
		int elapsed_day = elapsed - elapsed_prev_;
		elapsed_prev_ = elapsed;

		int hh = int(elapsed_day / 3600);
		elapsed_day -= hh * 3600;
		int mm = int(elapsed_day / 60);
		elapsed_day -= mm * 60;

		// Daily emory usage.
		int mem_now = getCurrentRSS();
		int mem_change = mem_now - mem_prev_;
		mem_prev_ = mem_now;

		char buf[200];
		sprintf(buf, "MInitModel::endDay() %d; Elapsed %2d:%02d:%02d; Mem Chg %.1f M\n", idate, hh, mm, elapsed_day, mem_change / 1024. / 1024.);
		cout << buf;
		cout << flush;
	}
}

void MInitModel::endJob()
{
	MEvent::Instance()->remove<map<string, vector<string> > >("", "marketTickers");
}

int MInitModel::arg_idate(string sdate)
{
	int ret = 0;
	if( sdate == "today" )
		ret = itoday();
	else if( !sdate.empty() )
	{
		char s = sdate[0];
		if( s == '-' || (s >= 48 && s <= 57) ) // minus sign and numbers.
		{
			int n = atoi( sdate.c_str() );
			if( n == 0 || n > 20000000 )
				ret = atoi( sdate.c_str() );
			else // relative date.
			{
				ret = itoday();
				string market = MEnv::Instance()->markets[0];
				if( n > 0 )
				{
					for( int i = 0; i < n; ++i )
						ret = nextClose(market, ret);
				}
				else if( n < 0 )
				{
					for( int i = 0; i < abs(n); ++i )
						ret = prevClose(market, ret);
				}
			}
		}
	}

	return ret;
}

void MInitModel::set_idate_list_ok()
{
	vector<string> markets = MEnv::Instance()->markets;
	string model2 = model_.substr(0, 2);

	if( !markets.empty() )
	{
		// Get the list of ok-dates.
		vector<vector<string> > vvOK;
		if( "US" == model2 || "UF" == model2 )
		{
			char cmd[1000];
			sprintf(cmd, " select idate from tickdataelvok \
						 where dataok = 1 and arcaok = 1 and inetok = 1 and nyseok = 1 \
						 and (batsok = 1 or idate < 20071121) and (edgxok = 1 or idate < 20080710) \
						 order by idate ");
			GODBC::Instance()->read("equitydata", cmd, vvOK);
		}
		else if( "CA" == model2 )
		{
			char cmd[1000];
			sprintf(cmd, " select idate from tickdataok "
						" where market in ('J') and dataok = 1 and idate between 20050101 and 20090216 group by idate having count(*) = 1 "
						" union select idate from tickdataok "
						" where market in ('J', 'P', 'C') and dataok = 1 and idate between 20090217 and 20090831 group by idate having count(*) = 3 "
						" union select idate from tickdataok "
						" where market in ('J', 'P', 'H', 'C') and dataok = 1 and idate between 20090901 and 20130416 group by idate having count(*) = 4 "
						" union select idate from tickdataok "
						" where market in ('J', 'H', 'C') and dataok = 1 and idate between 20130417 and 99999999 group by idate having count(*) = 3 "
						" order by idate");
			GODBC::Instance()->read(mto::hf(markets[0]), cmd, vvOK);
		}
		else
		{
			string selMarket = "";
			for( vector<string>::iterator it = markets.begin(); it != markets.end(); ++it )
			{
				if( selMarket.empty() )
					selMarket += (string)"( ";
				else
					selMarket += (string)" or ";

				string market = *it;
				string code = mto::code(market);

				char buf[100];
				sprintf( buf, "market = '%s'", code.c_str() );
				selMarket += buf;
			}
			selMarket += " ) ";

			char cmd[1000];
			sprintf(cmd, " select idate from tickdataok \
						 where %s \
						 group by idate \
						 having sum(dataOK) >= %d \
						 and count(*) = %d \
						 order by idate ",
						 selMarket.c_str(),
						 hff::minDataOK(model_),
						 markets.size() );
			GODBC::Instance()->read(mto::hf(markets[0]), cmd, vvOK);
		}

		vector<int> idates;
		vector<int> temp_idates;
		for( vector<vector<string> >::iterator it = vvOK.begin(); it != vvOK.end(); ++it )
		{
			int idate = atoi( (*it)[0].c_str() );
			if( idate > 0 )
				temp_idates.push_back(idate);
		}

		if( ndates_ > 0 || noosdates_ > 0 )
		{
			// fit dates.
			{
				vector<int>::iterator itTo = lower_bound(temp_idates.begin(), temp_idates.end(), udate_);
				vector<int>::iterator itFrom = itTo;
				int maxN = distance(temp_idates.begin(), itFrom);
				if( ndates_ > 0 )
				{
					int temp_ndates = ndates_ + ndatesFront_;
					if( temp_ndates <= maxN )
					{
						advance(itFrom, -temp_ndates);
						for( ; itFrom != itTo; ++itFrom )
							idates.push_back(*itFrom);
					}
					else
					{
						cerr << "MInitModel::beginJob() Not enough fit dates.\n";
						exit(4);
					}
				}
			}

			// oos dates.
			{
				vector<int>::iterator itFrom = lower_bound(temp_idates.begin(), temp_idates.end(), udate_);
				vector<int>::iterator itTo = itFrom;
				int maxNoos = distance(itFrom, temp_idates.end());
				if( noosdates_ > 0 )
				{
					if( noosdates_ <= maxNoos )
					{
						advance(itTo, noosdates_);
						for( ; itFrom != itTo; ++itFrom )
							idates.push_back(*itFrom);
					}
					else
					{
						cerr << "MInitModel::beginJob() Not enough oos dates.\n";
						exit(4);
					}
				}
			}
		}
		else if( d2_ >= d1_ )
		{
			vector<int>::iterator itd = lower_bound(temp_idates.begin(), temp_idates.end(), d1_);
			advance(itd, -ndatesFront_);
			vector<int>::iterator itEnd = upper_bound(temp_idates.begin(), temp_idates.end(), d2_);
			for( ; itd != itEnd; ++itd )
				idates.push_back(*itd);
		}

		sort(idates.begin(), idates.end());
		MEnv::Instance()->idates = idates;
	}
}

void MInitModel::set_idate_list_trade()
{
	set<int> dates;
	vector<string> markets = MEnv::Instance()->markets;
	for( vector<string>::iterator it = markets.begin(); it != markets.end(); ++it )
	{
		string market = *it;
		int idate = (int)GEX::Instance()->get(market)->NextOpen( QuoteTime(d1_, 040000, mto::tz(market)) ).Date();
		for( ; idate <= d2_; idate = (int)GEX::Instance()->get(market)->NextOpen( QuoteTime(idate, 200000, mto::tz(market)) ).Date() )
		{
			//if( !excludeDates_.count(idate) )
				dates.insert(idate);
		}
	}
	vector<int> idates(dates.begin(), dates.end());
	MEnv::Instance()->idates = idates;
}

void MInitModel::set_ticker_list()
{
	const vector<int>& idates = MEnv::Instance()->idates;
	int nDates = idates.size();
	string model2 = model_.substr(0, 2);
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

void MInitModel::set_uid_list()
{
	const vector<int>& idates = MEnv::Instance()->idates;
	int nDates = idates.size();
	string model2 = model_.substr(0, 2);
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

string MInitModel::sel_univ()
{
	string ret = "";
	string model2 = model_.substr(0, 2);
	if( ticker_choice_ == "univ" )
	{
		if( "US" == model2 || "CA" == model2 )
			ret = " and (inuniverse = 1 or (close_ > .5 and close_ * medvolume > 60000 and medVolatility > .005 and close_ < 900 and medmedsprd >= .00008 and medmedsprd < .04))";
		else
			ret = " and inuniverse = 1 ";
	}
	return ret;
}

int MInitModel::get_idate_from(string market, int idate)
{
	for( int i = 0; i < 20; ++i )
		idate = prevClose(market, idate);
	idate = prevClose(market, idate);
	return idate;
}

int MInitModel::get_idate_to(string market, int idate)
{
	idate = prevClose(market, idate);
	return idate;
}
