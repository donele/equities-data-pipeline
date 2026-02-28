#ifndef __Trade2Nbbo__
#define __Trade2Nbbo__
#include <optionlibs/TickData.h>
#include <string>
#include <map>

class Trade2Nbbo {
public:
	Trade2Nbbo(){}
	Trade2Nbbo(std::string ticker, int idate);

	typedef std::vector<TradeInfo>::iterator vti;

	void add_book(std::string book, vti itBegin, vti itEnd);
	bool advance();
	TradeInfo get_trade();

private:
	std::string ticker_;
	int idate_;
	TradeInfo trade_;
	std::map<std::string, std::pair<vti, vti> > mIters_;
	std::map<std::string, vti> mEnds_;
};

#endif