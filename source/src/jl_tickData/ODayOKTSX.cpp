#include <jl_tickData/ODayOKTSX.h>
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ODayOKTSX::ODayOKTSX()
{}

ODayOKTSX::ODayOKTSX(int interval)
:x_(interval),
enoughStock_(0),
quoteContinuous_(0),
nsymbol_trade_(0),
nsymbol_quote_(0),
nsymbol_xtrade_(0),
nsymbol_xquote_(0),
xtrade_(0),
xquote_(0),
message_("")
{
	double hour_open = 9.5;
	double hour_close = 16;

	msecs_open_ = hour_open*60.0*60.0*1000.0;
	msecs_close_ = hour_close*60.0*60.0*1000.0;
	n_xsec_day_ = ceil(((double)msecs_close_ - (double)msecs_open_)/1000.0/(double)x_);
	vnTrade_.resize(n_xsec_day_);
	vnQuote_.resize(n_xsec_day_);
}

ODayOKTSX::~ODayOKTSX()
{}

void ODayOKTSX::fill_trade(string& symbol, TradeInfo& trade)
{
	s_symbol_total_.insert(symbol);

	int msecs = trade.msecs;
	int nxsec = floor((double)(msecs - msecs_open_)/1000.0/(double)x_);
	if( msecs > msecs_open_ && msecs < msecs_close_ )
	{
		++vnTrade_[nxsec];
		++m_symbol_nTrade_[symbol];
	}

	return;
}

void ODayOKTSX::fill_quote(string& symbol, QuoteInfo& quote)
{
	s_symbol_total_.insert(symbol);

	int msecs = quote.msecs;
	int nxsec = floor((double)(msecs - msecs_open_)/1000.0/(double)x_);
	if( msecs > msecs_open_ && msecs < msecs_close_ )
	{
		++vnQuote_[nxsec];
		++m_symbol_nQuote_[symbol];
	}

	return;
}

void ODayOKTSX::finish_day()
{
	// enoughStock
	int n_symbol_total = 0;
	int n_symbol_valid_quote = 0;
	int n_symbol_trade = 0;
	int nsymbol_xquote = 0;
	int nsymbol_xtrade = 0;

	int nsymbol_40trade = 0;
	int nsymbol_60trade = 0;
	int nsymbol_80trade = 0;
	int nsymbol_100trade = 0;
	int nsymbol_200trade = 0;
	int nsymbol_200quote = 0;
	int nsymbol_300quote = 0;
	int nsymbol_400quote = 0;
	int nsymbol_500quote = 0;
	int nsymbol_600quote = 0;

	{
		n_symbol_total = s_symbol_total_.size();
		n_symbol_valid_quote = m_symbol_nQuote_.size();
		n_symbol_trade = m_symbol_nTrade_.size();

		// enoughStock with m_symbol_nxxxxx
		for( map<string, int>::const_iterator it = m_symbol_nQuote_.begin(); it != m_symbol_nQuote_.end(); ++it )
		{
			int nq = it->second;
			if( nq > xquote_ )
				++nsymbol_xquote;

			if( nq > 200 )
				++nsymbol_200quote;
			if( nq > 300 )
				++nsymbol_300quote;
			if( nq > 400 )
				++nsymbol_400quote;
			if( nq > 500 )
				++nsymbol_500quote;
			if( nq > 600 )
				++nsymbol_600quote;
		}

		for( map<string, int>::const_iterator it = m_symbol_nTrade_.begin(); it != m_symbol_nTrade_.end(); ++it )
		{
			int nt = it->second;
			if( nt > xtrade_ )
				++nsymbol_xtrade;

			if( nt > 40 )
				++nsymbol_40trade;
			if( nt > 60 )
				++nsymbol_60trade;
			if( nt > 80 )
				++nsymbol_80trade;
			if( nt > 100 )
				++nsymbol_100trade;
			if( nt > 200 )
				++nsymbol_200trade;
		}

		char output[200];
		sprintf( output, "%d %d %d %d %d %d %d %d %d %d",
			nsymbol_40trade, nsymbol_60trade, nsymbol_80trade, nsymbol_100trade, nsymbol_200trade,
			nsymbol_200quote, nsymbol_300quote, nsymbol_400quote, nsymbol_500quote, nsymbol_600quote );
		cout << output << endl;
		
		if( n_symbol_valid_quote >= nsymbol_quote_ && n_symbol_trade >= nsymbol_trade_
			&& nsymbol_xtrade >= nsymbol_xtrade_ && nsymbol_xquote >= nsymbol_xquote_ )
			enoughStock_ = 1;
		else if( n_symbol_valid_quote < nsymbol_quote_ || n_symbol_trade < nsymbol_trade_ )
			message_ = (string)"Not enough stocks";
		else if( nsymbol_xquote < nsymbol_xquote_ )
			message_ = (string)"Not enough quotes";
		else if( nsymbol_xtrade < nsymbol_xtrade_ )
			message_ = (string)"Not enough trades";
	}

	// quoteContinuous
	int nQ20 = 0;
	int nT10 = 0;
	{
		int n_interval_2min = ceil(2.0*60.0/(double)x_);
		for( int i=n_interval_2min; i<vnQuote_.size()-n_interval_2min; ++i )
			if( vnQuote_[i] < 20 )
			{
				++nQ20;
				if( message_.empty() )
				{
					int seconds = msecs_open_/1000 + i*x_;
					char when[40];
					sprintf( when, "%02d:%02d ", seconds/60/60, (seconds/60)%60 );
					message_ = (string)"TSX: gap at " + when;
				}
			}
		for( int i=n_interval_2min; i<vnTrade_.size()-n_interval_2min; ++i )
			if( vnTrade_[i] < 10 )
			{
				++nT10;
				if( message_.empty() )
				{
					int seconds = msecs_open_/1000 + i*x_;
					char when[40];
					sprintf( when, "%02d:%02d ", seconds/60/60, (seconds/60)%60 );
					message_ = (string)"TSX: gap at " + when;
				}
			}
		if( 0 == nQ20 && 0 == nT10 )
			quoteContinuous_ = 1;
	}

	return;
}

int ODayOKTSX::get_enoughStock()
{
	return enoughStock_;
}

int ODayOKTSX::get_quoteContinuous()
{
	return quoteContinuous_;
}

string ODayOKTSX::get_message()
{
	return message_;
}

void ODayOKTSX::require_nsymbol_trade( int nsymbol )
{
	nsymbol_trade_ = nsymbol;
	return;
}

void ODayOKTSX::require_nsymbol_quote( int nsymbol )
{
	nsymbol_quote_ = nsymbol;
	return;
}

void ODayOKTSX::require_nsymbol_xtrade( int nsymbol, int xtrade )
{
	nsymbol_xtrade_ = nsymbol;
	xtrade_ = xtrade;
	return;
}

void ODayOKTSX::require_nsymbol_xquote( int nsymbol, int xquote )
{
	nsymbol_xquote_ = nsymbol;
	xquote_ = xquote;
	return;
}