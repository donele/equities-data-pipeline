#ifndef __OCharaEAbase__
#define __OCharaEAbase__
#include "optionlibs/TickData.h"
#include <jl_lib/CrossStat.h>
#include <jl_lib/OneDayStat.h>
#include <set>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OCharaEAbase : public OneDayStat {
public:
	OCharaEAbase() {}
	OCharaEAbase(std::string market, int idate, int idate1, int idate40);
	virtual ~OCharaEAbase();

	virtual void fill_trade( std::string& symbol, TradeInfo& trade );
	virtual void fill_quote( std::string& symbol, QuoteInfo& quote );
	virtual void start_name( std::string& symbol );
	virtual void finish_name( std::string& symbol );
	virtual void finish_day();

	void clear();
	virtual void write_chara() = 0;
	virtual void write_med();
	virtual void write_qai();
	virtual void write_inUniv();

protected:
	int idate_;
	int idate_prev40_;
	int idate_prev_;
	int msecOpen_;
	int msecClose_;
	int mec_open_price_;
	int msecAuctionEnd_;
	bool yen100_;

	int volume_;
	int nTrades_;
	double open_;
	double close_;
	double high_;
	double low_;
	int nQuotes_;
	double medSprd_;
	bool last_crossed_;
	int last_msecs_;
	int len_cross_;
	int maxCross_;
	int sumCross_;

	// tickValid
	double max_msecs_single_cross_;
	double max_msecs_ticker_cross_;

	// inUniverse
	double price_limit_loose_;
	double price_limit_tight_;
	double volume_limit_loose_;
	double volume_limit_tight_;
	double n_trades_limit_loose_;
	double n_trades_limit_tight_;
	double max_med_sprd_;

	std::string market_;
	std::string uidHead_;
	std::string med_identifier_;
	std::map<std::string, std::set<std::string> > excludeMap_;

	TickerHistory* th_;
	CrossStat cs_;

	std::vector<std::pair<int, int> > vBreaks_;
	std::vector<double> vMsec_;
	std::vector<double> vBid_;
	std::vector<double> vAsk_;
	std::vector<double> vSprd_;

	std::vector<std::string> vTicker_;
	std::vector<int> vVolume_;
	std::vector<double> vVolatility_;
	std::vector<int> vNTrades_;
	std::vector<double> vOpen_;
	std::vector<double> vClose_;
	std::vector<double> vHigh_;
	std::vector<double> vLow_;
	std::vector<int> vNQuotes_;
	std::vector<double> vMedSprd_;
	std::vector<int> vMaxCross_;
	std::vector<int> vSumCross_;

	virtual void wc_clear_day() {return;}
	virtual void wc_create_rows() {return;}
	virtual void wc_write_from_bin() {return;}

	bool wc_get_dataOK();
	void wc_fillup_QAI();
	void wc_fillup_QAI_only();
	void wc_fillup_prevChara();

	double wc_get_open_QAI( std::string& uid );
	std::string wc_get_isin_QAI( std::string& uid );
	void wc_fill_currency();
	std::string currQAItoChara( std::string currQAI );

	void wq_get_totRet( std::map<std::string, double>& m, std::set<std::string>& uids,
		int idate );
	void wq_get_QAIvars( std::set<std::string>& uids,
		std::map<std::string, std::string>& m_uid_isin, std::map<std::string, std::string>& m_uid_secType,
		std::map<std::string, double>& m_uid_high, std::map<std::string, double>& m_uid_low );
	void wq_fill_sectype_prev();
	void wq_get_close( std::map<std::string, double>& m, std::set<std::string>& uids,
		int idate );
	//double wq_find_cumAdjust(std::string uid, double adjust);

	bool valid_sectype( std::string sectype );
	void update_chara_table_column( std::string col_name, const std::vector<std::string>& vect_key,
		const std::vector<std::string>& vect_value, std::string key_name, std::string value_type );
};

#endif