#ifndef __hff__
#define __hff__
#include <string>
#include <vector>
#include <map>
#include <unordered_map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

namespace hff {
	// const variables are used in hff.cpp to allocate the memory, or in sig.cpp and MMakeSample.cpp.
	// Also used in MMakeHedge.cpp and MMakePredIndex.cpp.
	const int sec_on_ = 900;
	const int om_num_basic_sig_ = 16;
	const int om_num_sig_ = 64;
	const int om_num_err_sig_ = 16;
	const int tm_num_basic_sig_ = 12;
	const int tm_num_sig_ = 16;
	//const int num_time_slices_ = 13;
	const int max_book_sigs_ = 32;

	const float typ_med_sprd_ = 0.0015;
	const float min_med_sprd_ = 0.00008;
	const float max_med_sprd_ = 0.02;
	const float max_ret_ = 100000.;
	const float onret_sig_clip_ = 800;
	const int min_quotes_ = 20;
	const int min_trades_ = 5;
	const float om_hilo_tol_ = 0.0001;
	const float tm_volu_mom_lb_1_ = 600;
	const float tm_volu_mom_lb_2_ = 3600;
	const float min_hiloD_ = 5.;
	const int max_qtmax_lag_ = 200;
	const int max_qtmax_lag2_ = 1200;
	const float min_price_ = 0.01;
	const float skip_qt_ = 500.;
	const float om_max_ret_ = 500.;
	const float om_max_tar_ret_ = 10000.;
	const int om_priorqutime_ = 0;
	const int om_stale_trd_ = 60;
	const float om_fill_imb_clip_ = 5.;
	const int om_target_offset_ = 1;
	const int tm_target_offset_ = 61;
	const int tm_target_60_ = 3600;
	const float tm_target_clip_ = 600.;
	const float tm_target_60_clip_ = 1000.;
	const int max_book_levels_ = 3;
	const float min_tob_nbbo_dif_ = 0.005;
	const float minSprdOff_ = 0.0001;
	const float tm_ret300_sig_clip_ = 400.;
	const int max_qtwt_lag_ = 100000;
	const int om_stale_qut_ = 100000;
	const float om_max_clip_ = 200;
	const float multi_lin_sprd_clip_ = 50;
	const int skip_first_secs_ = 120;
	//const int om_bin_sample_freq_ = 30;
	//const int om_txt_sample_freq_ = 600;
	//const int tm_bin_sample_freq_ = 300;
	//const int tm_txt_sample_freq_ = 300;
	const int om_tree_min_fit_sprd_ = 0;
	const int om_tree_max_fit_sprd_ = 200;
	const int maxNewsSigs_ = 10;
	const double min_tick_default_ = 0.00005;
	const float clip_pred_index_ = 1000000.;
	const float clip_index_ = 5.;
	const int var_fit_days_ = 20;
	const int cb_ref_nevt_ = -101;
	const int cb_ref_eevt_ = -102;

	const int regular_sample_ = 1 << 1;
	const int nbbo_event_ = 1 << 2;
	const int trade_event_ = 1 << 3;
	const int book_trade_event_ = 1 << 4;
	const int time_event_ = 1 << 5;
	const int news_event_ = 1 << 6;
	const int exploratory_event_ = 1 << 7;
	const int trade_and_exploratory_event_ = 1 << 8;

	struct CLASS_DECLSPEC IndexFilter {
		IndexFilter(std::string model, std::vector<std::string> names_, int horizon_, int targetLag_, int length_);
		std::string title() const;

		std::string myTitle;
		std::vector<std::string> names;
		int fitDays;
		int length;
		int horizon;
		int targetLag;
		int skip;
		std::vector<int> clip;
	};
	
	FUNC_DECLSPEC int filtClip(std::string name);

	struct CLASS_DECLSPEC LinearModel {
		LinearModel(){}
		LinearModel(std::string model);
		void addHorizon(int horizon, int lag);
		void set_idate(int idate) const;
		void om_univ_fit_days(int n);
		void om_err_fit_days(int n);
		int om_univ_fit_days() const;
		int om_err_fit_days() const;

		std::string market;
		std::string mCode;
		bool useShortMrets;
		bool writeCompTicker;
		bool allowCross;
		int nHorizon;
		int sampleDelay;
		std::vector<std::string> markets;
		std::vector<std::pair<int, int> > vHorizonLag;
		std::vector<std::string> ecns;
		std::vector<int> useom;
		std::vector<int> useomErr;
		mutable int openMsecs;
		mutable int closeMsecs;
		mutable int n1sec;
		int exploratoryDelay;
		int minSpreadMMS;
		int maxSpreadMMS;
		int gridInterval;
		mutable int gpts;
		int nSlices;
		int nSig;
		int nErrSig;
		int minPts;
		int minPtsTm;
		int nTrees;
		int modelNumber;
		int minNrowsParam;
		int transientMsecs;
		int om_bin_sample_freq;
		int om_txt_sample_freq;
		int tm_bin_sample_freq;
		int tm_txt_sample_freq;
		int num_time_slices;
		bool om_use_tm_input;
		bool use_pred_index;
		bool use_etf_filter;
		bool use_us_arca_trade_event;
	private:
		int om_univ_fit_days_;
		int om_err_fit_days_;
	};

