#include <jl_bin/RIChistory.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <list>
#include <cctype>
using namespace std;

RIChistory::RIChistory(std::string market, int idate)
:last_date_(-1), idate_(idate), market_(market), map_mode_(0) 
{ 
	// RIC <-> sedol
	string exRIC = "";
	if ("AG" == market_ || "AK" == market_ || "AQ" == market_ || "AW" == market_ || "MJ" == market_)
		exRIC = mto::exRIC(market);
	vector<string> vPath = get_paths(market, idate);
	/*
	Format = 4 and 5 are new style mappings: read ticker file for every day. Format 5 has slightly different column
	layout, which is due to download API version being upgraded to V5.6. This upgrade is necessary for data processing of Brazil. 
	*/
	for( vector<string>::iterator it = vPath.begin(); it != vPath.end(); ++it )
	{ 
		string path = *it;
		ifstream ifs(path.c_str());
		if( ifs.is_open() )
		{
			string line;
			int format = 0;
			{
				getline(ifs, line);
				vector<string> splitline = splitN(line, ',');
				int nf = splitline.size();
				if( splitline[0] == "#RIC" && splitline[1] == "Date[G]" && splitline[2] == "Time[G]" && 
					splitline[3] == "GMT Offset" && splitline[4] == "Type" && splitline[5] == "Ticker Symbol")
					format = 4;
				else if( nf > 9 && splitline[0] == "#RIC" )
					format = 1;
				else if( nf > 4 && splitline[0] == "SEDOL" )
					format = 2;
				else if( nf >= 6 && splitline[0] == "#RIC" )
					format = 3; 
				else if(nf = 5 && splitline[1] == "Date[L]" && splitline[2] == "Time[L]")
					format =5;
			}  
     
			if( 1 == format )
			{
				while( !ifs.eof() )
				{
					getline(ifs, line);
					vector<string> splitline = splitN(line, ',');
					string ric = splitline[0];
					string sedol = splitline[3];
					if( sedol.size() == 7 && !ric.empty() && date_valid(idate, splitline[8], splitline[9]) )
					{
						mrs_[ric] = sedol;
						msr_[sedol] = ric;
					}
				}
			}
			//else if( nf > 4 && splitline[0] != "SEDOL" && splitline[3] == exRIC ) // Format 2
			else if( 2 == format )
			{
				while( !ifs.eof() )
				{
					getline(ifs, line);
					vector<string> splitline = splitN(line, ',');
					string ric = splitline[2];
					string sedol = splitline[0];
					if( sedol.size() == 7 && !ric.empty() )
					{
						mrs_[ric] = sedol;
						msr_[sedol] = ric;
					}
				}
			}
			else if( 3 == format )
			{
				while( !ifs.eof() )
				{
					getline(ifs, line);
					vector<string> splitline = splitN(line, ',');
					if( splitline.size() >= 6 )
					{
						string ric = splitline[0];
						string sedol = splitline[3];
						if( sedol.size() == 7 && !ric.empty() && date_valid(idate, splitline[4], splitline[5]) )
						{
					  		mrs_[ric] = sedol;
							msr_[sedol] = ric;
						}
					}
				}
			}   
			else if (4 == format) 
			{
				std::set<std::string> sric;
				std::multimap<std::string, std::pair<int, std::string> > mmrt;
				typedef multimap<std::string, std::pair<int, std::string> >::const_iterator Tmmcit;
				while ( !ifs.eof() )
				{ 
					while(getline(ifs, line) && line != "") // make sure the trailing empty line is excluded
					{
						vector<string> splitline = splitN(line, ',');
						string ric = splitline[0];
						string ticker = splitline[5];            
						int start_date = convert_date(splitline[1]);
						if (ticker_valid(ticker))
						{
							mmrt.insert(make_pair(ric, make_pair(start_date, ticker)));
							sric.insert(ric);
						}
					} // read each line
				} // end of file

				for ( set<string>::const_iterator cit = sric.begin(); cit != sric.end(); ++cit )
				{
					map<int, pair<std::string, std::string> > mDateRicTicker;
					list<int> lDate;
					pair<Tmmcit, Tmmcit> range = mmrt.equal_range(*cit);
					for ( Tmmcit mi = range.first; mi != range.second; ++mi)
					{
						mDateRicTicker.insert(make_pair(mi->second.first, make_pair(mi->first, mi->second.second)));
						lDate.push_back(mi->second.first);
					}
					lDate.sort();
					int date = lDate.front();
					for ( list<int>::const_reverse_iterator crit = lDate.rbegin(); crit != lDate.rend(); ++crit)
					{
						if ( (*crit) <= idate_ )
						{
							date = *crit;
							break;
						}
					}
					mrt_.insert(make_pair(mDateRicTicker[date].first, mDateRicTicker[date].second));
				} // loop over RIC
			} // new mapping
			else if (5 == format)
			{
				std::set<std::string> sric;
				std::multimap<std::string, std::pair<int, std::string> > mmrt;
				typedef multimap<std::string, std::pair<int, std::string> >::const_iterator Tmmcit;
				while ( !ifs.eof() )
				{ 
					while(getline(ifs, line) && line != "") // make sure the trailing empty line is excluded
					{
						vector<string> splitline = splitN(line, ',');
						string ric = splitline[0];
						string ticker = splitline[4];            
						int start_date = convert_date(splitline[1]);
						if (ticker_valid(ticker))
						{
							mmrt.insert(make_pair(ric, make_pair(start_date, ticker)));
							sric.insert(ric);
						}
					} // read each line
				} // end of file

				for ( set<string>::const_iterator cit = sric.begin(); cit != sric.end(); ++cit )
				{
					map<int, pair<std::string, std::string> > mDateRicTicker;
					list<int> lDate;
					pair<Tmmcit, Tmmcit> range = mmrt.equal_range(*cit);
					for ( Tmmcit mi = range.first; mi != range.second; ++mi)
					{
						mDateRicTicker.insert(make_pair(mi->second.first, make_pair(mi->first, mi->second.second)));
						lDate.push_back(mi->second.first);
					}
					lDate.sort();
					int date = lDate.front();
					for ( list<int>::const_reverse_iterator crit = lDate.rbegin(); crit != lDate.rend(); ++crit)
					{
						if ( (*crit) <= idate_ )
						{
							date = *crit;
							break;
						}
					}
					mrt_.insert(make_pair(mDateRicTicker[date].first, mDateRicTicker[date].second));
				} // loop over RIC
			} // for Brazil starting from 2008/10/23
		} // file is open
	} // loop over files
 
	// sedol <-> ticker from stockCharacteristics table
	if( "AT" == market || "AH" == market ||
		( ("AS" == market || "AG" == market || "AK" == market || "AQ" == market || "AW" == market) && idate >= 20080103) ||
		( ("EA" == market || "EB" == market || "EI" == market || "EP" == market || "EF" == market || "EL" == market) && idate >= 20070402 ) ||
		( ("ED" == market || "EM" == market || "EZ" == market || "EO" == market || "EX" == market || "EC" == market || "EW" == market || "EY" == market) && idate >= 20070801 ) ||
		( ("MJ" == market) && idate >= 20070801 )
		)
	{
		//string cmd = (string)" select sedol, symbol from stockCharacteristics "
		//	+ " where market = " + quote(mto::code(market))
		//	+ " and idate = " + itos(idate);
		char cmd[1000];
		sprintf(cmd, "select sedol, symbol from stockCharacteristics "
			" where market = '%s' "
			" and idate = (select max (idate) from stockCharacteristics where market = '%s' and idate <= %d)",
			mto::code(market).c_str(),
			mto::code(market).c_str(),
			idate);

		vector<vector<string> > vv;
		GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string sedol = trim( (*it)[0] );
			string ticker = trim( (*it)[1] );
			if( !sedol.empty() && !ticker.empty() )
			{
				mst_[sedol] = ticker;
				mts_[ticker] = sedol;
			}
		}
	}
	else // ticker = sedol
	{
		for( map<string, string>::iterator it = msr_.begin(); it != msr_.end(); ++it )
		{
			string sedol = it->first;
			if( !sedol.empty() )
			{
				mst_[sedol] = sedol;
				mts_[sedol] = sedol;
			}
		}
	}
}

