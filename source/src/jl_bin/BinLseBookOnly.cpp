#include <jl_bin/BinLseBookOnly.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <jl_lib/Book.h>
#include <map>
#include <iterator>
#include <ostream>
#include <algorithm>
#include <functional>
#include <limits.h>
using namespace std;
using namespace lseBook;

BinLseBookOnly::BinLseBookOnly()
:yyyymm_(0),
mo_(0),
iDiv_(1),
nDiv_(1),
iMin_(0),
iMax_(9),
uintMax_( (unsigned int)UINT_MAX ),
verbose_(false),
input_dir_(""),
output_dir_("")
{
	// The earliest possible order entry for SETS order book is 7:50 AM.
	// Order expirations can be issued as early as 7:00 AM.
	msecEarliest_ = 7.0*60*60*1000; // 7:00 AM
}

BinLseBookOnly::~BinLseBookOnly()
{}

void BinLseBookOnly::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void BinLseBookOnly::set_output_dir( string odir )
{
	output_dir_ = odir;
	return;
}

void BinLseBookOnly::set_yyyymm( int yyyymm )
{
	yyyymm_ = yyyymm;
	mo_ = yyyymm%100;
	return;
}

void BinLseBookOnly::set_div( int i, int n )
{
	iDiv_ = i;
	nDiv_ = n;
	int interval = ceil(10.0/(double)n);
	iMin_ = min(0 + (i-1)*interval, 9);
	iMax_ = min(0 + (i)*interval - 1, 9);
	return;
}

void BinLseBookOnly::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinLseBookOnly::set_files( string odfile, string ohfile )
{
	//odfile_ = odfile;
	//ohfile_ = ohfile;
	infiles_.push_back(odfile);
	infiles_.push_back(ohfile);
	return;
}

void BinLseBookOnly::add_file( string aFile )
{
	infiles_.push_back(aFile);
	return;
}

void BinLseBookOnly::make_bin()
{
	read_input();
	write_bin();
	return;
}

void BinLseBookOnly::read_input()
{
	//vector<string> infiles;
	//infiles.push_back(odfile_);
	//infiles.push_back(ohfile_);

	for( vector<string>::iterator it = infiles_.begin(); it != infiles_.end(); ++it )
	{
		string inpath = input_dir_ + (*it);
		ifstream ifs( inpath.c_str() );
		if( ifs.is_open() )
		{
			int nlines = 0;
			double power = 0;
			cout << " Reading file " << inpath << endl;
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
					fill_obe_orderDetail( split_line );
				else if( 15 == line_size )
					fill_obe_orderHistory( split_line );
			}
			ifs.close();
		}
	}

	for( map<string, Vobe>::iterator it = mobe_.begin(); it != mobe_.end(); ++it )
	{
		sort(it->second.begin(), it->second.end(), OrderBookEntryLess());
		set_prices(it->second);
		if( verbose_ )
		{
			string ticker = it->first;
			char filename[100];
			sprintf( filename, "book_%s_%d.txt", ticker.c_str(), yyyymm_ );
			ofstream ofs( filename );
			copy(it->second.begin(), it->second.end(), ostream_iterator<OrderBookEntry>(ofs,"\n"));
		}
	}

	return;
}

void BinLseBookOnly::set_prices( Vobe& vobe )
{
	// OrderHistory doesn't contain the price field. Find the matching
	// OrderCode from the OrderDetail to get the price.
	// Matching entry from order detail is usually located at near past.
	// Linear time algorithm (find_if) with reverse_iterator should be effective.
	VobeIter ob = vobe.begin();
	VobeIter oe = vobe.end();
	VobeRIter ore = vobe.rend();

	for( VobeIter it = ob+1; it != oe; ++it )
	{
		string code = it->code;
		if( it->price == (unsigned int)UINT_MAX )
		{
			VobeRIter rit = (VobeRIter)it;
			VobeRIter idetail = find_if(rit, ore, bind1st(OrderBookEntryCodeEqual(),code));
			if( idetail != ore )
			{
				unsigned price = idetail->price;
				it->price = price;
			}
		}
	}
	vobe.erase( remove_if(vobe.begin(), vobe.end(),
				not1( bind2nd(OrderBookEntryPriceLess(), uintMax_) ) ), vobe.end() );
	Vobe(vobe.begin(), vobe.end()).swap(vobe);

	return;
}

