#ifndef __ODayOKstock__
#define __ODayOKstock__

#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <string>
#include <fstream>
#include <map>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ODayOKstock : public OneDayStat {
public:
	ODayOKstock();
	ODayOKstock(int interval);
	ODayOKstock(int interval_quote, int interval_trade);
	virtual ~ODayOKstock();

	virtual void fill_trade(std::string& symbol, TradeInfo& trade);
	virtual void fill_quote(std::string& symbol, QuoteInfo& quote);
	virtual void finish_day();

	int get_enoughStock();
	int get_quoteContinuous();
	std::string get_message();
	void require_nsymbol_trade( int nsymbol );
	void require_nsymbol_quote( int nsymbol );
	void require_nsymbol_xtrade( int nsymbol, int xtrade );
	void require_nsymbol_xquote( int nsymbol, int xquote );
	void require_nquote_bin( int nquote );
	void require_ntrade_bin( int ntrade );
	void require_inverted_limit( double limit );
	void push_back_skip_interval_quote( int i );
	void push_back_skip_interval_trade( int i );

private:
	int interval_quote_;
	int interval_trade_;
	int nsymbol_trade_;
	int nsymbol_quote_;
	int nsymbol_xtrade_;
	int nsymbol_xquote_;
	int xtrade_;
	int xquote_;
	int nQbin_min_;
	int nTbin_min_;
	double inverted_limit_;
	int n_interval_quote_;
	int n_interval_trade_;
	int msecOpen_;
	int msecClose_;
	int enoughStock_;
	int quoteContinuous_;
	std::string message_;

	// for enoughStock
	std::set<std::string> s_symbol_total_;
	std::map<std::string, int> m_symbol_nTrade_;
	std::map<std::string, int> m_symbol_nQuote_;
	int n_symbol_total_;
	int n_symbol_valid_quote_;
	int n_symbol_trade_;

	// for quoteContinuous
	int nquote_total_;
	std::vector<int> vnTrade_;
	std::vector<int> vnQuote_;
	std::vector<int> skip_interval_quote_;
	std::vector<int> skip_interval_trade_;

	// for invertedQuotes
	std::map<std::string, int> m_symbol_nInvQuote_;

	void set_enoughStock();
	void set_quoteContinuous();
	void set_invertedQuotes();
};

#endif