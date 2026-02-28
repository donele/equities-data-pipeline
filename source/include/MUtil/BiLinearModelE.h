#ifndef __BiLinearModelE__
#define __BiLinearModelE__
#include <MUtil.h>
#include <jl_lib.h>
#include <vector>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

// Deprecated. 10/23/2013.
// One linear model instead of one for each timeslice (for universam model) and ticker (for stock specific model).
// Take longer to calculate with almost identical prediction.

class CLASS_DECLSPEC BiLinearModelE {
public:
	BiLinearModelE();
	BiLinearModelE(int nHorizon, int num_time_slices, int om_num_sig, int om_num_err_sig, double ridgeReg,
		std::set<std::string>& uids, int pid, bool debug_wgt = false, int verbose = 0);
	void endJob();

	void weight_dir(std::string weight_dir);
	void minPts(int n);
	void beginDay(int idate/*, int idateFirstUniv, int idateFirstErr*/);
	void endDay(int idate, int idateFirstUniv, int idateFirstErr);
	void write_weights(int idate);
	void update(int iT, int timeIdx, std::vector<float>& v, double target);
	void updateErr(int iT, std::string uid, std::vector<float>& v, double target);
	double pred(int iT, int timeIdx, std::vector<float>& v);
	double predIndex(int iT, int timeIdx, std::vector<float> v);
	double predErr(int iT, std::string uid, std::vector<float>& v);
	double predErrIndex(int iT, std::string uid, std::vector<float> v);

private:
	int pid_;
	int verbose_;
	int minPts_;
	int nTimeSlices_;
	int nTickers_;
	int lenUniv_;
	int lenErr_;
	bool debug_wgt_;
	std::string weight_dir_;
	std::string dir_;
	std::set<int> sIdate_;
	std::vector<std::string> uids_;
	std::vector<OLSmovMM> olsmov_;
	std::vector<OLSmovMM> olsmovErr_;
	int get_index(std::string uid);
};

#endif
