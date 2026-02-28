#ifndef __BinEUBook__
#define __BinEUBook__

#include "optionlibs/TickData.h"
#include "euBook.h"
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

class CLASS_DECLSPEC BinEUBook {
public:
	BinEUBook();
	~BinEUBook();

	void set_input_dir(std::string idir);
	void set_output_dir(std::string odir);
	void set_yyyymm( int yyyymm );
	void set_div( int i, int n );
	void set_verbose( bool v );
	std::string get_market();
	//void set_files(std::string odfile, std::string ohfile);
	void add_inputfile(std::string file);
	void make_bin();

private:
	int exCode_;
	int msecEarliest_;
	int yyyymm_;
	int mo_;
	int iDiv_;
	int nDiv_;
	int iMin_;
	int iMax_;
	unsigned uintMax_;
	bool verbose_;
	std::string market_;
	std::string input_dir_;
	std::string output_dir_;
	std::vector<std::string> infiles_;
	std::set<std::string> stocks_;

	std::map<std::string, euBook::Vobe> mobe_;
	std::set<int> dates_;

	bool set_market( std::string& filename );
	void fill_obe_order( std::vector<std::string>& split_line );
	void fill_obe_trade( std::vector<std::string>& split_line );
	void fill_tradeNum( euBook::Vobe& vobe );
	void remove_market_orders( euBook::Vobe& vobe );
	unsigned get_idate( std::string& s );
	unsigned get_msecs( std::string& s );
	//unsigned get_orderID(int idate, int orderNum, unsigned char bs);
	void read_input();
	void write_bin();
	bool selected( std::string& ticker );
	unsigned get_order_type( euBook::VobeIter it );
	void insert_overnight_orders( TickSeries<OrderData>& ts, euBook::Vobe& vobe );
	void insert_order( TickSeries<OrderData>& ts, OrderData& od );
	void update_outstanding_orders( euBook::Vobe& v, euBook::VobeIter it, OrderData& od );
	euBook::VobeIterPair find_equal_range( euBook::VobeIter vobeBegin, euBook::VobeIter vobeEnd, int date);
};

#endif