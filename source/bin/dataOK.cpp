#include <jl_tickData/DokLive.h>
#include <jl_tickData/DokUSbook.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <iostream>
#include <map>
#include <string>
using namespace std;

void exit_usage();

void exit_usage()
{
	printf( "Usage: dataOK.exe -d 20080101 [-m EA EB EI AT (-bbo -book)|-m UP UQ UN UC UD -n 20] (-p)\n" );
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

	bool bbo = false;
	bool book = false;
	bool comb = false;
	bool test = false;
	bool useAllTickers = false;
	if( amm.count("bbo") )
		bbo = true;
	if( amm.count("book") )
		book = true;
	if( amm.count("comb") )
		comb = true;
	if( amm.count("p") )
		test = true;
	if( amm.count("a") )
		useAllTickers = true;

	// Loop over the exchanges.
	if( amm.count("m") )
	{
		pair<mmit, mmit> markets = amm.equal_range("m");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string m = mi->second;
			cout << m << endl;

			if( "U" == mto::region(m) ) // US book data
			{
				int ndir = atoi( amm.find("n")->second.c_str() );

				DokUSbook dok(m, ndir, test); // number of subdirectories.
				dok.day_loop(d1, d2);
			}
			else
			{
				DokLive dok(m, bbo, book, comb, test, useAllTickers);
				dok.day_loop( d1, d2 );
			}
		}
	}

	return 0;
}
