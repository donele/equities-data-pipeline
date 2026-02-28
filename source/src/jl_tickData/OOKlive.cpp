#include <jl_tickData/OOKlive.h>
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
#include <fstream>
#include <algorithm>
#include <numeric>
#include <iterator>
#include <functional>
using namespace std;

OOKlive::OOKlive(string market, int interval, int interval_trade, bool do_trade, bool do_quoteRat, int idate, vector<string> tickers_inuniverse, bool debug)
:debug_(debug),
interval_quote_(interval),
interval_trade_(interval_trade),
do_trade_(do_trade),
do_quoteRat_(do_quoteRat),
enoughStock_(false),
quoteContinuous_(false),
nquote_total_(0),
nsymbol_trade_(0),
nsymbol_quote_(0),
nsymbol_xtrade_(0),
nsymbol_xquote_(0),
xtrade_(0),
xquote_(0),
max_gap_length_(0),
max_badQuote_length_(0),
max_frac_bad_ticker_(0),
max_frac_cross_time_(0),
max_msecs_single_cross_(),
max_msecs_ticker_cross_(),
min_nTrades_bad_(5),
min_nQuotes_bad_(200),
msecOpen_(mto::msecOpen(market, idate)),
msecClose_(mto::msecClose(market, idate)),
tickers_inuniverse_(tickers_inuniverse),
message_("")
{
	n_interval_quote_ = ceil(((double)msecClose_ - (double)msecOpen_)/1000.0/(double)interval_quote_);
	n_interval_trade_ = ceil(((double)msecClose_ - (double)msecOpen_)/1000.0/(double)interval_trade_);
	vnTrade_.resize(n_interval_trade_);
	vnQuote_.resize(n_interval_quote_);
	vsUpdatingUnivTicker_.resize(n_interval_quote_);
	vnGoodQuote_.resize(n_interval_quote_);
	univ_tickers_ = get_univ_tickers(market, idate);

	//breaks_ = mto::breaks( market );
	int delayOpen = 0;
	int delayClose = 0;
	if( "EM" == market && idate < 20090929 )
		delayOpen = 5; // Borsa Italiana starts continuous trading at 8:05 (London time).
	if( ("EZ" == market) && idate > 20080516 )
	{
		delayOpen = 20;
		delayClose = 15;
	}
	sessions_ = mto::sessions(market, delayOpen, delayClose, 0);
	cs_.reset(market, 99999999);
}

OOKlive::~OOKlive()
{}

void OOKlive::fill_trade(string& symbol, TradeInfo& trade)
{
	s_symbol_total_.insert(symbol);

	int msecs = trade.msecs;
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		int nxsec = floor((double)(msecs - msecOpen_)/1000.0/(double)interval_trade_);
		++vnTrade_[nxsec];
		++m_symbol_nTrade_[symbol];
	}

	return;
}

void OOKlive::fill_quote(string& symbol, QuoteInfo& quote)
{
	++nquote_total_;
	s_symbol_total_.insert(symbol);

	int msecs = quote.msecs;
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		// cross
		cs_.add_quote(quote);

		int nxsec = floor((double)(msecs - msecOpen_)/1000.0/(double)interval_quote_);
		++vnQuote_[nxsec]; // for continuity calculation
		if( binary_search(univ_tickers_.begin(), univ_tickers_.end(), symbol) )
			vsUpdatingUnivTicker_[nxsec].insert(symbol); // updating  universe size ratio
		++m_symbol_nQuote_[symbol]; // for enough stock calculation

		double mid = get_mid( quote.bid, quote.ask );
		if( mid > 0 )
		{
			double sprd = (quote.ask - quote.bid)/mid;
			if( sprd < 0.1 )
				++vnGoodQuote_[nxsec]; // for good quote ratio calculation
		}
	}

	return;
}

void OOKlive::finish_name(string& symbol)
{
	cs_.endTicker();
	m_symbol_maxCross_[symbol] = cs_.get_max_cross();
	m_symbol_sumCross_[symbol] = cs_.get_sum_cross();
	cs_.beginTicker();

	return;
}

void OOKlive::finish_day()
{
	set_enoughStock();
	set_quoteContinuous();

	cout << (enoughStock_ && quoteContinuous_) << " " << message_ << endl;

	return;
}

