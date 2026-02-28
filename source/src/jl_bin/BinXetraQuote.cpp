#include <jl_bin/BinXetraQuote.h>
#include "optionlibs/TickData.h"
#include <jl_bin/tickDataUtil.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
#include <set>
#include <algorithm>
#include <iterator>
#include <vector>
using namespace std;

BinXetraQuote::BinXetraQuote()
:date_min_(1),
date_max_(31)
{}

BinXetraQuote::~BinXetraQuote()
{}

void BinXetraQuote::limit_dates( int dmin, int dmax )
{
	date_min_ = dmin;
	date_max_ = dmax;
	return;
}

void BinXetraQuote::make_bin()
{
	map<int, map<string, vector<QuoteInfo> > > m_date_isin_vquote;
	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		string filename = *it;

		const unsigned char bidEx = exCode_;
		const unsigned char askEx = exCode_;

		// Write quote binary
		string input_path = input_dir_ + filename;
		ifstream infile( input_path.c_str() );
		if( infile.is_open() )
		{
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

				//split_line_ = Alg::string_split_keep_null(line,';');
				split_line_ = splitN(line,';');
				int line_size = split_line_.size();
				if( 8 == line_size )
				{
					string isin = split_line_[1];
					if( isin.size() == 12 )
					{
						string type = get_type();
						int msecs = get_msecs();
						if( "B" == type || "A" == type )
						{
							int idate = get_idate();
							if( idate % 100 >= date_min_ && idate % 100 <= date_max_ )
							{
								int qty = get_qty();
								double prc = get_prc();

								QuoteInfo quote;
								quote.msecs = msecs;
								quote.bidEx = bidEx;
								quote.askEx = askEx;
								if( "B" == type )
								{
									quote.bid = prc;
									quote.bidSize = qty;
									quote.ask = 0;
									quote.askSize = 0;
								}
								else if( "A" == type )
								{
									quote.bid = 0;
									quote.bidSize = 0;
									quote.ask = prc;
									quote.askSize = qty;
								}

								m_date_isin_vquote[idate][isin].push_back(quote);
							}
						}
					}
				}
			} // while !eof
			infile.close();


		} // if file is open
	} // for each file (or month)

	write_binary( m_date_isin_vquote );

	return;
}

void BinXetraQuote::write_binary( map<int, map<string, vector<QuoteInfo> > >& m )
{
	map<int, map<string, vector<QuoteInfo> > >::iterator it_date;
	for( it_date = m.begin(); it_date != m.end(); ++it_date )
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

				double lastBidQty = 0;
				double lastBidPrc = 0;
				double lastAskQty = 0;
				double lastAskPrc = 0;

				QuoteInfo last_quote;
				vector<QuoteInfo>::iterator itq;
				for( itq = it_isin->second.begin(); itq != it_isin->second.end(); ++itq )
				{
					++nquote_total;
					QuoteInfo q = *itq;

					if( 0 == q.bid && 0 == q.bidSize )
					{
						q.bid = lastBidPrc;
						q.bidSize = lastBidQty;
						lastAskPrc = q.ask;
						lastAskQty = q.askSize;
					}
					else if( 0 == q.ask && 0 == q.askSize )
					{
						q.ask = lastAskPrc;
						q.askSize = lastAskQty;
						lastBidPrc = q.bid;
						lastBidQty = q.bidSize;
					}

					if( 0 == q.ask )
						q.ask = 10000000;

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

					/*
					if( q.msecs >= msecOpen_ && q.msecs <= msecClose_ )
					{
						++nquote_intraday;

						if( q.ask == q.bid )
							++nquote_zerosprd;
						if( q.ask < q.bid )
							++nquote_inverted;
						if( q.ask > q.bid )
							++nquote_valid;

						tSto.Insert(it_isin->first.c_str(), q);
					}
					*/
				}
				tSto.Insert(it_isin->first.c_str(), last_quote);
			}
			it_date->second.erase( it_isin++ );
		}

		//ofstream ofs( ("summary_xetra_quote_" + Alg::itos(idate) + ".txt").c_str() );
		ofstream ofs( ("summary_xetra_quote_" + itos(idate) + ".txt").c_str() );
		ofs << " total " << nquote_total << endl;
		ofs << " intraday " << nquote_intraday << endl;
		ofs << " inverted " << nquote_inverted << endl;
		ofs << " zerosprd " << nquote_zerosprd << endl;
		ofs << " valid " << nquote_valid << endl;
		ofs << " #isin " << nisins << endl;
		ofs << " #isin (#quotes > 10) " << nisins10 << endl;

		tSto.WriteBIN(idate, output_dir_.c_str(), true);
	}

	return;
}

int BinXetraQuote::get_msecs()
{
	int msecs = 0;
	int hh = atoi( split_line_[3].substr(11,2).c_str() ); // CET
	int mm = atoi( split_line_[3].substr(14,2).c_str() );
	int ss = atoi( split_line_[3].substr(17,2).c_str() );
	int hsec = atoi( split_line_[4].c_str() );
	msecs = (hh-1)*60*60*1000 + mm*60*1000 + ss*1000 + hsec*10; // return GMT
	return msecs;
}

int BinXetraQuote::get_idate()
{
	string& s = split_line_[3];
	int idate = atoi( (s.substr(0,4) + s.substr(5,2) + s.substr(8,2)).c_str() );
	return idate;
}

int BinXetraQuote::get_qty()
{
	int qty = atoi( split_line_[6].c_str() );
	return qty;
}

double BinXetraQuote::get_prc()
{
	double prc = atof( split_line_[5].c_str() );
	return prc;
}

string BinXetraQuote::get_type()
{
	string type = split_line_[7];
	return type;
}