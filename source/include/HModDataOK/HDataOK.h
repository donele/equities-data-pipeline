#ifndef __HDataOK__
#define __HDataOK__
#include <HLib/HModule.h>
//#include <HModDataOK.h>
#include <HModDataOK/OKEnoughStock.h>
#include <HModDataOK/OKBadQuotes.h>
#include <HModDataOK/OKBadSymbols.h>
#include <HModDataOK/OKDiscontinuousSymbols.h>
#include <HModDataOK/OKTimeStamp.h>
#include <HModDataOK/OKContinuous.h>
#include <map>
#include <string>
#include <vector>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC HDataOK: public HModule {
public:
	HDataOK(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HDataOK();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	virtual void endMarket();
	virtual void endJob();

	void set_params(std::string market, int idate);
	void write_db( std::string market, int idate, int qc, int es, int dataOK, std::string& message);
	void write_db_CJ( std::string market, int idate, int qc, int es, int dataOK, std::string& message);
	void write_db_CL( std::string market, int idate, int dataOK, std::string& message);

private:
	bool useAllTickers_;
	bool printOnly_;
	int verbose_;

	OKContinuous contQuote_;
	OKContinuous contTrade_;
	OKEnoughStock enoughStockQuote_;
	OKEnoughStock enoughStockTrade_;
	OKBadQuotes badQuotes_;
	OKBadSymbols badSymbols_;
	OKDiscontinuousSymbols discontSymbols_;
	OKTimeStamp timeStampOrder_;
	OKTimeStamp timeStampTrade_;

	// OKEnoughStock
	int min_symbol_quote_;
	int min_symbol_trade_;
	int minSymbol_minQuote_;
	int minSymbol_minTrade_;
	int minQuote_;
	int minTrade_;

	// OKContinuous
	int min_count_quote_;
	int min_count_trade_;
	int max_gap_length_quote_; // seconds
	int max_gap_length_trade_; // seconds
	int max_gap_length_sum_quote_; // seconds
	int max_gap_length_sum_trade_; // seconds

	// OKBadQuotes
	int max_badQuote_length_;
	double max_badQuote_rat_;

	// OKBadSymbols
	double max_frac_bad_ticker_;
	double max_frac_cross_time_;
	double max_msecs_single_cross_;
	double max_msecs_ticker_cross_;

	// OKDiscontinuousSymbols
	int max_discontinuous_tickers_;
	double max_discontinuous_tickers_rat_;

	std::set<std::string> valid_symbols_;
	std::set<std::string> equity_symbols_;
	std::vector<std::string> univ_tickers_;

	void set_params_default();
	void append_message(std::string& message0, std::string message1);
	std::string select_message(std::string message, std::string sel);
	std::string combine_messages(std::string m1, std::string m2);
	std::string dbTruncate50(std::string m);
};

#endif