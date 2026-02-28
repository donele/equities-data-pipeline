#ifndef __OdiffQuote__
#define __OdiffQuote__
#include "optionlibs/TickData.h"
#include <jl_lib/CrossStat.h>
#include "TFile.h"
#include "TGraph.h"
#include "TH1F.h"
#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OdiffQuote {
public:
	OdiffQuote(std::string market, int idate, int idate_prev, bool inuniv, int sMult1, int sMult2,
		bool ignoreOddLot, bool useMarketOpenClose);
	void set_params(std::vector<std::string> dir1, std::vector<std::string> dir2, std::string outdir, double min_price,
		bool useAllTickers, bool write_root, int n_graph, int verbose, bool price_only);
	void compare();

private:
	struct BBOcomp {
		// Count good if Bid and Ask agree.
		int nAll; // all the tickers.
		int nGood; // good tickers only.
		int nAllPrc;
		int nAllSize;
		int nGoodPrc;
		int nGoodSize;
		// Bid and Ask separately count.
		int nPrcAgreeAll;
		int nSizeAgreeAll;
		int nTotalAll;
		int nPrcAgreeGood;
		int nSizeAgreeGood;
		int nTotalGood;
		BBOcomp():nPrcAgreeAll(0), nSizeAgreeAll(0), nTotalAll(0),
			nPrcAgreeGood(0), nSizeAgreeGood(0), nTotalGood(0),
			nAll(0), nGood(0), nAllPrc(0),
			nAllSize(0), nGoodPrc(0), nGoodSize(0){}
	};

	struct SymbolStat {
		int inUniv;
		int ndiffTot;
		int ndiffPrc;
		int ntotal;
		SymbolStat(bool inUniv_, int ndiffTot_, int ndiffPrc_, int ntotal_)
			:inUniv(inUniv_?1:0), ndiffTot(ndiffTot_), ndiffPrc(ndiffPrc_), ntotal(ntotal_){}
	};

	int idate_;
	int idate_prev_;
	int verbose_;
	bool write_root_;
	int n_graph_;
	int n_graph_written_;
	bool inuniv_;
	bool useAllTickers_;
	bool longTicker_;
	bool price_only_;
	int msecPreopen_;
	int msecOpen_;
	int msecClose_;
	int open_delay_;
	double min_price_;
	int latency_;
	int sMult1_;
	int sMult2_;
	bool ignoreOddLot_;
	bool useMarketOpenClose_;
	std::string market_;
	std::vector<std::string> dir1_;
	std::vector<std::string> dir2_;
	std::string outdir_;

	TFile* f_;
	TH1F* hLat_;

	std::vector<std::pair<int, int> > vBreaks_;

	BBOcomp bbocomp_;
	int min_nquotes_;
	int max_nquotes_;
	std::map<std::string, struct SymbolStat> m_symbol_stat_;
	std::set<std::string> s_ticker_draw_;

	void get_ticker_draw();
	void set_min_max(TGraph* gr);
	void loop_names(TickAccessMulti<QuoteInfo>& ta1, TickAccessMulti<QuoteInfo>& ta2,
		std::vector<std::string>& tickers, std::vector<std::string>& univ_names);
	void get_equity_names_sorted(std::vector<std::string>& equity_names);
	void get_univ_names_sorted(std::vector<std::string>& univ_names);
	void fill_quotes( std::vector<QuoteInfo>& vq, TickSeries<QuoteInfo>& series, CrossStat& cs, int sMult );
	void compare_quotes( std::vector<QuoteInfo>& vq1, std::vector<QuoteInfo>& vq2,
				bool good_ticker, bool inUniv, std::string symbol);
	void update_comparison(bool good_bid_price, bool good_ask_price, bool ood_bid_size, bool good_ask_size,
				bool good_timing, bool good_ticker );
	std::vector<double>::iterator get_lower_bound( std::vector<double>::iterator it1,
		std::vector<double>::iterator it2, double t );
	void update_latency(std::vector<double>& q1x, std::vector<double>& q1bid, std::vector<double>& q1ask,
		std::vector<double>& q1bidSize, std::vector<double>& q1askSize,
		std::vector<double>& q2x, std::vector<double>& q2bid, std::vector<double>& q2ask,
		std::vector<double>& q2bidSize, std::vector<double>& q2askSize);
	void write_root( std::string symbol,
		std::vector<double>& q1x, std::vector<double>& q1bid, std::vector<double>& q1ask,
		std::vector<double>& q1bidSize, std::vector<double>& q1askSize, std::vector<double>& q1sprd,
		std::vector<double>& q2x, std::vector<double>& q2bid, std::vector<double>& q2ask,
		std::vector<double>& q2bidSize, std::vector<double>& q2askSize, std::vector<double>& q2sprd,
		std::vector<double>& diffX, std::vector<double>& diffBid, std::vector<double>& diffAsk,
		std::vector<double>& diffBidSize, std::vector<double>& diffAskSize );
};

#endif