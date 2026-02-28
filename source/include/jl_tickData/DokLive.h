#ifndef __DokLive__
#define __DokLive__
#include <jl_lib/DayLoop.h>
#include "optionlibs/TickData.h"
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DokLive : public DayLoop {
public:
	DokLive( std::string market, bool bbo, bool book, bool comb, bool test, bool useAllTickers );
	virtual ~DokLive();

	virtual void day_loop(int startDay, int lastDay);

private:
	bool test_;
	bool bbo_;
	bool book_;
	bool comb_;
	bool useAllTickers_;
	bool do_quoteRat_;
	std::string market_;

	bool longTicker_;
	int n_ticker_min_;
	int min_symbol_trade_;
	int min_symbol_quote_;
	int nsymbol_xtrade_;
	int nsymbol_xquote_;
	int xtrade_;
	int xquote_;
	int interval_; // seconds
	int interval_trade_;
	int max_gap_length_; // seconds
	int max_badQuote_length_;
	double max_frac_bad_ticker_;
	double max_frac_cross_time_;
	double max_msecs_single_cross_;
	double max_msecs_ticker_cross_;
	std::string bin_dir_;

	void set_params(int idate);
	void write_db_main( int idate, int qc, int es, int dataOK, const std::string& message);
	void write_db_book( int idate, int dataOK, const std::string& message);
};

#endif