#include <HSecRet/HSecRetIndexFutures.h>
#include <HLib/HEvent.h>
#include <HLib/HEnv.h>
#include <jl_lib.h>
#include <map>
#include <string>
#include "TFile.h"
using namespace std;

HSecRetIndexFutures::HSecRetIndexFutures(string moduleName, multimap<string, string>& conf)
:HModule(moduleName),
write_(false)
{
	if( conf.count("debug") )
		debug_ = conf.find("debug")->second == "true";
	if( conf.count("write") )
		write_ = conf.find("write")->second == "true";
}

HSecRetIndexFutures::~HSecRetIndexFutures()
{}

void HSecRetIndexFutures::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;
	e5Name_ = "E5_FUT";
	return;
}

void HSecRetIndexFutures::beginMarket()
{
	string market = HEnv::Instance()->market();
	mktName_ = market + "_FUT";

	return;
}

void HSecRetIndexFutures::beginMarketDay()
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();

	if( data_ok(market, idate) )
	{
		OneSecRet ret(market, idate);
		read_quotes(ret, market, idate, RICfutures::Instance()->most_traded_ticker(market, idate));
		if( mto::region(market) == "E" ) // STOXX 50 futures.
			read_quotes(ret, "E5", idate, RICfutures::Instance()->most_traded_ticker("E5", idate));

		ret.calculate_each_return();

		TickSeries<ReturnData> tsE5;
		ret.insert_return(e5Name_, tsE5);

		TickSeries<ReturnData> ts;
		ret.insert_return(mktName_, ts);

		if( write_ )
		{
			// Write the file.
			TickStorage<ReturnData> tsr;
			tsr.Import(e5Name_, tsE5);
			tsr.Import(mktName_, ts);
			string outdir = get_outdir(market);
			char buf[200];
			sprintf( buf, "%d Writing in the directory %s\n", idate, outdir.c_str() );
			cout << buf;
			tsr.WriteBIN(idate, outdir.c_str(), mto::longTicker(market));
		}
		else
		{
			HEvent::Instance()->add<TickSeries<ReturnData> >("", e5Name_, tsE5);
			HEvent::Instance()->add<TickSeries<ReturnData> >("", mktName_, ts);
		}
	}

	return;
}

void HSecRetIndexFutures::beginTicker(string ticker)
{
	return;
}

void HSecRetIndexFutures::endTicker(string ticker)
{
	return;
}

void HSecRetIndexFutures::endMarketDay()
{
	return;
}

void HSecRetIndexFutures::endMarket()
{
	if( !write_ )
		HEvent::Instance()->remove<TickSeries<ReturnData> >("", mktName_);
	return;
}

void HSecRetIndexFutures::endDay()
{
	if( !write_ )
		HEvent::Instance()->remove<TickSeries<ReturnData> >("", e5Name_);
}

void HSecRetIndexFutures::endJob()
{
	return;
}

bool HSecRetIndexFutures::data_ok(string market, int idate)
{
	if( mto::region(market) == "E" )
		return data_ok_simple(market, idate) && data_ok_simple("E5", idate);
	else
		return data_ok_simple(market, idate);
	return false;
}

bool HSecRetIndexFutures::data_ok_simple(string market, int idate)
{
	string ticker = RICfutures::Instance()->most_traded_ticker(market, idate);
	string indir = get_indir(market);
	TickAccess<QuoteInfo> ta(indir, mto::longTicker(market));
	vector<string> symbols;
	ta.GetNames(idate, &symbols);

	if( find(symbols.begin(), symbols.end(), ticker) != symbols.end() )
	{
		TickSeries<QuoteInfo> ts;
		ta.GetTickSeries(ticker, idate, &ts);
		int ntq = ts.NTicks();
		if( ntq > 100 )
			return true;
	}
	return false;
}

void HSecRetIndexFutures::read_quotes(OneSecRet& ret, string market, int idate, string ticker)
{
	string indir = get_indir(market);
	TickAccess<QuoteInfo> ta(indir, mto::longTicker(market));
	vector<string> symbols;
	ta.GetNames(idate, &symbols);

	if( find(symbols.begin(), symbols.end(), ticker) != symbols.end() )
	{
		TickSeries<QuoteInfo> ts;
		ta.GetTickSeries(ticker, idate, &ts);

		string tickerRet = market + "_FUT";

		int ntq = ts.NTicks();
		ts.StartRead();
		QuoteInfo quote;
		for( int n=0; n<ntq; ++n )
		{
			ts.Read(&quote);
			ret.add_quote( tickerRet, quote );
		}
	}
	return;
}

string HSecRetIndexFutures::get_indir(string market)
{
	string subdir = "";
	string reg = mto::region(market);
	if( reg == "E" )
		subdir = "eu";
	else if( reg == "A" )
		subdir = "asia";

	string indir = "\\\\smrc-ltc-mrct16\\data00\\tickC\\" + subdir + "\\futureHist\\" + mto::code(market);
	return indir;
}

string HSecRetIndexFutures::get_outdir(string market)
{
	string subdir = "";
	string reg = mto::region(market);
	if( reg == "E" )
		subdir = "eu";
	else if( reg == "A" )
		subdir = "asia";

	string outdir = "\\\\smrc-ltc-mrct16\\data00\\tickC\\" + subdir + "\\futureHist\\" + mto::code(market);
	return outdir;
}
