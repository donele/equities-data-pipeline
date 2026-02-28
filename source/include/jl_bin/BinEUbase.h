#ifndef __BinEUbase__
#define __BinEUbase__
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

class CLASS_DECLSPEC BinEUbase : public Bin
{
public:
	BinEUbase();
	~BinEUbase();

protected:
	int exCode_;
	std::string market_;
	std::vector<std::string> split_line_;

	bool set_market( std::string& filename );
};

#endif