	struct CLASS_DECLSPEC NonLinearModel {
		NonLinearModel(){}
		NonLinearModel(std::string model, const LinearModel& linMod);
		void addHorizon(int horizon, int lag);

		int nHorizon;
		int maxHorizon;
		int nTrees;
		std::vector<std::pair<int, int> > vHorizonLag;
	};

	struct CLASS_DECLSPEC CharaInfo {
		CharaInfo():medVolume(0.), medVolatility(0.), medmedSprd(0.), medNquotes(0.), medNtrades(0.), volatility(0.), close(0.), open(0.), high(0.), low(0.),
			nTrades(0), nQuotes(0), volume(0), adjust(0.), tickValid(0), inUniv(0){}
		float medVolume;
		float medVolatility;
		float medmedSprd;
		float medNquotes;
		float medNtrades;
		float volatility;
		float close;
		float open;
		float high;
		float low;
		int nTrades;
		int nQuotes;
		int volume;
		float adjust;
		int tickValid;
		int inUniv;
		std::string ticker;
		std::string market;
		std::string sectype;
	};

	struct CLASS_DECLSPEC CharaContainer {
		std::unordered_map<std::string, std::unordered_map<int, std::unordered_map<std::string, CharaInfo> > > mMktIdtTkr;
		bool getCharaInfo(std::string market, int idate, std::string uid, CharaInfo& chara) const;
		void deleteOlder(std::string market, int idate);
		bool exists(std::string market, int idate);
		std::unordered_map<std::string, hff::CharaInfo>& createAndReturn(std::string market, int idate);
	};

	struct CLASS_DECLSPEC StateInfo {
		StateInfo(){}
		StateInfo(const LinearModel& linMod, const NonLinearModel& nonLinMod);
		void init(const LinearModel& linMod, const NonLinearModel& nonLinMod);
		void init_vars();
		void init_arrays(const LinearModel& linMod, const NonLinearModel& nonLinMod);

		int msso; // msecs from open 
		float timeFrac;

		float mqut;
		float absSprd;

		float sprd;
		float bid;
		float ask;
		float bsize;   // 20070606  changed int to float for europe
		float asize;
		int maxbsize;	// max in the interval t - MAX_QTMAX_LAG to t
		int maxasize;
		int maxbsize2;	// max in the interval t - MAX_QTMAX_LAG2 to t
		int maxasize2;

		float mretp5;
		float mret1;
		float mret5;
		float mret15;
		float mret30;
		float mret60;
		float mret120;
		float mret300;
		float mret600;
		float mret1200;
		float mret2400;
		float mret4800;

		float mret300L;
		float mret600L;
		float mret1200L;
		float mret2400L;
		float mret4800L;

		float voluMom600;
		float voluMom3600;
		float mretOpen; // mretOpenL; // "open" to T - 1200

		// new 20070808
		float quimMax2;
		float intraVoluMom;
		float relativeHiLo;
		float midCwap;
		float midVwap;
		float midCwap600;
		float midVwap600;

		// new on 20080227
		float mI600, mI3600, mIIntra;
		float mI5, mI15, mI30, mI60, mI120, mI300;
		float ltrade;
		float qIm5;

		float hiloLag1;
		float hiloLag2;
		float hilo900;
		float bollinger300;
		float bollinger900;
		float bollinger1800;
		float bollinger3600;

		int tsinceq;    // now in milliseconds 
		int tsincet;
		float isExp;	// if it is an exploratory event.
		float tsincen;
		int tlastq;
		int tlastt;

		std::vector<float> sig1;
		std::vector<float> sig10;
		std::vector<float> sigBook;
		float fIm1;
		float fIm2;
		float fillImbTm10;
		float fillImbTm5;
		float fillImbT;
		float fillImbTp1;
		float indxPredWS1;
		float indxPredWS2;
		float indxPred1Adj;
		float indxPred2Adj;
		float indxPred1Sprd;
		float indxPred2Sprd;
		float news;
		float newsSenti;
		float newsVol;
		float dswmdsTop;
		float dswmds;
		float dswmdp;

		float eventARCA;
		float eventNSDQ;
		float eventNYSE;
		float eventBATS;
		float eventEDGX;
		float eventEDGA;
		float eventTakeRatMkt;
		float eventTakeRatTot;
		float bidDepth900;
		float askDepth900;
		float bestPostTrade;
		float sipDiffMid;
		float sipDiffSide;

		short validq;
		short validt;
		short valid; // summary of various valid flags; = 1 if validq+validt + dayOK + tobdayOK + inUniv = 5
		short validTm;
		short tobOK;
		short sampleType;
		short askPersists; // default is 1.
		short bidPersists;

		std::vector<float> target;
		std::vector<float> targetUH;
		float target1ResH; // hedge the 1 min residual
		float target60Intra; // from 60 min (maxHorizon) to close
		float targetClose;
		float targetNextClose;
		float target10Err;
		float target60IntraUH; // from 60 min (maxHorizon) to close
		float targetCloseUH;
		float targetNextCloseUH;

