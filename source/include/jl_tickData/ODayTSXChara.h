#ifndef __ODayTSXChara__
#define __ODayTSXChara__

#include "optionlibs/TickData.h"
#include <jl_lib/OneDayStat.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ODayTSXChara : public OneDayStat {
public:
	ODayTSXChara();
	ODayTSXChara(int idate);
	virtual ~ODayTSXChara();

	virtual void fill_trade(std::string& symbol, TradeInfo& trade);
	virtual void fill_quote(std::string& symbol, QuoteInfo& quote);
	virtual void start_name( std::string& symbol );
	virtual void finish_name( std::string& symbol );
	virtual void finish_day();

	void clear();
	void write_chara();
	void write_med();
	void write_inUniv();
	void write_qai();
	std::string get_uid( std::string ticker );

private:
	int idate_;
	int idate_prev_;
	int msecOpen_;
	int msecClose_;
	int msec_15min_;
	bool dataok_;

	int volume_;
	int nTrades_;
	double open_;
	double close_;
	double high_;
	double low_;
	int nQuotes_;
	double medSprd_;

	std::string sdate_;
	std::string qdate_;
	std::string sdate_prev_;
	std::string	qdate_prev_;
	std::string market_;

	std::vector<std::string> exclude_list_;
	std::vector<std::string> exclude_extension_list_;
	std::vector<std::string> include_list_;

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

	bool is_excluded( const std::string& ticker );
	bool to_be_included( const std::string& ticker );
	double get_adjust( std::map<std::string, int>& m_uid_index_today,
		std::map<std::string, int>& m_uid_index_prev, std::string uid, std::vector<std::vector<std::string> >& vvQAI );
	double find_cumAdjust(std::string uid, std::string sAdj);
};

#endif