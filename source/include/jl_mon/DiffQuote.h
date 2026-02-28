#ifndef __DiffQuote__
#define __DiffQuote__
#include "optionlibs/TickData.h"
#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DiffQuote
{
public:
	DiffQuote(std::string market, std::vector<std::string> dir1, std::vector<std::string> dir2, std::string outdir,
		bool inuniv, int sMult1 = 1, int sMult2 = 1, bool ignoreOddLot = false, bool useMarketOpenClose=true);
	~DiffQuote();

	void set_useAllTickers( bool tf );
	void set_verbose( int level );
	void set_write_root( bool tf );
	void set_n_graph( int n );
	void compare(int day1, int day2);
	void set_price_only( bool tf );
	void set_useMarketOpenClose( bool tf );

private:
	int verbose_;
	bool useAllTickers_;
	bool write_root_;
	bool ignoreOddLot_;
	bool price_only_;
	bool useMarketOpenClose_;
	int n_graph_;
	bool inuniv_;
	int sMult1_;
	int sMult2_;
	double min_price_;
	std::string market_;
	std::vector<std::string> dir1_;
	std::vector<std::string> dir2_;
	std::string outdir_;
};

#endif