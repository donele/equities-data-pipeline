#include <jl_tickData/ORetMarket.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <string>
using namespace std;

ORetMarket::ORetMarket(string market, int idate)
:market_(market)
{
	longTicker_ = mto::longTicker(market);
	msecOpen_ = mto::msecOpen(market, idate);
	if( "CL" == market_ )
		msecClose_ = mto::msecClose("CJ", idate); // Use TSX close instead of MNX close.
	else
		msecClose_ = mto::msecClose(market, idate);

	if( mto::region(market_) == "C" )
	{
		if( mto::code(market_) == "J" )
			tickerHead_ = "TSX";
		else if( mto::code(market_) == "L" )
			tickerHead_ = "MNX";
	}
	else if( mto::region(market_) == "A" || mto::region(market_) == "M" || mto::region(market_) == "S" )
	{
		tickerHead_ = mto::code(market_);
	}
	else if( mto::region(market_) == "E" )
	{
		//if( mto::code(market_) == "F" )
		//	tickerHead_ = "XETRA";
		//else if( mto::code(market_) == "L" )
		//	tickerHead_ = "LSE";
		//else
			tickerHead_ = mto::code(market_);
	}
}

ORetMarket::~ORetMarket()
{}

string ORetMarket::get_symbol_ret(string symbol)
{
	return symbol;
}

void ORetMarket::insert_return( TickStorage<ReturnData>& tsR )
{
	if( "CL" == market_ ) // Montreal
		insert_each_return( tsR );
	else
		insert_average_return( tsR, tickerHead_ + "_RET" );
	return;
}

void ORetMarket::read_back( std::string bin_dir, int idate )
{
	read_back_average( bin_dir, idate, tickerHead_ + "_RET", longTicker_ );
	return;
}