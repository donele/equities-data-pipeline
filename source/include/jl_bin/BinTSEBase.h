#ifndef __BinTSEBase__
#define __BinTSEBase__
#include <vector>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinTSEBase{
public:
	//BinTSEBase();
	BinTSEBase(std::string market, int idate, int yesterday, std::string indir, std::string outdir);
	~BinTSEBase();

protected:
	int idate_;
	int yesterday_;
	int msecOpen_;
	int msecClose_;
	std::string market_;
	std::string RICexch_;
	std::string input_dir_;
	std::string output_dir_;
	std::map<std::string, int> m_MMM_mm_;
	std::vector<std::string> files_;

	unsigned get_idate( std::string& s );
	int get_msecs( int idate, std::string& s );
	bool is_ticker(const std::string& ticker);
};

#endif