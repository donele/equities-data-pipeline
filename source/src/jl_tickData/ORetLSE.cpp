#include <jl_tickData/ORetLSE.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ORetLSE::ORetLSE()
{
	double hour_open = 8.0;
	double hour_close = 16.5;

	msecOpen_ = hour_open*60.0*60.0*1000.0;
	msecClose_ = hour_close*60.0*60.0*1000.0;
}

ORetLSE::~ORetLSE()
{}

string ORetLSE::get_symbol_ret(string symbol)
{
	return symbol;
}

void ORetLSE::insert_return( TickStorage<ReturnData>& tsR )
{
	insert_average_return( tsR, "LSE_RET" );
	return;
}

void ORetLSE::read_back( std::string bin_dir, int idate )
{
	read_back_average( bin_dir, idate, "LSE_RET" );
	return;
}
