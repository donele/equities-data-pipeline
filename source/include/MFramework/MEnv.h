#ifndef __MEnv__
#define __MEnv__
#include <string>
#include <vector>
#include <MFramework.h>
#include <MUtil.h>
#include <boost/thread.hpp>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC MEnv {
public:
	static MEnv* Instance();
	void initialize();
	bool multiThread() const;
	bool multiThreadModule;
	bool multiThreadTicker;
	int nMaxThreadTicker;
	int udate;
	//int iMarketRep;
	//int marketRep;
	std::string loopingOrder;
	std::string sourceFlag;
	std::vector<std::string> markets;
	std::string hffit_base_dir;
	std::vector<int> idates;
	std::map<std::string, std::vector<int> > midates;
	std::vector<std::string> tickersDebug;
	std::vector<std::string> tickers;
	std::string market;
	std::string model;
	int nTickerMax;
	int idate;
	int d1;
	int d2;

	hff::IndexFilters indexFilters;
	hff::LinearModel linearModel;
	hff::NonLinearModel nonLinearModel;
	FutSigPar futSigPar;

	boost::mutex io_mutex;
	boost::mutex event_mutex;

private:
	static MEnv* instance_;
	struct Cleaner { ~Cleaner(); };
	friend struct Cleaner;
	MEnv();
	MEnv( const MEnv& );
	const MEnv& operator=( const MEnv& );
};

#endif
