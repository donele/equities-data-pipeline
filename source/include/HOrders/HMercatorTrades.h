#ifndef __HMercatorTrades__
#define __HMercatorTrades__
#include <HLib/HModule.h>
#include <map>
#include <string>
#include <vector>

class CLASS_DECLSPEC HMercatorTrades: public HModule {
public:
	HMercatorTrades(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HMercatorTrades();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginDay();
	virtual void beginMarketDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	virtual void endMarket();
	virtual void endJob();

private:
	//bool do_root_;
	std::string source_;
	std::string source_ext_;
	std::string news_ext_;
	std::string execType_;
	double min_price_;
	double max_price_;
	int min_msso_;
	int max_msso_;
	std::vector<std::vector<std::string> > orders_;
	std::vector<std::string> vUniv_;
	std::vector<std::string> tickers_;

	int open_msecs_;
	bool news_not_neutral_;
	bool intraday_news_;
	bool overnight_news_;
	bool use_global_news_;
	bool use_dj_news_;
	int news_thres_;
	std::set<int> news_groups_;
	int news_rel_min_;
	int news_nov_min_;
	int post_news_min_;
	int post_news_max_;
	NewsCatRP newsCatRP_;

	bool news_valid(int ms, const std::vector<QuoteInfo>* pnews);
	void getMtrades(std::vector<double>& msecs, std::vector<double>& prcs, std::vector<double>& vols,
		std::vector<double>& signs, std::vector<int>& scheds, std::string ticker);
	void get_mid_series(std::vector<double>& midM, std::vector<double>& msecM,
		const std::vector<double>* msecQ, const std::vector<double>* midQ);
	void replace_zeros(std::vector<double>& series);
};

#endif