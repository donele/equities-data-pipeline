#ifndef __HSecRetMult__
#define __HSecRetMult__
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

class CLASS_DECLSPEC HSecRetMult: public HModule {
public:
	HSecRetMult(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HSecRetMult();

	virtual void beginJob();
	//virtual void beginMarket();
	virtual void beginDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	//virtual void endMarket();
	virtual void endJob();

private:
	bool write_;
	std::string outdir_;
	std::vector<std::string> markets_;
	std::string retName_;
	//OneSecRet ret_;

	void get_tickers(std::set<std::string>& sTicker, int idate );
	void read_quotes(OneSecRet& ret, std::set<std::string>& sTicker, int idate);
	void calculate_market_cap_returns(OneSecRet& ret, int idate);
	void get_ticker_cap(std::map<std::string, double>& mapTickerCap, int idate );
	//double get_market_cap(double price, std::string curr, double shareOut, int idate);
	void get_tickers_lists( std::set<std::string>& sTickerHiCap, std::set<std::string>& sTickerLoCap,
		std::map<std::string, double>& mapTickerCap );
};

#endif
