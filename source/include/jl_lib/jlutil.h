#ifndef __jlutil__
#define __jlutil__
#include <string>
#include <map>
#include <vector>
#include <math.h>
#include <optionlibs/TickData.h>
#include <limits>
#include <float.h>
#include <jl_lib/MSessions.h>
#include <jl_lib/crossCompile.h>

typedef std::multimap<std::string, std::string>::iterator mmit;

extern const double ltmb_; // a number less than minimum bid increment of any known market.
extern const double basis_pts_;
#ifdef _WIN32
extern const double min_double_;
extern const double max_double_;
extern const float max_float_;
extern const int max_int_;
#else
extern const double min_double_;
extern const double max_double_;
extern const float max_float_;
extern const float max_int_;
#endif
extern const std::string tickC_dir_;
extern const std::string tickR_dir_;
extern const std::string tickMon_dir_;

FUNC_DECLSPEC std::string xpf(std::string path);
FUNC_DECLSPEC bool is_number(const std::string& s);
FUNC_DECLSPEC int sign(double d);
FUNC_DECLSPEC double clip_off(double d, double clip);
FUNC_DECLSPEC void clip(double& d, double clip);
FUNC_DECLSPEC void clip(float& d, float clip);
FUNC_DECLSPEC std::string itos(int i);
FUNC_DECLSPEC std::string dtos(double d, int p);
FUNC_DECLSPEC std::string dtosN0n(double d, int p);
FUNC_DECLSPEC std::string itoq(int idate);
FUNC_DECLSPEC int qtoi(std::string qdate);
FUNC_DECLSPEC std::string quote(const std::string& s);
FUNC_DECLSPEC std::string quoteN(const std::string& s);
FUNC_DECLSPEC std::string trim(const std::string& s);
FUNC_DECLSPEC std::multimap<std::string, std::string> get_amm(int argc, char* argv[]);
FUNC_DECLSPEC std::map<std::string, std::string> get_am( int argc, char* argv[] );
FUNC_DECLSPEC int itoday();
FUNC_DECLSPEC std::string timestamp();
FUNC_DECLSPEC std::vector<std::string> split( const std::string& s, const char d = ' ' );
FUNC_DECLSPEC std::vector<std::string> splitN( const std::string& s, const char d = ' ' );
FUNC_DECLSPEC int MMMtomm(std::string MMM);
FUNC_DECLSPEC int Mmmtomm(std::string Mmm);
FUNC_DECLSPEC double get_mid(double bid, double ask);
FUNC_DECLSPEC double get_mid(const QuoteInfo& quote);
FUNC_DECLSPEC double get_sprd(double bid, double ask);
FUNC_DECLSPEC int prevClose(std::string market, int idate);
FUNC_DECLSPEC int nextClose(std::string market, int idate);
FUNC_DECLSPEC int advance_idate(std::string market, int idate, int dd);
FUNC_DECLSPEC void print_mr(MultiRegress& mr);
struct CLASS_DECLSPEC inRange:
	public std::binary_function<std::pair<int, int>, int, bool> {
		bool operator()(const std::pair<int, int>& p, const int& t) const;
	};
struct CLASS_DECLSPEC inRangeStrict:
	public std::binary_function<std::pair<int, int>, int, bool> {
		bool operator()(const std::pair<int, int>& p, const int& t) const;
	};
FUNC_DECLSPEC void getLotSizeCA( std::map<std::string, int>& m, int idate );
FUNC_DECLSPEC std::string HK_4digit( std::string ticker );
FUNC_DECLSPEC std::string HK_QAI( std::string ticker );
FUNC_DECLSPEC std::string HK_ticker( std::string ticker, int idate );
FUNC_DECLSPEC std::string QHtoBloomberg( std::string market, std::string ticker );
FUNC_DECLSPEC std::string removeColon( std::string ticker );
FUNC_DECLSPEC std::string baseTicker(std::string ticker);
FUNC_DECLSPEC std::string currCharaToQAI( std::string currChara );
FUNC_DECLSPEC std::vector<std::string> base_names( std::vector<std::string>& tickers );
FUNC_DECLSPEC std::string base_name( std::string ticker );
FUNC_DECLSPEC std::vector<std::string> comp_ticker( std::vector<std::string>& tickers, std::string market );
FUNC_DECLSPEC std::vector<std::string> comp_ticker( std::vector<std::string>& tickers, std::string market, int idate );
FUNC_DECLSPEC std::vector<std::string> get_univ_uids( std::string market, int idate );
FUNC_DECLSPEC std::vector<std::string> get_univ_tickers( std::string market, int idate );
FUNC_DECLSPEC std::vector<std::string> get_univ_tickers( std::string market, int idate1, int idate2 );
FUNC_DECLSPEC std::vector<std::string> get_univ_tickers( std::string market, int idate, std::vector<int> univ );
FUNC_DECLSPEC void get_close( std::map<std::string, double>& m, std::string market, int idate);
FUNC_DECLSPEC void check_and_delete(std::string dbname, std::string chk, std::string cmd);
FUNC_DECLSPEC void check_and_insert_or_update(std::string dbname, std::string chk, std::string ins, std::string upt);
FUNC_DECLSPEC void check_and_exit(std::string dbname, std::string chk);
FUNC_DECLSPEC std::vector<std::string> primaries();
FUNC_DECLSPEC bool isECN( std::string market );
FUNC_DECLSPEC bool isECN_EU( std::string market );
FUNC_DECLSPEC double volatility_n
	( std::vector<double>& vMsec, std::vector<double>& vBid, std::vector<double>& vAsk, std::string market, int n = 100, int idate = 99999999 );
