#ifndef __BinLiffeBase__
#define __BinLiffeBase__
#include <jl_bin/Bin.h>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinLiffeBase : public Bin
{
public:
	BinLiffeBase();
	~BinLiffeBase();

	void set_ticker_base( std::string ticker );
	virtual void make_bin();

protected:
	int exCode_;
	std::string ticker_base_;
	std::map<std::string, std::string> m_Mmm_MM_;
};

#endif