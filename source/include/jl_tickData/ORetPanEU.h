#ifndef __ORetPanEU__
#define __ORetPanEU__
#include <jl_tickData/ORet.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ORetPanEU : public ORet {
public:
	ORetPanEU();
	virtual ~ORetPanEU();

	virtual std::string get_symbol_ret(std::string symbol);
	virtual void average_returns();
	virtual void insert_return( TickStorage<ReturnData>& tsR );
	virtual void read_back( std::string bin_dir, int idate );
	void insert_average_return_paneu( TickStorage<ReturnData>& tsR, std::string symbol );

	void set_market(std::string market);

private:
	std::string market_;
};

#endif