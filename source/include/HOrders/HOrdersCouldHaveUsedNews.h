#ifndef __HOrdersCouldHaveUsedNews__
#define __HOrdersCouldHaveUsedNews__
#include <HLib/HModule.h>
#include <jl_lib/NewsCatRP.h>
#include <HOrders.h>
#include <boost/thread.hpp>
#include <jl_lib/Sessions.h>
#include <map>
#include <TFile.h>
#include <TProfile.h>
#include <TH1.h>
#include <TH2.h>
#include <TGraph.h>
#include <string>
#include <vector>

class CLASS_DECLSPEC HOrdersCouldHaveUsedNews: public HModule {
public:
	HOrdersCouldHaveUsedNews(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HOrdersCouldHaveUsedNews();

	virtual void beginJob();
	virtual void beginMarket();
	virtual void beginDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	virtual void endMarket();
	virtual void endJob();

private:
	struct Objects {
		Objects(){}
		Objects(std::string market, int nMonths, int nDays, std::map<int, int>& mCatBin, NewsCatRP& newsCatRP);
		TH1F resizeBins(TH1& hist);
		void finalize();
		void endTicker(double newsSignalDay, std::string ticker, int verbose);
		void endDay(int idate, int verbose);
		int gain2n(double gain);
		void fill_hist(TH1F& hist, std::vector<double>& v);

		int nBinMonth;
		int nBinDay;
		int idate_prev;
		int nbinsGain;
		std::vector<double> binxGain;

		double pnl;
		double pnl_news;
		double pnl_nonews;
		double pnlDay;
		std::map<int, double> mCatPnlMonthly;
		std::map<int, double> mCatPnlDaily;

		TProfile p_gain_news;
		TProfile p_pnl_news;
		TH1F h_nord_news;
		TH1F h_pnl_cat; // Cum pnl vs news cat.
		TH1F h_nord_cat; // Number of orders vs news cat.
		TProfile p_pnl_cat; // Avg pnl vs news cat.
		TProfile p_gain_cat; // Avg gain vs news cat.
		TProfile p_gain_sprd; // Avg gain vs spread.

		TH1F h_gain;
		TH1F h_gain_nonews;
		TH1F h_gain_news;
		TH1F h_gain_negnews;
		TH1F h_gain_posnews;

		TH1F h_pnl;
		TH1F h_pnl_nonews;
		TH1F h_pnl_news;
		TH1F h_pnl_negnews;
		TH1F h_pnl_posnews;

		TH1F h_pnl_monthly;
		TH1F h_pnl_monthly_nonews;
		TH1F h_pnl_monthly_news;

		std::map<int, TH1F> mCatHistPnlMonthly;
		std::map<int, TH1F> mCatHistPnlDaily;

		std::vector<double> v_nord_gain;
		TH1F h_nord_gain;
		TProfile p_rat_gain;
		TH1F hh_nord_gain;
		TH1F hh_rat_gain;
	};

private:
	int nDay_;
	char execType_;
	int orderSchedType_;
	int filled_;
	int crossed_; // -1: crossed, 0: all, 1: not-crossed.
	int verbose_;
	int msecOpen_;
	int msecClose_;
	std::string dest_;
	std::string region_;
	std::map<int, int> mCatBin_;
	NewsCatRP newsCatRP_;
	Sessions sessions_;

	boost::mutex hist_mutex_;
	boost::mutex fillrat_mutex_;
	boost::mutex nOrd_mutex_;
	boost::mutex vio_mutex_;

	Objects obj_;

	void select_orders( std::vector<MercatorOrder>& orders, const std::vector<MercatorOrder>* vMOrder );
	void fill_hist( std::vector<MercatorOrder>& orders, std::string ticker, std::vector<double>& cumN1s, std::vector<int>& cat1s );
};

#endif