#ifndef __BinTSETradeQuote__
#define __BinTSETradeQuote__
#include "BinTSEBase.h"
#include "optionlibs/TickData.h"
#include <string>
#include <vector>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinTSETradeQuote : public BinTSEBase{
public:
	BinTSETradeQuote(std::string market, int idate, int yesterday, std::string indir, std::string outdir);
	~BinTSETradeQuote();

	void set_verbose( bool v );
	void make_bin();

private:
	int exCode_;
	unsigned uintMax_;
	bool verbose_;
	double prc_fac_;

	void get_file_list();
	void fill_tickSeries( std::vector<std::string>& v, std::string ticker,
		TickSeries<QuoteInfo>* tsQ,	TickSeries<TradeInfo>* tsT );
};

#endif