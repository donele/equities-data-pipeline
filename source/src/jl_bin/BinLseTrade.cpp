#include <jl_bin/BinLseTrade.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <map>
#include <iterator>
#include <ostream>
#include <algorithm>
#include <limits.h>
using namespace std;
using namespace lseBook;

BinLseTrade::BinLseTrade()
:yyyymm_(0),
mo_(0),
iDiv_(1),
nDiv_(1),
iMin_(0),
iMax_(9),
msecOpen_(8*60*60*1000 + 1*60*1000),
msecClose_(16*60*60*1000 + 30*60*1000),
verbose_(false),
exCode_('L'),
input_dir_(""),
output_dir_("")
//trfile_("")
{}

BinLseTrade::~BinLseTrade()
{}

void BinLseTrade::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void BinLseTrade::set_output_dir( string odir )
{
	output_dir_ = odir;
	return;
}

void BinLseTrade::set_yyyymm( int yyyymm )
{
	yyyymm_ = yyyymm;
	mo_ = yyyymm%100;
	return;
}

void BinLseTrade::set_div( int i, int n )
{
	iDiv_ = i;
	nDiv_ = n;
	int interval = ceil(10.0/(double)n);
	iMin_ = min(0 + (i-1)*interval, 9);
	iMax_ = min(0 + (i)*interval - 1, 9);
	return;
}

void BinLseTrade::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinLseTrade::set_file( string trfile )
{
	//trfile_ = trfile;
	infiles_.push_back(trfile);
	return;
}

void BinLseTrade::add_file( string trfile )
{
	infiles_.push_back(trfile);
	return;
}

void BinLseTrade::make_bin()
{
	read_input();
	write_bin();
	return;
}

void BinLseTrade::read_input()
{
	int nlines = 0;
	double power = 0;
	for( vector<string>::iterator it = infiles_.begin(); it != infiles_.end(); ++it )
	{
		string inpath = input_dir_ + (*it);
		ifstream ifs( inpath.c_str() );

	//string inpath = input_dir_ + trfile_;
	//ifstream ifs( inpath.c_str() );
		if( ifs.is_open() )
		{
			while( !ifs.eof() )
			{
				string line;
				vector<string> split_line;
				getline(ifs, line);
				if( ++nlines == pow(2.0,power) )
				{
					cout << " reading line #" << nlines << endl;
					++power;
				}
				//split_line = Alg::string_split_keep_null(line,',');
				split_line = splitN(line,',');
				int line_size = split_line.size();
				if( 17 == line_size )
					fill_tradeReport( split_line );
			}
			ifs.close();
		}
	}

	for( map<string, Vtre>::iterator it = mtre_.begin(); it != mtre_.end(); ++it )
	{
		sort(it->second.begin(), it->second.end(), TradeReportEntryLess());
		if( verbose_ )
		{
			string ticker = it->first;
			char filename[100];
			sprintf( filename, "trade_%s_%d.txt", ticker.c_str(), yyyymm_ );
			ofstream ofs( filename );
			copy(it->second.begin(), it->second.end(), ostream_iterator<TradeReportEntry>(ofs,"\n"));
		}
	}

	return;
}

