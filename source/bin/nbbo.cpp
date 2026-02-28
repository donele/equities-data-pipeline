#include <jl_tickData/Nbbo.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
using namespace std;

void exit_usage();

void exit_usage()
{
	printf( "Usage: nbbo.exe -d idate -m market(s) \n" );
	printf( "	-d idate\n" );
	printf( "	-d1 idate start\n" );
	printf( "	-d2 idate end\n" );
	printf( "	-m market\n" );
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

	// Market.
	string market = "";
	if( amm.count("m") )
		market = amm.find("m")->second;

	// Books.
	vector<string> vbooks;
	if( amm.count("b") )
	{
		pair<mmit, mmit> books = amm.equal_range("b");
		for( mmit mi = books.first; mi != books.second; ++mi )
		{
			string book = mi->second;
			vbooks.push_back(book);
		}
	}

	if( !market.empty() && !vbooks.empty() )
	{
		Nbbo nbbo(market, vbooks);

		if( amm.count("nd") )
		{
			string dir = amm.find("nd")->second;
			if( !dir.empty() )
				nbbo.nbbo_dir(dir);
		}
		if( amm.count("td") )
		{
			string dir = amm.find("td")->second;
			if( !dir.empty() )
				nbbo.tob_dir(dir);
		}
		if( amm.count("t") )
		{
			string ticker = amm.find("t")->second;
			if( !ticker.empty() )
				nbbo.ticker(ticker);
		}
		if( amm.count("n") )
		{
			int n = atoi( amm.find("n")->second.c_str() );
			if( n > 0 )
				nbbo.nDiv(n);
		}

		// EH Dir
		if( amm.count("EHdir") )
		{
			string dir = amm.find("EHdir")->second;
			nbbo.set_dir("EH", dir);
		}

		// EG Dir
		if( amm.count("EGdir") )
		{
			string dir = amm.find("EGdir")->second;
			nbbo.set_dir("EG", dir);
		}

		if( amm.count("f") )
		{
			pair<mmit, mmit> forced = amm.equal_range("f");
			for( mmit mi = forced.first; mi != forced.second; ++mi )
			{
				string book = mi->second;
				nbbo.force(book);
			}
		}

		nbbo.run( d1, d2 );
	}
}