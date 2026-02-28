#include <jl_bin/DBookBBOTSE.h>
#include <jl_bin/BinTSEBook.h>
#include <jl_bin/BinTSETradeQuote.h>
#include <jl_lib/Book.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <vector>
#include <string>
using namespace std;

DBookBBOTSE::DBookBBOTSE(string market)
:verbose_(false),
write_order_book_(false),
write_trade_quote_(false),
market_(market),
input_dir_(""),
output_dir_("")
{}

DBookBBOTSE::~DBookBBOTSE()
{}

void DBookBBOTSE::set_write_order_book( bool tf )
{
	write_order_book_ = tf;
	return;
}

void DBookBBOTSE::set_write_trade_quote( bool tf )
{
	write_trade_quote_ = tf;
	return;
}

void DBookBBOTSE::day_loop(int startDay, int lastDay)
{
	Exchange ex(mto::ex(market_));
	QuoteTime today(startDay, 040000, mto::tz(market_));
	int idate = (int)ex.NextOpen(today).Date();
	for( ; idate <= lastDay; idate = (int)ex.NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		QuoteTime today(idate, 200000, mto::tz(market_));
		int yesterday = (int)(today + RealTime(-1.)).Date();

		// Order book binary
		if( write_order_book_ )
		{
			BinTSEBook btb( market_, idate, yesterday, input_dir_, output_dir_ );
			btb.make_bin();
		}

		// Trade/Quote binary
		if( write_trade_quote_ )
		{
			BinTSETradeQuote bttq( market_, idate, yesterday, input_dir_, output_dir_ );
			bttq.make_bin();
		}
	}

	return;
}

void DBookBBOTSE::finish()
{
	return;
}

void DBookBBOTSE::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void DBookBBOTSE::set_input_dir( string s )
{
	input_dir_ = s;
	return;
}

void DBookBBOTSE::set_output_dir( string s )
{
	output_dir_ = s;
	return;
}
