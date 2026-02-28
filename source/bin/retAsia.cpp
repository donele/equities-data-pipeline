#include <HCore/HCore.h>
#include <jl_lib.h>
#include <string>
using namespace std;

void exit_usage();

void exit_usage()
{
	cout << "retAsia.exe -d yyyymmdd -m AT AS\n";
	cout << "retAsia.exe -d1 yyyymmdd -d2 yyyymmdd -m AT AS AH\n";
	exit(0);
	return;
}

int main(int argc, char* argv[])
{
	if( argc < 2 )
		exit_usage();

	Arg arg(argc, argv);
	HConfig conf;

	// HInit.
	string market = "";
	int idate1 = 0;
	{
		ModuleInfo mInfo("HInit", "HInit", 0);

		multimap<string, string> options;

		if( arg.isGiven("m") )
		{
			vector<string> markets = arg.getVals("m");
			for( vector<string>::iterator it = markets.begin(); it != markets.end(); ++it )
			{
				string market = *it;
				options.insert( make_pair("market", market) );
			}
		}

		if( arg.isGiven("d") )
		{
			string d = arg.getVal("d");
			options.insert( make_pair("dateFrom", d) );
			options.insert( make_pair("dateTo", d) );
			idate1 = atoi(d.c_str());
		}
		else
		{
			if( arg.isGiven("d1") )
			{
				string d1 = arg.getVal("d1");
				options.insert( make_pair("dateFrom", d1) );
				idate1 = atoi(d1.c_str());
			}

			if( arg.isGiven("d2") )
			{
				string d2 = arg.getVal("d2");
				options.insert( make_pair("dateTo", d2) );
			}
		}

		options.insert( make_pair("loopingOrder", "dmt") );

		conf.add_module( make_pair( mInfo, options ) );
	}

	// HTickRead.
	{
		ModuleInfo mInfo("HTickRead", "HTickRead", 1);

		multimap<string, string> options;

		options.insert( make_pair( "tickerInUniverse", "" ) );
		options.insert( make_pair( "read", "quote" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	// HSecRet.
	{
		ModuleInfo mInfo("HSecRet", "HSecRet", 1);

		multimap<string, string> options;

		conf.add_module( make_pair( mInfo, options ) );
	}

	// HSecRetMultWrite.
	{
		ModuleInfo mInfo("HSecRetMultWrite", "HSecRetMultWrite", 2);

		multimap<string, string> options;

		if( arg.isGiven("od") )
		{
			string outdir = arg.getVal("od");
			options.insert( make_pair( "outdir", outdir ) );
		}

		options.insert( make_pair( "writeMarketCashReturn", "true" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	HCore hf(conf);
	hf.run();
}






















/*
#include <jl_tickData/DRetMarket.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <stdio.h>
using namespace std;

void exit_usage();
string get_bin_dir(string market);

void exit_usage()
{
	printf( "Usage: retAsia.exe -d idate -m market(s)\n" );
	printf( "	-d idate\n" );
	printf( "	-d1 idate start\n" );
	printf( "	-d2 idate end\n" );
	printf( "	-m market(s)\n" );
	printf( "Example: retAsia.exe -d 20070101 -m AT AH\n" );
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

	// Loop over the markets.
	if( amm.count("m") )
	{
		pair<mmit, mmit> markets = amm.equal_range("m");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string market = mi->second;
			DRetMarket drm(market);
			drm.day_loop(d1, d2);
		}
	}
}
*/
