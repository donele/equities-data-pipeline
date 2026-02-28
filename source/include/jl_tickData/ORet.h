#ifndef __ORet__
#define __ORet__

#include "optionlibs/TickData.h"
#include <string>
#include <vector>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ORet {
public:
	ORet();
	virtual ~ORet();

	void set_debug_output( std::string filename );
	void fill_quote(std::string symbol, QuoteInfo& quote);

	virtual std::string get_symbol_ret(std::string symbol) = 0;
	void calculate_return(bool average = true);

	virtual void average_returns();
	virtual void insert_return( TickStorage<ReturnData>& tsR ) = 0;
	void insert_each_return( TickStorage<ReturnData>& tsR );
	void insert_average_return( TickStorage<ReturnData>& tsR, std::string symbol );

	virtual void read_back( std::string bin_dir, int idate ) = 0;
	void read_back_each( std::string bin_dir, int idate, bool longTicker = false );
	void read_back_average( std::string bin_dir, int idate, std::string symbol, bool longTicker = false );

protected:
	bool verbose_;
	std::string debug_output_;
	int msecOpen_;
	int msecClose_;
	std::map<std::string, std::vector<double> > mvMsec_;
	std::map<std::string, std::vector<double> > mvBid_;
	std::map<std::string, std::vector<double> > mvAsk_;
	std::map<std::string, std::vector<double> > mvRet_;
	std::vector<double> vAvgSecRet_;
};

#endif