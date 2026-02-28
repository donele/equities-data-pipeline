#include <gtlib_fitting/TargetInfo.h>
#include <string>
#include <boost/format.hpp>
using namespace std;

namespace gtlib {

	TargetInfo::TargetInfo(vector<string> tn, vector<float> tw, vector<string> bpn)
		:targetNames(tn),
		targetWeights(tw),
		bmPredNames(bpn)
	{}

	int TargetInfo::nTargets()
	{
		return targetNames.size();
	}

	string TargetInfo::fullTargetName()
	{
		string fullName;
		int nT = nTargets();
		if( nT == 1 )
			fullName = targetNames[0];
		else if( nT > 1 )
		{
			for( int i = 0; i < nT; ++i )
			{
				if( i > 0 )
					fullName += (string)"_";
				fullName += boost::str(boost::format("%s_%.1f") % targetNames[i] % targetWeights[i]);
			}
		}
		int nP = bmPredNames.size();
		for( int i = 0; i < nP; ++i )
		{
			fullName += (string)"_x";
			fullName += bmPredNames[i];
		}
		return fullName;
	}

	int TargetInfo::maxHorizon()
	{
		int maxHorizon = 0;
		for( auto it = targetNames.begin(); it != targetNames.end(); ++it )
		{
			int N = it->size();
			int pos_semicolon = it->find(";");
			if( N > 3 && it->substr(0, 3) == "tar" )
			{
				int horizon = atoi(it->substr(3, pos_semicolon - 3).c_str()) + atoi(it->substr(pos_semicolon + 1, N - pos_semicolon).c_str());
				if( horizon > maxHorizon )
					maxHorizon = horizon;
			}
			else if( N > 6 && it->substr(0, 6) == "restar" )
			{
				int horizon = atoi(it->substr(3, pos_semicolon - 6).c_str()) + atoi(it->substr(pos_semicolon + 1, N - pos_semicolon).c_str());
				if( horizon > maxHorizon )
					maxHorizon = horizon;
			}
		}
		return maxHorizon;
	}

} // N.S. gtlib
