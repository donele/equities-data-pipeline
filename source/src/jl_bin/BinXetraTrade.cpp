#include <jl_bin/BinXetraTrade.h>
#include "optionlibs/TickData.h"
#include <jl_bin/tickDataUtil.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
using namespace std;

BinXetraTrade::BinXetraTrade()
{}

BinXetraTrade::~BinXetraTrade()
{}

void BinXetraTrade::make_bin()
{
	map<int, map<string, vector<TradeInfo> > > m_date_isin_vtrade;
	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		string filename = *it;

		// Write trade binary
		string input_path = input_dir_ + filename;
		ifstream infile( input_path.c_str() );
		if( infile.is_open() )
		{
			TradeInfo trade;

			cout << " reading file " << filename << endl;
			int idate = 0;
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

				//split_line_ = Alg::string_split_keep_null(line,';');
				split_line_ = splitN(line,';');
				int line_size = split_line_.size();
				if( 10 == line_size )
				{
					string isin = split_line_[5];
					if( isin.size() == 12 )
					{
						string type = get_type();
						int msecs = get_msecs();
						string exchange = get_exchange();
						if( "" == type && msecs >= msecOpen_ && msecs <= msecClose_ && "EDE" == exchange )
						{
							int idate = get_idate();
							int qty = get_qty();
							double prc = get_prc();

							if( qty > 0 )
							{
								trade.msecs = msecs;
								trade.qty = qty;
								trade.price = prc;
								trade.flags = 0;

								m_date_isin_vtrade[idate][isin].push_back(trade);
							}
						}
					}
				}
			} // while !eof
			infile.close();
		} // if file is open
	} // for each file (or month)

	write_binary( m_date_isin_vtrade );

	return;
}

void BinXetraTrade::write_binary( map<int, map<string, vector<TradeInfo> > >& m )
{
	map<int, map<string, vector<TradeInfo> > >::iterator it_date;
	for( it_date = m.begin(); it_date != m.end(); ++it_date )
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

		//ofstream ofs( ("summary_xetra_trade_" + Alg::itos(idate) + ".txt").c_str() );
		ofstream ofs( ("summary_xetra_trade_" + itos(idate) + ".txt").c_str() );
		ofs << " total " << ntrade_total << endl;
		ofs << " #isin " << nisins << endl;

		tSto.WriteBIN(idate, output_dir_.c_str(), true);
	}
	return;
}

int BinXetraTrade::get_msecs()
{
	int msecs = 0;
	int hh = atoi( split_line_[2].substr(11,2).c_str() ); // CET
	int mm = atoi( split_line_[2].substr(14,2).c_str() );
	int ss = atoi( split_line_[2].substr(17,2).c_str() );
	int hsec = atoi( split_line_[3].c_str() );
	msecs = (hh-1)*60*60*1000 + mm*60*1000 + ss*1000 + hsec*10; // return GMT
	return msecs;
}

int BinXetraTrade::get_idate()
{
	string& s = split_line_[2];
	int idate = atoi( (s.substr(0,4) + s.substr(5,2) + s.substr(8,2)).c_str() );
	return idate;
}

int BinXetraTrade::get_qty()
{
	int qty = atoi( split_line_[9].c_str() );
	return qty;
}

double BinXetraTrade::get_prc()
{
	double prc = atof( split_line_[7].c_str() );
	return prc;
}

string BinXetraTrade::get_type()
{
	string type = split_line_[8];
	return type;
}

string BinXetraTrade::get_exchange()
{
	string exchange = split_line_[0];
	return exchange;
}