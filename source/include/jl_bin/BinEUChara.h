#ifndef __BinEUChara__
#define __BinEUChara__

#include "BinEUbase.h"

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinEUChara : public BinEUbase
{
public:
	BinEUChara();
	~BinEUChara();

	virtual void make_bin();
	void set_yyyymm(int yyyymm);

protected:
	int yyyymm_;

	//virtual int get_msecs();
	virtual int get_idate();
	//virtual int get_qty();
	//virtual double get_prc();
	virtual std::string get_type();
	int get_cross();
	std::string get_currency();
};

#endif