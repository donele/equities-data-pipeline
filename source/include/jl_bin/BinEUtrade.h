#ifndef __BinEUtrade__
#define __BinEUtrade__

#include "BinEUbase.h"

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinEUtrade : public BinEUbase
{
public:
	BinEUtrade();
	~BinEUtrade();

	virtual void make_bin();

protected:
	virtual int get_msecs();
	virtual int get_idate();
	virtual int get_qty();
	virtual double get_prc();
	virtual std::string get_type();
	int get_cross();
};

#endif