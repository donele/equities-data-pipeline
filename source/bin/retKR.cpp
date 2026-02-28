#include <HCore/HCore.h>
#include <jl_lib.h>
#include <string>
using namespace std;

void exit_usage();

void exit_usage()
{
	cout << "retKR.exe -d yyyymmdd \n";
	cout << "retKR.exe -d1 yyyymmdd -d2 yyyymmdd \n";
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
			options.insert( make_pair("market", "AK AQ") );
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
	// Calculate K_RET and Q_RET.
	{
		ModuleInfo mInfo("HSecRet", "HSecRet", 1);

		multimap<string, string> options;

		conf.add_module( make_pair( mInfo, options ) );
	}

	//// HSecRetMult.
	//// Calculate KR_RET. Write to the old directory.
	//{
	//	ModuleInfo mInfo("HSecRetMult", "HSecRetMult", 1);

	//	multimap<string, string> options;

	//	if( arg.isGiven("od") )
	//	{
	//		string outdir = arg.getVal("od");
	//		options.insert( make_pair( "outdir", outdir ) );
	//	}
	//	else
	//		options.insert( make_pair( "outdir", "\\\\smrc-ltc-nas03\\gf1\\tickC\\asia\\return\\kr" ) );

	//	options.insert( make_pair( "market", "AK AQ" ) );
	//	options.insert( make_pair( "write", "true" ) );

	//	conf.add_module( make_pair( mInfo, options) );
	//}

	// HSecRetMult.
	// Calculate KR_RET. Do not write.
	{
		ModuleInfo mInfo("HSecRetMult", "HSecRetMult_new", 1);

		multimap<string, string> options;

		options.insert( make_pair( "market", "AK AQ" ) );
		options.insert( make_pair( "write", "false" ) );

		conf.add_module( make_pair( mInfo, options) );
	}

	// HSecRetMultWrite.
	// Write all the returns in the usual directory.
	{
		ModuleInfo mInfo("HSecRetMultWrite", "HSecRetMultWrite", 2);

		multimap<string, string> options;

		if( arg.isGiven("od") )
		{
			string outdir = arg.getVal("od");
			options.insert( make_pair( "outdir", outdir ) );
		}

		options.insert( make_pair( "writeMarketCashReturn", "true" ) );
		options.insert( make_pair( "retName", "KR_RET" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	HCore hf(conf);
	hf.run();
}
