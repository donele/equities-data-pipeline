#ifndef __USnbbo__
#define __USnbbo__
#include <string>
#include <vector>
#include <map>
#include "optionlibs/TickData.h"

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC USnbbo {
public:
	USnbbo(std::vector<std::string> markets);
	void nbbo_dir(std::string nbbo_dir);
	void tob_dir(std::string tob_dir);
	void ticker(std::string ticker);
	void nDiv(int n);
	void run(int d1, int d2);
	typedef std::vector<QuoteInfo>::iterator vqi;
/*
private:
	class Tob2Nbbo {
	public:
		Tob2Nbbo(){}
		Tob2Nbbo(std::string ticker, int idate);
		void add_market(std::string market, vqi itBegin, vqi itEnd);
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
	};*/

private:
	int idate_;
	int nDiv_;
	std::string nbbo_dir_;
	std::string tob_dir_;
	std::string ticker_;
	std::vector<std::string> markets_;
	std::vector<std::string> bookSources_;
	std::vector<TickStorage<QuoteInfo> > vts_;
	std::map<std::string, std::pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > > mTaTs_;

	int get_iDiv(std::string ticker);
	void beginDay();
	void loopTickers();
	void endDay();
	void add_bindir(TickAccessMulti<QuoteInfo>& ta, std::string market);
	void get_nbbo(TickSeries<QuoteInfo>& ts, std::map<std::string, std::vector<QuoteInfo> >& mvq);
	//bool advance(std::map<std::string, std::pair<vqi, vqi> >& mIters, std::map<std::string, vqi>& mEnds);
};

#endif