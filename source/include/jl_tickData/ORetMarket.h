#ifndef __ORetMarket__
#define __ORetMarket__
#include <jl_tickData/ORet.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ORetMarket : public ORet {
public:
	ORetMarket(std::string market, int idate);
	virtual ~ORetMarket();

	virtual std::string get_symbol_ret(std::string symbol);
	virtual void insert_return( TickStorage<ReturnData>& tsR );
	virtual void read_back( std::string bin_dir, int idate );

private:
	bool longTicker_;
	std::string market_;
	std::string tickerHead_;
};

#endif