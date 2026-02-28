#include <HSecRet/HSecRetMult.h>
#include <jl_lib/OneSecRet.h>
#include <HLib.h>
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <vector>
#include <algorithm>
#include <string>
#include <map>
using namespace std;

HSecRetMult::HSecRetMult(string moduleName, multimap<string, string>& conf)
:HModule(moduleName, true),
write_(false)
{
	if( conf.count("write") )
		write_ = conf.find("write")->second == "true";
	if( conf.count("outdir") )
		outdir_ = xpf(conf.find("outdir")->second);

	// markets
	typedef multimap<string, string>::iterator mmit;
	if( conf.count("market") )
	{
		pair<mmit, mmit> markets = conf.equal_range("market");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string m = mi->second;
			vector<string> vm = split(m);
			for( vector<string>::iterator it = vm.begin(); it != vm.end(); ++it )
				markets_.push_back(*it);
		}
	}

	// Korean
	if( markets_.size() == 2 && find(markets_.begin(), markets_.end(), "AK") != markets_.end() && find(markets_.begin(), markets_.end(), "AQ") != markets_.end() )
		retName_ = "KR";
	else if( markets_.size() == 4 &&
		find(markets_.begin(), markets_.end(), "EA") != markets_.end() && find(markets_.begin(), markets_.end(), "EP") != markets_.end() &&
		find(markets_.begin(), markets_.end(), "EF") != markets_.end() && find(markets_.begin(), markets_.end(), "EL") != markets_.end() )
		retName_ = "PANEU";
}

HSecRetMult::~HSecRetMult()
{}

void HSecRetMult::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	if( retName_.empty() )
	{
		cerr << "Error: HSecRetMult::retName_ is empty.\n";
		exit(5);
	}
	return;
}

void HSecRetMult::beginDay()
{
	int idate = HEnv::Instance()->idate();
	GCurr::Instance()->set_idate(idate);

	// Composite returns.
	{
		// Find the inuniverse ticker list from previous trading day.
		set<string> sTicker;
		get_tickers( sTicker, idate );
		if( sTicker.empty() )
			return;

		// Create OneSecRet. 
		string market = "";
		if( retName_ == "KR" )
			market = "AK";
		else if( retName_ == "PANEU" )
			market = "EU";
		OneSecRet ret(market, idate);
		read_quotes(ret, sTicker, idate);

		// Calculate returns for individual tickers.
		if( retName_ == "PANEU" )
			ret.calculate_each_return_paneu();
		else
			ret.calculate_each_return();

		// Calculate average returns.
		ret.calculate_average_return();

		// Write the file.
		if( write_ )
		{
			if( !outdir_.empty() )
			{
				TickStorage<ReturnData> tsr;
				ret.insert_average_return(tsr, retName_ + "_RET");

				char buf[200];
				sprintf( buf, "%d Writing in the directory %s\n", idate, outdir_.c_str() );
				cout << buf;
				tsr.WriteBIN(idate, outdir_.c_str(), mto::longTicker(market));
			}
		}
		else
		{
			{
				TickSeries<ReturnData> ts;
				ret.insert_average_return(ts);
				HEvent::Instance()->add<TickSeries<ReturnData> >("", retName_ + "_RET", ts);
			}

			{
				TickSeries<ReturnData> ts;
				ret.insert_average_return_sig(ts);
				HEvent::Instance()->add<TickSeries<ReturnData> >("", retName_ + "_SIG", ts);
			}

			calculate_market_cap_returns(ret, idate);
		}
	}

	return;
}

void HSecRetMult::beginTicker(string ticker)
{
	return;
}

void HSecRetMult::endTicker(string ticker)
{
	return;
}

void HSecRetMult::endDay()
{
	if( !write_ )
		HEvent::Instance()->remove<TickSeries<ReturnData> >("", retName_ + "_RET");
	return;
}

void HSecRetMult::endJob()
{
	return;
}

void HSecRetMult::get_tickers( set<string>& sTicker, int idate )
{
	int nMarketOK = 0;
	for( vector<string>::iterator itm = markets_.begin(); itm != markets_.end(); ++itm )
	{
		string market = *itm;
		if( mto::dataOK(market, idate) )
		{
			++nMarketOK;
			QuoteTime today(idate, 120000, mto::tz(market));
			int idate_prev = (int)GEX::Instance()->get(market)->PrevClose(today).Date();
			string selChara = mto::selChara(market, idate_prev);
			string cmd = (string)" select " + mto::compTicker(market) + " from stockCharacteristics "
				+ " where " + selChara
				+ " and inuniverse = 1 ";

			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it)
			{
				string ticker = trim((*it)[0]);
				sTicker.insert( ticker );
			}
		}
	}
	if( nMarketOK > 0 && sTicker.empty() )
	{
		char buf[200];
		sprintf( buf, "Error: tickers not found %d\n", idate );
		cerr << buf;
	}

	return;
}

void HSecRetMult::read_quotes(OneSecRet& ret, set<string>& sTicker, int idate)
{
	// Market Loop.
	for( vector<string>::iterator itm = markets_.begin(); itm != markets_.end(); ++itm )
	{
		string market = *itm;
		vector<string> quote_dirs = mto::bindirs(market, idate);

		// TickAccessMulti
		TickAccessMulti<QuoteInfo> taq;
		for( vector<string>::iterator itd = quote_dirs.begin(); itd != quote_dirs.end(); ++itd )
		{
			string dir = *itd;
			taq.AddRoot(dir, mto::longTicker(market));
		}

		// Get names.
		vector<string> names;
		taq.GetNames(idate, &names);
		names = comp_ticker(names, market);

		// Ticker loop to read the quotes.
		TickSeries<QuoteInfo> tsq;
		for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
		{
			string ticker = (*it);
			if( sTicker.count(ticker) ) // inUniverse.
			{
				taq.GetTickSeries( ticker.c_str(), idate, &tsq );
				int nQticks = tsq.NTicks();
				tsq.StartRead();
				QuoteInfo quote;
				for( int u=0; u<nQticks; ++u )
				{
					tsq.Read(&quote);
					ret.add_quote( ticker, quote );
				}
			}
		}
	}

	return;
}

