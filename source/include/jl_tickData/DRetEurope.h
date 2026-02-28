#ifndef __DRetEurope__
#define __DRetEurope__
#include "optionlibs/TickData.h"
#include <jl_lib/DayLoop.h>
#include <jl_tickData/ORet.h>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class ORetPanEU;
class CLASS_DECLSPEC DRetEurope : public DayLoop {
public:
	DRetEurope(std::vector<std::string> markets);
	virtual ~DRetEurope();

	virtual void day_loop(int startDay, int lastDay);

private:
	const static int NM = 4;
	std::vector<std::string> markets_;
	std::vector<std::string> paneu_markets_;
	std::map<std::string, int> write_;

	int get_next_idate(int idate, int delay = 1);
	bool loop_europe( std::string market, ORet& or, int idate, int nTickerMin, bool paneu );
};

#endif