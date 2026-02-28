#ifndef __mFtns__
#define __mFtns__
#include <jl_lib/crossCompile.h>
#include <vector>
//#include <fstream>
#include <optionlibs/TickData.h>
//#include <MFramework.h>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

namespace mFtns {
	FUNC_DECLSPEC bool valid_quote(const QuoteInfo& quote, const double medMedSprd = 0., const double minSpreadMMS = 0., const double maxSpreadMMS = 0.);
	FUNC_DECLSPEC bool valid_trade(const TradeInfo& trade);
	FUNC_DECLSPEC void get_mid_series(std::vector<double>& vMid1s, const std::vector<QuoteInfo>* quotes,
		int openMsecs, int closeMsecs, int lagMsecs = 0, bool fill = true, bool remove_cross = false);
};

#endif