#ifndef __RIChistory__
#define __RIChistory__
#include <string>
#include <vector>
#include <map>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC RIChistory {
  static bool isEXticker(std::string ticker);
public:
	RIChistory(std::string market, int idate);
	bool date_valid(const int idate, const std::string& s1, const std::string& s2);
	bool date_valid(const int idate, const std::string& s);
	int convert_date(const std::string& s);
	void get_RICs(std::vector<std::string>& rics);
	void get_tickers(std::vector<std::string>& tickers);

	std::string RICToSedol(std::string ric);
	std::string SedolToRIC(std::string sedol);
	std::string SedolToTicker(std::string sedol);
	std::string TickerToSedol(std::string sedol);
	std::string RICToTicker(std::string ric);
	std::string TickerToRIC(std::string ticker);  
  int GetMapMode() const;

private:
	int last_date_;
	int idate_;
	int map_mode_; // 0 for old mapping RIC->SEDOLs->Ticker, 1 for RIC->Ticker directly 
	std::string market_;
	std::map<std::string, std::string> mrs_;
	std::map<std::string, std::string> msr_;
	std::map<std::string, std::string> mst_;
	std::map<std::string, std::string> mts_;
	std::map<std::string, std::string> mrt_;
	//std::multimap<std::string, std::pair<int, std::string> > mmrt_;
	std::vector<std::string> get_paths(std::string market, int idate);
	//std::string RICToTicker(std::string ric, int idate);
	std::string Ticker(std::string ric); 
	std::string CompositeTicker(std::string ric);
	bool ticker_valid(std::string ticker);
	void ECNTickerCode(std::string& ticker, std::string& code);
};

#endif