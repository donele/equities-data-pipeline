#ifndef __HSecRet__
#define __HSecRet__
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

class CLASS_DECLSPEC HSecRet: public HModule {
public:
	HSecRet(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HSecRet();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginMarketDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endMarketDay();
	virtual void endMarket();
	virtual void endJob();

private:
	bool write_;
	std::string outdir_;
	bool averageReturn_;
	std::string avgRetName_;
	OneSecRet ret_;
};

#endif
