#include <HSecRet/HSecRetMultCap.h>
#include <jl_lib/OneSecRet.h>
#include <HLib.h>
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <vector>
#include <algorithm>
#include <string>
#include <map>
using namespace std;

HSecRetMultCap::HSecRetMultCap(string moduleName, multimap<string, string>& conf)
:HModule(moduleName, true)
{
	if( conf.count("outdir") )
		outdir_ = conf.find("outdir")->second;

	assert_loopingOrder_mdt();
}

HSecRetMultCap::~HSecRetMultCap()
{}

void HSecRetMultCap::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	if( outdir_.empty() )
	{
		cerr << "Error: HSecRetMultCap::outdir_ is empty.\n";
		exit(5);
	}
	return;
}

void HSecRetMultCap::beginMarket()
{
	string market = HEnv::Instance()->market();
	if( market == "EU" )
	{
		markets_.push_back("EA");
		markets_.push_back("EP");
		markets_.push_back("EF");
		markets_.push_back("EL");
		set_idate_list();
	}

	return;
}

void HSecRetMultCap::beginMarketDay()
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();

	// Find the inuniverse ticker list from previous trading day.
	map<string, double> mapTickerCap;
	get_ticker_cap( mapTickerCap, idate );
	if( mapTickerCap.empty() )
		return;

	// Tickers lists in universe.
	set<string> sTickerAll;
	set<string> sTickerHiCap;
	set<string> sTickerLoCap;
	get_tickers_lists( sTickerAll, sTickerHiCap, sTickerLoCap, mapTickerCap );

	// Create OneSecRet.
	OneSecRet ret(market, idate);
	read_quotes(ret, sTickerAll, idate);

	// Calculate returns for individual tickers.
	ret.calculate_each_return();


	// Write the file.
	if( 1 )
	{
	}
	else
	{
		// Calculate average returns.
		TickStorage<ReturnData> tsr;

		ret.calculate_average_return(sTickerAll); // All the tickers inuniverse.
		ret.insert_average_return(tsr, "PANEU_RET");

		ret.calculate_average_return(sTickerHiCap); // High Cap tickers.
		ret.insert_average_return(tsr, "PANEU_HC_RET");

		ret.calculate_average_return(sTickerLoCap); // Low Cap tickers.
		ret.insert_average_return(tsr, "PANEU_LC_RET");

		char buf[200];
		sprintf( buf, "%d Writing in the directory %s\n", idate, outdir_.c_str() );
		cout << buf;
		tsr.WriteBIN(idate, outdir_.c_str(), mto::longTicker(market));
	}

	return;
}

void HSecRetMultCap::beginTicker(string ticker)
{
	return;
}

void HSecRetMultCap::endTicker(string ticker)
{
	return;
}

void HSecRetMultCap::endMarketDay()
{
	return;
}

void HSecRetMultCap::endMarket()
{
	return;
}

void HSecRetMultCap::endJob()
{
	return;
}

void HSecRetMultCap::set_idate_list()
{
	int d1 = HEnv::Instance()->d1();
	int d2 = HEnv::Instance()->d2();
	vector<int> idates;
	for( int idate = get_next_idate(d1, 0); idate <= d2; idate = get_next_idate(idate, 1) )
		idates.push_back(idate);
	HEnv::Instance()->idates(idates);
	return;
}

int HSecRetMultCap::get_next_idate(int idate, int delay)
{
	int hhmmss = 200000;
	if( 0 == delay )
		hhmmss = 040000;

	QuoteTime today(idate, hhmmss, "GMT");
	int date_min = 99999999;
	for( vector<string>::iterator it = markets_.begin(); it != markets_.end(); ++it )
	{
		string m = *it;
		int date = (int)GEX::Instance()->get(m)->NextOpen(today).Date();
		if( date < date_min )
			date_min = date;
	}
	return date_min;
}

void HSecRetMultCap::get_ticker_cap( map<string, double>& mapTickerCap, int idate )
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
			string cmd = (string)" select " + mto::compTicker(market) + ", close_, currency, shareout from stockCharacteristics "
				+ " where " + selChara
				+ " and inuniverse = 1 ";

			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it)
			{
				string ticker = trim( (*it)[0] );
				double price = atof( (*it)[1].c_str() );
				string curr = trim( (*it)[2] );
				double shareOut = atof( (*it)[3].c_str() );
				double cap = get_market_cap(price, curr, shareOut, idate);
				mapTickerCap.insert( make_pair(ticker, cap) );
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

double HSecRetMultCap::get_market_cap(double price, string curr, double shareOut, int idate)
{
	static int currDate = 0;
	static map<string, double> mCurrScale;

	if( idate != currDate )
	{
		currDate = idate;
		mCurrScale.clear();
	}

	double scale = 0;
	if( mCurrScale.count(curr) )
		scale = mCurrScale[curr];
	else
	{
		string cmd = (string)" select midrate from gprcfwr "
			+ " where date_ = " + quote(itoq(currDate))
			+ " and currency_ = " + currCharaToQAI(curr)
			+ " and period = '01M' and periodicity = 'D' ";

		vector<vector<string> > vv;
		GODBC::Instance()->get("qai")->ReadTable(cmd, &vv);
		if( !vv.empty() )
			scale = atof( vv[0][0].c_str() );

		if( curr == "GBX" )
			scale /= 100.0;
		else if( curr == "100YEN" || curr == "100KRW" )
			scale *= 100.0;
		mCurrScale[curr] = scale;
	}

	double ret = price * shareOut * scale;
	return ret;
}

void HSecRetMultCap::get_tickers_lists( set<string>& sTicker, set<string>& sTickerHiCap, set<string>& sTickerLoCap,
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
		sTicker.insert(ticker);
		if( cap >= minHiCap )
			sTickerHiCap.insert(ticker);
		else if( cap <= maxLoCap )
			sTickerLoCap.insert(ticker);
	}
	return;
}

void HSecRetMultCap::read_quotes(OneSecRet& ret, set<string>& sTicker, int idate)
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
		if( idate < 20090706 )
		{
			vector<string> vtemp;
			for( vector<string>::iterator itn = names.begin(); itn != names.end(); ++itn )
			{
				string ticker = *itn;
				string compositTicker = mto::code(market) + ":" + ticker;
				vtemp.push_back( compositTicker );
			}
			names = vtemp;
		}

		// Ticker loop to read the quotes.
		TickSeries<QuoteInfo> tsq;
		for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
		{
			string ticker = (*it);
			if( sTicker.count(ticker) )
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
