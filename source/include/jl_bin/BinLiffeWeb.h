#ifndef __BinLiffeWeb__
#define __BinLiffeWeb__

#include "BinLiffeBase.h"
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinLiffeWeb : public BinLiffeBase
{
public:
	BinLiffeWeb();
	~BinLiffeWeb();

private:
	virtual std::string get_type();
	virtual std::string get_ticker();
	virtual int get_idate();
	virtual int get_msecs();
	virtual int get_qty();
	virtual double get_prc();
};

#endif