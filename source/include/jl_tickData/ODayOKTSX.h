#ifndef __ODayOKTSX__
#define __ODayOKTSX__
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ODayOKTSX : public OneDayStat {
public:
	ODayOKTSX();
	ODayOKTSX(int interval);
	virtual ~ODayOKTSX();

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

private:
	int x_;
	int nsymbol_trade_;
	int nsymbol_quote_;
	int nsymbol_xtrade_;
	int nsymbol_xquote_;
	int xtrade_;
	int xquote_;
	int n_xsec_day_;
	int msecs_open_;
	int msecs_close_;
	int enoughStock_;
	int quoteContinuous_;
	std::string message_;

	// for enoughStock
	std::set<std::string> s_symbol_total_;
	int n_symbol_total_;
	int n_symbol_valid_quote_;
	int n_symbol_trade_;

	// for quoteContinuous
	std::vector<int> vnTrade_;
	std::vector<int> vnQuote_;

	// for enoughStock
	std::map<std::string, int> m_symbol_nTrade_;
	std::map<std::string, int> m_symbol_nQuote_;
};

#endif