FUNC_DECLSPEC double volatility_day
	( std::vector<double>& vMsec, std::vector<double>& vBid, std::vector<double>& vAsk, std::string market, int idate );
FUNC_DECLSPEC double volatility_session
	( std::vector<double>& vMsec, std::vector<double>& vBid, std::vector<double>& vAsk, std::vector<double>& vt );
FUNC_DECLSPEC std::string sedol6to7(std::string sedol6);
FUNC_DECLSPEC void get_intersection(std::vector<std::string>& v1, std::vector<std::string>& v2, std::vector<std::string>& v3);
FUNC_DECLSPEC void get_union(std::vector<std::string>& v1, std::vector<std::string>& v2, std::vector<std::string>& v3);
FUNC_DECLSPEC void get_ma(std::vector<double>& ma, std::vector<double>& v, int n);

/*
FUNC_DECLSPEC std::string paste_symbol_string_sql( const std::vector<std::string>& vect_symbol, 
												  const std::vector<std::string>& vect_var,  std::string var_type );
*/
FUNC_DECLSPEC std::string paste_key_value_sql( const std::vector<std::string>& vect_key,
											  const std::vector<std::string>& vect_value, std::string key_name, std::string value_type);
struct CLASS_DECLSPEC Acc
{
	double sum;
	double sum2;
	double n;

	Acc();
	void add(double x);
	double mean() const;
	double var() const;
	double stdev() const;
	double RMS() const;
	void clear();
	Acc& operator+=(const Acc &rhs);
	const Acc operator+(const Acc &rhs) const;
};
FUNC_DECLSPEC std::ostream& operator <<(std::ostream& os, const Acc& obj);
FUNC_DECLSPEC std::istream& operator >>(std::istream& is, Acc& obj);
struct CLASS_DECLSPEC Corr {
	Acc accX;
	Acc accY;
	Acc accXY;

	void add(double x, double y);
	double cov() const;
	double corr() const;
	void clear();
	Corr& operator+=(const Corr &rhs);
	const Corr operator+(const Corr &rhs) const;
};
struct CLASS_DECLSPEC CorrInfo {
	CorrInfo(){}
	CorrInfo(int nInputs);
	void clear();
	void add(const std::vector<float>& input, float target);
	std::vector<Corr> vCorr;
	std::vector<std::vector<Corr> > vvCorr;
	std::vector<Acc> vAcc;
	Acc accY;
};
FUNC_DECLSPEC std::ostream& operator <<(std::ostream& os, const Corr& obj);
FUNC_DECLSPEC std::istream& operator >>(std::istream& is, Corr& obj);
struct CLASS_DECLSPEC EconVal {
	Acc accTargetBottom;
	Acc accPredBottom;
	Acc accTargetTop;
	Acc accPredTop;

	void addBottom(double target, double pred);
	void addTop(double target, double pred);
	void clear();
	double econVal();
	double bias();
	double malpred();
};
struct CLASS_DECLSPEC CharaProfile {
	std::vector<float> v;
	std::map<std::string, int> mSymbolIndx;
	std::vector<int> vIndx;

	void read(std::string market, int idate, std::string condVar, int nP, std::string symbol);
	void read(std::vector<std::string>& market, int idate, std::string condVar, int nP, std::string symbol);
	int get_indx(std::string symbol);
};
FUNC_DECLSPEC int PrintMemoryInfoSimple();
FUNC_DECLSPEC unsigned long get_pid();
FUNC_DECLSPEC int change_timezone( int msecs, std::string tzFrom, std::string tzTo, int idate );
FUNC_DECLSPEC size_t getPeakRSS( );
FUNC_DECLSPEC size_t getCurrentRSS( );


#endif
