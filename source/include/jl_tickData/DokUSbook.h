#ifndef __DokUSbook__
#define __DokUSbook__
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

class CLASS_DECLSPEC DokUSbook : public DayLoop {
public:
	DokUSbook( std::string market, int ndir, bool test );
	virtual ~DokUSbook();

	virtual void day_loop(int startDay, int lastDay);

private:
	bool test_;
	int ndir_;
	int lot_;
	std::string bookname_;
	std::string bookdir_;
	std::string market_;

	bool longTicker_;
	int n_ticker_min_;
	int min_symbol_quote_;
	int nsymbol_xquote_;
	int xquote_;
	int interval_; // seconds
	int max_gap_length_; // seconds
	double max_frac_bad_ticker_;
	double max_frac_cross_time_;
	double max_msecs_single_cross_;
	double max_msecs_ticker_cross_;
	std::string bin_dir_;

	void set_params(int idate);
	void write_db_book(int idate, int dataOK, std::string& message);
  //bool read_book( std::string bin_dir, int idate, OneDayStat* ods, int nTickerMin = 0 );
  bool read_book( std::string market, int idate, OneDayStat* ods, int nTickerMin = 0 );
};

#endif