vector<string> RIChistory::get_paths(string market, int idate)
{
	vector<string> vPath;
	// Singapore should always use the old mapping.
	if( "G" == market || "AG" == market )
	{
		map_mode_ = 0;
		vPath.push_back(tickC_dir_ + "\\" + mto::region_long(market) + "\\RIC\\" + mto::exRIC(market) + "_RICs_20100107.csv");
		//last_date_ = 20100106;
		last_date_ = 21000000;
	}
	else // other markets have old and new mapping  
	{
		// default is to use the new mapping
		map_mode_ = 1;
		string sdate = itos(idate);
		string yyyy = sdate.substr(0,4);
		string mm = sdate.substr(4,2);
		char buf[512];
		//sprintf (buf, "%s\\%s\\Reuters\\%s\\Tickers\\%s\\%s\\%s_Tickers_%s.csv", tickR_dir_, mto::region_long(market), mto::code(market), yyyy, mm, market, sdate);
		vPath.push_back(tickR_dir_ + "\\" + mto::region_long(market) + "\\Reuters\\" + mto::code(market) + "\\Tickers\\" + yyyy + "\\" + 
								mm + "\\" + market + "_Tickers_" + sdate + ".csv");

		if( ("H" == market || "AH" == market) && idate >= 20070301 && idate <= 20071031 )
		{
		  map_mode_ = 0;
			vPath.push_back(tickC_dir_ + "\\asia\\RIC\\HKG_RICs.csv");
		}
		else if( ("H" == market || "AH" == market) && idate >= 20071101 && idate <= 20080230 )
		{
		  map_mode_ = 0;
			vPath.push_back(tickC_dir_ + "\\asia\\RIC\\HKG_RICs_Tranche1.csv");
			vPath.push_back(tickC_dir_ + "\\asia\\RIC\\HKG_RICs_Tranche2.csv");
		}
		else if( ("AK" == market || "AQ" == market) && idate > 20090320 && idate <= 20100228)
		{
		  map_mode_ = 0;
			vPath.push_back(tickC_dir_ + "\\" + mto::region_long(market) + "\\RIC\\" + mto::exRIC(market) + "_RICs_20100107.csv");
			//last_date_ = 20100106;
		  last_date_ = 20100228;
		}
		else if( ("AW" == market || "MJ" == market) && idate <= 20100228)
		{
		  map_mode_ = 0;
			vPath.push_back(tickC_dir_ + "\\" + mto::region_long(market) + "\\RIC\\" + mto::exRIC(market) + "_RICs_20100107.csv");
			last_date_ = 20100106;
		}
	}
	return vPath;
}

