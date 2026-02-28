#include <jl_tickData/ODayOKstock.h>
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <fstream>
#include <algorithm>
using namespace std;

ODayOKstock::ODayOKstock()
{}

ODayOKstock::ODayOKstock(int interval)
:interval_quote_(interval),
interval_trade_(interval),
enoughStock_(0),
quoteContinuous_(0),
nquote_total_(0),
nsymbol_trade_(0),
nsymbol_quote_(0),
nsymbol_xtrade_(0),
nsymbol_xquote_(0),
xtrade_(0),
xquote_(0),
nQbin_min_(0),
nTbin_min_(0),
inverted_limit_(1.0),
msecOpen_(0),
msecClose_(0),
message_("")
{}

ODayOKstock::ODayOKstock(int interval_quote, int interval_trade)
:interval_quote_(interval_quote),
interval_trade_(interval_trade),
enoughStock_(0),
quoteContinuous_(0),
nquote_total_(0),
nsymbol_trade_(0),
nsymbol_quote_(0),
nsymbol_xtrade_(0),
nsymbol_xquote_(0),
xtrade_(0),
xquote_(0),
nQbin_min_(0),
nTbin_min_(0),
inverted_limit_(1.0),
msecOpen_(0),
msecClose_(0),
message_("")
{}

ODayOKstock::~ODayOKstock()
{}

void ODayOKstock::fill_trade(string& symbol, TradeInfo& trade)
{
	s_symbol_total_.insert(symbol);

	int msecs = trade.msecs;
	int nxsec = floor((double)(msecs - msecOpen_)/1000.0/(double)interval_trade_);
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		++vnTrade_[nxsec];
		++m_symbol_nTrade_[symbol];
	}

	return;
}

void ODayOKstock::fill_quote(string& symbol, QuoteInfo& quote)
{
	++nquote_total_;
	s_symbol_total_.insert(symbol);

	int msecs = quote.msecs;
	int nxsec = floor((double)(msecs - msecOpen_)/1000.0/(double)interval_quote_);
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		if( quote.bid > quote.ask && msecs > msecOpen_ + 8*60*1000 
			//&& !count(skip_interval_quote_.begin(), skip_interval_quote_.end(), nxsec) )
			&& find(skip_interval_quote_.begin(), skip_interval_quote_.end(), nxsec) == skip_interval_quote_.end())
			++m_symbol_nInvQuote_[symbol];
		++vnQuote_[nxsec];
		++m_symbol_nQuote_[symbol];
	}

	return;
}

void ODayOKstock::finish_day()
{
	set_enoughStock();
	set_quoteContinuous();
	set_invertedQuotes();

	return;
}

void ODayOKstock::set_enoughStock()
{
	// enoughStock
	int n_symbol_total = 0;
	int n_symbol_valid_quote = 0;
	int n_symbol_trade = 0;
	int nsymbol_xquote = 0;
	int nsymbol_xtrade = 0;

	int nsymbol_20trade = 0;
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
	int nsymbol_1000quote = 0;
	int nsymbol_2000quote = 0;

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
		if( nq > 1000 )
			++nsymbol_1000quote;
		if( nq > 2000 )
			++nsymbol_2000quote;
	}

	for( map<string, int>::const_iterator it = m_symbol_nTrade_.begin(); it != m_symbol_nTrade_.end(); ++it )
	{
		int nt = it->second;
		if( nt > xtrade_ )
			++nsymbol_xtrade;

		if( nt > 20 )
			++nsymbol_20trade;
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

	if( n_symbol_valid_quote >= nsymbol_quote_ && n_symbol_trade >= nsymbol_trade_
		&& nsymbol_xtrade >= nsymbol_xtrade_ && nsymbol_xquote >= nsymbol_xquote_ )
		enoughStock_ = 1;

	cout << n_symbol_total << " "
		<< n_symbol_valid_quote << " "
		<< n_symbol_trade << " "

		<< nsymbol_20trade << " "
		<< nsymbol_40trade << " "
		<< nsymbol_60trade << " "
		<< nsymbol_80trade << " "
		<< nsymbol_100trade << " "
		<< nsymbol_200trade << " "
		<< nsymbol_200quote << " "
		<< nsymbol_300quote << " "
		<< nsymbol_400quote << " "
		<< nsymbol_500quote << " "
		<< nsymbol_600quote << " "
		<< nsymbol_1000quote << " "
		<< nsymbol_2000quote << " "
		<< endl;

	return;
}

