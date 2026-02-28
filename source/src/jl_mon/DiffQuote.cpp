#include <jl_mon/DiffQuote.h>
#include <jl_mon/OdiffQuote.h>
#include <vector>
#include <iostream>
#include <algorithm>
#include <iterator>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
using namespace std;

DiffQuote::DiffQuote(string market, vector<string> dir1, vector<string> dir2, string outdir,
					 bool inuniv, int sMult1, int sMult2, bool ignoreOddLot, bool useMarketOpenClose)
:verbose_(false),
useAllTickers_(false),
write_root_(false),
price_only_(false),
useMarketOpenClose_(useMarketOpenClose),
inuniv_(inuniv),
n_graph_(0),
market_(market),
min_price_(0),
dir1_(dir1),
dir2_(dir2),
outdir_(outdir),
sMult1_(sMult1),
sMult2_(sMult2),
ignoreOddLot_(ignoreOddLot)
{
	if( mto::currISO(market_) == "EUR" )
	{
		if( "EM" == market_ )
			min_price_ = 0.005;
		else
			min_price_ = 0.5;
	}
	else if( "EL" == market_ )
		min_price_ = 50;
	else if( "AT" == market_ )
		min_price_ = 0.3;
	else if( "AH" == market_ )
		min_price_ = 0;
	else if( "C" == mto::region(market_) )
		min_price_ = 2.0;
	else if( "US" == market_ )
		min_price_ = 1.0;
}

DiffQuote::~DiffQuote()
{}

void DiffQuote::compare( int day1, int day2 )
{
	Exchange ex(mto::ex(market_));
	int idate = (int)ex.NextOpen( QuoteTime(day1, 040000, mto::tz(market_)) ).Date();
	for( ; idate <= day2; idate = (int)ex.NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		int idate_prev = (int)ex.PrevClose( QuoteTime(idate, 040000, mto::tz(market_)) ).Date();
		OdiffQuote odq(market_, idate, idate_prev, inuniv_, sMult1_, sMult2_, ignoreOddLot_, useMarketOpenClose_);
		odq.set_params(dir1_, dir2_, outdir_, min_price_, useAllTickers_, write_root_, n_graph_, verbose_, price_only_);
		odq.compare();
	}

	return;
}

void DiffQuote::set_useAllTickers( bool tf )
{
	useAllTickers_ = tf;
	return;
}

void DiffQuote::set_verbose( int level )
{
	verbose_ = level;
	return;
}

void DiffQuote::set_write_root( bool tf )
{
	write_root_ = tf;
	return;
}

void DiffQuote::set_n_graph( int n )
{
	n_graph_ = n;
	return;
}

void DiffQuote::set_price_only( bool tf )
{
	price_only_ = tf;
	return;
}

void DiffQuote::set_useMarketOpenClose( bool tf )
{
	useMarketOpenClose_ = tf;
	return;
}
