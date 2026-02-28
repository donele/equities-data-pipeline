#ifndef __TwentyDays__
#define __TwentyDays__
#include "optionlibs/TickData.h"
#include <string>
#include <list>

struct OneDayChara {
	int idate;

	int volume;
	double volatility;
	int nTrades;
	int nQuotes;
	double medSprd;
};

class TwentyDays
{
public:
	TwentyDays();
	~TwentyDays();

	void add( OneDayChara& chara );
	void write_med(std::string isin, int idate, std::string market);
	void write_med(std::string identifier, std::string isin, int idate, std::string market);
	void get_median(double& medVolume, double& medVolatility, double& medNTrades,
								double& medNQuotes, double& medMedSprd);

private:
	double medVolume_;
	double medVolatility_;
	double medNTrades_;
	double medNQuotes_;
	double medMedSprd_;

	int idate_;
	std::list<double> lVolume;
	std::list<double> lVolatility;
	std::list<double> lNTrades;
	std::list<double> lNQuotes;
	std::list<double> lMedSprd;

	void get_median();
	double get_median( std::list<double>& l );
};

#endif