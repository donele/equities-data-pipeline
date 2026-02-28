#include <HSecRet/HSecRetMultWrite.h>
#include <jl_lib/OneSecRet.h>
#include <HLib.h>
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <vector>
#include <algorithm>
#include <string>
#include <map>
using namespace std;

HSecRetMultWrite::HSecRetMultWrite(string moduleName, multimap<string, string>& conf)
:HModule(moduleName, true),
msecFillZeros_(0)
{
	if( conf.count("outdir") )
		outdir_ = conf.find("outdir")->second;
	if( conf.count("basedir") )
		basedir_ = conf.find("basedir")->second;
	if( conf.count("msecFillZeros") )
		msecFillZeros_ = atoi( conf.find("msecFillZeros")->second.c_str() );
	if( conf.count("writeMarketCashReturn") )
		writeMarketCashReturn_ = conf.find("writeMarketCashReturn")->second == "true";
	if( conf.count("writeMarketFuturesReturn") )
		writeMarketFuturesReturn_ = conf.find("writeMarketFuturesReturn")->second == "true";

	// Return names.
	typedef multimap<string, string>::iterator mmit;
	if( conf.count("retName") )
	{
		pair<mmit, mmit> markets = conf.equal_range("retName");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string m = mi->second;
			vector<string> vm = split(m);
			for( vector<string>::iterator it = vm.begin(); it != vm.end(); ++it )
				retNames_.push_back(*it);
		}
	}

	assert_loopingOrder_dmt();
}

HSecRetMultWrite::~HSecRetMultWrite()
{}

void HSecRetMultWrite::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;
	return;
}

void HSecRetMultWrite::beginMarketDay()
{
}

void HSecRetMultWrite::beginTicker(string ticker)
{
}

void HSecRetMultWrite::endTicker(string ticker)
{
}

void HSecRetMultWrite::endMarketDay()
{
	string market = HEnv::Instance()->market();
	int idate = HEnv::Instance()->idate();

	string mktRetName = mto::retName(market);
	string mktFutRetName = market + "_FUT";

	vector<string> vRetName(retNames_.begin(), retNames_.end());
	if( writeMarketCashReturn_ )
		vRetName.push_back(mktRetName);
	if( writeMarketFuturesReturn_ )
		vRetName.push_back(mktFutRetName);

	// TickStorage
	TickStorage<ReturnData> tsr;

	for( vector<string>::iterator it = vRetName.begin(); it != vRetName.end(); ++it )
	{
		string name = *it;
		const TickSeries<ReturnData>* pts = static_cast<const TickSeries<ReturnData>* >(HEvent::Instance()->get("", name));
		if( pts != 0 )
		{
			TickSeries<ReturnData> ts;
			ts = *pts;
			if( msecFillZeros_ > 0 )
				fill_zeros(ts, msecFillZeros_);
			tsr.Import(name, ts);
		}
	}

	// Write the file.
	string dir = "";
	if( !outdir_.empty() )
		dir = xpf(outdir_);
	else if( !basedir_.empty() )
		dir = xpf(basedir_ + "\\" + mto::code(market));
	else
		dir = mto::bindir( market, idate );

	if( !dir.empty() )
	{
		char buf[200];
		sprintf( buf, "%d Writing in the directory %s\n", idate, dir.c_str() );
		cout << buf;
		tsr.WriteBIN(idate, dir.c_str(), mto::longTicker(market));
	}
	return;
}

void HSecRetMultWrite::endJob()
{
	return;
}

void HSecRetMultWrite::fill_zeros(TickSeries<ReturnData>& ts, int msecEnd)
{
	const ReturnData* lastReturn = ts.LastTick();
	for( int msecs = lastReturn->msecs + 1000; msecs <= msecEnd; msecs += 1000 )
	{
		ReturnData ret;
		ret.msecs = msecs;
		ret.ret = 0;
		ts.Write(ret);
	}
}
