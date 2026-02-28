#ifndef __mto__
#define __mto__
#include <jl_lib/crossCompile.h>
#include <string>
#include <vector>

namespace mto {
	FUNC_DECLSPEC std::string ex(std::string m);
	FUNC_DECLSPEC std::string country(std::string m);
	FUNC_DECLSPEC std::string MIC(std::string m);
	FUNC_DECLSPEC std::string exRIC(std::string m);
	FUNC_DECLSPEC std::string tz(std::string m, int idate = 0);
	FUNC_DECLSPEC std::string region(std::string m);
	FUNC_DECLSPEC bool isInternational(std::string m);
	FUNC_DECLSPEC std::string region_long(std::string m);
	FUNC_DECLSPEC std::string code(std::string m);
	FUNC_DECLSPEC int exFlag(std::string m);
	FUNC_DECLSPEC bool longTicker(std::string m);
	FUNC_DECLSPEC std::string uidHead(std::string m);
	FUNC_DECLSPEC std::string hf(std::string m);
	FUNC_DECLSPEC std::string hfpar(std::string m, int idate);
	FUNC_DECLSPEC std::string hfdbg(std::string m);
	FUNC_DECLSPEC std::string hfo(std::string m, int idate = 0);
	FUNC_DECLSPEC std::string ok(std::string m);
	FUNC_DECLSPEC std::string th(std::string m);
	FUNC_DECLSPEC std::string bindir(std::string m, int idate);
	FUNC_DECLSPEC std::string bindirBook(std::string m, int idate);
	FUNC_DECLSPEC std::string bindirReturn(std::string m, int idate);
	FUNC_DECLSPEC std::string bindirFuture(std::string m, int idate);
	FUNC_DECLSPEC std::string nbbodir(std::string m, int idate);
	FUNC_DECLSPEC std::vector<std::string> bindirs(std::string m, int idate);
	FUNC_DECLSPEC std::vector<std::string> nbbodirs(std::string m, int idate);
	FUNC_DECLSPEC std::vector<std::string> bindirsBook(std::string m, int idate);
	FUNC_DECLSPEC std::string extel(std::string m);
	FUNC_DECLSPEC std::string extelCountry(std::string m);
	FUNC_DECLSPEC std::string city(std::string m);
	FUNC_DECLSPEC std::string currQAI(std::string m);
	FUNC_DECLSPEC std::string currISO(std::string m);
	FUNC_DECLSPEC std::string currChara(std::string m);
	FUNC_DECLSPEC double currWgt(std::string m);
	FUNC_DECLSPEC double fee_bpt(std::string m);
	FUNC_DECLSPEC std::string selChara(int idate);
	FUNC_DECLSPEC std::string selChara(std::string m, int idate);
	FUNC_DECLSPEC std::string selChara(std::string m, int idate0, int idata1);
	FUNC_DECLSPEC std::string selOrder(std::string m, int idate);
	FUNC_DECLSPEC std::string selVal(std::string m);
	FUNC_DECLSPEC std::string selInfo(std::string m);
	FUNC_DECLSPEC std::string selType(std::string m);
	FUNC_DECLSPEC std::string selTypeTight(std::string m);
	FUNC_DECLSPEC std::string ts(std::string m);
	FUNC_DECLSPEC std::string compTicker(std::string m);
	FUNC_DECLSPEC std::string compTicker(std::string m, int idate);
	FUNC_DECLSPEC std::string compTicker(std::string ticker, std::string market);
	FUNC_DECLSPEC std::string compTicker(std::string ticker, std::string market, int idate);
	FUNC_DECLSPEC std::vector<std::string> compTickers(std::vector<std::string>& tickers, std::string market);
	FUNC_DECLSPEC std::string retName(std::string m);
	FUNC_DECLSPEC std::string andMarketSel(std::string m);
	FUNC_DECLSPEC int msecOpen(std::string m, int idate = 99999999);
	FUNC_DECLSPEC int msecClose(std::string m, int idate = 99999999);
	FUNC_DECLSPEC std::vector<std::pair<int, int> > breaks(std::string market, int delay = 0, int idate = 99999999);
	FUNC_DECLSPEC std::vector<std::pair<int, int> > sessions(std::string market, int delayOpen = 0, int delayClose = 0, int delayOther = 0, int idate = 99999999);
	FUNC_DECLSPEC bool dataOK(std::string market, int idate);
	FUNC_DECLSPEC std::vector<int> dates(std::string market, int d1, int d2);
	FUNC_DECLSPEC int lotSize(std::string market, int idate);
	FUNC_DECLSPEC double convertPriceQAItoChara(double qai_price, std::string currQAI);
}

#endif