bool RIChistory::date_valid(const int idate, const string& s1, const string& s2)
{
	int d1 = convert_date(s1);
	int d2 = convert_date(s2);
	if( idate <= last_date_ || (d1 > 19000000 && d2 < 21000000 && idate >= d1 && idate <= d2) )
		return true;
	return false;
}

bool RIChistory::date_valid(const int idate, const std::string &s)
{
  int d1 = convert_date(s);
  int d2 = d1+5;
  if ( idate <= last_date_ || (d1 > 19000000 && d2 < 21000000 && idate >= d1 && idate <= d2) ) 
    return true;
  return false;
}

int RIChistory::convert_date(const string& s)
{
	vector<string> ss = split(s, '-');
	int yy = atoi( ss[2].c_str() );
	int mm = Mmmtomm( ss[1] );
	if( mm == 0 )
		mm = MMMtomm(ss[1] );
	int dd = atoi( ss[0].c_str() );

	int yyyy = 0;
	if( yy < 40 )
		yyyy = 2000 + yy;
	else if( yy < 100 )
		yyyy = 1900 + yy;
	else if( yy > 1000 )
		yyyy = yy;

	int idate = yyyy * 10000 + mm * 100 + dd;
	return idate;
}

void RIChistory::get_RICs(vector<string>& rics)
{
	rics.clear();
	for( map<string, string>::iterator it = mrs_.begin(); it != mrs_.end(); ++it )
	{
		string ric = it->first;
		if( !ric.empty() )
			rics.push_back(ric);
	}
	return;
}

void RIChistory::get_tickers(vector<string>& tickers)
{
	tickers.clear();
	for( map<string, string>::iterator it = mts_.begin(); it != mts_.end(); ++it )
	{
		string ticker = it->first;
		if( !ticker.empty() )
			tickers.push_back(ticker);
	}
	return;
}

std::string RIChistory::RICToSedol(std::string ric)
{
	map<string, string>::iterator it = mrs_.find(ric);
	if( it != mrs_.end() )
		return it->second;
	return "";
}

std::string RIChistory::SedolToRIC(std::string sedol)
{
	map<string, string>::iterator it = msr_.find(sedol);
	if( it != msr_.end() )
		return it->second;
	return "";
}

std::string RIChistory::SedolToTicker(std::string sedol)
{
	map<string, string>::iterator it = mst_.find(sedol);
	if( it != mst_.end() )
		return it->second;
	return "";
}

