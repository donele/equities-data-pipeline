#include <jl_tickData/ORetTSX.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ORetTSX::ORetTSX()
{
	double hour_open = 9.5;
	double hour_close = 16.0;

	msecOpen_ = hour_open*60.0*60.0*1000.0;
	msecClose_ = hour_close*60.0*60.0*1000.0;
}

ORetTSX::~ORetTSX()
{}

string ORetTSX::get_symbol_ret(string symbol)
{
	return symbol;
}

void ORetTSX::insert_return( TickStorage<ReturnData>& tsR )
{
	insert_average_return( tsR, "TSX_RET" );
	return;
}

void ORetTSX::read_back( std::string bin_dir, int idate )
{
	read_back_average( bin_dir, idate, "TSX_RET" );
	return;
}
