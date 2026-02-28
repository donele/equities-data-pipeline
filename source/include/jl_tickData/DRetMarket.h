#ifndef __DRetMarket__
#define __DRetMarket__
#include <jl_tickData/ORet.h>
#include <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DRetMarket : public DayLoop {
public:
	DRetMarket(std::string market);
	virtual ~DRetMarket();

	virtual void day_loop(int startDay, int lastDay);
	void set_bin_dir( std::string bin_dir );

private:
	std::string market_;
	std::string bin_dir_;
	bool longTicker_;

	bool loop_ret( ORet* oret, int idate, int nTickerMin );
};


#endif