#ifndef __BinXetraBase__
#define __BinXetraBase__
#include <jl_bin/Bin.h>
#include <vector>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinXetraBase : public Bin
{
public:
	BinXetraBase();
	~BinXetraBase();

protected:
	int exCode_;
	std::vector<std::string> split_line_;
};

#endif