void OOKlive::set_enoughStock()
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
	if( n_symbol_total > 10 )
	{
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

		if( do_trade_ )
		{
			if( n_symbol_valid_quote >= nsymbol_quote_ && n_symbol_trade >= nsymbol_trade_
				&& nsymbol_xtrade >= nsymbol_xtrade_ && nsymbol_xquote >= nsymbol_xquote_ )
				enoughStock_ = 1;
		}
		else
		{
			if( n_symbol_valid_quote >= nsymbol_quote_ && nsymbol_xquote >= nsymbol_xquote_ )
				enoughStock_ = 1;
		}
	}

	if( !enoughStock_ )
	{
		string this_message = "Not enough stocks; ";
		if( message_.find(this_message, 0) == string::npos )
			message_ += this_message;
	}

	cout << " total: " << n_symbol_total
		<< " valid quote: " << n_symbol_valid_quote
		<< " trade: " << n_symbol_trade << endl;

	cout << nsymbol_20trade << " "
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

void OOKlive::set_quoteContinuous()
{
	int n_symbol_total = s_symbol_total_.size();
	if( n_symbol_total > 10 )
	{
		bool continuity = check_continuity();
		bool inverted = check_inverted();

		quoteContinuous_ = continuity && inverted;
	}
	return;
}

bool OOKlive::check_continuity()
{
	bool quoteContinuous = false;
	bool goodQuoteRat = true;
	if( do_quoteRat_ )
		goodQuoteRat = check_goodQuoteRat();
	if( goodQuoteRat )
		quoteContinuous = check_continuity( vnQuote_, interval_quote_ );

	bool tradeContinuous = false;
	if( do_trade_ )
		tradeContinuous = check_continuity( vnTrade_, interval_trade_ );
	else
		tradeContinuous = true;

	return quoteContinuous && tradeContinuous;
}

bool OOKlive::check_updatingUniv()
{
	bool ret = false;
	if( univ_tickers_.empty() )
		ret = true;
	else
	{
	}
	return true;
}

bool OOKlive::check_goodQuoteRat()
{
	int nBadBins = 0;
	int n_interval_2min = ceil(2.0*60.0/(double)interval_quote_);
	int imax = vnQuote_.size() - n_interval_2min - 1;
	for( int i = n_interval_2min; i <= imax; ++i )
	{
		double nAll = vnQuote_[i];
		double nGood = vnGoodQuote_[i];
		double goodQuoteRat = 1.0;
		bool data_exist = nAll > 20 && nGood > 20;
		int seconds = msecOpen_/1000 + i*interval_quote_;
		bool is_break = find_if(sessions_.begin(), sessions_.end(), bind2nd(inRange(), seconds*1000)) == sessions_.end();
		bool is_end = (i == imax);

		if( !is_break && !is_end && data_exist )
		{
			goodQuoteRat = nGood / nAll;
			if( goodQuoteRat < 0.8 )
			{
				++nBadBins;
			}
		}
	}

	bool ret = true;
	if( nBadBins * interval_quote_ > max_badQuote_length_ ) // seconds
	{
		ret = false;
		message_ += "excessive bad quotes; ";
	}
	cout << nBadBins << endl;

	return ret;
}

bool OOKlive::check_continuity( vector<int>& vn, int interval )
{
	int gap_begins = 0;
	int gap_length = 0;
	vector<int> v_gap_lengths;
	int longest_gap = 0;
	string gap_message = "";

	bool no_data = true;
	int n_interval_2min = ceil(2.0*60.0/(double)interval);
	int imax = vn.size() - n_interval_2min - 1;
	for( int i = n_interval_2min; i <= imax; ++i )
	{
		bool is_gap = vn[i] < 1;
		int seconds = msecOpen_/1000 + i*interval;
		bool is_break = find_if(sessions_.begin(), sessions_.end(), bind2nd(inRange(), seconds*1000)) == sessions_.end();
		bool is_end = (i == imax);

		if( gap_length == 0 && is_gap && !is_break ) // new gap
		{
			gap_begins = seconds;
			gap_length += interval;
		}
		else if( gap_length > 0 && is_gap && !is_break && !is_end ) // continuing gap
		{
			gap_length += interval;
		}
		else if( gap_length > 0 && (!is_gap || is_break || is_end) ) // end of gap
		{
			v_gap_lengths.push_back(gap_length);

			if( !is_end && !no_data )
			{
				char timestamp[10];
				sprintf( timestamp, "%02d:%02d", gap_begins/60/60, (gap_begins/60)%60 );
				if( message_.find(timestamp, 0) == string::npos )
				{
					char this_message[40];
					sprintf( this_message, "%d s gap %s; ", gap_length, timestamp );

					// Select the longest gap.
					if( gap_length > longest_gap )
						gap_message = this_message;
				}
			}
			else if( !is_end && no_data )
			{
				string header = "No data until";
				if( message_.find(header, 0) == string::npos )
				{
					char timestamp[10];
					sprintf( timestamp, "%02d:%02d", seconds/60/60, (seconds/60)%60 );
					char this_message[40];
					sprintf( this_message, "%s %s; ", header.c_str(), timestamp );
					message_ += this_message;
				}
				no_data = false;
			}
			else if( !no_data )
			{
				string header = "No data after";
				char timestamp[10];
				sprintf( timestamp, "%02d:%02d", gap_begins/60/60, (gap_begins/60)%60 );
				if( message_.find(header, 0) == string::npos )
				{
					char this_message[40];
					sprintf( this_message, "%s %s; ", header.c_str(), timestamp );
					message_ += this_message;
				}
			}
			gap_length = 0;
		}

		if( !is_gap )
			no_data = false;
	}

	if( !gap_message.empty() )
		message_ += gap_message;

	sort(v_gap_lengths.begin(), v_gap_lengths.end());
	bool continuous = v_gap_lengths.empty() || *(v_gap_lengths.rbegin()) <= max_gap_length_;

	return continuous;
}

