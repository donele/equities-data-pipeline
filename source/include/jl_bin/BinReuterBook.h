#ifndef __BinReuterBook__
#define __BinReuterBook__
#include <jl_bin/BinReuterBase.h>
#include "optionlibs/TickData.h"
#include <jl_lib/Book.h>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <utility>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinReuterBook : public BinReuterBase{
public:
	//BinReuterBook(std::string market, int idate, int yesterday, std::string indir, std::string outdir);
	BinReuterBook(std::string market, int idate, int yesterday);
	~BinReuterBook();

	void set_verbose( bool v );
	void make_bin();

private:
	unsigned uintMax_;
	bool verbose_;
	int prc_mult_;
	int size_mult_;
	int iBid_;
	int bid_ask_offset_;
	int nField_;
	int idate_;

	bool valid_line( std::vector<std::string>& v );
	void get_file_list();
	bool book_complete( std::vector<std::string>& v, int level );
	void fill_tickSeries( std::vector<std::string>& v, std::vector<std::string>& last_line,
			Book* book, TickSeries<OrderData>* tsO, TickSeries<QuoteInfo>* tsQ );
	Book get_orderbook( std::vector<std::string>& v, std::vector<std::string>& last_line,
			bool pre_open );
	std::vector<QuoteInfo> update_book( Book* book, std::vector<OrderData>& orders );
};

#endif