std::string RIChistory::TickerToSedol(std::string ticker)
{
	map<string, string>::iterator it = mts_.find(ticker);
	if( it != mts_.end() )
		return it->second;
	return "";
}

std::string RIChistory::RICToTicker(std::string ric)
{
  string ticker = "";
  if (map_mode_ == 0)
  {
	  string sedol = RICToSedol(ric);
	  ticker = SedolToTicker(sedol);
  }
  else if (map_mode_ == 1)
  {
    if ( isECN_EU(market_) )
    {
      ticker = CompositeTicker(ric);
    }
    else 
    {
      if ( idate_ < 20090706 )
        ticker = Ticker(ric);
      else ticker = CompositeTicker(ric);
    }
  }
  return ticker;
}

std::string RIChistory::TickerToRIC(std::string ticker)
{
	string sedol = TickerToSedol(ticker);
	string ric = SedolToRIC(sedol);
	return ric;
}

std::string RIChistory::Ticker(std::string ric)
{
  string ticker = "";
  map<string, string>::iterator it = mrt_.find(ric);
  if ( it != mrt_.end() )
    ticker = it -> second;
  else ticker = "";  
  return ticker;
}

std::string RIChistory::CompositeTicker(std::string ric)
{
  string code = "";
  string ticker = "";
  string comp_ticker = "";
  map<string, string>::iterator it = mrt_.find(ric);
  if ( it != mrt_.end() )
    ticker = it -> second;
  else ticker = "";
  if ( !ticker.empty() )
  {
    if ( isECN_EU(market_) )
    {
      ECNTickerCode(ticker, code);
      if ( code.empty() )
        comp_ticker = "";
      else
        comp_ticker = code + ":" + ticker;
    }
    else 
    {
      code = mto::code(market_);
      comp_ticker = code + ":" + ticker;
    }
  }
  else comp_ticker = "";
  return comp_ticker;
}

int RIChistory::GetMapMode() const
{
  return map_mode_;
}

bool RIChistory::ticker_valid(std::string ticker)
{
  return (ticker.find('_') == string::npos && ticker.find('.') == string::npos);
}

void RIChistory::ECNTickerCode(std::string& ticker, std::string& code)
{
  int pos = -1;
  for (int i = 0; i != ticker.size(); ++i)
  {
    if (islower(ticker[i])) 
    {
      pos = i;
      break;
    }
  }
  if (pos >= 0)
  {
    string lowerletter = "";
    lowerletter = ticker.at(pos);
    ticker = ticker.substr(0, pos);
    if (lowerletter == "a") code = "A";
    else if (lowerletter == "b") code = "B";
    else if (lowerletter == "c") code = "C";
    else if (lowerletter == "d") code = "F";
    else if (lowerletter == "e") code = "D";
    else if (lowerletter == "h") code = "Y";
    else if (lowerletter == "l") code = "L";
    else if (lowerletter == "v") code = "L";
    else if (lowerletter == "m") code = "M";
    else if (lowerletter == "o") code = "O";
    else if (lowerletter == "p") code = "P";
    else if (lowerletter == "s") code = "W";
    else if (lowerletter == "u") code = "I";
    else if (lowerletter == "z") 
    {
      if ("ET" == market_)
        code = "X";
      else if ("EG" == market_)
      {
        if ( isEXticker(ticker) )
          code = "X";
        else 
          code = "Z";
      }
    }
    else code = "";
  }
  else 
  {
    code = "";
    ticker = "";
  }
}

bool RIChistory::isEXticker(std::string ticker)
{
  if ("ABBN" == ticker || "ADEN" == ticker || "ATLN" == ticker || "BAER" == ticker || "BALN" == ticker ||
      "CFR" == ticker || "CLN" == ticker || "CSGN" == ticker || "GAM" == ticker || "GEBN" ==  ticker ||
      "GIVN" == ticker || "HOLN" == ticker || "KNIN" == ticker || "LOGN" == ticker || "LONN" == ticker ||
      "NESN" == ticker || "NOBN" == ticker || "NOVN" == ticker || "PPHN" == ticker || "ROG" == ticker ||
      "RUKN" == ticker || "SCMN" == ticker || "SGSN" == ticker || "SLHN" == ticker || "SOON" == ticker ||
      "SYNN" == ticker || "SYST" == ticker || "UBSN" == ticker || "UHR" == ticker || "ZURN" == ticker)
        return true;
  else 
    return false;     
}
