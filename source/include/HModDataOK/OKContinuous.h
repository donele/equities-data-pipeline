#ifndef __OKContinuous__
#define __OKContinuous__
#include <jl_lib.h>
#include <optionlibs/TickData.h>
#include <string>
#include <vector>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OKContinuous {
public:
	OKContinuous();
	OKContinuous(std::string market, int idate);

	template <typename T> inline void processTicker(const TickSeries<T>* pts);
	bool isGood(std::string& message, int min_count, int max_gap_length, int max_gap_lengh_sum, std::string source = "");

private:
	int N_;
	int interval_; // second.
	int msecOpen_;
	int msecClose_;

	Sessions sessions_;
	std::vector<int> vCount_;
	void add(int msecs);
};

template <typename T> inline void OKContinuous::processTicker(const TickSeries<T>* pts)
{
  int nt = pts->NTicks();
	if( nt > 0 )
  {
    const_cast<TickSeries<T>*>(pts)->StartRead();
	  T tickinfo;
	  for( int n=0; n<nt; ++n )
    {
	    const_cast<TickSeries<T>*>(pts)->Read(&tickinfo);
      add(tickinfo.msecs);
    }
  }
}

#endif
