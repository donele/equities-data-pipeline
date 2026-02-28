#ifndef __BinXetraTrade__
#define __BinXetraTrade__

#include "BinXetraBase.h"
#include "optionlibs/TickData.h"
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinXetraTrade : public BinXetraBase
{
public:
	BinXetraTrade();
	~BinXetraTrade();

	virtual void make_bin();

protected:
	virtual std::string get_type();
	virtual int get_msecs();
	virtual int get_idate();
	virtual int get_qty();
	virtual double get_prc();
	std::string get_exchange();
	void write_binary( std::map<int, std::map<std::string, std::vector<TradeInfo> > >& m );
};

#endif