		float pr1;
		float pr1err;
		float bmpred;
		std::vector<float> pred;
		std::vector<float> predIndex;
		std::vector<float> predErr;
		std::vector<float> predVar;
		std::vector<float> sigIndex1;
		std::vector<float> sigIndex2;
		std::vector<float> sigIndex3;
		std::vector<float> sigIndex4;
		std::vector<float> sigIndex5;
		std::vector<float> sigIndex6;

		int gptOK;
		std::vector<float> om;
		std::vector<float> omErr;
		std::vector<float> targetErr;
		std::vector<float> tm;
	};

	struct CLASS_DECLSPEC SigC {
		SigC(){}
		SigC(const LinearModel& linMod, const NonLinearModel& nonLinMod);
		~SigC();
		void init(const LinearModel& linMod, const NonLinearModel& nonLinMod);
		void init(const LinearModel& linMod, const NonLinearModel& nonLinMod, int n);
		void init(const LinearModel& linMod, const NonLinearModel& nonLinMod, const std::vector<int>& vMsecs);
		void init_vars();
		void init_si(const LinearModel& linMod, const NonLinearModel& nonLinMod);
		void init_si(const LinearModel& linMod, const NonLinearModel& nonLinMod, int n);
		void init_si(const LinearModel& linMod, const NonLinearModel& nonLinMod, const std::vector<int>& vMsecs);

		std::string ticker;
		float avgDlyVolume;
		float avgDlyVolat;
		float adjPrevClose;
		float medSprd;
		float medNquotes;
		float medNtrades;
		float medNbooktrades;
		float prevDayVolume;
		float prevDayVolat;
		float mretIntraLag1;
		float hiloQAI;
		float hiloLag1Open;
		float hiloLag1Rat;
		float hiLag1;
		float loLag1;
		float mretIntraLag2;
		float hiloQAI2;
		float hiloLag2Open;
		float hiloLag2Rat;
		float hiLag2;
		float loLag2;
		float mretONLag1;
		float closeNextCloseRet;
		int inUnivChara;
		int inUnivFit;
		float firstMidQt;
		int firstQtGpt;
		float sprdOpen;
		float fxRate;
		float logVolu;
		float logPrice;
		float logMedSprd;
		float northRST;
		float northTRD;
		float northBP;
		float isSecTypeF;
		float tarON;
		std::string exchangeChar;
		std::string sectype;
		float exchange;
		std::vector<StateInfo> sI;
	};

	struct CLASS_DECLSPEC OrderQty {
		OrderQty():msecs(0), signedQty(0){}
		OrderQty(int m, int q):msecs(m), signedQty(q){}
		int msecs;
		int signedQty;
	};

	struct CLASS_DECLSPEC StateInfoH {
		StateInfoH(){}
		StateInfoH(const StateInfo& sI);
		int gptOK;
		std::vector<float> target;
		float target60Intra;
		float targetClose;
		float targetNextClose;
	};

	struct CLASS_DECLSPEC SigH {
		SigH(){}
		SigH(const SigC& sig, std::string ticker);
		float get_hedged_target(int sec, int len, int lag) const;
		friend std::ostream& operator <<(std::ostream& os, const SigH& lhs);
		std::string ticker;
		int inUnivFit;
		float northBP;
		float northTRD;
		float northRST;
		float tarON;
		std::vector<StateInfoH> sIH;
	};

	struct CLASS_DECLSPEC SigHLess:
		public std::binary_function<SigH, SigH, bool> {
			bool operator()(const SigH& lhs, const SigH& rhs) const;
		};

	struct CLASS_DECLSPEC SignalHeader {
		SignalHeader():nrows(0), ncols(0){}
		SignalHeader(int nrows_, int ncols_, std::vector<std::string> l):nrows(nrows_), ncols(ncols_), labels(l){}
		void print(std::ostream& os);

		int nrows;
		int ncols;
		std::vector<std::string> labels;
	};

	struct CLASS_DECLSPEC Signal {
		Signal(int ncols_):ncols(ncols_){}
		Signal(std::vector<float> v_):v(v_), ncols(v_.size()){}
		void print(std::ostream& os);

		int ncols;
		std::vector<float> v;
	};

	struct CLASS_DECLSPEC Prediction {
		Prediction(int ncols_):ncols(ncols_){}
		int ncols;
		std::vector<float> v;
	};
}

FUNC_DECLSPEC std::ostream& operator <<(std::ostream& os, const hff::SignalHeader& obj);
FUNC_DECLSPEC std::ostream& operator <<(std::ostream& os, const hff::Signal& obj);
FUNC_DECLSPEC std::istream& operator >>(std::istream& is, hff::SignalHeader& obj);
FUNC_DECLSPEC std::istream& operator >>(std::istream& is, hff::Signal& obj);
FUNC_DECLSPEC std::istream& operator >>(std::istream& is, hff::Prediction& obj);

#endif