void BinLseBookOnly::write_bin()
{
	// keep track of outstanding orders.
	// Remaining orders at the end of the day should be added next morning.
	map<string, Vobe> mobeOutstanding;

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
		TickStorage<OrderData> tso; // TickStorage for today

		// ticker loop.
		for( map<string, Vobe>::iterator it_ticker = mobe_.begin(); it_ticker != mobe_.end(); ++it_ticker )
		{
			string ticker = it_ticker->first;
			if( ticker.empty() )
				return;
			Vobe& vobeOut = mobeOutstanding[ticker]; // outstanding orders will be updated.
			Vobe& vobeAll = mobe_[ticker];

			// Add overnight orders first.
			TickSeries<OrderData> ts;
			if( !previous_month )
				insert_overnight_orders( ts, vobeOut );

			// Locate today's orders.
			VobeIter vobeBegin = vobeAll.begin();
			VobeIter vobeEnd = vobeAll.end();

			// This line with 'equal_range' doesn't work with VS2005.
			//VobeIterPair p = equal_range( vobeBegin, vobeEnd, date, OrderBookEntryDateLess());

			// This line works with VS2005 and older versions.
			VobeIterPair p = find_equal_range( vobeBegin, vobeEnd, date);

			// Process today's orders.
			for( VobeIter obeIt = p.first; obeIt != p.second; ++obeIt )
			{
				OrderBookEntry obe = *obeIt;
				OrderData od;
				od.msecs = uintMax_;
				od.price = uintMax_;
				od.size = uintMax_;
				od.type = uintMax_;

				// update outstanding orders.
				update_outstanding_orders( vobeOut, obeIt, od );

				// Add orders.
				if( !previous_month && od.msecs < uintMax_ )
					insert_order( ts, od );
			}

			// Remove today's orders and save memory.
			vobeAll.erase(p.first, p.second);
			Vobe(vobeAll.begin(), vobeAll.end()).swap(vobeAll);

			// Done for the day for the ticker.
			if( !previous_month )
				tso.Import( ticker, ts );
		}

		if( !previous_month )
		{
			char output_dir[100];
			sprintf( output_dir, "%s_%d", output_dir_.c_str(), iDiv_ );
			tso.WriteBIN( date, output_dir, true );

			if( verbose_ ) // readback
			{
				TickAccess<OrderData> taBack( output_dir, true );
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
				}
			}
		}
		tso.Clear();
	} // days loop

	return;
}

unsigned BinLseBookOnly::get_order_type( VobeIter it )
{
	unsigned char action = it->action;
	int add_del = -1;
	if( 'F' == action || 'A' == action )
		add_del = 0; // add
	else if( 'D' == action || 'E' == action || 'P' == action || 'M' == action || 'T' == action || 'Z' == action )
		add_del = 1; // del
	else
	{
		cerr << " action '" << action << "' is invalid. " << endl;
		exit(1);
	}

	unsigned char bs = it->bs;
	int buy_sell = -1;
	if( 'B' == bs )
		buy_sell = 0; // buy
	else if( 'S' == bs )
		buy_sell = 1; // sell
	else
	{
		cerr << " buy/sell '" << bs << "' is invalid. " << endl;
		exit(1);
	}

	unsigned type = add_del + 2*buy_sell;
	return type;
}

void BinLseBookOnly::insert_overnight_orders( TickSeries<OrderData>& ts, Vobe& vobe )
{
	OrderData order;
	order.msecs = msecEarliest_ - 1;

	for( VOrderBookEntryIter it = vobe.begin(); it != vobe.end(); ++it )
	{
		unsigned price = it->price;
		if( price < (unsigned int)UINT_MAX && price > 0 )
		{
			order.type = get_order_type( it );
			order.size = it->volume_left; // left
			order.price = price;
			ts.Write( order );
		}
	}
	
	return;
}

void BinLseBookOnly::insert_order( TickSeries<OrderData>& ts, OrderData& od )
{
	ts.Write( od );
	
	return;
}

void BinLseBookOnly::update_outstanding_orders( VOrderBookEntry& v, VOrderBookEntryIter it,
											  OrderData& od)
{
	unsigned char action = it->action;

	// if F or A, just add
	if( 'F' == action || 'A' == action )
	{
		v.push_back(*it);
		od.msecs = it->msecs;
		od.price = it->price;
		od.size = it->volume_executed;
		od.type = get_order_type( it );
	}

	// if M, D, E or T, remove
	else if( 'M' == action || 'D' == action || 'E' == action || 'T' == action )
	{
		VobeIter entry = find_if(v.begin(), v.end(), bind1st(OrderBookEntryCodeEqual(),it->code));
		if( entry != v.end() )
		{
			od.msecs = it->msecs;
			//od.price = it->price;
			od.price = entry->price;
			od.size = entry->volume_left;
			od.type = get_order_type(it);
			v.erase(entry);
		}
	}

	// if P or Z, update
	else if( 'P' == action || 'Z' == action )
	{
		VOrderBookEntryIter entry = find_if(v.begin(), v.end(), bind1st(OrderBookEntryCodeEqual(),it->code));
		if( entry != v.end() )
		{
			unsigned volume_pred = entry->volume_left;
			entry->volume_left = it->volume_left;
			od.msecs = it->msecs;
			//od.price = it->price;
			od.price = entry->price;
			od.size = volume_pred - it->volume_left;
			od.type = get_order_type(it);
		}
	}

	return;
}

