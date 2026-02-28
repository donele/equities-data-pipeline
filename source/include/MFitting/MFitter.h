#ifndef __MFitter__
#define __MFitter__
#include <MFramework.h>
#include <map>
#include <string>
#include <vector>
#include <jl_lib/crossCompile.h>
#include <gtlib_fitting/fittingObjs.h>
#include <gtlib_fitting/TargetInfo.h>
#include <gtlib_fitting/FitData.h>
#include <gtlib_fitting/BoostedDecisionTree.h>

class CLASS_DECLSPEC MFitter: public MModuleBase {
public:
	MFitter(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~MFitter();

	virtual void beginJob();
	virtual void beginDay();
	virtual void endDay();
	virtual void endJob();

private:
	bool debug_;
	std::string sigType_;
	std::string fitDesc_;
	std::string sigModel_; // signal files are under this subdirectory.
	std::string fitDir_;
	//bool do_corr_;
	//bool do_fit_;
	//bool do_analyze_;
	//bool read_multithread_;
	//bool rollingModelDate_;
	//double evQuantile_;
	boost::timer timer_;

	int nTrees_;
	float shrinkage_;
	int minPtsNode_;
	int maxLeafNodes_;
	int maxTreeLevels_;
	gtlib::VariablesInfo varInfo_;
	gtlib::TargetInfo targetInfo_;
	gtlib::FitData fitData_;
	gtlib::BoostedDecisionTreeParam bdtParam_;
	std::vector<float> vTotalTargetToday_;
	std::vector<float> vTotalBmPredToday_;

	// Constructor
	void initialize();
	std::string getSigModel();
	std::string getSigType();
	int getNTrees();

	// beginJob
	void read_data();
	std::vector<int> get_fitdates();
	std::map<int, std::pair<int, int>> getIdateOffsetNdata(const std::vector<int>& fitdates);
	int getNNewData(std::string path);
	void read_data(int idate);
	void read_sig_file(int idate);
	void read_bm_pred(int idate);
	void calculate_fit_target(int idate);
	std::vector<int> get_index(hff::SignalHeader& sh, std::vector<std::string>& names);

	void printElapsed();
	void corr_input();
	void fit();
	//void analyze();
	void write_prediction(std::vector<int>& testDates, std::vector<std::vector<float> >& vvSpectator, std::map<int, std::pair<int, int> >& mOffset, std::string predDir);

	std::vector<std::string> getConfigValuesString(const std::multimap<std::string, std::string>& conf, std::string id);
	std::vector<float> getConfigValuesFloat(const std::multimap<std::string, std::string>& conf, std::string id);

	//std::vector<std::string> getConfigValuesString(const std::multimap<std::string, std::string>& conf, std::string id)
	//{
	//	std::vector<std::string> v;
	//	if( conf.count(id) )
	//	{
	//		auto inputs = conf.equal_range(id);
	//		for( auto mi = inputs.first; mi != inputs.second; ++mi )
	//		{
	//			T val = static_cast<T>mi->second.c_str();
	//			v.push_back(val);
	//		}
	//	}
	//}
};

#endif
