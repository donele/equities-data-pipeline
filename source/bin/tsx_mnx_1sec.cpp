#include <jl_tickData/TSXSecRet.h>
#include <jl_lib/jlutil.h>
#include <map>
using namespace std;

int main(int argc, char* argv[])
{
	// Arguments.
	multimap<string, string> amm = get_amm(argc, argv);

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
		exit(1);

	string dirTSX;
	if( amm.count("tsxdir") )
		dirTSX = xpf(amm.find("tsxdir") -> second);

	TSXSecRet tsr( d1, d2, dirTSX );

	return 0;
}
