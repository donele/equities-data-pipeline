#ifndef __Tob2Nbbo__
#define __Tob2Nbbo__
#include <optionlibs/TickData.h>
#include <string>
#include <map>

class Tob2Nbbo {
public:
	Tob2Nbbo(){}
	Tob2Nbbo(std::string ticker, int idate);
	typedef std::vector<QuoteInfo>::iterator vqi;
	void add_book(std::string book, vqi itBegin, vqi itEnd);
	bool advance();
	bool update_quote();
	QuoteInfo get_quote();

private:
	std::string ticker_;
	int idate_;
	int msecs_;
	QuoteInfo quote_;
	std::map<std::string, std::pair<vqi, vqi> > mIters_;
	std::map<std::string, vqi> mEnds_;

	void update_bid( QuoteInfo& nbboQuoteBid, QuoteInfo& tobQuote );
	void update_ask( QuoteInfo& nbboQuoteAsk, QuoteInfo& tobQuote );
};

#endif