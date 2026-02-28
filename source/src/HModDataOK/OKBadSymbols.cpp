#include <HModDataOK/OKBadSymbols.h>
#include <jl_lib.h>
using namespace std;

OKBadSymbols::OKBadSymbols()
{}

OKBadSymbols::OKBadSymbols(string market, int idate)
:min_nQuotes_(200),
min_nTrades_(5),
nQuotes_(0),
nTrades_(0),
nTrades_total_(0)
{
	int delayOpen = 0;
	int delayClose = 0;
	if( "CL" == market )
		delayClose = 15 * 60;
	sessions_ = Sessions(market, idate, delayOpen, delayClose);
	cs_.reset(market, idate);
}

void OKBadSymbols::add_quote(QuoteInfo& quote, string symbol)
{
	bool in_session = sessions_.inSession(quote.msecs);
	if( in_session )
	{
		cs_.add_quote(quote);
		++nQuotes_;
	}
	return;
}

void OKBadSymbols::processTicker(const TickSeries<QuoteInfo> *ptsQ, std::string ticker, bool inuniv)
{
  int ntq = ptsQ->NTicks();
	if( ntq > 0 && inuniv )
  {
		const_cast<TickSeries<QuoteInfo>*>(ptsQ)->StartRead();
		QuoteInfo quote;
		for( int n=0; n<ntq; ++n )
		{
		  const_cast<TickSeries<QuoteInfo>*>(ptsQ)->Read(&quote);	
	    add_quote(quote, ticker);
		}
  }
  endTicker(ticker);
}

//void OKBadSymbols::add_trade(int msecs, string symbol)
//{
	//bool in_session = sessions_.inSession(msecs);
	//if( in_session )
	//{
	//	++nTrades_;
	//	++nTrades_total_;
	//}
	//return;
//}

void OKBadSymbols::endTicker(string ticker)
{
	cs_.endTicker();
	m_symbol_maxCross_[ticker] = cs_.get_max_cross();
	m_symbol_sumCross_[ticker] = cs_.get_sum_cross();
	cs_.beginTicker();

	m_symbol_nQuote_[ticker] = nQuotes_;
	m_symbol_nTrade_[ticker] = nTrades_;
	nQuotes_ = 0;
	nTrades_ = 0;

	s_symbol_total_.insert(ticker);
	return;
}

bool OKBadSymbols::isGood(string& message, int max_msecs_single_cross, int max_msecs_ticker_cross, double max_frac_bad_ticker, double max_frac_cross_time)
{
	set<string> bad_symbols;
	set<string> good_symbols;
	double tot_lenCross = 0;
	for( set<string>::iterator it = s_symbol_total_.begin(); it != s_symbol_total_.end(); ++it )
	{
		string symbol = *it;
		int nt = m_symbol_nTrade_[symbol];
		int nq = m_symbol_nQuote_[symbol];
		int maxCross = m_symbol_maxCross_[symbol];
		int sumCross = m_symbol_sumCross_[symbol];

		if( (nTrades_total_ == 0 || nt > min_nTrades_) && nq > min_nQuotes_ )
		{
			if( maxCross > max_msecs_single_cross || sumCross > max_msecs_ticker_cross )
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

	int n_bad_symbols = bad_symbols.size();
	double n_symbol_total = n_bad_symbols + good_symbols.size();

	bool ret = true;
	if( n_symbol_total > 0 )
	{
		double len_trading = sessions_.length();
		double frac_bad_symbol = n_bad_symbols / n_symbol_total;
		double frac_cross_time = tot_lenCross / ( (n_symbol_total - n_bad_symbols) * len_trading);

		bool ret1 = frac_bad_symbol < max_frac_bad_ticker;
		bool ret2 = frac_cross_time < max_frac_cross_time;
		ret = ret1 && ret2;

		if( !ret1 )
		{
			char this_message[40];
			sprintf( this_message, "Crossed tickers %.2f%%", frac_bad_symbol * 100 );
			message = this_message;
		}
		else if( !ret2 )
		{
			char this_message[40];
			sprintf( this_message, "Total crossed time %.1e", frac_cross_time );
			message = this_message;
		}

		// Print.
		printf("> Frac bad symbol: %.3f, cross time: %.1e\n", frac_bad_symbol, frac_cross_time);
	}

	return ret;
}