void ODayOKstock::set_quoteContinuous()
{
	// quoteContinuous
	int nQbin_lt_x = 0;
	int nTbin_lt_x = 0;

	int n_interval_2min_quote = ceil(2.0*60.0/(double)interval_quote_);
	for( int i=n_interval_2min_quote; i<vnQuote_.size()-n_interval_2min_quote; ++i )
	{
		//if( !count(skip_interval_quote_.begin(), skip_interval_quote_.end(), i) && vnQuote_[i] < nQbin_min_ )
		if( find(skip_interval_quote_.begin(), skip_interval_quote_.end(), i) == skip_interval_quote_.end()
			&& vnQuote_[i] < nQbin_min_ )
		{
			++nQbin_lt_x;
			if( message_.empty() )
			{
				int seconds = msecOpen_/1000 + i*interval_quote_;
				char when[40];
				sprintf( when, "%02d:%02d ", seconds/60/60, (seconds/60)%60 );
				message_ = (string)"stock: gap at " + when;
			}
		}
	}

	int n_interval_2min_trade = ceil(2.0*60.0/(double)interval_trade_);
	for( int i=n_interval_2min_trade; i<vnTrade_.size()-n_interval_2min_trade; ++i )
	{
		//if( !count(skip_interval_trade_.begin(), skip_interval_trade_.end(), i) && vnTrade_[i] < nTbin_min_ )
		if( find(skip_interval_trade_.begin(), skip_interval_trade_.end(), i) == skip_interval_trade_.end()
			&& vnTrade_[i] < nTbin_min_ )
		{
			++nTbin_lt_x;
			if( message_.empty() )
			{
				int seconds = msecOpen_/1000 + i*interval_trade_;
				char when[40];
				sprintf( when, "%02d:%02d ", seconds/60/60, (seconds/60)%60 );
				message_ = (string)"stock: gap at " + when;
			}
		}
	}
		
	if( 0 == nQbin_lt_x && 0 == nTbin_lt_x )
		quoteContinuous_ = 1;

	cout << nQbin_lt_x << " "
		<< nTbin_lt_x << " "
		<< endl;

	return;
}

void ODayOKstock::set_invertedQuotes()
{
	double inverted_ratio = 0;

	inverted_ratio = (double)(m_symbol_nInvQuote_.size()) / m_symbol_nQuote_.size();
	if( inverted_ratio > inverted_limit_ && message_.empty() )
	{
		char msg[100];
		sprintf( msg, "Inverted tickers more than %.2f per cent", inverted_limit_*100 );
		message_ = (string)msg;
	}

	/*
	inverted_ratio = (double)ninverted_intraday_ / (double)nquote_total_;
	if( inverted_ratio > inverted_limit_ && message_.empty() )
	{
		char msg[100];
		sprintf( msg, "Quotes inverted more than %.2f per cent", inverted_limit_*100 );
		message_ = (string)msg;
	}
	*/
	/*
	{
		int nsymbol = m_symbol_nInvQuote_.size();
		int nsymbol_inverted = 0;
		for( map<string, int>::iterator it = m_symbol_nInvQuote_.begin(); it != m_symbol_nInvQuote_.end(); ++it )
		{
			if( it->second > 0 )
				++nsymbol_inverted;
		}
		inverted_ratio = (double)nsymbol_inverted / (double)nsymbol;
		if( inverted_ratio > inverted_limit_ && message_.empty() )
		{
			char msg[100];
			sprintf( msg, "Tickers with inverted quotes more than %.2f per cent", inverted_limit_*100 );
			message_ = (string)msg;
		}
	}
	*/
		
	if( quoteContinuous_ == 1 )
	{
		if( inverted_ratio < inverted_limit_ )
			quoteContinuous_ = 1;
		else
			quoteContinuous_ = 0;
	}

	cout << inverted_ratio << endl;

	return;
}

int ODayOKstock::get_enoughStock()
{
	return enoughStock_;
}

int ODayOKstock::get_quoteContinuous()
{
	return quoteContinuous_;
}

string ODayOKstock::get_message()
{
	return message_;
}

void ODayOKstock::require_nsymbol_trade( int nsymbol )
{
	nsymbol_trade_ = nsymbol;
	return;
}

void ODayOKstock::require_nsymbol_quote( int nsymbol )
{
	nsymbol_quote_ = nsymbol;
	return;
}

void ODayOKstock::require_nsymbol_xtrade( int nsymbol, int xtrade )
{
	nsymbol_xtrade_ = nsymbol;
	xtrade_ = xtrade;
	return;
}

void ODayOKstock::require_nsymbol_xquote( int nsymbol, int xquote )
{
	nsymbol_xquote_ = nsymbol;
	xquote_ = xquote;
	return;
}

void ODayOKstock::require_nquote_bin( int nquote )
{
	nQbin_min_ = nquote;
	return;
}

void ODayOKstock::require_ntrade_bin( int ntrade )
{
	nTbin_min_ = ntrade;
	return;
}

void ODayOKstock::require_inverted_limit( double limit )
{
	inverted_limit_ = limit;
	return;
}

void ODayOKstock::push_back_skip_interval_quote( int i )
{
	skip_interval_quote_.push_back( i );
	return;
}

void ODayOKstock::push_back_skip_interval_trade( int i )
{
	skip_interval_trade_.push_back( i );
	return;
}