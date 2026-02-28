#include <jl_bin/DBinReuters.h>
#include <jl_lib/jlutil.h>
#include <stdio.h>
#include <map>
using namespace std;

void exit_usage();

void exit_usage()
{
	printf( "Usage: ReutersAscii2Bin.exe -d idate -m market\n" );
	printf( "	-d idate\n" );
	printf( "	-d1 idate start\n" );
	printf( "	-d2 idate end\n" );
	printf( "	-m market\n" );
	printf( "	-book\n" );
	printf( "	-bbo\n" );
	printf( "Example: ReutersAscii2Bin.exe -d 20070101 -m AT -bbo -book\n" );
	printf( "Example: ReutersAscii2Bin.exe -d1 20070101 -d2 20071231 -m AT -book\n" );
	exit(1);
}

int main(int argc, char* argv[])
{
	// Arguments.
	multimap<string, string> amm = get_amm(argc, argv);
	typedef multimap<string, string>::iterator mmit;

	// Dates.
	int d1 = 0;
	int d2 = 0;
	if( amm.count("d") )
	{
		d1 = atoi( amm.find("d")->second.c_str() );
		d2 = d1;
	}
	else if( amm.count("d1") && amm.count("d2") )
	{
		d1 = atoi( amm.find("d1")->second.c_str() );
		d2 = atoi( amm.find("d2")->second.c_str() );
	}
	else
		exit_usage();

	// markets
	if( amm.count("m") )
	{
		pair<mmit, mmit> markets = amm.equal_range("m");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string market = mi->second;

			DBinReuters dbbt(market);
			dbbt.set_verbose(false);
			if( amm.count("book") )
				dbbt.set_write_order_book(true);
			if( amm.count("bbo") )
				dbbt.set_write_trade_quote(true);
			if( amm.count("future") )
			{
				dbbt.set_future(true);
				dbbt.set_write_trade_quote(true);
			}
			dbbt.day_loop(d1, d2);
		}
	}
}