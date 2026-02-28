#ifndef __BinXetraQuote__
#define __BinXetraQuote__

#include "BinXetraBase.h"
#include "optionlibs/TickData.h"
#include <map>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinXetraQuote : public BinXetraBase
{
public:
	BinXetraQuote();
	~BinXetraQuote();

	virtual void make_bin();
	void limit_dates( int dmin, int dmax );

protected:
	int date_min_;
	int date_max_;

	std::string get_type();
	int get_msecs();
	int get_idate();
	int get_qty();
	double get_prc();
	void write_binary( std::map<int, std::map<std::string, std::vector<QuoteInfo> > >& m );
};

#endif