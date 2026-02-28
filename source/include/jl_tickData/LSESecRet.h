#ifndef __LSESecRet__
#define __LSESecRet__

#include "optionlibs/TickData.h"
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class ORet;

class CLASS_DECLSPEC LSESecRet {
public:
	LSESecRet();
	LSESecRet( std::string dir_lse, std::string dir_liffe, int startDay, int lastDay );
	~LSESecRet();

	bool loop_liffe( std::string exchange, ORet* ods, std::string bin_dir );
	bool loop_lse( std::string exchange, ORet* ods, std::string bin_dir );
	std::vector<std::string> get_liffe_names( std::vector<std::string>& temp_names );

private:
	int idate_;
	std::string market_;
	std::string sdate_;
	std::string sdate_prev_;
};

#endif