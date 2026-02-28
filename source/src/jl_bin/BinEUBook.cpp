#include <jl_bin/BinEUBook.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <map>
#include <iterator>
#include <ostream>
#include <algorithm>
#include <functional>
#include <limits.h>
#include <set>
using namespace std;
using namespace euBook;

BinEUBook::BinEUBook()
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
	// Previous day's remaining orders. Put them in at 7:15 AM.
	msecEarliest_ = 7*60*60*1000 + 15*60*1000;
}

BinEUBook::~BinEUBook()
{}

bool BinEUBook::set_market( string& filename )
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
			return false;
		}
	}
	else
		return false;

	char buf[10];
	sprintf( buf, "E%c", exCode_ );
	market_ = buf;

	return true;
}

void BinEUBook::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void BinEUBook::set_output_dir( string odir )
{
	output_dir_ = odir;
	return;
}

void BinEUBook::set_yyyymm( int yyyymm )
{
	yyyymm_ = yyyymm;
	mo_ = yyyymm%100;
	return;
}

void BinEUBook::set_div( int i, int n )
{
	iDiv_ = i;
	nDiv_ = n;
	int interval = ceil(10.0/(double)n);
	iMin_ = min(0 + (i-1)*interval, 9);
	iMax_ = min(0 + (i)*interval - 1, 9);
	return;
}

void BinEUBook::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinEUBook::add_inputfile( string file )
{
	infiles_.push_back(file);
	set_market(file);
	return;
}

string BinEUBook::get_market()
{
	return market_;
}

void BinEUBook::make_bin()
{
	read_input();
	write_bin();
	return;
}

void BinEUBook::read_input()
{
	if( infiles_[0].find("Trade", 0) == string::npos )
	{
		cout << " The first input file must be a trade file. " << endl;
		exit(3);
	}

	for( vector<string>::iterator it = infiles_.begin(); it != infiles_.end(); ++it )
	{
		string inpath = input_dir_ + (*it);
		ifstream ifs( inpath.c_str() );
		if( ifs.is_open() )
		{
			cout << " BinEUBook::read_input() Reading file " << inpath << endl;
			int nlines = 0;
			double power = 0;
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
				if( 21 == line_size )
					fill_obe_order( split_line );
				else if( 22 == line_size )
					fill_obe_trade( split_line );
			}
			ifs.close();
		}
	}

	for( map<string, Vobe>::iterator it = mobe_.begin(); it != mobe_.end(); ++it )
	{
		//fill_tradeNum(it->second);
		sort(it->second.begin(), it->second.end(), OrderBookEntryLess());
		remove_market_orders(it->second);
		if( verbose_ )
		{
			string ticker = it->first;
			char filename[100];
			sprintf( filename, "obe_%s_%d.txt", ticker.c_str(), yyyymm_ );
			ofstream ofs( filename );
			copy(it->second.begin(), it->second.end(), ostream_iterator<OrderBookEntry>(ofs,"\n"));
		}
	}

	return;
}

void BinEUBook::fill_tradeNum( Vobe& vobe )
{
	for( VobeIter it = vobe.begin(); it != vobe.end(); ++it )
	{
		if( it->action == 'T' )
		{
			OrderID oID;
			oID.insertDate = it->insertDate;
			oID.orderNum = it->orderNum;
			oID.bs = it->bs;

			unsigned tradeNum = it->tradeNum;

			VobeIter matched = find_if( vobe.begin(), vobe.end(),
				bind1st(OrderBookEntryIDEqual(), oID) );
			if( matched != vobe.end() )
			{
				if( matched->tradeNum == 0 )
					matched->tradeNum = tradeNum;
			}
		}
	}

	return;
}

void BinEUBook::remove_market_orders( Vobe& vobe )
{
	for( VobeIter it = vobe.begin(); it != vobe.end(); ++it )
	{
		if( it->action == 'A' )
		{
			VobeIter cit = it;
			while( ++cit != vobe.end() && cit->msecs == it->msecs )
			{
				if( cit->insertDate == it->insertDate && cit->orderNum == it->orderNum
					&& cit->bs == it->bs )
				{
					if( cit->action == 'D' )
					{
						it->volume_executed = 0;
						it->volume_left = 0;
						cit->volume_executed = 0;
						cit->volume_left = 0;
					}
					else if( cit->action == 'T' )
					{
						if( it->volume_executed >= cit->volume_executed )
						{
							it->volume_executed = it->volume_executed - cit->volume_executed;
							it->volume_left = it->volume_executed;
							cit->volume_executed = 0;
							cit->volume_left = 0;
						}
						else
						{
							it->volume_executed = 0;
							it->volume_left = 0;
							cit->volume_executed = 0;
							cit->volume_left = 0;
						}
					}
				}
			}
		}
	}
/*
	for( VobeIter it = vobe.begin(); it != vobe.end(); )
	{
		if( it->volume_executed == 0 && it->volume_left == 0 )
		{
			if( distance(it, vobe.end()) == 1 )
			{
				vobe.erase(it);
				break;
			}
			else
				vobe.erase(it);
		}
		else
			++it;
	}
*/
	return;
}

