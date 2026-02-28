#ifndef __Nbbo__
#define __Nbbo__
#include <string>
#include <vector>
#include <map>
#include <set>
#include <optionlibs/TickData.h>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC Nbbo {
public:
	Nbbo(std::string market, std::vector<std::string> books);
	void nbbo_dir(std::string nbbo_dir);
	void tob_dir(std::string tob_dir);
	void ticker(std::string ticker);
	void nDiv(int n);
	void run(int d1, int d2);
	void set_dir(std::string book, std::string dir);
	void force(std::string book);

	typedef std::vector<QuoteInfo>::iterator vqi;
	typedef std::vector<TradeInfo>::iterator vti;

private:
	int idate_;
	int nDiv_;
	bool write_trade_;
	bool longTicker_;
	std::string nbbo_dir_;
	std::string tob_dir_;
	std::string ticker_;
	std::string market_;
	std::vector<std::string> books_;
	std::vector<std::string> bookSources_;
	std::set<std::string> books_forced_;
	std::map<std::string, int> mBookLotsize_;
	std::map<std::string, std::string> mDir_;

	std::vector<TickStorage<QuoteInfo> > vtsQuote_;
	std::map<std::string, std::pair<TickAccessMulti<QuoteInfo>, TickSeries<QuoteInfo> > > mTaTsQuote_;

	std::vector<TickStorage<TradeInfo> > vtsTrade_;
	std::map<std::string, std::pair<TickAccessMulti<TradeInfo>, TickSeries<TradeInfo> > > mTaTsTrade_;

	void beginDayQuote(int idate);
	void loopTickersQuote();
	void writeQuote();
	void beginDayTrade(int idate);
	void loopTickersTrade();
	void writeTrade();

	std::set<std::string> get_tickers_quote();
	std::set<std::string> get_tickers_trade();
	int get_iDiv(std::string ticker);
	template <class T>
	void add_bindir(TickAccessMulti<T>& ta, std::string market);
	void get_nbbo(TickSeries<QuoteInfo>& ts, std::map<std::string, std::vector<QuoteInfo> >& mvq);
	void get_nbbo(TickSeries<TradeInfo>& ts, std::map<std::string, std::vector<TradeInfo> >& mvt);
};

#endif