void BinLseTrade::write_bin()
{
	// day loop.
	for( set<int>::iterator it_dates = dates_.begin(); it_dates != dates_.end(); ++it_dates )
	{
		int date = *it_dates;
		int yyyymm = date/100;
		bool previous_month = false;
		if( yyyymm < yyyymm_ ) // Data from previous months?
			previous_month = true;
		else if( yyyymm > yyyymm_ )
		{
			cerr << " ERROR: Date " << yyyymm << "xx is invalid " << endl;
			exit(1);
		}
		TickStorage<TradeInfo> tst; // TickStorage for today

		// ticker loop.
		for( map<string, Vtre>::iterator it_ticker = mtre_.begin(); it_ticker != mtre_.end(); ++it_ticker )
		{
			//string ticker9 = it_ticker->first;
			//if( ticker9.empty() )
			//	return;
			//Vtre& vtreAll = mtre_[ticker9];

			string ticker = it_ticker->first;
			if( ticker.empty() )
				return;
			Vtre& vtreAll = mtre_[ticker];

			TickSeries<TradeInfo> tsTrade;

			// Locate today's orders.
			VtreIter vtreBegin = vtreAll.begin();
			VtreIter vtreEnd = vtreAll.end();
			//VtreIterPair p = equal_range( vtreBegin, vtreEnd, date, TradeReportEntryDateLess() );
			VtreIterPair p = find_equal_range( vtreBegin, vtreEnd, date );

			// Process today's orders.
			for( VtreIter treIt = p.first; treIt != p.second; ++treIt )
			{
				TradeReportEntry tre = *treIt;
				TradeInfo trade;
				trade.flags = 0;
				trade.msecs = tre.msecs;
				trade.qty = tre.volume;
				trade.price = tre.price;

				if( !previous_month )
					tsTrade.Write( trade );
			}

			// Remove today's orders and save memory.
			vtreAll.erase(p.first, p.second);
			Vtre(vtreAll.begin(), vtreAll.end()).swap(vtreAll);

			// Done for the day for the ticker.
			if( !previous_month )
				tst.Import( ticker, tsTrade );
		}

		if( !previous_month )
		{
			char output_dir[100];
			sprintf( output_dir, "%s_%d", output_dir_.c_str(), iDiv_ );
			tst.WriteBIN( date, output_dir, true );

			if( verbose_ ) // readback
			{
				/*
				TickAccess<OrderData> taBack( output_dir );
				vector<string> names;
				taBack.GetNames(date, &names);

				for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
				{
					OrderData order;
					TickSeries<OrderData> tsBack;

					string symbol = *it;
					char filename[100];
					sprintf( filename, "readback_%s_%d.txt", symbol.c_str(), date );
					ofstream ofs( filename );

					taBack.GetTickSeries( symbol.c_str(), date, &tsBack );
					int nTicks = tsBack.NTicks();
					tsBack.StartRead();
					for( int u=0; u<nTicks; ++u )
					{
						tsBack.Read(&order);
						ofs << order << endl;
					}
				}*/
			}
		}
		tst.Clear();
	} // days loop

	return;
}

void BinLseTrade::fill_tradeReport( vector<string>& v )
{
	//string ticker9 = v[1].substr(2,9);
	string& ticker = v[1];
	string& cur = v[4];
	string& tradeType = v[11];
	string& segm = v[2];
	if( !ticker.empty() && selected(ticker) && tradeType == "AT" && cur != "JPY" &&
		segm_is_domestic(segm) )
	{
		int msecs = get_msecs( v[9] );
		if( msecs > msecOpen_ && msecs < msecClose_ )
		{
			int idate = get_idate( v[8] );
			int msgNum = atoi( v[0].c_str() );
			double price = atof( v[6].c_str() );
			int volume = atoi( v[7].c_str() );

			TradeReportEntry tre(idate, msecs, msgNum, price, volume);
			mtre_[ticker].push_back(tre);
			dates_.insert(idate);
		}
	}

	return;
}

bool BinLseTrade::selected( string& ticker )
{
	int last_digit = atoi(ticker.substr(11,1).c_str());
	return last_digit >= iMin_ && last_digit <= iMax_;
}

unsigned BinLseTrade::get_idate( string& s )
{
	if( s.size() != 8 )
		return 0;

	unsigned idate = 10000*atoi( s.substr(4,4).c_str() ) + 100*atoi( s.substr(2,2).c_str() ) + atoi( s.substr(0,2).c_str() );
	return idate;
}

unsigned BinLseTrade::get_msecs( string& s )
{
	//vector<string> hhmmss = Alg::string_split( s, ':' );
	vector<string> hhmmss = split( s, ':' );
	if( hhmmss.size() != 3 )
		return 0;

	unsigned msecs = atoi( hhmmss[0].c_str() )*60*60*1000
		+ atoi( hhmmss[1].c_str() )*60*1000
		+ atoi( hhmmss[2].c_str() )*1000;

	return msecs;
}

VtreIterPair BinLseTrade::find_equal_range( VtreIter vtreBegin, VtreIter vtreEnd, int date )
{
	VtreIterPair p(vtreEnd, vtreEnd);

	for( VtreIter it = vtreBegin; it != vtreEnd; ++it )
	{
		TradeReportEntry& tre = *it;
		if( tre.idate == date )
		{
			p.first = it;
			break;
		}
	}
	for( VtreIter it = p.first; it != vtreEnd; ++it )
	{
		TradeReportEntry& tre = *it;
		if( tre.idate != date )
		{
			p.second = it;
			break;
		}
	}

	return p;
}

bool BinLseTrade::segm_is_domestic( string& segm )
{
	return "SET1" == segm || "SET2" == segm || "SET3" == segm || "ETFS" == segm
		|| "AMSM" == segm || "SSMM" == segm || "SSMU" == segm || "STMM" == segm;
}