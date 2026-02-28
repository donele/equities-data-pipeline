#ifndef __writeSig__
#define __writeSig__
#include <vector>
#include <fstream>
#include <MFramework.h>

namespace writeSig {
	// Headers.
	void write_bmTxt_header(std::ofstream& bmTxt);
	void write_omTxt_header(std::ofstream& omTxt);
	void write_omBin_header(std::ofstream& omBin, std::ofstream& omBinTxt);
	void write_tmTxt_header(std::ofstream& tmTxt);
	void write_tmBin_header(std::ofstream& tmBin, std::ofstream& tmBinTxt);

	// Content for each ticker.
	void write_bmTxt(std::ofstream& omTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);
	void write_omTxt(std::ofstream& omTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);
	int write_omBin(std::ofstream& omBin, std::ofstream& omBintxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs, bool debug_sprd);
	void write_tmTxt(std::ofstream& tmTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);
	int write_tmBin(std::ofstream& tmBin, std::ofstream& tmBintxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs, bool debug_sprd);

	void update_ncols(std::ofstream& ofs, int cnt);
};

#endif
 