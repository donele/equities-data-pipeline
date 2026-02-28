#ifndef __HSecRetIndexFutures__
#define __HSecRetIndexFutures__
#include <HLib/HModule.h>
#include <jl_lib/OneSecRet.h>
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

class CLASS_DECLSPEC HSecRetIndexFutures: public HModule {
public:
	HSecRetIndexFutures(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HSecRetIndexFutures();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginMarketDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endMarketDay();
	virtual void endMarket();
	virtual void endDay();
	virtual void endJob();

private:
	bool debug_;
	//int msecFillZeros_;
	bool write_;
	std::string e5Name_;
	std::string mktName_;

	bool data_ok(std::string market, int idate);
	bool data_ok_simple(std::string market, int idate);
	void read_quotes(OneSecRet& ret, std::string market, int idate, std::string ticker);
	std::string get_indir(std::string market);
	std::string get_outdir(std::string market);
	//void fill_zeros(TickSeries<ReturnData>& ts, int msecEnd);
};

#endif
