#include <HCore/HCore.h>
#include <jl_lib.h>
#include <string>
using namespace std;

void exit_usage();

void exit_usage()
{
	cout << "retEU.exe -d yyyymmdd -m EA EB EI\n";
	cout << "retEU.exe -d1 yyyymmdd -d2 yyyymmdd -m EA EB EI EP EF EL ED EM EZ EO EX EC EW EY\n";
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
		else
		{
			options.insert( make_pair("market", "EA EB EI EP EF EL ED EM EZ EO EX EC EW EY") );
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

		options.insert( make_pair( "ticker", "univ" ) );
		options.insert( make_pair( "read", "quote" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	// HSecRet.
	{
		ModuleInfo mInfo("HSecRet", "HSecRet", 1);

		multimap<string, string> options;

		conf.add_module( make_pair( mInfo, options ) );
	}

	// HSecRetMult.
	{
		ModuleInfo mInfo("HSecRetMult", "HSecRetMult", 1);

		multimap<string, string> options;

		options.insert( make_pair( "market", "EA EP EF EL" ) );
		options.insert( make_pair( "write", "false" ) );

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

		options.insert( make_pair( "msecFillZeros", "59400000" ) );
		options.insert( make_pair( "writeMarketCashReturn", "true" ) );
		options.insert( make_pair( "retName", "PANEU_RET" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	HCore hf(conf);
	hf.run();
}
