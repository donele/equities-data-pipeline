#include <HSecRet/HSecRet.h>
#include <jl_lib/OneSecRet.h>
#include <HLib.h>
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <vector>
#include <algorithm>
#include <string>
#include <map>
using namespace std;

HSecRet::HSecRet(string moduleName, multimap<string, string>& conf)
:HModule(moduleName, true),
averageReturn_(true),
write_(false)
{
	if( conf.count("write") )
		write_ = conf.find("write")->second == "true";
	if( conf.count("outdir") )
		outdir_ = xpf(conf.find("outdir")->second);
	if( conf.count("averageReturn") )
		averageReturn_ = conf.find("averageReturn")->second == "true";
}

HSecRet::~HSecRet()
{}

void HSecRet::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	return;
}

void HSecRet::beginMarket()
{
	string market = HEnv::Instance()->market(); 
	avgRetName_ = mto::retName(market);

	return;
}

void HSecRet::beginMarketDay()
{
	string market = HEnv::Instance()->market(); 
	int idate = HEnv::Instance()->idate();

	// Create OneSecRet.
	ret_ = OneSecRet(market, idate);

	return;
}

void HSecRet::beginTicker(string ticker)
{
	const TickSeries<QuoteInfo>* tsQ = static_cast<const TickSeries<QuoteInfo>*>(HEvent::Instance()->get(ticker, "quotes"));
	int nQticks = tsQ->NTicks();
	const_cast<TickSeries<QuoteInfo>*>(tsQ)->StartRead();
	QuoteInfo quote;
	for( int u=0; u<nQticks; ++u )
	{
		const_cast<TickSeries<QuoteInfo>*>(tsQ)->Read(&quote);
		ret_.add_quote( ticker, quote );
	}
	return;
}

void HSecRet::endTicker(string ticker)
{
	return;
}

void HSecRet::endMarketDay()
{
	string market = HEnv::Instance()->market();
	int idate = HEnv::Instance()->idate();

	// Calculate returns for individual tickers.
	ret_.calculate_each_return();

	// Calculate average returns.
	TickStorage<ReturnData> tsr;

	if( write_ )
	{
		if( averageReturn_ )
		{
			ret_.calculate_average_return();
			ret_.insert_average_return(tsr, avgRetName_);
		}
		else
			ret_.insert_each_return(tsr);

		// Write the file.
		char buf[200];
		sprintf( buf, "%d Writing in the directory %s\n", idate, outdir_.c_str() );
		cout << buf;
		tsr.WriteBIN(idate, outdir_.c_str(), mto::longTicker(market));
	}
	else
	{
		if( averageReturn_ )
		{
			ret_.calculate_average_return();
			TickSeries<ReturnData> ts;
			ret_.insert_average_return(ts);
			HEvent::Instance()->add<TickSeries<ReturnData> >("", avgRetName_, ts);
		}
	}

	return;
}

void HSecRet::endMarket()
{
	return;
}

void HSecRet::endJob()
{
	return;
}
