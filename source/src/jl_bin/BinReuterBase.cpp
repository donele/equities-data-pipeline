#include <jl_bin/BinReuterBase.h>
#include "optionlibs/TickData.h"
#include <jl_bin/RIChistory.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <vector>
using namespace std;

BinReuterBase::BinReuterBase(string market, int idate, int yesterday, string sourceType, bool future)
:group_(0),
future_base_size_(0),
longTicker_(mto::longTicker(market)),
future_(future),
market_(market),
idate_(idate),
yesterday_(yesterday),
source_(sourceType)
{
	msecOpen_ = mto::msecOpen(market_, idate);
	msecClose_ = mto::msecClose(market_, idate);

	if( !future_ )
		rh_ = new RIChistory(market_, idate);

	if( idate >= 20070401 && idate <= 20080501 )
		set_group_1();

	if( future_ )
		set_future_base();

	get_file_list();
}

BinReuterBase::~BinReuterBase()
{}

void BinReuterBase::get_file_list()
{
	if( "AT" == market_ || "AS" == market_ || "AK" == market_ || "AQ" == market_ ) // Market opens late night UTC and closes next day.
	{
		get_file(yesterday_);
		get_file(idate_);
	}
	else // Market opens and closes the same day UTC.
		get_file(idate_);
	return;
}

