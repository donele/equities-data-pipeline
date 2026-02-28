#ifndef __OOKlive__
#define __OOKlive__
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <jl_lib/CrossStat.h>
#include <string>
#include <fstream>
#include <map>
#include <vector>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OOKlive : public OneDayStat {
public:
	OOKlive(std::string market, int interval, int interval_trade, bool do_trade, bool do_quoteRat, int idate, std::vector<std::string> tickers_inuniverse, bool debug = false);
	virtual ~OOKlive();

	virtual void fill_trade(std::string& symbol, TradeInfo& trade);
	virtual void fill_quote(std::string& symbol, QuoteInfo& quote);
	virtual void finish_name(std::string& symbol);
	virtual void finish_day();

	int get_enoughStock();
	int get_quoteContinuous();
	std::string get_message();
	void require_nsymbol_trade( int nsymbol );
	void require_nsymbol_quote( int nsymbol );
	void require_nsymbol_xtrade( int nsymbol, int xtrade );
	void require_nsymbol_xquote( int nsymbol, int xquote );
	void set_max_gap_length( int l );
	void set_max_badQuote_length( int l );
	void set_max_frac_bad_ticker( double f );
	void set_max_frac_cross_time( double f );
	void set_max_msecs_single_cross( double f );
	void set_max_msecs_ticker_cross( double f );

private:
	bool debug_;
	int interval_quote_;
	int interval_trade_;
	bool do_trade_;
	bool do_quoteRat_;
	int nsymbol_trade_;
	int nsymbol_quote_;
	int nsymbol_xtrade_;
	int nsymbol_xquote_;
	int xtrade_;
	int xquote_;
	int max_gap_length_;
	int max_badQuote_length_;
	double max_frac_bad_ticker_;
	double max_frac_cross_time_;
	double max_msecs_single_cross_;
	double max_msecs_ticker_cross_;
	int min_nTrades_bad_;
	int min_nQuotes_bad_;
	int n_interval_quote_;
	int n_interval_trade_;
	int msecOpen_;
	int msecClose_;
	bool enoughStock_;
	bool quoteContinuous_;
	std::string message_;
	std::vector<std::pair<int, int> > sessions_;
	std::vector<std::string> tickers_inuniverse_;
	std::vector<std::string> univ_tickers_;

	// for enoughStock
	std::set<std::string> s_symbol_total_;
	std::map<std::string, int> m_symbol_nTrade_;
	std::map<std::string, int> m_symbol_nQuote_;
	int n_symbol_total_;
	int n_symbol_valid_quote_;
	int n_symbol_trade_;

	// for quoteContinuous
	int nquote_total_;
	std::vector<int> vnTrade_;
	std::vector<int> vnQuote_;
	std::vector<std::set<std::string> > vsUpdatingUnivTicker_;
	std::vector<int> vnGoodQuote_;
	std::vector<int> skip_interval_quote_;
	std::vector<int> skip_interval_trade_;

	// for invertedQuotes
	double max_inverted_fraction_ntickers_;
	double max_inverted_fraction_length_;
	CrossStat cs_;
	std::map<std::string, int> m_symbol_maxCross_;
	std::map<std::string, int> m_symbol_sumCross_;

	void set_enoughStock();
	void set_quoteContinuous();

	bool check_goodQuoteRat();
	bool check_updatingUniv();
	bool check_continuity();
	bool check_continuity( std::vector<int>& vn, int interval );
	bool check_inverted();
};

#endif