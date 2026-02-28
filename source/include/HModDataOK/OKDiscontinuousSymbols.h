#ifndef __OKDiscontinuousSymbols__
#define __OKDiscontinuousSymbols__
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

class CLASS_DECLSPEC OKDiscontinuousSymbols {
public:
	OKDiscontinuousSymbols();
	OKDiscontinuousSymbols(std::string market, int idate);

  void processTicker(const TickSeries<QuoteInfo>* ptsQ, std::string ticker, bool inuniv);
	bool isGood(std::string& message, int max_nBadTickers, double max_badRat);

private:
	int msecOpen_;
	int msecClose_;
	int msecHour_;
	int minNquotes_;

	QuoteInfo last_quote_;
	QuoteInfo last_quote_bid_;
	QuoteInfo last_quote_ask_;
	Sessions sessions_;
	std::vector<int> vGap_;
	std::vector<int> vGapBid_;
	std::vector<int> vGapAsk_;
	std::map<std::string, int> mTickerGood_;

	int goodTicker(std::string ticker, std::vector<int>& v);
  void add(QuoteInfo& quote);
  void endTicker(std::string ticker);
};

#endif