bool OOKlive::check_inverted()
{
	set<string> bad_symbols;
	set<string> good_symbols;
	double tot_lenCross = 0;
	for( set<string>::iterator it = s_symbol_total_.begin(); it != s_symbol_total_.end(); ++it )
	{
		string symbol = *it;
		//if( tickers_inuniverse_.empty() || binary_search(tickers_inuniverse_.begin(), tickers_inuniverse_.end(), symbol) )
		{
			int nt = m_symbol_nTrade_[symbol];
			int nq = m_symbol_nQuote_[symbol];
			int maxCross = m_symbol_maxCross_[symbol];
			int sumCross = m_symbol_sumCross_[symbol];

			if( (!do_trade_ || nt > min_nTrades_bad_) && nq > min_nQuotes_bad_ )
			{
				if( maxCross > max_msecs_single_cross_ || sumCross > max_msecs_ticker_cross_ )
					bad_symbols.insert(symbol);
				else
				{
					good_symbols.insert(symbol);
					tot_lenCross += sumCross;
				}
			}
			else
				good_symbols.insert(symbol);
		}
	}

	if( debug_ )
		copy(bad_symbols.begin(),bad_symbols.end(), ostream_iterator<string>(cout, "\n"));

	int n_bad_symbols = bad_symbols.size();
	double n_symbol_total = n_bad_symbols + good_symbols.size();
	double len_trading = msecClose_ - msecOpen_;
	double frac_bad_symbol = n_bad_symbols / n_symbol_total;
	double frac_cross_time = tot_lenCross / ( (n_symbol_total - n_bad_symbols) * len_trading);

	bool ret1 = frac_bad_symbol < max_frac_bad_ticker_;
	bool ret2 = frac_cross_time < max_frac_cross_time_;

	if( !ret1 )
	{
		char this_message[40];
		sprintf( this_message, "Bad tickers %.2f%%; ", frac_bad_symbol * 100 );
		if( message_.find(this_message, 0) == string::npos )
			message_ += this_message;
	}

	if( !ret2 )
	{
		char this_message[40];
		sprintf( this_message, "Total crossed time %.1e; ", frac_cross_time );
		if( message_.find(this_message, 0) == string::npos )
			message_ += this_message;
	}

	cout << "\t" << frac_bad_symbol << "\t" << frac_cross_time << endl;

	return ret1 && ret2;
}

int OOKlive::get_enoughStock()
{
	return enoughStock_;
}

int OOKlive::get_quoteContinuous()
{
	return quoteContinuous_;
}

string OOKlive::get_message()
{
	return message_;
}

void OOKlive::require_nsymbol_trade( int nsymbol )
{
	nsymbol_trade_ = nsymbol;
	return;
}

void OOKlive::require_nsymbol_quote( int nsymbol )
{
	nsymbol_quote_ = nsymbol;
	return;
}

void OOKlive::require_nsymbol_xtrade( int nsymbol, int xtrade )
{
	nsymbol_xtrade_ = nsymbol;
	xtrade_ = xtrade;
	return;
}

void OOKlive::require_nsymbol_xquote( int nsymbol, int xquote )
{
	nsymbol_xquote_ = nsymbol;
	xquote_ = xquote;
	return;
}

void OOKlive::set_max_gap_length( int l )
{
	max_gap_length_ = l;
	return;
}

void OOKlive::set_max_badQuote_length( int l )
{
	max_badQuote_length_ = l;
	return;
}

void OOKlive::set_max_frac_bad_ticker( double f )
{
	max_frac_bad_ticker_ = f;
	return;
}

void OOKlive::set_max_frac_cross_time( double f )
{
	max_frac_cross_time_ = f;
	return;
}

void OOKlive::set_max_msecs_single_cross( double f )
{
	max_msecs_single_cross_ = f;
	return;
}

void OOKlive::set_max_msecs_ticker_cross( double f )
{
	max_msecs_ticker_cross_ = f;
	return;
}