#ifndef __OStat__
#define __OStat__
#include <jl_lib/OneDayStat.h>
#include "optionlibs/TickData.h"
#include <jl_lib/CrossStat.h>
#include <jl_lib/Book.h>
#include "TH1.h"
#include "TFile.h"
#include <string>
#include <vector>
#include <map>
#include <set>

class __declspec(dllexport) OStat : public OneDayStat {
public:
	OStat();
	OStat(std::string market, int date, std::vector<int>& interval, int ntickers, std::string out_dir,
		int extra_view);
	virtual ~OStat();

	virtual void fill_trade(std::string& symbol, TradeInfo& trade);
	virtual void fill_quote(std::string& symbol, QuoteInfo& quote);
	virtual void fill_order(std::string& symbol, OrderData& order);
	virtual void finish_name( std::string& symbol );
	virtual void finish_day();

private:
	std::string market_;
	int date_;
	int extra_view_;
	int msec_low_;
	int msec_high_;
	int msec_depth_low_;
	int msec_depth_high_;
	int x_;
	int sec_open_15min_;
	int sec_begin_;
	int sec_end_;
	int n_xsec_trading_;
	int n_ticker_bid_ask_;
	int n_ticker_bid_ask_drawn_;
	int minRelevance_;
	std::string out_dir_;
	TFile* file_;

	// Distribution of the number of quote/trade/order per x seconds.
	TH1F* h_n_symbols_;
	TH1F* h_trade_xsec_;
	TH1F* h_volume_xsec_;
	TH1F* h_quote_xsec_;
	TH1F* h_order_xsec_;
	TH1F* h_depth_mean_;
	TH1F* h_depth_max_;

	std::set<std::string> s_symbol_total_;
	CrossStat cs_;
	Book book_;
	double ticker_sum_depth_;
	double ticker_depth_obs_;
	double ticker_max_depth_;
	double total_mean_depth_;
	double total_mean_depth_obs_;
	double total_max_depth_;
	double total_max_depth_obs_;
	double total_quotes_;
	double total_trades_;
	double total_orders_;

	// Store bid/ask prices to make graphs.
	std::vector<double> vSec_;
	std::vector<double> vBid_;
	std::vector<double> vAsk_;
	std::vector<double> vSprd_;
	//std::map<std::string, std::vector<double> > m_symbol_vSec_;
	//std::map<std::string, std::vector<double> > m_symbol_vBid_;
	//std::map<std::string, std::vector<double> > m_symbol_vAsk_;
	//std::map<std::string, std::vector<double> > m_symbol_vSprd_;

	// Trades
	std::vector<double> vTSec_;
	std::vector<double> vTPrc_;
	std::vector<double> vTSze_;
	//std::map<std::string, std::vector<double> > m_symbol_vTSec_;
	//std::map<std::string, std::vector<double> > m_symbol_vTPrc_;
	//std::map<std::string, std::vector<double> > m_symbol_vTSze_;

	// Number of trade/quote/order for each symbol
	int trade_;
	int quote_;
	int order_;
	std::map<std::string, int> m_symbol_trade_;
	std::map<std::string, int> m_symbol_quote_;
	std::map<std::string, int> m_symbol_order_;
	void find_prc_min_max(double& prc_min, double& prc_max, std::vector<double>& bid, std::vector<double>& ask);
	void find_min_max(double& prc_min, double& prc_max, std::vector<double>& v);

	void plot_bid_ask(std::string symbol);
};

#endif