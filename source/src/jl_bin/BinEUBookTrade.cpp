#include <jl_bin/BinEUBookTrade.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <map>
#include <iterator>
#include <ostream>
#include <algorithm>
#include <limits.h>
using namespace std;
using namespace euBook;

BinEUBookTrade::BinEUBookTrade()
:yyyymm_(0),
mo_(0),
iDiv_(1),
nDiv_(1),
iMin_(0),
iMax_(9),
msecOpen_(8*60*60*1000 + 1*60*1000),
msecClose_(16*60*60*1000 + 25*60*1000),
verbose_(false),
exCode_(0),
market_(""),
input_dir_(""),
output_dir_(""),
trfile_("")
{}

BinEUBookTrade::BinEUBookTrade(string market)
:yyyymm_(0),
mo_(0),
iDiv_(1),
nDiv_(1),
iMin_(0),
iMax_(9),
msecOpen_(8*60*60*1000 + 1*60*1000),
msecClose_(16*60*60*1000 + 25*60*1000),
verbose_(false),
exCode_(market[0]),
market_(market),
input_dir_(""),
output_dir_(""),
trfile_("")
{}

BinEUBookTrade::~BinEUBookTrade()
{}

void BinEUBookTrade::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void BinEUBookTrade::set_output_dir( string odir )
{
	output_dir_ = odir;
	return;
}

void BinEUBookTrade::set_yyyymm( int yyyymm )
{
	yyyymm_ = yyyymm;
	mo_ = yyyymm%100;
	return;
}

void BinEUBookTrade::set_div( int i, int n )
{
	iDiv_ = i;
	nDiv_ = n;
	int interval = ceil(10.0/(double)n);
	iMin_ = min(0 + (i-1)*interval, 9);
	iMax_ = min(0 + (i)*interval - 1, 9);
	return;
}

void BinEUBookTrade::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinEUBookTrade::set_file( string trfile )
{
	trfile_ = trfile;
	set_market( trfile );
	return;
}

void BinEUBookTrade::make_bin()
{
	read_input();
	write_bin();
	return;
}

void BinEUBookTrade::set_market( string& filename )
{
	string city;
	int pos = filename.find("-");
	if( pos != string::npos )
	{
		if( pos > 8 )
			city = filename.substr(8, pos-8);
	}

	if( !city.empty() )
	{
		if( "Amsterdam" == city )
			exCode_ = 'A';
		else if( "Brussels" == city )
			exCode_ = 'B';
		else if( "Lisbon" == city )
			exCode_ = 'I';
		else if( "Paris" == city )
			exCode_ = 'P';
		else
		{
			cerr << " ERROR: unknown city " << city << endl;
			return;
		}
	}
	else
		return;

	char buf[10];
	sprintf( buf, "E%c", exCode_ );
	market_ = buf;

	return;
}

void BinEUBookTrade::read_input()
{
	int nlines = 0;
	double power = 0;
	string inpath = input_dir_ + trfile_;
	ifstream ifs( inpath.c_str() );
	if( ifs.is_open() )
	{
		cout << " BinEUBookTrade::read_input() Reading file " << inpath << endl;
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
			//split_line = Alg::string_split_keep_null(line,';');
			split_line = splitN(line,';');
			int line_size = split_line.size();
			if( 22 == line_size )
				fill_tradeReport( split_line );
		}
		ifs.close();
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

void BinEUBookTrade::write_bin()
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
			string ticker = it_ticker->first;
			if( ticker.empty() )
				return;
			Vtre& vtreAll = mtre_[ticker];

			TickSeries<TradeInfo> tsTrade;

			// Locate today's orders.
			VtreIter vtreBegin = vtreAll.begin();
			VtreIter vtreEnd = vtreAll.end();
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
			sprintf( output_dir, "%s\\%s_%d", output_dir_.c_str(), mto::code(market_).c_str(), iDiv_ );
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

void BinEUBookTrade::fill_tradeReport( vector<string>& v )
{
	string& ticker = v[1];
	string& cur = v[7];
	string& crossTrade = v[18];
	string& categ = v[4];
	if( ticker.size() == 12 && selected(ticker) && crossTrade == "0" && cur == "EUR" &&
		categ == "Share" )
	{
		int msecs = get_msecs( v[13] );
		if( msecs > msecOpen_ && msecs < msecClose_ )
		{
			int idate = get_idate( v[12] );
			int msgNum = atoi( v[10].c_str() );
			double price = atof( v[19].c_str() );
			int volume = atoi( v[20].c_str() );

			TradeReportEntry tre(idate, msecs, msgNum, price, volume);
			mtre_[ticker].push_back(tre);
			dates_.insert(idate);
		}
	}

	return;
}

bool BinEUBookTrade::selected( string& ticker )
{
	int last_digit = atoi(ticker.substr(11,1).c_str());
	return last_digit >= iMin_ && last_digit <= iMax_;
}

unsigned BinEUBookTrade::get_idate( string& s )
{
	if( s.size() != 10 )
		return 0;

	unsigned idate = 10000*atoi( s.substr(0,4).c_str() ) + 100*atoi( s.substr(5,2).c_str() ) + atoi( s.substr(8,2).c_str() );
	return idate;
}

unsigned BinEUBookTrade::get_msecs( string& s )
{
	//vector<string> hhmmss = Alg::string_split( s, ':' );
	vector<string> hhmmss = split( s, ':' );
	if( hhmmss.size() != 3 )
		return 0;

	unsigned msecs = (atoi( hhmmss[0].c_str() ) - 1)*60*60*1000 // subtract 1 hour
		+ atoi( hhmmss[1].c_str() )*60*1000
		+ atoi( hhmmss[2].c_str() )*1000;

	return msecs;
}

VtreIterPair BinEUBookTrade::find_equal_range( VtreIter vtreBegin, VtreIter vtreEnd, int date )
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