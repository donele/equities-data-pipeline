#include <HCore/HCore.h>
#include <jl_lib/Arg.h>
#include <string>
using namespace std;

void exit_usage();
void exit_usage()
{
	cout << "hDataOK.exe -d yyyymmdd -m MM\n";
	cout << "hDataOK.exe -d1 yyyymmdd -d2 yyyymmdd -m MM\n";
	cout << "\t-p Print the summary only, and do not write the database.\n";
	cout << "\t-a Force use all the tickers.\n";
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
	{ 
		ModuleInfo mInfo("HInit", "HInit", 0);

		multimap<string, string> options;

		vector<string> markets = arg.getVals("m");
		for( vector<string>::iterator it = markets.begin(); it != markets.end(); ++it )
		{
			string market = *it;
			options.insert( make_pair("market", market) );
		}

		if( arg.isGiven("d") )
		{
			string d = arg.getVal("d");
			options.insert( make_pair("dateFrom", d) );
			options.insert( make_pair("dateTo", d) );
		}
		else
		{
			if( arg.isGiven("d1") )
			{
				string d1 = arg.getVal("d1");
				options.insert( make_pair("dateFrom", d1) );
			}

			if( arg.isGiven("d2") )
			{
				string d2 = arg.getVal("d2");
				options.insert( make_pair("dateTo", d2) );
			}
		}

		options.insert( make_pair( "requireDataOK", "false" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	// HTickRead.
	{
		ModuleInfo mInfo("HTickRead", "HTickRead", 1);

		multimap<string, string> options;

		options.insert( make_pair( "ticker", "tickData" ) );
		options.insert( make_pair( "read", "order" ) );
		options.insert( make_pair( "read", "quote" ) );
		options.insert( make_pair( "read", "trade" ) );

		conf.add_module( make_pair( mInfo, options) );
	}

	// HDataOK.
	{
		ModuleInfo mInfo("HDataOK", "HDataOK", 2);

		multimap<string, string> options;

		if( arg.isGiven("p") )
			options.insert( make_pair("printOnly", "true") );
		if( arg.isGiven("a") )
			options.insert( make_pair("useAllTickers", "true") );

		conf.add_module( make_pair( mInfo, options) );
	}

	HCore hf(conf);
	hf.run();
}