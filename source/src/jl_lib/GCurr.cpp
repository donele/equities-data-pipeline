#include <jl_lib/GCurr.h>
//#include <jl_lib.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <string>
#include <vector>
using namespace std;

GCurr* GCurr::instance_ = 0;

GCurr* GCurr::Instance()
{
	if( instance_ == 0 )
		instance_ = new GCurr();
	return instance_;
}

GCurr::GCurr()
{}

void GCurr::set_idate(int idate)
{
	if( idate_ != idate )
	{
		idate_ = idate;

		//vector<vector<string> > vvQAIRet;
		//string cmdQAI = (string)"SELECT currency_, rate "
		//	+ " FROM gprcexr"
		//	+ " where Date_ = (select max(Date_) from gprcexr where Date_ <=" + quote(itoq(idate)) + ") ";
		//GODBC::Instance()->get("qai")->ReadTable(cmdQAI, &vvQAIRet);

		//for( vector<vector<string> >::iterator it = vvQAIRet.begin(); it != vvQAIRet.end(); ++it )
		//{
		//	string curr = trim( (*it)[0] );
		//	if( !curr.empty() )
		//	{
		//		double rate = atof( (*it)[1].c_str() );
		//		m_[curr] = rate;
		//	}
		//}
		vector<vector<string> > vvRet;
		string cmd = (string)"SELECT name, rate "
			+ " FROM currency"
			+ " where idate = (select max(idate) from currency where idate <=" + quote(itos(idate)) + ") ";
		GODBC::Instance()->get("equitydata")->ReadTable(cmd, &vvRet);

		for( vector<vector<string> >::iterator it = vvRet.begin(); it != vvRet.end(); ++it )
		{
			string curr = trim( (*it)[0] );
			if( !curr.empty() )
			{
				double rate = atof( (*it)[1].c_str() );
				m_[curr] = 1./ rate;
			}
		}
	}
	return;
}

double GCurr::convert(string marketTo, string marketFrom, double price)
{
	//string currFrom = mto::currQAI(marketFrom);
	//string currTo = mto::currQAI(marketTo);
	string currFrom = mto::currISO(marketFrom);
	string currTo = mto::currISO(marketTo);
	double ret = price;
	if( currFrom != currTo )
	{
		ret = m_[currTo] / m_[currFrom] * price;
		if( marketFrom == "EL" || marketFrom == "MJ" )
			ret /= 100.0;
		else if( marketFrom == "AK" || marketFrom == "AQ" || marketFrom == "AT" )
			ret *= 100.0;
	}
	return ret;
}

double GCurr::exchrat(string marketTo, string marketFrom)
{
	//string currFrom = mto::currQAI(marketFrom);
	//string currTo = mto::currQAI(marketTo);
	string currFrom = mto::currISO(marketFrom);
	string currTo = mto::currISO(marketTo);
	double ret = 1.;
	if( currFrom != currTo )
	{
		ret = m_[currTo] / m_[currFrom];
		if( marketFrom == "EL" || marketFrom == "MJ" )
			ret /= 100.0;
		else if( marketFrom == "AK" || marketFrom == "AQ" || marketFrom == "AT" )
			ret *= 100.0;
	}
	return ret;
}
