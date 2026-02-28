#ifndef __MInitModel__
#define __MInitModel__
#include <MFramework/MModuleBase.h>
#include "optionlibs/TickData.h"
#include <boost/thread.hpp>
#include <boost/timer.hpp>
#include <vector>
#include <string>
#include <map>
#include <set>
#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC MInitModel: public MModuleBase {
public:
	MInitModel(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~MInitModel();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	virtual void endMarket();
	virtual void endJob();

private:
	int verbose_;
	bool multiThreadModule_;
	bool multiThreadTicker_;
	bool requireDataOK_;
	int nMaxThreadTicker_;
	int udate_;
	int d1_;
	int d2_;
	int ndatesFront_;
	int ndates_;
	int noosdates_;
	int elapsed_prev_;
	int mem_prev_;
	std::string dateAutoDetect_;
	std::string model_;
	std::string ticker_choice_;
	std::string hffit_base_dir_;
	std::map<std::string, std::vector<std::string> > marketTickers_;
	boost::timer timer_;

	int arg_idate(std::string sdate);
	void set_idate_list_ok();
	void set_idate_list_trade();
	void set_ticker_list();
	void set_uid_list();
	std::string sel_univ();
	int get_idate_from(std::string market, int idate);
	int get_idate_to(std::string market, int idate);
};

#endif
