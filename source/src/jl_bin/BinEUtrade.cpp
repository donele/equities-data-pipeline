#include <jl_bin/BinEUtrade.h>
#include "optionlibs/TickData.h"
#include <jl_bin/tickDataUtil.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <string>
#include <map>
#include <algorithm>
using namespace std;

BinEUtrade::BinEUtrade()
{}

BinEUtrade::~BinEUtrade()
{}

void BinEUtrade::make_bin()
{
	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		string filename = *it;
		if( !set_market(filename) )
			break;

		// Write trade binary
		string input_path = input_dir_ + filename;
		ifstream infile( input_path.c_str() );
		if( infile.is_open() )
		{
			TradeInfo trade;
			map<int, map<string, vector<TradeInfo> > > m_date_isin_vtrade;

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
				if( 22 == line_size || 18 == line_size )
				{
					string isin = split_line_[1];
					string type = get_type();
					string category = split_line_[4];
					int cross_ind = 1;
					if( 22 == line_size )
						cross_ind = atoi( split_line_[18].c_str() );
					else if( 18 == line_size )
						cross_ind = atoi( split_line_[14].c_str() );

					if( isin.size() == 12 && "1" == type && 0 == cross_ind && "Share" == category )
					{
						int qty = 0;
						double prc = 0;
						if( 22 == line_size )
						{
							qty = atoi( split_line_[20].c_str() );
							prc = atof( split_line_[19].c_str() );
						}
						else if( 18 == line_size )
						{
							qty = atoi( split_line_[16].c_str() );
							prc = atof( split_line_[15].c_str() );
						}

						int msecs = get_msecs();
						if( msecs >= msecOpen_ && msecs <= msecClose_ )
						{
							int idate = get_idate();

							TradeInfo trade;
							trade.msecs = msecs;
							trade.qty = qty;
							trade.price = prc;
							trade.flags = 0;

							m_date_isin_vtrade[idate][isin].push_back(trade);
						}
					}
				}
			} // while !eof
			infile.close();

			map<int, map<string, vector<TradeInfo> > >::iterator it_date;
			for( it_date = m_date_isin_vtrade.begin(); it_date != m_date_isin_vtrade.end(); ++it_date )
			{
				int ntrade_total = 0;
				int nisins = it_date->second.size();

				int idate = it_date->first;
				TickStorage<TradeInfo> tSto;
				map<string, vector<TradeInfo> >::iterator it_isin;
				for( it_isin = it_date->second.begin(); it_isin != it_date->second.end(); )
				{
					stable_sort(it_isin->second.begin(), it_isin->second.end(), TradeMsecLess());
					vector<TradeInfo>::iterator itq;
					for( itq = it_isin->second.begin(); itq != it_isin->second.end(); ++itq )
					{
						++ntrade_total;
						tSto.Insert(it_isin->first.c_str(), *itq);
					}
					it_date->second.erase( it_isin++ );
				}

				ofstream ofs( ("summary_eu_" + market_ + "_trade_" + itos(idate) + ".txt").c_str() );
				ofs << " total " << ntrade_total << endl;
				ofs << " #isin " << nisins << endl;

				tSto.WriteBIN(idate, (output_dir_ + "\\" + mto::code(market_)).c_str(), true);
			}
		} // if file is open
	} // for each file (or month)

	return;
}

int BinEUtrade::get_msecs()
{
	vector<string> v = split(split_line_[13], ':');
	int hh = atoi( v[0].c_str() ); // CET
	int mm = atoi( v[1].c_str() );
	int ss = atoi( v[2].c_str() );
	int msecs = (hh-1)*60*60*1000 + mm*60*1000 + ss*1000; // return GMT
	return msecs;
}

int BinEUtrade::get_idate()
{
	string& s = split_line_[12];
	int idate = atoi( (s.substr(0,4) + s.substr(5,2) + s.substr(8,2)).c_str() );
	return idate;
}

int BinEUtrade::get_qty()
{
	int qty = atoi( split_line_[20].c_str() );
	return qty;
}

double BinEUtrade::get_prc()
{
	double prc = atof( split_line_[19].c_str() );
	return prc;
}

string BinEUtrade::get_type()
{
	string type = split_line_[11];
	return type;
}

int BinEUtrade::get_cross()
{
	int cross = atoi( split_line_[18].c_str() );
	return cross;
}