#include "optionlibs/TickData.h"
#include <jl_tickData/DokUSbook.h>
#include <jl_tickData/OOKlive.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
#include <jl_lib/Book.h>
#include <jl_lib/GODBC.h>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

DokUSbook::DokUSbook( string market, int ndir, bool test )
:test_(test),
ndir_(ndir),
lot_(1),
market_(market),
longTicker_(false),
n_ticker_min_(10),
min_symbol_quote_(0),
nsymbol_xquote_(0),
xquote_(0),
interval_(10), // seconds
max_gap_length_(20), // seconds
max_frac_bad_ticker_(0.1),
max_frac_cross_time_(1e-5),
max_msecs_single_cross_(0),
max_msecs_ticker_cross_(0),
bin_dir_("")
{
	if( "UP" == market_ )
	{
		bookname_ = "arca";
		bookdir_ = "arcabook";
	}
	else if( "UQ" == market_ )
	{
		bookname_ = "inet";
		bookdir_ = "inetbook";
	}
	else if( "UN" == market_ )
	{
		bookname_ = "nyse";
		bookdir_ = "nyseultrabook";
	}
	else if( "UC" == market_ )
	{
		bookname_ = "bats";
		bookdir_ = "batsbook";
	}
	else if( "UD" == market_ )
	{
		bookname_ = "edgx";
		bookdir_ = "edgx";
	}
	else if( "UJ" == market_ )
	{
		bookname_ = "edga";
		bookdir_ = "edga";
	}
	else if( "UX" == market_ )
	{
		bookname_ = "psx";
		bookdir_ = "psx";
	}
	else if( "UB" == market_ )
	{
		bookname_ = "bx";
		bookdir_ = "bx";
	}
	else if( "UY" == market_ )
	{
		bookname_ = "byx";
		bookdir_ = "byx";
	}
}

DokUSbook::~DokUSbook()
{}

void DokUSbook::day_loop( int startDay, int lastDay )
{
	Exchange ex(mto::ex(market_));
	QuoteTime today(startDay, 040000, mto::tz(market_));
	int idate = (int)ex.NextOpen(today).Date();
	int idate_prev = (int)ex.PrevClose(today).Date();
	TickerHistory th;
	for(; idate <= lastDay; idate = (int)ex.NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		set_params(idate);

		// Equity type securities from previous day.
		set<string> valid_symbols;
		{
			string cmd = (string)" select uniqueID from stockCharacteristics "
				+ " where idate = " + itos(idate_prev)
				+ " and inUniverse = 1 ";
			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string uid = trim( (*it)[0] );
				string symbol = th.UniqueToTicker(uid, idate);
				if( !symbol.empty() )
					valid_symbols.insert(symbol);
			}
		}

		bool do_trade = false;
		vector<string> vnull;
		OOKlive* ook = new OOKlive(market_, interval_, interval_, do_trade, false, idate, vnull, test_);

		// US book problem of losing the last 0 - 30 minutes data.
		//if( idate >= 20070727 && idate <= 20080204 )
		//{
		//	int msecClose = mto::msecClose(market_);
		//	ook->skip_msecs( msecClose - 30*60*1000, msecClose );
		//}

		set_valid_symbols(valid_symbols);

		ook->require_nsymbol_quote( min_symbol_quote_ );
		ook->require_nsymbol_xquote( nsymbol_xquote_, xquote_ );
		ook->set_max_gap_length( max_gap_length_ );
		ook->set_max_frac_bad_ticker( max_frac_bad_ticker_ );
		ook->set_max_frac_cross_time( max_frac_cross_time_ );
		ook->set_max_msecs_single_cross( max_msecs_single_cross_ );
		ook->set_max_msecs_ticker_cross( max_msecs_ticker_cross_ );

		bool data = read_book( market_, idate, ook, n_ticker_min_ );
		if( !test_ )
		{
			int qc = 0;
			int es = 0;
			int dataOK = 0;
			string message = "";
			if( data )
			{
				qc = ook->get_quoteContinuous();
				es = ook->get_enoughStock();
				if( 1 == qc && 1 == es )
					dataOK = 1;

				string temp_message = ook->get_message();
				int size_message = temp_message.size();
				if( size_message <= 50 )
					message = temp_message;
				else
					message = temp_message.substr(0, 48) + "..";
			}
			else
				message = "Error reading tick data.";

			write_db_book(idate, dataOK, message);
		}

		delete ook;
	}

	return;
}

