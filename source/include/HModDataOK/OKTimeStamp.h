#ifndef __OKTimeStamp__
#define __OKTimeStamp__
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <string>
#include <vector>
#include <set>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OKTimeStamp {
public:
	OKTimeStamp();
	OKTimeStamp(std::string market, int idate);

	template<typename T> void processTicker(const TickSeries<T>* pts, std::string ticker, bool isEquity);
	// void processTicker(const TickSeries<OrderData>* ptsO, std::string ticker, bool isEquity);
	bool isGood(std::string& message, std::string source);
  
private:
	Sessions sessions_;
	int last_msecs_;
	int bad_msecs_;
	int nTicker_;
	std::map<std::string, int> mTickerBadTS_;
	void add(int msecs, std::string symbol);
	void endTicker(std::string ticker);
};

template<typename T> void OKTimeStamp::processTicker(const TickSeries<T>* pts, std::string ticker, bool isEquity)
{
	int nt = pts->NTicks();
	const_cast<TickSeries<T>* >(pts) -> StartRead();
	T tickinfo;
	for(int n = 0; n != nt; ++n)
	{
   		const_cast<TickSeries<T>* >(pts) -> Read(&tickinfo);
		if( isEquity )
			add(tickinfo.msecs, ticker);
	}
	endTicker(ticker);
}
#endif
