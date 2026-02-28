#include <jl_bin/BinTSEBase.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <string>
#include <vector>
using namespace std;

BinTSEBase::BinTSEBase(string market, int idate, int yesterday, string indir, string outdir)
:market_(market),
idate_(idate),
yesterday_(yesterday),
input_dir_(indir),
output_dir_(outdir)
{
	m_MMM_mm_["JAN"] = 1;
	m_MMM_mm_["FEB"] = 2;
	m_MMM_mm_["MAR"] = 3;
	m_MMM_mm_["APR"] = 4;
	m_MMM_mm_["MAY"] = 5;
	m_MMM_mm_["JUN"] = 6;
	m_MMM_mm_["JUL"] = 7;
	m_MMM_mm_["AUG"] = 8;
	m_MMM_mm_["SEP"] = 9;
	m_MMM_mm_["OCT"] = 10;
	m_MMM_mm_["NOV"] = 11;
	m_MMM_mm_["DEC"] = 12;

	if( "T" == market_ || "AT" == market_ )
		RICexch_ = "T";
	else if( "H" == market_ || "AH" == market )
		RICexch_ = "HK";

	msecOpen_ = mto::msecOpen(market_, idate);
	msecClose_ = mto::msecClose(market_, idate);
}

BinTSEBase::~BinTSEBase()
{}

unsigned BinTSEBase::get_idate( string& s )
{
	if( s.size() != 11 )
		return 0;

	vector<string> ddMMMyyyy = split(s, '-');
	int yyyy = atoi( ddMMMyyyy[2].c_str() );
	int mm = m_MMM_mm_[ddMMMyyyy[1]];
	int dd = atoi( ddMMMyyyy[0].c_str() );

	unsigned idate = 10000*yyyy + 100*mm + dd;
	return idate;
}

int BinTSEBase::get_msecs( int idate, string& s )
{
	vector<string> hhmmss = split( s, ':' );
	if( hhmmss.size() != 3 )
		return 0;

	vector<string> ss_sss;
	if( hhmmss[2].size() == 6 )
		ss_sss = split( hhmmss[2], '.' );

	int ihhmmss = atoi(hhmmss[0].c_str())*10000 + atoi(hhmmss[1].c_str())*100
		+ atoi(ss_sss[0].c_str());
	QuoteTime qt(idate, ihhmmss, "UTC"); // idate can be today or yesterday.
	qt.SetTimeZone(mto::tz(market_));
	QuoteTime midnight(idate_, 0, mto::tz(market_)); // idate_ is today.
	int msecs = ROUND(86400000. * (qt - midnight).Days());
	int sss = atoi(ss_sss[1].c_str());
	msecs += sss;

	return msecs;
}

bool BinTSEBase::is_ticker( const string& ticker )
{
	if( "T" == market_ || "AT" == market_ )
	{
		if( ticker.size() == 4 )
		{
			int iticker = atoi(ticker.c_str());
			return iticker > 1000 && iticker < 10000;
		}
	}
	else if( "H" == market_ || "AH" == market_ )
	{
		if( ticker.size() == 4 )
		{
			int iticker = atoi(ticker.c_str());
			return iticker > 0 && iticker < 10000;
		}
	}
	return false;
}
