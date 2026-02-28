#include <jl_tickData/ODayOKMNX.h>
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ODayOKMNX::ODayOKMNX()
{}

ODayOKMNX::ODayOKMNX(int interval)
:x_(interval),
n_inverted_(0),
futureContinuous_(0),
message_("")
{
	double hour_open = 9.5;
	double hour_close = 16.25;

	msecs_open_ = hour_open*60.0*60.0*1000.0;
	msecs_close_ = hour_close*60.0*60.0*1000.0;
	n_xsec_day_ = ceil(((double)msecs_close_ - (double)msecs_open_)/1000.0/(double)x_);
	vnQuote_.resize(n_xsec_day_);
}

ODayOKMNX::~ODayOKMNX()
{}

void ODayOKMNX::fill_trade(string& symbol, TradeInfo& trade)
{
	return;
}

void ODayOKMNX::fill_quote(string& symbol, QuoteInfo& quote)
{
	s_symbol_total_.insert(symbol);

	int msecs = quote.msecs;
	int nxsec = floor((double)(msecs - msecs_open_)/1000.0/(double)x_);
	if( msecs > msecs_open_ && msecs < msecs_close_ )
	{
		++vnQuote_[nxsec];
		++m_symbol_nQuote_[symbol];

		double bid = quote.bid;
		double ask = quote.ask;
		if( ask <= bid )
			++n_inverted_;
	}

	return;
}

void ODayOKMNX::finish_day()
{
	// quoteContinuous
	int nQ1 = 0;
	if( n_inverted_ > 2 ) // this is a bad day.
	{
		futureContinuous_ = 0;
		if( message_.empty() )
		{
			char msg[100];
			sprintf( msg, "MNX: %d inverted quotes", n_inverted_ );
			message_ = msg;
		}
		return;
	}
	else
	{
		int n_interval_2min = ceil(2.0*60.0/(double)x_);
		int n_interval_17min = ceil(17.0*60.0/(double)x_);
		for( int i=n_interval_2min; i<vnQuote_.size()-n_interval_17min; ++i )
			if( vnQuote_[i] < 1 )
			{
				++nQ1;
				if( message_.empty() )
				{
					int seconds = msecs_open_/1000 + i*x_;
					char when[40];
					sprintf( when, "%02d:%02d", seconds/60/60, (seconds/60)%60 );
					message_ = (string)"MNX: gap at " + when;
				}
			}
		if( 0 == nQ1 )
			futureContinuous_ = 1;
	}

	return;
}

int ODayOKMNX::get_futureContinuous()
{
	return futureContinuous_;
}

string ODayOKMNX::get_message()
{
	return message_;
}