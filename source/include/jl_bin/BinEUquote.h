#ifndef __BinEUquote__
#define __BinEUquote__
#include "BinEUbase.h"
#include <set>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinEUquote : public BinEUbase
{
public:
	BinEUquote();
	~BinEUquote();

	virtual void make_bin();
	void limit_dates( int dmin, int dmax );

protected:
	int date_min_;
	int date_max_;

	virtual int get_msecs();
	virtual int get_idate();
	virtual int get_qtyBid();
	virtual int get_qtyAsk();
	virtual double get_prcBid();
	virtual double get_prcAsk();
	void get_isin( std::set<std::string>& isins );
};

#endif