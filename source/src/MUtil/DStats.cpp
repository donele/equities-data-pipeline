#include <MUtil/DStats.h>
#include <jl_lib.h>
#include <vector>
using namespace std;

DStats::DStats(string model, int idate)
{
	exit(9);
	if( "US" == model )
	{
		char cmd[1000];
		sprintf(cmd, " select u.uniqueID, d.valid from dailyStatsElv d, underInfo u "
			" where d.idate = %d and u.secID = d.secID ",
			idate);

		vector<vector<string> > vv;
		//GODBC::Instance()->get("equityData")->ReadTable(cmd, &vv);
		GODBC::Instance()->read("equityData", cmd, vv);

		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string uid = trim((*it)[0]);
			int valid = atoi((*it)[1].c_str());
			if( valid == 1 )
				uids_.insert(uid);
		}
	}
}

bool DStats::isValid(string market, string uid)
{
	if( "US" == market )
		return uids_.count(uid);
	return true;
}