#include <jl_bin/DBinReuters.h>
#include <jl_bin/BinReuterBook.h>
#include <jl_bin/BinReuterTradeQuote.h>
#include <jl_lib/Book.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <vector>
#include <string>
using namespace std;

DBinReuters::DBinReuters(string market)
:verbose_(false),
write_order_book_(false),
write_trade_quote_(false),
future_(false),
market_(market)
{}

DBinReuters::~DBinReuters()
{}

void DBinReuters::set_write_order_book( bool tf )
{
	write_order_book_ = tf;
	return;
}

void DBinReuters::set_write_trade_quote( bool tf )
{
	write_trade_quote_ = tf;
	return;
}

void DBinReuters::set_future( bool tf )
{
	future_ = tf;
	return;
}

void DBinReuters::day_loop(int startDay, int lastDay)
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
			BinReuterBook btb( market_, idate, yesterday );
			btb.make_bin();
		}

		// Trade/Quote binary
		if( write_trade_quote_ )
		{
			BinReuterTradeQuote bttq( market_, idate, yesterday, future_ );
			bttq.make_bin();
		}
	}
	return;
}

void DBinReuters::finish()
{
	return;
}

void DBinReuters::set_verbose( bool v )
{
	verbose_ = v;
	return;
}