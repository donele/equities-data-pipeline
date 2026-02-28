#ifndef __ODayOKMNX__
#define __ODayOKMNX__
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

class CLASS_DECLSPEC ODayOKMNX : public OneDayStat {
public:
	ODayOKMNX();
	ODayOKMNX(int interval);
	virtual ~ODayOKMNX();

	virtual void fill_trade(std::string& symbol, TradeInfo& trade);
	virtual void fill_quote(std::string& symbol, QuoteInfo& quote);
	virtual void finish_day();

	int get_futureContinuous();
	std::string get_message();

private:
	int x_;
	int n_inverted_;
	int n_xsec_day_;
	int msecs_open_;
	int msecs_close_;
	int futureContinuous_;
	std::string message_;

	// for enoughStock
	std::set<std::string> s_symbol_total_;
	int n_symbol_total_;
	int n_symbol_valid_quote_;

	// for quoteContinuous
	std::vector<int> vnQuote_;

	// for enoughStock
	std::map<std::string, int> m_symbol_nQuote_;
};

#endif