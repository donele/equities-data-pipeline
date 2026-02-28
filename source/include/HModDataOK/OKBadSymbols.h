#ifndef __OKBadSymbols__
#define __OKBadSymbols__
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <string>
#include <vector>
#include <set>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OKBadSymbols {
public:
	OKBadSymbols();
	OKBadSymbols(std::string market, int idate);

  void processTicker(const TickSeries<QuoteInfo>* ptsQ, std::string ticker, bool inuniv);
	//void add_trade(int msecs, std::string symbol);
	bool isGood(std::string& message, int max_msecs_single_cross, int max_msecs_ticker_cross, double max_frac_bad_ticker, double max_frac_cross_time);

private:
	Sessions sessions_;
	int min_nTrades_;
	int min_nQuotes_;

	int nQuotes_;
	int nTrades_;
	int nTrades_total_;
	CrossStat cs_;
	std::set<std::string> s_symbol_total_;
	std::map<std::string, int> m_symbol_cnt_;
	std::map<std::string, int> m_symbol_nTrade_;
	std::map<std::string, int> m_symbol_nQuote_;
	std::map<std::string, int> m_symbol_maxCross_;
	std::map<std::string, int> m_symbol_sumCross_;
  void add_quote(QuoteInfo& quote, std::string symbol);
  void endTicker(std::string ticker);
};

#endif
