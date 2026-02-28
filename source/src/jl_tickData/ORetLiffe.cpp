#include <jl_tickData/ORetLiffe.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ORetLiffe::ORetLiffe()
{
	double hour_open = 8.0; // LSE opening time.
	double hour_close = 16.5; // LSE closing time. (Not the closing of Euronext.liffe)

	msecOpen_ = hour_open*60.0*60.0*1000.0;
	msecClose_ = hour_close*60.0*60.0*1000.0;
}

ORetLiffe::~ORetLiffe()
{}

string ORetLiffe::get_symbol_ret(string symbol)
{
	// Liffe Futures
	string symbol_ret = "";
	for( int i=0; i<9; ++i )
	{
		char n[10];
		sprintf( n, "%d", i );
		string digit = n;
		int pos = symbol.find(digit,0);
		if( pos != string::npos )
		{
			symbol_ret = symbol.substr(0,pos) + "_RET";
			break;
		}
	}

	return symbol_ret;
}

void ORetLiffe::insert_return( TickStorage<ReturnData>& tsR )
{
	insert_each_return( tsR );
	return;
}

void ORetLiffe::read_back( std::string bin_dir, int idate )
{
	read_back_each( bin_dir, idate );
	return;
}
