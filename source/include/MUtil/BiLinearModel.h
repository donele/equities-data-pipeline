#ifndef __BiLinearModel__
#define __BiLinearModel__
#include <MUtil.h>
#include <jl_lib.h>
#include <vector>
#include <unordered_map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BiLinearModel {
public:
	BiLinearModel();
	BiLinearModel(int nHorizon, int num_time_slices, int om_num_sig, int om_num_err_sig, double ridgeRegUniv, double ridgeRegSS,
		std::set<std::string>& uids, int pid, bool debug_wgt = false, int verbose = 0);
	void endJob();

	void weight_dir(std::string weight_dir);
	void minPts(int n);
	void set_verbose();
	void beginDay(int idate);
	void endDay(int idate, int idateFirstUniv, int idateFirstErr);
	void write_weights(int idate, bool check_valid = true);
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
	int num_time_slices_;
	bool debug_wgt_;
	bool remove_covmat_;
	std::string weight_dir_;
	std::string dir_;
	std::set<int> sIdate_;
	std::vector<std::vector<OLSmovMM> > olsmov_;
	std::vector<std::unordered_map<std::string, OLSmovMM> > olsmovErr_;

	bool valid_weights();
	void calculate_coeffs();
	void calculate_coeffs_univ(int i);
	void calculate_coeffs_err(int i);
};

#endif