void BinEUBook::write_bin()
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
			cerr << " ERROR: Date " << date << " is invalid " << endl;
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
				if( !previous_month && od.msecs < uintMax_ && od.price > 0 && od.size > 0 )
					insert_order( ts, od );
			}

			// Remove today's orders and save memory.
			vobeAll.erase(p.first, p.second);
			Vobe(vobeAll.begin(), vobeAll.end()).swap(vobeAll);

			// Done for the day for the ticker.
			if( !previous_month && ts.NTicks() > 10 )
				tso.Import( ticker, ts );
		}

		if( !previous_month )
		{
			char output_dir[100];
			//sprintf( output_dir, "%s\\%s_%d", output_dir_.c_str(), market_.c_str(), iDiv_ );
			sprintf( output_dir, "%s\\%s_%d", output_dir_.c_str(), mto::code(market_).c_str(), iDiv_ );
			tso.WriteBIN( date, output_dir, true );
/*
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
			*/
		}
		tso.Clear();
	} // days loop

	return;
}

unsigned BinEUBook::get_order_type( VobeIter it )
{
	unsigned char action = it->action;
	int add_del = -1;
	if( 'A' == action )
		add_del = 0; // add
	else if( 'D' == action || 'T' == action ) // T for trade, D for deletion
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

void BinEUBook::insert_overnight_orders( TickSeries<OrderData>& ts, Vobe& vobe )
{
	OrderData order;
	order.msecs = msecEarliest_ - 1;

	for( VOrderBookEntryIter it = vobe.begin(); it != vobe.end(); ++it )
	{
		unsigned price = it->price;
		unsigned volume = it->volume_left;
		unsigned volume_exe = it->volume_executed;
		if( !(volume_exe == 0 && volume == 0 ) )
		{
			if( price < (unsigned int)UINT_MAX && price > 0 )
			{
				order.type = get_order_type( it );
				// Use volume_left. All of these are additions.
				// Using volume_executed might not work.
				order.size = volume;
				order.price = price;
				ts.Write( order );
			}
		}
	}
	
	return;
}

void BinEUBook::insert_order( TickSeries<OrderData>& ts, OrderData& od )
{
	ts.Write( od );
	
	return;
}

void BinEUBook::update_outstanding_orders( VOrderBookEntry& v, VOrderBookEntryIter it,
											  OrderData& od)
{
	if( it->volume_executed == 0 && it->volume_left == 0 )
		return;

	unsigned char action = it->action;
	//int oID = it->orderID;
	OrderID oID;
	oID.insertDate = it->insertDate;
	oID.orderNum = it->orderNum;
	oID.bs = it->bs;

	// add
	if( 'A' == action )
	{
		v.push_back(*it);
		od.msecs = it->msecs;
		od.price = it->price;
		od.size = it->volume_executed;
		od.type = get_order_type( it );
	}

	// remove
	else if( 'D' == action )
	{
		VobeIter entry = find_if(v.begin(), v.end(), bind1st(OrderBookEntryIDEqual(), oID));
		if( entry != v.end() )
		{
			od.msecs = it->msecs;
			od.price = it->price;
			od.size = entry->volume_left; // remove the volume left
			od.type = get_order_type(it);
			v.erase(entry);
		}
	}

	// if Trade, update
	else if( 'T' == action )
	{
		VOrderBookEntryIter entry = find_if(v.begin(), v.end(), bind1st(OrderBookEntryIDEqual(), oID));
		if( entry != v.end() )
		{
			unsigned volume_prev = entry->volume_left;
			entry->volume_left =
				(volume_prev >= it->volume_executed)?(volume_prev - it->volume_executed):0;
			od.msecs = it->msecs;
			//od.price = it->price;
			od.price = entry->price; // Do not take the price from the trade data.
			//od.size = volume_pred - it->volume_left;
			od.size = min(it->volume_executed, volume_prev);
			od.type = get_order_type(it);
			if( entry->volume_left == 0 )
				v.erase(entry);
		}
	}

	return;
}

void BinEUBook::fill_obe_order( vector<string>& v )
{
	string& ticker = v[1];
	int crossTrade = atoi( v[11].c_str() );
	string orderType = v[8];
	if( ticker.size() == 12 && selected(ticker) && orderType == "L" &&
		//count(stocks_.begin(), stocks_.end(), ticker) && crossTrade == 0 )
		stocks_.count( ticker) && crossTrade == 0 )
	{
		unsigned orderNum = atoi( v[6].c_str() );
		unsigned temp_bs = v[12][0];
		unsigned char bs = 0;
		if( temp_bs == 'A' )
			bs = 'B';
		else if( temp_bs == 'V' )
			bs = 'S';

		float fprice = atof( v[15].c_str() )*10000.0;
		unsigned price = 0;
		if( fprice > (unsigned int)UINT_MAX )
			price = (unsigned int)UINT_MAX;
		else
			price = ceil(fprice - 0.1);
		if( price <= 0 )
			return;

		unsigned volume_executed = atoi( v[13].c_str() );
		unsigned insertDate = get_idate( v[4] );
		unsigned startDate = get_idate( v[16] );
		unsigned startMM = startDate % 100;
		unsigned msecs = get_msecs( v[5] );
		unsigned final_idate = get_idate( v[17] );
		unsigned final_msecs = get_msecs( v[18] );

		if( mo_ != startMM && ( final_idate < 10000000 || final_msecs < 10000000 ) )
			return;
		else
		{
			// Add the order
			if( startDate > 10000000 && msecs > 10000000 )
			{
				dates_.insert(startDate);
				unsigned char action = 'A'; // A: add
				unsigned volume_left = volume_executed;
				//unsigned orderID = get_orderID(insertDate, orderNum, bs);

				OrderBookEntry obe(startDate, msecs, insertDate, orderNum, bs,
					action, price, volume_executed, volume_left);
				mobe_[ticker].push_back(obe);

				// Delete the order
				{
					string oStat = v[19];
					//if( oStat != "X" && idate > 10000000 && msecs > 10000000 )
					if( final_idate > 10000000 && final_msecs > 10000000 )
					{
						unsigned char action = 'D'; // A: add
						//unsigned volume_executed = atoi( v[11].c_str() );
						unsigned volume_left = 0;

						OrderBookEntry obe(final_idate, final_msecs, insertDate, orderNum, bs,
							action, price, volume_executed, volume_left);
						mobe_[ticker].push_back(obe);
					}
				}
			}
		}
	}

	return;
}

void BinEUBook::fill_obe_trade( vector<string>& v )
{
	string& categ = v[4];
	int crossTrade = atoi( v[18].c_str() );
	string& ticker = v[1];
	//if( (categ == "Share" || categ == "Tracker") &&
	if( categ == "Share" && ticker.size() == 12 && selected(ticker) && crossTrade == 0 )
	{
		stocks_.insert(ticker);
		unsigned idate = get_idate( v[12] );
		unsigned msecs = get_msecs( v[13] );

		if( idate > 10000000 && msecs > 10000000 )
		{
			dates_.insert(idate);
			unsigned char action = 'T';

			float fprice = atof( v[19].c_str() )*10000.0;
			unsigned price = 0;
			if( fprice > (unsigned int)UINT_MAX )
				price = (unsigned int)UINT_MAX;
			else
				price = ceil(fprice - 0.1);
			if( price <= 0 )
				return;

			unsigned volume_executed = atoi(v[20].c_str());
			unsigned volume_left = 0;
			unsigned tradeNum = atoi(v[10].c_str());

			// remove an order
			{
				unsigned orderDate = get_idate( v[15] );
				if( orderDate > 0 )
				{
					unsigned orderNum = atoi( v[14].c_str() );
					unsigned char bs = 'B';

					OrderBookEntry obe(idate, msecs, orderDate, orderNum, bs, action, price, volume_executed, volume_left);
					obe.tradeNum = tradeNum;
					mobe_[ticker].push_back(obe);
				}
			}

			// remove the other order
			{
				unsigned orderDate = get_idate( v[17] );
				if( orderDate > 0 )
				{
					unsigned orderNum = atoi( v[16].c_str() );
					unsigned char bs = 'S';

					OrderBookEntry obe(idate, msecs, orderDate, orderNum, bs, action, price, volume_executed, volume_left);
					obe.tradeNum = tradeNum;
					mobe_[ticker].push_back(obe);
				}
			}
		}
	}

	return;
}

bool BinEUBook::selected( string& ticker )
{
	int last_digit = atoi(ticker.substr(11,1).c_str());
	bool selected = last_digit >= iMin_ && last_digit <= iMax_;
	return selected;
}

unsigned BinEUBook::get_idate( string& s )
{
	if( s.size() != 10 )
		return 0;

	unsigned idate = 10000*atoi( s.substr(0,4).c_str() ) + 100*atoi( s.substr(5,2).c_str() )
		+ atoi( s.substr(8,2).c_str() );
	return idate;
}

unsigned BinEUBook::get_msecs( string& s )
{
	//vector<string> hhmmss = Alg::string_split( s, ':' );
	vector<string> hhmmss = split( s, ':' );
	if( hhmmss.size() != 3 )
		return 0;

	unsigned msecs = (atoi( hhmmss[0].c_str() ) - 1)*60*60*1000 // subtract 1 hour.
		+ atoi( hhmmss[1].c_str() )*60*1000
		+ atoi( hhmmss[2].c_str() )*1000;
	return msecs;
}

VobeIterPair BinEUBook::find_equal_range( VobeIter vobeBegin, VobeIter vobeEnd, int date)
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