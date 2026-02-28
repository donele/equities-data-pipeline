#ifndef __OKEnoughStock__
#define __OKEnoughStock__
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

class CLASS_DECLSPEC OKEnoughStock {
public:
	OKEnoughStock();
	OKEnoughStock(std::string market, int idate);
	
  template<typename T> inline void processTicker(const TickSeries<T>* pts, std::string ticker);
	bool isGood(std::string& message, int minNsymbol, int minSymbol_minCnt, int minCnt, std::string source);

private:
	Sessions sessions_;
	std::map<std::string, int> m_symbol_cnt_;
	int* pCnt_;
  void beginTicker(std::string ticker);
  void add(int msecs, std::string symbol);
};

template <typename T> inline void OKEnoughStock::processTicker(const TickSeries<T>* pts, std::string ticker)
{
	int nt = pts -> NTicks();
	if( nt > 0 ) 
	{
		beginTicker(ticker);
		const_cast<TickSeries<T>*>(pts)->StartRead();
		T tickinfo;
		for( int n=0; n<nt; ++n )
		{
			  const_cast<TickSeries<T>*>(pts)->Read(&tickinfo);
			  add(tickinfo.msecs, ticker);
		}
	}
}

#endif
