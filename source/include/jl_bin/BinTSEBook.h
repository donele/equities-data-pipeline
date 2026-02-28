#ifndef __BinTSEBook__
#define __BinTSEBook__
#include <jl_bin/BinTSEBase.h>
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

class CLASS_DECLSPEC BinTSEBook : public BinTSEBase{
public:
	BinTSEBook(std::string market, int idate, int yesterday, std::string indir, std::string outdir);
	~BinTSEBook();

	void set_verbose( bool v );
	void make_bin();

private:
	unsigned uintMax_;
	bool verbose_;
	int prc_mult_;

	void get_file_list();
	bool book_complete( std::vector<std::string>& v, int level );
	void fill_tickSeries( std::vector<std::string>& v, std::vector<std::string>& last_line,
		Book* book,	TickSeries<OrderData>* tsO,	TickSeries<QuoteInfo>* tsQ, int* recovered );
	Book get_orderbook( std::vector<std::string>& v, std::vector<std::string>& last_line,
		bool pre_open, int* recovered );
	std::vector<QuoteInfo> update_book( Book* book, std::vector<OrderData>& orders );
};

#endif