void BinReuterBase::get_file(int idate)
{
	char inpath[400];
	if( future_ )
	{
		if( "E5" == market_ )
		{
			sprintf( inpath, "%s\\STOXX\\%s\\%d\\%02d\\Ffutures_%s_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				source_.c_str(), idate);
			files_.push_back(inpath);
		}
		else
		{
			sprintf( inpath, "%s\\futures\\%s\\%d\\%02d\\Ffutures_%s_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				source_.c_str(), idate);
			files_.push_back(inpath);
		}
	}
	else
	{
		if( "AT" == market_ )
		{
			string fileHeader = "";
			if( idate < 20070700 || (idate > 20070900 && idate < 20071200) )
				fileHeader = "Ronin_TYO_Equities";
			else if( idate < 20070900 )
				fileHeader = "Ronin_TYO";
			else if( idate < 20080500 )
				fileHeader = "Ronin_Group" + itos(group_);

			sprintf( inpath, "%s\\%s\\%d\\%02d\\%s_%s_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				fileHeader.c_str(), source_.c_str(), idate );
			files_.push_back(inpath);
		}
		else if( "AH" == market_ && idate_ <= 20080231 ) // HK data provided in two files/day.
		{
			string fileHeader = "";
			if( idate >= 20070301 && idate <= 20071231 )
				fileHeader = "RoninCapital_HKG_Equities";
			else if( idate >= 20080101 && idate <= 20080231 )
				fileHeader = "RoninCapitalPt2_HKG_Equities";

			sprintf( inpath, "%s\\%s\\Tranche1\\%d\\%02d\\%s_%s_Tranche1_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				fileHeader.c_str(), source_.c_str(), idate );
			files_.push_back(inpath);

			sprintf( inpath, "%s\\%s\\Tranche2\\%d\\%02d\\%s_%s_Tranche2_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				fileHeader.c_str(), source_.c_str(), idate );
			files_.push_back(inpath);
		}
		/*
		else if( idate >= 20070401 && idate <= 20080430 ) // 1 year historical data
		{
			string fileHeader = "Ronin_Group" + itos(group_);

			sprintf( inpath, "%s\\%s\\%d\\%02d\\%s_%s_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				fileHeader.c_str(), source_.c_str(), idate );
			files_.push_back(inpath);
		}
		else if( idate > 20080430 ) // Updates via FTP
		{
			sprintf( inpath, "%s\\%s\\%d\\%02d\\%s_%s_%d.csv",
				input_dir(idate).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				market_.c_str(), source_.c_str(), idate );
				
			files_.push_back(inpath);
		}
		*/
		else
		{
			sprintf( inpath, "%s\\%s\\%s\\%d\\%02d\\%s_%s_%d.csv",
				input_dir(idate).c_str(), mto::code(market_).c_str(), source_.c_str(), idate/10000, idate%10000/100,
				market_.c_str(), source_.c_str(), idate);
			files_.push_back(inpath);
		}
	}

	return;
}

string BinReuterBase::input_dir(int idate)
{
	string ret = "";
	string region = "";
	region = mto::region_long(market_);

	if( future_ )
	{
		ret = "\\\\smrc-nas09\\gf1\\tickR\\futures\\Reuters";
	}
	else
	{
		if( market_ == "AT" && idate < 20071200 ) // Old Tokyo data.
			ret = "\\\\smrc-chi-lacie3\\data\\tickC\\jp\\rawHist";
		else if( market_ == "AH" && idate < 20080300 ) // Old HK data.
			ret = "\\\\smrc-chi-lacie3\\data\\tickC\\hk\\rawHist";
		/*
		else if( (idate_ >= 20070401 && idate_ <= 20080430) || idate_ > 20080430 ) // 1 year historical data and FTP updates.
			ret = "\\\\smrc-ltc-nas01\\data01\\tickR\\" + region + "\\Reuters\\" + mto::code(market_);
			*/
		else
			ret = tickR_dir_ + "\\" + mto::region_long(market_) + "\\Reuters";
	}

	return ret;
}

string BinReuterBase::output_dir()
{
	string ret = "";
	string region = "";
	region = mto::region_long(market_);

	if( future_ )
	{
		ret = tickC_dir_ + "\\" + region + "\\futureHist\\" + mto::code(market_);
	}
	else
	{
		if( market_ == "AT" ) // Tokyo historical data is under a non-standard directory.
			ret = tickC_dir_ + "\\jp\\binHist";
		else if( market_ == "AH" && idate_ < 20080300 ) // Old HK data.
			ret = tickC_dir_ + "\\asia\\binHist\\" + mto::code(market_);
		else if( idate_ >= 20070401 && idate_ < 20110221) // 1 year historical data and ongoing updates.
		{
			if( "eu" == region || "ma" == region || "sa" == region )
				ret = "\\\\smrc-ltc-mrct16\\data00\\tickC\\" + region + "\\binReuters\\" + mto::code(market_);
			else if( "asia" == region )
				ret = "\\\\smrc-ltc-mrct16\\data00\\tickC\\" + region + "\\binHist\\" + mto::code(market_);
		}
		else if (idate_ >= 20110221)
		{
			if( "eu" == region || "ma" == region || "sa" == region )
				ret = tickC_dir_ + "\\" + region + "\\binReuters\\" + mto::code(market_);
			else if( "asia" == region )
				ret = tickC_dir_ + "\\" + region + "\\binHist\\" + mto::code(market_);
		}
	}

	return ret;
}

void BinReuterBase::set_group_1()
{
	if( "EA" == market_ )
		group_ = 1;
	else if( "AS" == market_ )
		group_ = 2;
	else if( "EB" == market_ )
		group_ = 3;
	else if( "EC" == market_ )
		group_ = 4;
	else if( "EF" == market_ )
		group_ = 5;
	else if( "EY" == market_ )
		group_ = 6;
	else if( "AH" == market_ )
		group_ = 7;
	else if( "AQ" == market_ )
		group_ = 8;
	else if( "AK" == market_ )
		group_ = 9;
	else if( "EI" == market_ )
		group_ = 10;
	else if( "ED" == market_ )
		group_ = 11;
	else if( "EM" == market_ )
		group_ = 12;
	else if( "EO" == market_ )
		group_ = 13;
	else if( "EP" == market_ )
		group_ = 14;
	else if( "AG" == market_ )
		group_ = 15;
	else if( "EW" == market_ )
		group_ = 16;
	else if( "EZ" == market_ )
		group_ = 17;
	else if( "AT" == market_ )
		group_ = 18;
	else if( "EX" == market_ )
		group_ = 19;
	return;
}

void BinReuterBase::set_future_base()
{
	if( "EA" == market_ )
		future_base_ = "AEX";
	else if( "EB" == market_ )
		future_base_ = "BFX";
	else if( "EI" == market_ )
		future_base_ = "PSI20";
	else if( "EP" == market_ )
		future_base_ = "FCE";
	else if( "EF" == market_ )
		future_base_ = "FDX";
	else if( "EL" == market_ )
		future_base_ = "FFI";
	else if( "ED" == market_ )
		future_base_ = "MFXI";
	else if( "EM" == market_ )
		future_base_ = "IFS";
	else if( "EZ" == market_ )
		future_base_ = "FSMI";
	else if( "EO" == market_ )
		future_base_ = "OBX";
	else if( "EC" == market_ )
		future_base_ = "OMXC20";
	else if( "EW" == market_ )
		future_base_ = "OMXS30";
	else if( "EY" == market_ )
		future_base_ = "OMXH25";
	else if( "E5" == market_ )
		future_base_ = "STXX";
	else if( "AT" == market_ )
		future_base_ = "JNI";
	else if( "AS" == market_ )
		future_base_ = "YAP";
	else if( "AH" == market_ )
		future_base_ = "HSI";
	else if( "AK" == market_ )
		future_base_ = "KS";
	else if( "AG" == market_ )
		future_base_ = "SSG";
	else if( "AW" == market_ )
		future_base_ = "TX";
	future_base_size_ = future_base_.size();
	return;
}

unsigned BinReuterBase::get_idate( string& s )
{
	if( s.size() != 11 )
		return 0;

	vector<string> ddMMMyyyy = split(s, '-');
	int yyyy = atoi( ddMMMyyyy[2].c_str() );
	int mm = MMMtomm(ddMMMyyyy[1]);
	int dd = atoi( ddMMMyyyy[0].c_str() );

	unsigned idate = 10000*yyyy + 100*mm + dd;
	return idate;
}

int BinReuterBase::get_msecs( int idate, string& s )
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

	if ( "SS" == market_ ) // need to shift Sao Paulo one hour earlier in Feb-March period
	{
		const int ONEHOUR = 60*60*1000;
		if ( (idate_ >= 20090216 && idate_ <=20090306) || (idate_ >= 20100222 && idate_ <= 20100312) )
			msecs -= ONEHOUR;
	}

	return msecs;
}

vector<string> BinReuterBase::splitN_Reuter( const string& s, const char d )
{
   int pos = -1;
	vector<int> positions(1,pos);
	while( 1 )
	{
		pos = s.find(d, pos+1);
		if( pos != string::npos )
			positions.push_back(pos);
		else
		{
			positions.push_back(s.size());
			break;
		}
	}

	vector<string> ret;
	for( int i=0; i<positions.size()-1; ++i )
	{
		int len = positions[i+1]-positions[i]-1;
		// comment out the following line to add a null string if the line ends with a delimiter
		// if( !( i == positions.size()- 2 && len == 0 ) ) 
		ret.push_back( s.substr( positions[i]+1, len ) );
	}
	return ret;
}