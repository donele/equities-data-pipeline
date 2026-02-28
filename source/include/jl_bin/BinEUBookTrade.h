#ifndef __BinEUBookTrade__
#define __BinEUBookTrade__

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

class CLASS_DECLSPEC BinEUBookTrade {
public:
	BinEUBookTrade();
	BinEUBookTrade(std::string market);
	~BinEUBookTrade();

	void set_input_dir(std::string idir);
	void set_output_dir(std::string odir);
	void set_yyyymm( int yyyymm );
	void set_div( int i, int n );
	void set_verbose( bool v );
	void set_file(std::string trfile);
	void set_market( std::string& filename );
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
	std::string market_;
	std::string input_dir_;
	std::string output_dir_;
	std::string trfile_;

	std::map<std::string, euBook::Vtre> mtre_;
	std::set<int> dates_;

	void fill_tradeReport( std::vector<std::string>& split_line );
	unsigned get_idate( std::string& s );
	unsigned get_msecs( std::string& s );
	void read_input();
	void write_bin();
	bool selected( std::string& ticker );
	euBook::VtreIterPair find_equal_range( euBook::VtreIter vtreBegin, euBook::VtreIter vtreEnd, int date );
};

#endif