void BinLseBookOnly::fill_obe_orderDetail( vector<string>& v )
{
	string& ticker = v[3];
	string& cur = v[5];
	string& segm = v[1];
	string& otype = v[9];
	if( !ticker.empty() && selected(ticker) && cur != "JPY" && segm_is_domestic(segm)
		&& otype != "MO" )
	{
		unsigned idate = get_idate( v[14] );
		unsigned msecs = get_msecs( v[15] );
		unsigned msgNum = atoi( v[16].c_str() );
		string orderCode = v[0];
		unsigned char bs = v[7][0];
		unsigned char action = v[13][0]; // A: add, F: start of day
		float fprice = atof( v[10].c_str() )*10000.0;
		if( fprice > (unsigned int)UINT_MAX )
			return;
		unsigned price = ceil(fprice - 0.1);
		if( price <= 0 )
			return;
		unsigned volume_executed = atoi( v[11].c_str() );
		unsigned volume_left = atoi( v[11].c_str() );

		OrderBookEntry obe(idate, msecs, msgNum, orderCode, bs, action, price, volume_executed, volume_left);
		mobe_[ticker].push_back(obe);
		dates_.insert(idate);
	}

	return;
}

void BinLseBookOnly::fill_obe_orderHistory( vector<string>& v )
{
	string& ticker = v[5];
	string& cur = v[7];
	string& segm = v[8];
	if( !ticker.empty() && selected(ticker) && cur != "JPY" && segm_is_domestic(segm) )
	{
		unsigned idate = get_idate( v[13] );
		unsigned msecs = get_msecs( v[14] );
		unsigned msgNum = atoi( v[12].c_str() );
		string orderCode = v[0];
		unsigned char bs = v[10][0];
		unsigned char action = v[1][0]; // D: delete, E: expire, P: partial match, M: match, T: transaction limit, Z: size decrease
		unsigned price = (unsigned int)UINT_MAX;
		unsigned volume_executed = 0;
		unsigned volume_left = 0;

		if( 'P' == action || 'M' == action || 'Z' == action )
		{
			volume_executed = atoi( v[3].c_str() );
			volume_left = atoi( v[9].c_str() );
		}
		else if( 'D' == action || 'E' == action || 'T' == action )
		{
			volume_executed = atoi( v[9].c_str() );
			volume_left = atoi( v[3].c_str() );
		}
		else
		{
			cerr << " BinLseBookOnly::fill_obe_orderHistory action '" << action << "' is invalid " << endl;
			copy(v.begin(), v.end(), ostream_iterator<string>(cerr, ","));
			exit(1);
		}

		OrderBookEntry obe(idate, msecs, msgNum, orderCode, bs, action, price, volume_executed, volume_left);
		mobe_[ticker].push_back(obe);
		dates_.insert(idate);
	}

	return;
}

bool BinLseBookOnly::selected( string& ticker )
{
	int last_digit = atoi(ticker.substr(11,1).c_str());
	return last_digit >= iMin_ && last_digit <= iMax_;
}

unsigned BinLseBookOnly::get_idate( string& s )
{
	if( s.size() != 8 )
		return 0;

	unsigned idate = 10000*atoi( s.substr(4,4).c_str() ) + 100*atoi( s.substr(2,2).c_str() ) + atoi( s.substr(0,2).c_str() );
	return idate;
}

unsigned BinLseBookOnly::get_msecs( string& s )
{
	//vector<string> hhmmss = Alg::string_split( s, ':' );
	vector<string> hhmmss = split( s, ':' );
	if( hhmmss.size() != 3 )
		return 0;

	unsigned msecs = 0;
	if( hhmmss[2].size() == 2 )
	{
		msecs = atoi( hhmmss[0].c_str() )*60*60*1000
			+ atoi( hhmmss[1].c_str() )*60*1000
			+ atoi( hhmmss[2].c_str() )*1000;
	}
	else if( hhmmss[2].size() == 6 )
	{
		//vector<string> ssmmm = Alg::string_split( hhmmss[2], '.' );
		vector<string> ssmmm = split( hhmmss[2], '.' );
		msecs = atoi( hhmmss[0].c_str() )*60*60*1000
			+ atoi( hhmmss[1].c_str() )*60*1000
			+ atoi( ssmmm[0].c_str() )*1000
			+ atoi( ssmmm[1].c_str() );
	}

	return msecs;
}

VobeIterPair BinLseBookOnly::find_equal_range( VobeIter vobeBegin, VobeIter vobeEnd, int date)
{
	VobeIterPair p(vobeEnd, vobeEnd);

	for( VobeIter it = vobeBegin; it != vobeEnd; ++it )
	{
		OrderBookEntry& obe = *it;
		if( obe.idate == date )
		{
			p.first = it;
			break;
		}
	}
	for( VobeIter it = p.first; it != vobeEnd; ++it )
	{
		OrderBookEntry& obe = *it;
		if( obe.idate != date )
		{
			p.second = it;
			break;
		}
	}

	return p;
}

bool BinLseBookOnly::segm_is_domestic( string& segm )
{
	return "SET1" == segm || "SET2" == segm || "SET3" == segm || "ETFS" == segm
		|| "AMSM" == segm || "SSMM" == segm || "SSMU" == segm || "STMM" == segm;
}