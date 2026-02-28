#include <jl_tickData/ORetMNX.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ORetMNX::ORetMNX()
{
	double hour_open = 9.5;
	double hour_close = 16.0; // TSX opening time. (Not MNX)

	msecOpen_ = hour_open*60.0*60.0*1000.0;
	msecClose_ = hour_close*60.0*60.0*1000.0;
}

ORetMNX::~ORetMNX()
{}

string ORetMNX::get_symbol_ret(string symbol)
{
	// MNX Futures
	string symbol_ret = symbol.substr(0,3) + "_RET";
	return symbol_ret;
}

void ORetMNX::insert_return( TickStorage<ReturnData>& tsR )
{
	insert_each_return( tsR );
	return;
}

void ORetMNX::read_back( std::string bin_dir, int idate )
{
	read_back_each( bin_dir, idate );
	return;
}
