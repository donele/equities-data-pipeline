#ifndef __BinLseTrade__
#define __BinLseTrade__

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

class CLASS_DECLSPEC BinLseTrade {
public:
	BinLseTrade();
	~BinLseTrade();

	void set_input_dir(std::string idir);
	void set_output_dir(std::string odir);
	void set_yyyymm( int yyyymm );
	void set_div( int i, int n );
	void set_verbose( bool v );
	void set_file(std::string trfile);
	void add_file(std::string trfile);
	void make_bin();

private:
	int msecEarliest_;
	int yyyymm_;
	int mo_;
	int iDiv_;
	int nDiv_;
	int iMin_;
	int iMax_;
	int msecOpen_;
	int msecClose_;
	bool verbose_;
	char exCode_;
	std::string input_dir_;
	std::string output_dir_;
	//std::string trfile_;
	std::vector<std::string> infiles_;

	std::map<std::string, lseBook::Vtre> mtre_;
	std::set<int> dates_;

	void fill_tradeReport( std::vector<std::string>& split_line );
	unsigned get_idate( std::string& s );
	unsigned get_msecs( std::string& s );
	void read_input();
	void write_bin();
	bool selected( std::string& ticker );
	bool segm_is_domestic( std::string& segm );
	lseBook::VtreIterPair find_equal_range( lseBook::VtreIter vtreBegin, lseBook::VtreIter vtreEnd, int date );
};

#endif