void HSecRetMult::calculate_market_cap_returns(OneSecRet& ret, int idate)
{
	// Find the inuniverse ticker list from previous trading day.
	map<string, double> mapTickerCap;
	get_ticker_cap( mapTickerCap, idate );

	set<string> sTickerHiCap;
	set<string> sTickerLoCap;
	get_tickers_lists( sTickerHiCap, sTickerLoCap, mapTickerCap );

	{
		ret.calculate_average_return(sTickerHiCap); // High Cap tickers.
		TickSeries<ReturnData> ts;
		ret.insert_average_return(ts);
		HEvent::Instance()->add<TickSeries<ReturnData> >("", retName_ + "_HC_RET", ts);
	}

	{
		ret.calculate_average_return(sTickerLoCap); // Low Cap tickers.
		TickSeries<ReturnData> ts;
		ret.insert_average_return(ts);
		HEvent::Instance()->add<TickSeries<ReturnData> >("", retName_ + "_LC_RET", ts);
	}
}

void HSecRetMult::get_ticker_cap( map<string, double>& mapTickerCap, int idate )
{
	int nMarketOK = 0;
	for( vector<string>::iterator itm = markets_.begin(); itm != markets_.end(); ++itm )
	{
		string market = *itm;
		if( !mto::bindir(market, idate).empty() && mto::dataOK(market, idate) )
		{
			++nMarketOK;
			int idate_use = 0;
			int cnt = 0;
			int cntMax = 40;
			for( int idate_past = prevClose(market, idate); ++cnt < cntMax; idate_past = prevClose(market, idate_past) )
			{
				// nUniverse.
				int nUniverse = 0;
				{
					char cmd[1000];
					sprintf( cmd, "select count(*) from stockcharacteristics \
								  where %s and inuniverse = 1",
								  mto::selChara(market, idate_past).c_str() );
					vector<vector<string> > vv;
					GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
					if( !vv.empty() )
						nUniverse = atoi(vv[0][0].c_str());
				}

				// valid shareout field.
				int validShareout = 0;
				{
					char cmd[1000];
					sprintf( cmd, "select count(*) from stockcharacteristics \
								  where %s and inuniverse = 1 and shareout > 0",
								  mto::selChara(market, idate_past).c_str() );
					vector<vector<string> > vv;
					GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
					if( !vv.empty() )
						validShareout = atoi(vv[0][0].c_str());
				}

				if( validShareout > 0.8 * nUniverse )
				{
					idate_use = idate_past;
					break;
				}
			}

			if( idate_use > 0 )
			{
				string cmd = (string)" select " + mto::compTicker(market) + ", close_, currency, shareout from stockCharacteristics "
					+ " where " + mto::selChara(market, idate_use)
					+ " and inuniverse = 1 ";

				vector<vector<string> > vv;
				GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
				for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it)
				{
					double shareOut = atof( (*it)[3].c_str() );
					if( shareOut > 1. )
					{
						string ticker = trim( (*it)[0] );
						double price = atof( (*it)[1].c_str() );
						double cap = GCurr::Instance()->convert("US", market, price) * shareOut;
						mapTickerCap.insert( make_pair(ticker, cap) );
					}
				}
			}
			else // use dollarvolume.
			{
				idate_use = prevClose(market, idate);
				char cmd[1000];
				sprintf( cmd, "select %s, close_ * medVolume from stockcharacteristics \
							  where %s and inuniverse = 1 ",
							  mto::compTicker(market).c_str(),
							  mto::selChara(market, idate_use).c_str() );
				vector<vector<string> > vv;
				GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
				for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
				{
					string ticker = trim( (*it)[0] );
					double dv = atof( (*it)[1].c_str() );
					mapTickerCap.insert( make_pair(ticker, dv) );
				}
			}
		}
	}
	if( nMarketOK > 0 && mapTickerCap.empty() )
	{
		char buf[200];
		sprintf( buf, "Error: tickers not found %d\n", idate );
		cerr << buf;
	}

	return;
}

void HSecRetMult::get_tickers_lists( set<string>& sTickerHiCap, set<string>& sTickerLoCap,
								map<string, double>& mapTickerCap )
{
	vector<double> vCap;
	for( map<string, double>::iterator it = mapTickerCap.begin(); it != mapTickerCap.end(); ++it )
	{
		double cap = it->second;
		vCap.push_back(cap);
	}
	sort(vCap.begin(), vCap.end());

	int nTickers = vCap.size();
	double minHiCap = vCap[nTickers/2];
	double maxLoCap = vCap[nTickers/2];
	for( map<string, double>::iterator it = mapTickerCap.begin(); it != mapTickerCap.end(); ++it )
	{
		string ticker = it->first;
		double cap = it->second;
		if( cap >= minHiCap )
			sTickerHiCap.insert(ticker);
		else if( cap <= maxLoCap )
			sTickerLoCap.insert(ticker);
	}
	return;
}

