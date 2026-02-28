#include <jl_bin/BinEUquote.h>
#include "optionlibs/TickData.h"
#include <jl_bin/tickDataUtil.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <iterator>
using namespace std;

BinEUquote::BinEUquote()
:date_min_(1),
date_max_(31)
{}

BinEUquote::~BinEUquote()
{}

void BinEUquote::limit_dates( int dmin, int dmax )
{
	date_min_ = dmin;
	date_max_ = dmax;
	return;
}

void BinEUquote::make_bin()
{
	map<int, map<string, vector<QuoteInfo> > > m_date_isin_vquote;

	if( !files_.empty() )
		set_market(files_[0]);

	set<string> isins;
	get_isin( isins );

	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		const unsigned char bidEx = exCode_;
		const unsigned char askEx = exCode_;

		// Write quote binary
		string filename = *it;
		string input_path = input_dir_ + filename;
		ifstream infile( input_path.c_str() );
		if( infile.is_open() )
		{
			QuoteInfo quote;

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
				if( 13 == line_size )
				{
					string isin = split_line_[1];
					if( isin.size() == 12 && isins.count(isin) )
					{
						int qty_ask = get_qtyAsk();
						int qty_bid = get_qtyBid();
						double prc_ask = get_prcAsk();
						double prc_bid = get_prcBid();

						if( 0 == prc_ask )
							prc_ask = 10000000;

						int msecs = get_msecs();
						{
							int idate = get_idate();
							if( idate % 100 >= date_min_ && idate % 100 <= date_max_ )
							{
								QuoteInfo quote;
								quote.msecs = msecs;
								quote.bidEx = bidEx;
								quote.bidSize = qty_bid;
								quote.bid = prc_bid;
								quote.ask = prc_ask;
								quote.askSize = qty_ask;
								quote.askEx = askEx;

								m_date_isin_vquote[idate][isin].push_back(quote);
							}
						}
					}
				}
			} // while !eof
			infile.close();
		}
	}

	map<int, map<string, vector<QuoteInfo> > >::iterator it_date;
	for( it_date = m_date_isin_vquote.begin(); it_date != m_date_isin_vquote.end(); ++it_date )
	{
		int nquote_total = 0;
		int nquote_intraday = 0;
		int nquote_inverted = 0;
		int nquote_zerosprd = 0;
		int nquote_valid = 0;
		int nisins = it_date->second.size();
		int nisins10 = 0;
	
		int idate = it_date->first;
		TickStorage<QuoteInfo> tSto;
		map<string, vector<QuoteInfo> >::iterator it_isin;
		for( it_isin = it_date->second.begin(); it_isin != it_date->second.end(); )
		{
			if( it_isin->second.size() > 10 )
			{
				++nisins10;

				stable_sort(it_isin->second.begin(), it_isin->second.end(), QuoteMsecLess());
				QuoteInfo last_quote;
				vector<QuoteInfo>::iterator itq;
				for( itq = it_isin->second.begin(); itq != it_isin->second.end(); ++itq )
				{
					++nquote_total;
					QuoteInfo& q = *itq;
					if( q.msecs > last_quote.msecs && last_quote.msecs >= msecOpen_ && last_quote.msecs <= msecClose_ )
					{
						++nquote_intraday;

						if( last_quote.ask == last_quote.bid )
							++nquote_zerosprd;
						if( last_quote.ask < last_quote.bid )
							++nquote_inverted;
						if( last_quote.ask > last_quote.bid )
							++nquote_valid;

						tSto.Insert(it_isin->first.c_str(), last_quote);
					}
					last_quote = q;
				}
				tSto.Insert(it_isin->first.c_str(), last_quote);
			}
			it_date->second.erase( it_isin++ );
		}

		ofstream ofs( ("summary_eu_" + market_ + "_quote_" + itos(idate) + ".txt").c_str() );
		ofs << " total " << nquote_total << endl;
		ofs << " intraday " << nquote_intraday << endl;
		ofs << " inverted " << nquote_inverted << endl;
		ofs << " zerosprd " << nquote_zerosprd << endl;
		ofs << " valid " << nquote_valid << endl;
		ofs << " #isin " << nisins << endl;
		ofs << " #isin (#quotes > 10) " << nisins10 << endl;

		tSto.WriteBIN(idate, (output_dir_ + "\\" + mto::code(market_)).c_str(), true);
	}

	return;
}

int BinEUquote::get_msecs()
{
	int msecs = 0;
	int hh = atoi( split_line_[5].substr(0,2).c_str() ); // CET
	int mm = atoi( split_line_[5].substr(3,2).c_str() );
	int ss = atoi( split_line_[5].substr(6,2).c_str() );
	msecs = (hh-1)*60*60*1000 + mm*60*1000 + ss*1000; // return GMT
	return msecs;
}

int BinEUquote::get_idate()
{
	string& s = split_line_[4];
	int idate = atoi( (s.substr(0,4) + s.substr(5,2) + s.substr(8,2)).c_str() );
	return idate;
}

int BinEUquote::get_qtyBid()
{
	int qty = atoi( split_line_[9].c_str() );
	return qty;
}

int BinEUquote::get_qtyAsk()
{
	int qty = atoi( split_line_[10].c_str() );
	return qty;
}

double BinEUquote::get_prcBid()
{
	double prc = atof( split_line_[7].c_str() );
	return prc;
}

double BinEUquote::get_prcAsk()
{
	double prc = atof( split_line_[8].c_str() );
	return prc;
}

void BinEUquote::get_isin( set<string>& s )
{
	string exchange = mto::extel(market_);

	vector<vector<string> > vv;
	string cmd = (string)"select Isin from Gprcinfo2 "
		+ " where QuoteCtry = " + quoteN(exchange.substr(0,2))
		+ " and Exchange = " + quoteN(exchange.substr(2,1))
		+ " and ( secType = '10' or secType = '54' or secType = '6C' or secType = '6D' "
		+ " or secType = '31' or secType = '34' )";
	GODBC::Instance()->get("qai")->ReadTable(cmd, &vv);
	if( !vv.empty() )
	{
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string isin = trim( (*it)[0] );
			if( !isin.empty() )
				s.insert( isin );
		}
	}
	return;
}
