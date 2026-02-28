#ifndef __CorrInput__
#define __CorrInput__
#include <MFitObj/DTBase.h>
#include <vector>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC CorrInput {
public:
	CorrInput();
	CorrInput(std::vector<std::vector<float> >* pvvInputTarget, std::vector<std::vector<float> >* pvvSpectator, bool debug_ticker);
	void setDir(std::string dir, int udate);
	void stat(std::vector<std::string>& inputNames, std::vector<int>& testDates, std::map<int, std::pair<int, int> >& mOffset,
		std::string model, std::string sigtype, std::string fitdesc);

private:
	bool isResTar_;
	bool debug_ticker_;
	int udate_;
	std::string statDir_;

	std::vector<std::vector<float> >* pvvInputTarget_;
	std::vector<std::vector<float> >* pvvSpectator_;

	Corr corrTicker_;
	std::map<int, std::string> mIndxTicker_;
	std::multimap<double, std::string> mCorrTicker_;

	void init_ticker_offset(int idate, std::string model, std::string sigtype, std::string fitdesc);
	void process_ticker(int iS, double mret60, double totTarget);
	void debug_ticker_end_day(std::ofstream& ofs, int testDate);
};

#endif