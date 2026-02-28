#include <jl_bin/BinLiffeWeb.h>
#include <string>
#include <cstdlib>

using namespace std;

BinLiffeWeb::BinLiffeWeb()
{}

BinLiffeWeb::~BinLiffeWeb()
{}

string BinLiffeWeb::get_type()
{
	string ret = the_line_.substr( the_line_.find(" ",28)+1, 1 );
	return ret;
}

int BinLiffeWeb::get_msecs()
{
	string hh = the_line_.substr( the_line_.find(" ",0)+1, 2 );
	string mm = the_line_.substr( the_line_.find(" ",0)+4, 2 );
	string ss = the_line_.substr( the_line_.find(" ",0)+7, 2 );
	int msecs = atoi(hh.c_str())*60*60*1000 + atoi(mm.c_str())*60*1000 + atoi(ss.c_str())*1000;
	return msecs;
}

int BinLiffeWeb::get_idate()
{
	int pos_1stdash = the_line_.find("-",0);
	string date_yyyy = the_line_.substr( the_line_.find("-",3)+1, 4 );
	string MMM = the_line_.substr( pos_1stdash+1, 3 );
	string date_mm = m_Mmm_MM_[MMM];
	string date_dd = the_line_.substr(0, pos_1stdash);
	if( 1 == pos_1stdash )
		date_dd = (string)"0" + date_dd;
	string date = date_yyyy + date_mm + date_dd;
	int idate = atoi(date.c_str());
	return idate;
}

string BinLiffeWeb::get_ticker()
{
	string expir_yy = the_line_.substr( the_line_.find(" ",19)+7, 2 );
	string expir_mm = m_Mmm_MM_[the_line_.substr( the_line_.find(" ",19)+1, 3 )];
	string ticker = ticker_base_ + expir_yy + expir_mm;
	return ticker;
}

int BinLiffeWeb::get_qty()
{
	int pos_last_space = the_line_.rfind(" ",the_line_.size()-1);
	string sqty = the_line_.substr( pos_last_space+1, the_line_.size()-1-pos_last_space );
	int qty = atoi( sqty.c_str() );
	return qty;
}

double BinLiffeWeb::get_prc()
{
	int pos_last_space = the_line_.rfind(" ",the_line_.size()-1);
	int pos_2ndlast_space = the_line_.rfind(" ",pos_last_space-1);
	string sprc = the_line_.substr( pos_2ndlast_space+1, pos_2ndlast_space-pos_last_space-1 );
	double prc = atof( sprc.c_str() );
	return prc;
}