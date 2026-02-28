#include <jl_tickData/USnbbo.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
using namespace std;

void exit_usage();

void exit_usage()
{
	printf( "Usage: usTob2Nbbo.exe -d idate -m market(s) \n" );
	printf( "	-d idate\n" );
	printf( "	-d1 idate start\n" );
	printf( "	-d2 idate end\n" );
	printf( "	-m market(s)\n" );
	printf( "   -n number of output dir(s)" );
	printf( "	-nd nbbo_dir\n" );
	printf( "	-td tob_dir\n" );
	printf( "	-t ticker\n" );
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

	// Exchanges.
	vector<string> vm;
	if( amm.count("m") )
	{
		pair<mmit, mmit> markets = amm.equal_range("m");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string market = mi->second;
			vm.push_back(market);
		}
	}

	USnbbo usnbbo(vm);
	if( amm.count("nd") )
	{
		string dir = amm.find("nd")->second;
		if( !dir.empty() )
			usnbbo.nbbo_dir(dir);
	}
	if( amm.count("td") )
	{
		string dir = amm.find("td")->second;
		if( !dir.empty() )
			usnbbo.tob_dir(dir);
	}
	if( amm.count("t") )
	{
		string ticker = amm.find("t")->second;
		if( !ticker.empty() )
			usnbbo.ticker(ticker);
	}
	if( amm.count("n") )
	{
		int n = atoi( amm.find("n")->second.c_str() );
		if( n > 0 )
			usnbbo.nDiv(n);
	}
	usnbbo.run( d1, d2 );
}