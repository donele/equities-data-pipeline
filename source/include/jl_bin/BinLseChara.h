#ifndef __BinLseChara__
#define __BinLseChara__

#include "optionlibs/TickData.h"
#include "lseBook.h"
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

class CLASS_DECLSPEC BinLseChara {
public:
	BinLseChara();
	~BinLseChara();

	void set_input_dir(std::string idir);
	void set_yyyymm( int yyyymm );
	void set_rewrite( bool tf );
	void set_file(std::string odfile);
	void add_file(std::string file);
	void set_nlines( int n );
	void write_db();

	struct lseCSS {
		std::string curr;
		std::string segm;
		std::string sect;
	};

private:
	int msecEarliest_;
	int yyyymm_;
	int mo_;
	int nlines_max_;
	bool rewrite_;
	std::string market_;
	std::string input_dir_;
	//std::string odfile_;
	std::vector<std::string> infiles_;
	std::map<int, std::map<std::string, struct lseCSS> > m_;

	void read_order_detail();
	void write_chara();
	void fill_map( std::vector<std::string>& split_line );
	unsigned get_idate( std::string& s );
	bool segm_is_domestic( std::string& segm );
};

#endif