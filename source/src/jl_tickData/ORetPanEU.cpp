#include <jl_tickData/ORetPanEU.h>
#include "optionlibs/TickData.h"
#include <string>
using namespace std;

ORetPanEU::ORetPanEU()
:market_("_")
{
	msecOpen_ = 8*60*60*1000;
	msecClose_ = 16*60*60*1000 + 30*60*1000;
}

ORetPanEU::~ORetPanEU()
{}

void ORetPanEU::set_market(string market)
{
	market_ = market;
	return;
}

string ORetPanEU::get_symbol_ret(string symbol)
{
	// symbol is uid, which is unique accross the markets.
	return symbol;
}

void ORetPanEU::insert_return( TickStorage<ReturnData>& tsR )
{
	insert_average_return_paneu( tsR, "PANEU_RET" );
	return;
}

void ORetPanEU::read_back( std::string bin_dir, int idate )
{
	read_back_average( bin_dir, idate, "PANEU_RET", true );
	return;
}

void ORetPanEU::average_returns()
{
	// Average the universe
	int sizeUniv = mvRet_.size();
	int sizeUniv_after1625 = 0;
	for( map<string, vector<double> >::iterator it = mvRet_.begin(); it != mvRet_.end(); ++it )
	{
		string market = it->first.substr(1,1);
		if( "L" == market || "F" == market )
			++sizeUniv_after1625;
	}

	int msec1625 = 16*60*60*1000 + 25*60*1000;
	vAvgSecRet_.clear();
	int n = (msecClose_ - msecOpen_)/1000;
	for( int i=0; i<=n; ++i )
	{
		double totRet = 0;
		for( map<string, vector<double> >::const_iterator it = mvRet_.begin(); it != mvRet_.end(); ++it )
			totRet += (it->second)[i];
		double avgSecRet = 0;
		if( i < (msec1625 - msecOpen_)/1000 )
		{
			if( sizeUniv != 0 )
				avgSecRet = totRet/(double)sizeUniv;
		}
		else
		{
			if( sizeUniv_after1625 != 0 )
				avgSecRet = totRet/(double)sizeUniv_after1625;
		}
		vAvgSecRet_.push_back( avgSecRet );
	}

	mvRet_.clear();
	return;
}

void ORetPanEU::insert_average_return_paneu( TickStorage<ReturnData>& tsR, string symbol )
{
	ReturnData rd;
	int msecs = msecOpen_;
	for( vector<double>::const_iterator it = vAvgSecRet_.begin(); it != vAvgSecRet_.end(); ++it )
	{
		rd.msecs = msecs;
		rd.ret = *it;
		tsR.Insert(symbol.c_str(), rd);
		msecs += 1000;
	}

	return;
}