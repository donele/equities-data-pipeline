#ifndef __HMon__
#define __HMon__
#include <HLib/HModule.h>
#include <jl_lib/Sessions.h>
#include <jl_lib/CrossStat.h>
#include <jl_lib/Book.h>
#include <map>
#include <string>
#include <vector>
#include <TH1F.h>
#include <TFile.h>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC HMon: public HModule {
public:
	HMon(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HMon();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	virtual void endMarket();
	virtual void endJob();

private:
	bool debug_;
	bool univ_tickers_;
	int interval_;
	int hist_margin_;
	int symbol_size_max_;
	int msec_low_;
	int msec_high_;
	int n_ticker_detail_;
	int n_ticker_detail_drawn_;

	std::set<std::string> s_ticker_detail_;
	std::string mon_dir_;
	TFile* file_;
	CrossStat cs_;
	Sessions sessions_depth_;
	std::set<std::string> s_symbol_total_;

	double total_mean_depth_;
	double total_mean_depth_obs_;
	double total_max_depth_;
	double total_max_depth_obs_;
	double total_quotes_;
	double total_trades_;
	double total_orders_;

	// Number of trade/quote/order for each symbol
	std::map<std::string, int> m_symbol_trade_;
	std::map<std::string, int> m_symbol_quote_;
	std::map<std::string, int> m_symbol_order_;

	TH1F* h_trade_total_;
	TH1F* h_volume_total_;
	TH1F* h_quote_total_;
	TH1F* h_order_total_;

	void reset();
	void find_prc_min_max(double& prc_min, double& prc_max, std::vector<double>& bid, std::vector<double>& ask);
	void find_min_max(double& prc_min, double& prc_max, std::vector<double>& v);
	void plot_bid_ask(std::string symbol, int idate,
		std::vector<double>& vSec, std::vector<double>& vBid, std::vector<double>& vAsk, std::vector<double>& vSprd,
		std::vector<double>& vTSec, std::vector<double>& vTPrc, std::vector<double>& vTSze);
	void get_ticker_detail(std::string market, int idate);
};

#endif