#ifndef __OKBadQuotes__
#define __OKBadQuotes__
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <string>
#include <vector>
#include <set>
#include <map>
#include "optionlibs/TickData.h"

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OKBadQuotes {
public:
	OKBadQuotes();
	OKBadQuotes(std::string market, int idate);

	void processTicker(const TickSeries<QuoteInfo>* ptsQ, std::string ticker, bool inuniv);
	bool isGood(std::string& message, int max_badQuote_length, double max_badQuote_rat);

private:
	int interval_;
	int N_;
	int msecOpen_;
	int msecClose_;
	Sessions sessions_;
	QuoteInfo last_quote_;

	std::vector<int> vnQuote_;
	std::vector<int> vnGoodQuote_;
	std::map<std::string, int> mTickerBadCnt_;

	bool valid_price(const QuoteInfo& lastQuote, const QuoteInfo& quote);
	void add(QuoteInfo& quote, std::string symbol);
	void endTicker();
};

#endif
