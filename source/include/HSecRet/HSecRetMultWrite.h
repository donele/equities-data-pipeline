#ifndef __HSecRetMultWrite__
#define __HSecRetMultWrite__
#include <HLib/HModule.h>
#include <jl_lib/OneSecRet.h>
#include <optionlibs/TickData.h>
#include <vector>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC HSecRetMultWrite: public HModule {
public:
	HSecRetMultWrite(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HSecRetMultWrite();

	virtual void beginJob();
	virtual void beginMarketDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endMarketDay();
	virtual void endJob();

private:
	bool dataOK_;
	bool writeMarketCashReturn_;
	bool writeMarketFuturesReturn_;
	int msecFillZeros_;
	std::string outdir_;
	std::string basedir_;
	std::vector<std::string> retNames_;

	void fill_zeros(TickSeries<ReturnData>& ts, int msecEnd);
};

#endif
