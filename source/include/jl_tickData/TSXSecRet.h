#ifndef __TSXSecRet__
#define __TSXSecRet__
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
class CLASS_DECLSPEC TSXSecRet {
public:
	TSXSecRet();
	TSXSecRet( int startDay, int lastDay, std::string dirTSX );
	~TSXSecRet();

	bool loop( std::string exchange, ORet* ods, std::string bin_dir );
	std::vector<std::string> get_MNX_names( std::vector<std::string>& temp_names );

private:
	int idate_;
	std::string market_;
	std::string sdate_;
	std::string sdate_prev_;
};

#endif