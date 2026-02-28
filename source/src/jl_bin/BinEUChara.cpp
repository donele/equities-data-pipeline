#include <jl_bin/BinEUChara.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <algorithm>
using namespace std;

BinEUChara::BinEUChara()
:yyyymm_(0)
{}

BinEUChara::~BinEUChara()
{}

void BinEUChara::make_bin()
{
	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		string filename = *it;
		if( !set_market(filename) )
			break;

		// Read trade file
		string input_path = input_dir_ + filename;
		ifstream infile( input_path.c_str() );
		if( infile.is_open() )
		{
			map<int, map<string, string> > m_date_isin_currency;

			cout << " reading file " << filename << endl;
			int nlines = 0;
			double power = 0;
			while( !infile.eof() )
			{
				string line;
				getline(infile, line);
				if( ++nlines == pow(2.0,power) )
				{
					cout << " reading line #" << nlines << endl;
					++power;
				}

				split_line_ = splitN(line,';');
				int line_size = split_line_.size();
				if( 22 == line_size )
				{
					string isin = split_line_[1];
					string type = get_type();
					string category = split_line_[4];
					int cross_ind = get_cross();
					if( isin.size() == 12 && "1" == type && 0 == cross_ind && "Share" == category )
					{
						string curr = get_currency();
						int idate = get_idate();
						m_date_isin_currency[idate][isin] = curr;
					}
				}
			} // while !eof
			infile.close();

			map<int, map<string, string> >::iterator it_date;
			for( it_date = m_date_isin_currency.begin(); it_date != m_date_isin_currency.end(); ++it_date )
			{
				int idate = it_date->first;

				vector<vector<string> > vvII;
				string cmdII = (string)"SELECT isin "
					+ " FROM stockCharacteristics "
					+ " WHERE idate = " + itos(idate)
					+ " and market = " + quoteN(mto::code(market_));
				GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdII, &vvII);

				set<string> isins;
				if( !vvII.empty() )
				{
					for( vector<vector<string> >::iterator it = vvII.begin(); it != vvII.end(); ++it )
						isins.insert( trim((*it)[0]) );
				}

				map<string, string>::iterator it_isin;
				for( it_isin = it_date->second.begin(); it_isin != it_date->second.end(); ++it_isin )
				{
					string isin = it_isin->first;
					string curr = it_isin->second;

					if( isins.count(isin) )
					{
						string cmd = (string)"update stockCharacteristics "
							+ " set currency = '" + curr + "' "
							+ " where isin = '" + isin + "'"
							+ " and idate = " + itos(idate)
							+ " and market = " + quoteN(mto::code(market_));
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
					}
				}
			}
		} // if file is open
	} // for each file (or month)

	return;
}

int BinEUChara::get_idate()
{
	string& s = split_line_[12];
	int idate = atoi( (s.substr(0,4) + s.substr(5,2) + s.substr(8,2)).c_str() );
	return idate;
}

string BinEUChara::get_type()
{
	string type = split_line_[11];
	return type;
}

int BinEUChara::get_cross()
{
	int cross = atoi( split_line_[18].c_str() );
	return cross;
}

string BinEUChara::get_currency()
{
	string currency = split_line_[7];
	return currency;
}

void BinEUChara::set_yyyymm(int yyyymm)
{
	yyyymm_ = yyyymm;
	return;
}
