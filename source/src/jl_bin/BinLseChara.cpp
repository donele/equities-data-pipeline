#include <jl_bin/BinLseChara.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <jl_bin/lseBook.h>
#include <map>
#include <set>
#include <iterator>
#include <ostream>
#include <algorithm>
#include <limits.h>
using namespace std;
using namespace lseBook;

BinLseChara::BinLseChara()
:yyyymm_(0),
mo_(0),
nlines_max_( (int)INT_MAX ),
rewrite_(false),
market_("EL"),
input_dir_("")
{}

BinLseChara::~BinLseChara()
{}

void BinLseChara::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void BinLseChara::set_yyyymm( int yyyymm )
{
	yyyymm_ = yyyymm;
	mo_ = yyyymm%100;
	return;
}

void BinLseChara::set_rewrite( bool tf )
{
	rewrite_ = tf;
	return;
}

void BinLseChara::set_file( string odfile )
{
	infiles_.push_back(odfile);
	return;
}

void BinLseChara::add_file( string file )
{
	infiles_.push_back(file);
	return;
}

void BinLseChara::set_nlines( int n )
{
	nlines_max_ = n;
	return;
}

void BinLseChara::write_db()
{
	read_order_detail();
	write_chara();
	return;
}

void BinLseChara::read_order_detail()
{
	for( vector<string>::iterator it = infiles_.begin(); it != infiles_.end(); ++it )
	{
		int nlines = 0;
		double power = 0;
		string inpath = input_dir_ + *it;
		ifstream ifs( inpath.c_str() );
		if( ifs.is_open() )
		{
			while( !ifs.eof() )
			{
				string line;
				getline(ifs, line);
				if( ++nlines > nlines_max_ )
					break;
				if( nlines == pow(2.0,power) )
				{
					cout << " reading line #" << nlines << endl;
					++power;
				}
				vector<string> split_line = splitN(line,',');
				int line_size = split_line.size();
				if( 17 == line_size )
					fill_map( split_line );
			}
			ifs.close();
		}
	}

	return;
}

void BinLseChara::write_chara()
{
	// day loop.
	map<int, map<string, struct lseCSS> >::iterator it;
	for( it = m_.begin(); it != m_.end(); ++it )
	{
		int date = it->first;
		string sdate = itos(date);
		int yyyymm = date/100;
		bool previous_month = false;
		if( yyyymm < yyyymm_ ) // Data from previous months?
			previous_month = true;
		else if( yyyymm > yyyymm_ )
		{
			cerr << " ERROR: Date " << yyyymm << "xx is invalid " << endl;
			exit(1);
		}

		if( !previous_month )
		{
			set<string> sIsin;
			if( rewrite_ )
			{
				// delete entries
				string cmdDel = (string)"delete stockCharacteristics "
					+ " where idate = " + itos( date )
					+ " and market = 'L'";
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmdDel.c_str());
			}
			else // get the list of existing isins on the day
			{
				vector<vector<string> > vvII;
				string cmdII = (string)"SELECT isin "
					+ " FROM stockCharacteristics "
					+ " WHERE idate = " + sdate
					+ " and market = 'L'";
				GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdII, &vvII);
				if( !vvII.empty() )
				{
					for( vector<vector<string> >::iterator it = vvII.begin(); it != vvII.end(); ++it )
						sIsin.insert( trim((*it)[0]) );
				}
			}

			// ticker loop.
			map<string, struct lseCSS>& m = it->second;
			map<string, struct lseCSS>::iterator itcss;
			for( itcss = m.begin(); itcss != m.end(); ++itcss )
			{
				string isin = itcss->first;
				if( !isin.empty() )
				{
					string curr = itcss->second.curr;
					string segm = itcss->second.segm;
					string sect = itcss->second.sect;

					// SQL command
					if( rewrite_ ) // create entry
					{
						string cmd = (string)"insert into stockCharacteristics "
							+ " (idate, isin, symbol, currency, segment, sector, market) "
							+ " values ("
							+ "'" + sdate + "', "
							+ "'" + isin + "', "
							+ "'" + isin + "', "
							+ "'" + curr + "', "
							+ "'" + segm + "', "
							+ "'" + sect + "', "
							+ quoteN(mto::code(market_)) + ")";
						GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
					}
					else // update
					{
						// update
						if( count(sIsin.begin(), sIsin.end(), isin) )
						{
							string cmd = (string)"update stockCharacteristics "
								+ " set currency = '" + curr + "', "
								+ " segment = '" + segm + "', "
								+ " sector = '" + sect + "' "
								+ " market = " + quoteN(mto::code(market_))
								+ " where isin = '" + isin + "'"
								+ " and idate = " + itos(date);
							GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
						}

						// create
						else
						{
							string cmd = (string)"insert into stockCharacteristics "
								+ " (idate, isin, symbol, currency, segment, sector, market) "
								+ " values ("
								+ itos(date) + ", "
								+ "'" + isin + "', "
								+ "'" + isin + "', "
								+ "'" + curr + "', "
								+ "'" + segm + "', "
								+ "'" + sect + "', "
								+ quoteN(mto::code(market_)) + ")";
							GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
						}
					}
				}
			}
		}
	} // days loop

	return;
}

void BinLseChara::fill_map( vector<string>& v )
{
	string& isin = v[3];
	string& cur = v[5];
	string& segm = v[1];
	if( !isin.empty() && cur != "JPY" && segm_is_domestic(segm) )
	{
		int idate = get_idate( v[14] );
		map<string, struct lseCSS>::iterator it = m_[idate].find(isin);
		if( it == m_[idate].end() )
		{
			struct lseCSS lc;
			lc.curr = v[5];
			lc.segm = v[1];
			lc.sect = v[2];

			m_[idate][isin] = lc;
		}
	}

	return;
}

unsigned BinLseChara::get_idate( string& s )
{
	if( s.size() != 8 )
		return 0;

	unsigned idate = 10000*atoi( s.substr(4,4).c_str() ) + 100*atoi( s.substr(2,2).c_str() ) + atoi( s.substr(0,2).c_str() );
	return idate;
}

bool BinLseChara::segm_is_domestic( string& segm )
{
	return "SET1" == segm || "SET2" == segm || "SET3" == segm || "ETFS" == segm
		|| "AMSM" == segm || "SSMM" == segm || "SSMU" == segm || "STMM" == segm;
}