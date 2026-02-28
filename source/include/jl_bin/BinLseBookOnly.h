#ifndef __BinLseBookOnly__
#define __BinLseBookOnly__

#include "optionlibs/TickData.h"
#include "lseBook.h"
#include <string>
#include <vector>
#include <set>
#include <utility>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinLseBookOnly {
public:
	BinLseBookOnly();
	~BinLseBookOnly();

	void set_input_dir(std::string idir);
	void set_output_dir(std::string odir);
	void set_yyyymm( int yyyymm );
	void set_div( int i, int n );
	void set_verbose( bool v );
	void set_files(std::string odfile, std::string ohfile);
	void add_file(std::string aFile);
	void make_bin();

private:
	int msecEarliest_;
	int yyyymm_;
	int mo_;
	int iDiv_;
	int nDiv_;
	int iMin_;
	int iMax_;
	unsigned uintMax_;
	bool verbose_;
	std::string input_dir_;
	std::string output_dir_;
	//std::string odfile_;
	//std::string ohfile_;
	std::vector<std::string> infiles_;

	std::map<std::string, lseBook::Vobe> mobe_;
	std::set<int> dates_;

	void fill_obe_orderHistory( std::vector<std::string>& split_line );
	void fill_obe_orderDetail( std::vector<std::string>& split_line );
	unsigned get_idate( std::string& s );
	unsigned get_msecs( std::string& s );
	void set_prices( lseBook::Vobe& vobe );
	void read_input();
	void write_bin();
	bool selected( std::string& ticker );
	bool segm_is_domestic( std::string& segm );
	unsigned get_order_type( lseBook::VobeIter it );
	void insert_overnight_orders( TickSeries<OrderData>& ts, lseBook::Vobe& vobe );
	void insert_order( TickSeries<OrderData>& ts, OrderData& od );
	void update_outstanding_orders( lseBook::Vobe& v, lseBook::VobeIter it, OrderData& od );
	lseBook::VobeIterPair find_equal_range( lseBook::VobeIter vobeBegin, lseBook::VobeIter vobeEnd, int date);
};

#endif