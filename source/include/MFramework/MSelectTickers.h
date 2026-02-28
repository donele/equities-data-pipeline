#ifndef __MSelectTickers__
#define __MSelectTickers__
#include <MFramework/MModuleBase.h>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <jl_lib/crossCompile.h>

class CLASS_DECLSPEC MSelectTickers: public MModuleBase {
public:
	MSelectTickers(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~MSelectTickers();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void endMarket();
	virtual void endJob();

private:
	int verbose_;
	std::string ticker_choice_;
	std::map<std::string, std::vector<std::string> > marketTickers_;

	void set_ticker_list();
	void set_uid_list();
	std::string sel_univ();
	int get_idate_from(std::string market, int idate);
	int get_idate_to(std::string market, int idate);
};

#endif
