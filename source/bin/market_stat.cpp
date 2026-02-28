#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include "optionlibs/TickData.h"
#include <jl_lib/GODBC.h>
#include <jl_lib/GEX.h>
#include <vector>
#include <string>
#include <fstream>
#include <iterator>
#include <map>
using namespace std;

bool is_holiday(int idate, string m);

int main()
{
	vector<string> locales;

	locales.push_back("EA");
	locales.push_back("EB");
	locales.push_back("EI");
	locales.push_back("EP");
	locales.push_back("EF");
	locales.push_back("EL");

	locales.push_back("ED");
	locales.push_back("EM");
	locales.push_back("EZ");
	locales.push_back("EO");
	locales.push_back("EX");
	locales.push_back("EC");
	locales.push_back("EW");
	locales.push_back("EY");

	locales.push_back("MJ");

	locales.push_back("AT");
	locales.push_back("AH");
	locales.push_back("AS");
	locales.push_back("AK");
	locales.push_back("AQ");
	locales.push_back("AG");
	locales.push_back("AW");

	locales.push_back("CJ");

	locales.push_back("SS");

	vector<string>::iterator locales_begin = locales.begin();
	vector<string>::iterator locales_end = locales.end();

	int i_today = itoday();
	int horizon = 10;
	map<int, vector<string> > date_cities;
	for( int i = 0; i < horizon; ++i )
	{
		QuoteTime today(i_today, 120000, "ET");
		QuoteTime qt = today + RealTime(i);
		int idate = (int)(qt.Date());
		date_cities[idate] = vector<string>();
		for( vector<string>::iterator it = locales_begin; it != locales_end; ++it )
		{
			string m = *it;
			if( is_holiday(idate, m) )
				date_cities[idate].push_back(mto::city(m));
		}
	}
	map<int, vector<string> >::iterator date_cities_begin = date_cities.begin();
	map<int, vector<string> >::iterator date_cities_end = date_cities.end();
	ofstream ofsh("holiday_alert.txt");
	for( map<int, vector<string> >::iterator it = date_cities_begin; it != date_cities_end; ++it )
	{
		if( it->second.size() > 0 )
		{
			ofsh << "[" << it->first << "] ";
			copy(it->second.begin(), it->second.end(), ostream_iterator<string>(ofsh, " "));
		}
	}
	ofsh.close();

	vector<string> markets;

	markets.push_back("EA");
	markets.push_back("EB");
	markets.push_back("EI");
	markets.push_back("EP");
	markets.push_back("EF");
	markets.push_back("EL");

	markets.push_back("ED");
	markets.push_back("EM");
	markets.push_back("EZ");
	markets.push_back("EO");
	markets.push_back("EX");
	markets.push_back("EC");
	markets.push_back("EW");
	markets.push_back("EY");

	markets.push_back("ET");
	markets.push_back("EH");
	markets.push_back("EG");

	markets.push_back("MJ");

	markets.push_back("AT");
	markets.push_back("AH");
	markets.push_back("AS");
	markets.push_back("AK");
	markets.push_back("AQ");
	markets.push_back("AG");
	markets.push_back("AW");

	markets.push_back("CJ");
	markets.push_back("CC");
	markets.push_back("CH");
	markets.push_back("CO");
	markets.push_back("CP");

	markets.push_back("SS");

	ofstream ofs("market_stat.txt");
	for( vector<string>::iterator it = markets.begin(); it != markets.end(); ++it )
	{
		string m = *it;

		// Prepare the data structure.
		map<string, vector<string> > m_sdate_vals;
		Exchange ex(mto::ex(m));
		int i_today = itoday();
		QuoteTime today(i_today, 200000, mto::tz(m));
		int idate = i_today;
		int min_idate = 0;
		for( int ndays = 0; ndays < 10; ++ndays, idate = (int)ex.PrevClose( QuoteTime(idate, 040000, mto::tz(m)) ).Date() )
		{
			min_idate = idate;
			string init = "unknown";
			m_sdate_vals[itos(idate)] = vector<string>(3, "-");
		}

		// tickValid
		{
			string reg = mto::region(m);
			if( mto::isInternational(m) || m == "CJ" )
			{
				string cmd = (string)" select idate, sum(inUniverse) from stockCharacteristics "
					+ " where idate <= " + itos(i_today) + " and idate >= " + itos(min_idate)
					+ mto::andMarketSel(m)
					+ " and tickValid = 1 "
					+ " group by idate order by idate desc ";
				vector<vector<string> > vv;
				GODBC::Instance()->get(mto::hf(m))->ReadTable(cmd, &vv);
				for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
				{
					string sdate = trim( (*it)[0] );
					if( min_idate > atoi( sdate.c_str() ) )
						break;

					if( m_sdate_vals.count(sdate) )
					{
						string nUniv = itos( atoi( (*it)[1].c_str() ) );
						if( nUniv.empty() )
							nUniv = "-";
						m_sdate_vals[sdate][1] = nUniv;
					}
				}
			}
		}

		// inUniverse
		{
			string cmd = (string)" select idate, sum(inUniverse) from stockCharacteristics "
				+ " where idate <= " + itos(i_today) + " and idate >= " + itos(min_idate)
				+ mto::andMarketSel(m)
				+ " group by idate order by idate desc ";
			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(m))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string sdate = trim( (*it)[0] );
				if( min_idate > atoi( sdate.c_str() ) )
					break;

				if( m_sdate_vals.count(sdate) )
				{
					string nUniv = itos( atoi( (*it)[1].c_str() ) );
					if( nUniv.empty() )
						nUniv = "-";
					m_sdate_vals[sdate][2] = nUniv;
				}
			}
		}

		// dataOK, bookOK
		{
			string cmd = (string)" select idate, dataOK, bookDataOK from tickDataOK "
				+ " where idate <= " + itos(i_today)
				+ mto::andMarketSel(m)
				+ " order by idate desc ";
			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(m))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string sdate = trim( (*it)[0] );
				if( min_idate > atoi( sdate.c_str() ) )
					break;

				string dataOK = trim( (*it)[1] );
				//if( dataOK.empty() )
				//	dataOK = "-";
				string bookOK = trim( (*it)[2] );
				//if( bookOK.empty() )
				//	bookOK = "-";

				string val = "-";
				if( !dataOK.empty() && !bookOK.empty() )
				{
					if( dataOK == "1" && bookOK == "1" )
						val = "1";
					else
						val = "0";

					if( m_sdate_vals.count(sdate) )
					{
						m_sdate_vals[sdate][0] = val;
						//m_sdate_vals[sdate][1] = bookOK;
					}
				}
			}
		}

		for( map<string, vector<string> >::reverse_iterator it = m_sdate_vals.rbegin(); it != m_sdate_vals.rend(); ++it )
		{
			string sdate = it->first;
			ofs << m << "\t" << sdate << "\t";
			copy(it->second.begin(), it->second.end(), ostream_iterator<string>(ofs, "\t"));
			ofs << endl;
		}
	}
	ofs.close();

	return 0;
}

bool is_holiday(int idate, string m)
{
	// Check if market opens.
	QuoteTime qt = QuoteTime(idate, 120000, mto::tz(m));
	if( GEX::Instance()->get(m)->OpenRatio(qt) < 0.1 ) // market does not open.
	{
		// Check if idate is weekend.
		int n = 0;
		for( ; n < 4; ++n, qt = qt - RealTime(7) )
		{
			if( GEX::Instance()->get(m)->OpenRatio(qt) > 0.1 ) // not a weekend.
				return true;
		}
	}

	return false; // Market opens on idate or idate is weekend.
}