bool DokUSbook::read_book( string market, int idate, OneDayStat* ods, int nTickerMin )
{
	TickAccessMulti<OrderData> taO;
  vector<string> book_dirs = mto::bindirsBook(market, idate);
  int num_subdir = book_dirs.size();
	for( int n=0; n<num_subdir; ++n )
	{
		taO.AddRoot(book_dirs[n], longTicker_);
	}

	TickSeries<OrderData> tsO;

	vector<string> names;
	taO.GetNames(idate,&names);
	cout << idate << " order: " << names.size() << endl;
	if( names.size() < nTickerMin )
		return false; // Not a trading day. Go to the next day.

	OrderData order;
	QuoteInfo quote;
	QuoteInfo last_quote;
	for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
	{
		string symbol = (*it);
		if( !valid_symbols_.empty() && !valid_symbols_.count(symbol) )
			continue;

		// Read Order binary
		Book book;
		//TickSeries<QuoteInfo> tsQ;
		taO.GetTickSeries( symbol.c_str(), idate, &tsO );
		int nOticks = tsO.NTicks();
		tsO.StartRead();
		for( int u=0; u<nOticks; ++u )
		{
			tsO.Read(&order);
			book.update(order);

			if( book.get_quote(quote, lot_) )
			{
				if( last_quote.msecs > 0 && last_quote.msecs < quote.msecs )
				{
					if( last_quote.bid > 0 && last_quote.ask > 0 && last_quote.ask < 99999999 )
					{
						//tsQ.Write(last_quote);
						ods->fill_quote(symbol, quote);
					}
				}
				last_quote = quote;
			}
		}
		//tsQ.Write(last_quote);
		ods->fill_quote(symbol, quote);

		ods->finish_name( symbol );
	}

	ods->finish_day();

	return true;
}

void DokUSbook::set_params(int idate)
{
	bin_dir_ = xpf("\\\\smrc-nas09\\gf0\\book_us\\" + bookdir_ + "\\");
	if( "UP" == market_ )
	{
		if( idate >= 20070208 )
		{
			min_symbol_quote_ = 3000;
			nsymbol_xquote_ = 3000;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UQ" == market_ )
	{
		if( idate >= 20070208 )
		{
			min_symbol_quote_ = 3000;
			nsymbol_xquote_ = 3000;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UN" == market_ )
	{
		if( idate >= 20070312 && idate < 20080602 )
		{
			min_symbol_quote_ = 1500;
			nsymbol_xquote_ = 1500;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else if( idate >= 20080602 )
		{
			min_symbol_quote_ = 1500;
			nsymbol_xquote_ = 1500;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UC" == market_ )
	{
		if( idate >= 20071120 )
		{
			min_symbol_quote_ = 2500;
			nsymbol_xquote_ = 2500;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UD" == market_ )
	{
		if( idate >= 20080709 )
		{
			min_symbol_quote_ = 2500;
			nsymbol_xquote_ = 2500;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UJ" == market_ )
	{
		if( idate >= 20101012 ) // edga uses the same parameters as edgx
		{
			min_symbol_quote_ = 2500;
			nsymbol_xquote_ = 2500;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UB" == market_ )
	{
		if( idate >= 20120101 )
		{
			min_symbol_quote_ = 2000;
			nsymbol_xquote_ = 2000;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UY" == market_ )
	{
		if( idate >= 20120101 )
		{
			min_symbol_quote_ = 2000;
			nsymbol_xquote_ = 2000;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "UX" == market_ )
	{
		if( idate >= 20120101 )
		{
			min_symbol_quote_ = 1800;
			nsymbol_xquote_ = 1800;
			xquote_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else
		exit(1);

	return;
}

void DokUSbook::write_db_book(int idate, int dataOK, string& message)
{
	//read from table
	vector<vector<string> > records;
	string cmd0 = (string)"select idate from tickDataElvOK "
		+ " where idate = " + itos(idate);
	GODBC::Instance()->get("equitydata")->ReadTable(cmd0, &records);

	if( 0 == records.size() )
	{
		// Create a row.
		string cmd = (string)" insert into tickDataElvOK "
			+ " (idate, " + bookname_ + "OK, " + bookname_ + "Remark)"
			+ " values (" + itos(idate) + ", " + itos(dataOK) + ", " + quoteN(message) + ")";
		GODBC::Instance()->get("equitydata")->ExecDirect(cmd.c_str());
	}
	else
	{
		// update tickDataOK
		string cmd0 = (string)"update tickDataElvOK "
			+ " set " + bookname_ + "OK = " + itos(dataOK) + ", "
			+ bookname_ + "Remark = " + quoteN(message)
			+ " where idate = " + itos(idate);
		GODBC::Instance()->get("equitydata")->ExecDirect(cmd0.c_str());
	}

	return;
}
