#ifndef __HSecRetMultCap__
#define __HSecRetMultCap__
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

class CLASS_DECLSPEC HSecRetMultCap: public HModule {
public:
	HSecRetMultCap(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HSecRetMultCap();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginMarketDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endMarketDay();
	virtual void endMarket();
	virtual void endJob();

private:
	std::string outdir_;
	std::vector<std::string> markets_;

	void set_idate_list();
	int get_next_idate(int idate, int delay);
	void get_ticker_cap(std::map<std::string, double>& mapTickerCap, int idate );
	double get_market_cap(double price, std::string curr, double shareOut, int idate);
	void get_tickers_lists( std::set<std::string>& sTicker, std::set<std::string>& sTickerHiCap, std::set<std::string>& sTickerLoCap,
		std::map<std::string, double>& mapTickerCap );
	void read_quotes(OneSecRet& ret, std::set<std::string>& sTicker, int idate);
};

#endif
