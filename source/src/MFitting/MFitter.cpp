#include <MFitting/MFitter.h>
#include <MFitting.h>
#include <MFitObj.h>
#include <MFramework.h>
#include <map>
#include <string>
#include <boost/filesystem.hpp>
#include <algorithm>
#include <boost/bind.hpp>
using namespace std;
using namespace fitPath;
using namespace gtlib;

MFitter::MFitter(string moduleName, multimap<string, string>& conf)
:MModuleBase(moduleName),
debug_(false),
//debug_corr_ticker_(false),
fitDesc_("reg"),
//do_corr_(true),
//do_fit_(false),
//do_analyze_(false),
//read_multithread_(false),
//rollingModelDate_(false),
//evQuantile_(0.01),
nTrees_(0),
shrinkage_(0.1),
minPtsNode_(5000),
maxLeafNodes_(500),
maxTreeLevels_(1000)
{
	if( conf.count("debug") )
		debug_ = conf.find("debug")->second == "true";
	//if( conf.count("debugCorrTicker") )
		//debug_corr_ticker_ = conf.find("debugCorrTicker")->second == "true";
	//if( conf.count("doCorr") )
		//do_corr_ = conf.find("doCorr")->second == "true";
	//if( conf.count("doFit") )
		//do_fit_ = conf.find("doFit")->second == "true";
	//if( conf.count("doAnalyze") )
		//do_analyze_ = conf.find("doAnalyze")->second == "true";
	//if( conf.count("readMultithread") )
		//read_multithread_ = conf.find("readMultithread")->second == "true";
	//if( conf.count("rollingModelDate") )
		//rollingModelDate_ = conf.find("rollingModelDate")->second == "true";
	if( conf.count("fitDesc") )
		fitDesc_ = conf.find("fitDesc")->second;
	if( conf.count("sigModel") )
		sigModel_ = conf.find("sigModel")->second;
	//if( conf.count("nthreads") )
		//nthreads_ = atoi(conf.find("nthreads")->second.c_str());
	//if( conf.count("evQuantile") )
		//evQuantile_ = atoi(conf.find("evQuantile")->second.c_str());

	// Boosted Decisiontree parameters.
	if( conf.count("nTrees") )
		nTrees_ = atoi(conf.find("nTrees")->second.c_str());
	if( conf.count("minPtsNode") )
		minPtsNode_ = atoi(conf.find("minPtsNode")->second.c_str());

	// Input Names, target names, target weights, and spectator names.
	varInfo_.inputNames = getConfigValuesString(conf, "input");
	varInfo_.targetNames = getConfigValuesString(conf, "targetName");
	varInfo_.bmPredNames = getConfigValuesString(conf, "bmPredName");
	varInfo_.spectatorNames = getConfigValuesString(conf, "spectator");
	varInfo_.targetWeights = getConfigValuesFloat(conf, "targetWeight");

	initialize();
}

void MFitter::initialize()
{
	if( varInfo_.targetNames.size() == 1 && varInfo_.targetWeights.empty() )
		varInfo_.targetWeights.push_back(1.);
	assert(varInfo_.targetNames.size() == varInfo_.targetWeights.size());
 
	targetInfo_ = TargetInfo(varInfo_.targetNames, varInfo_.targetWeights, varInfo_.bmPredNames);
	sigModel_ = getSigModel();
	sigType_ = getSigType();
	nTrees_ = getNTrees();

	bdtParam_.bParam.nTrees = nTrees_;
	bdtParam_.bParam.shrinkage = shrinkage_;
	bdtParam_.dtParam.minPtsNode = minPtsNode_;
	bdtParam_.dtParam.maxLeafNodes = maxLeafNodes_;
	bdtParam_.dtParam.maxTreeLevels = maxTreeLevels_;
}

string MFitter::getSigModel()
{
	string s = sigModel_;
	if( s.empty() )
		s = MEnv::Instance()->model;
	return s;
}

string MFitter::getSigType()
{
	string sigType;
	int max_horizon = targetInfo_.maxHorizon();
	int tenMinInSec = 10 * 60;
	if( max_horizon <= tenMinInSec )
		sigType = "om";
	else
		sigType = "tm";
	return sigType;
}

int MFitter::getNTrees()
{
	int n = nTrees_;
	if( n == 0 )
	{
		if( sigType_ == "om" )
		{
			const auto& linMod = MEnv::Instance()->linearModel;
			n = linMod.nTrees;
		}
		else if( sigType_ == "tm" )
		{
			const auto& nonLinMod = MEnv::Instance()->nonLinearModel;
			n = nonLinMod.nTrees;
		}
	}
	return n;
}

MFitter::~MFitter()
{}

// beginJob() ------------------------------------------------------------------
void MFitter::beginJob()
{
	timer_.restart();
	cout << moduleName_ << "::beginJob()" << endl;
	string model = MEnv::Instance()->model;
	fitDir_ = get_fit_dir(model, targetInfo_.fullTargetName(), fitDesc_);

	read_data();
	printElapsed();
	corr_input();
	printElapsed();
	fit();
	printElapsed();
}

void MFitter::read_data()
{
	vector<int> fitdates = get_fitdates();
	fitData_ = FitData(getIdateOffsetNdata(fitdates), varInfo_.inputNames, varInfo_.spectatorNames);
	for( int idate : fitdates )
		read_data(idate);
	fitData_.printReadSummary();
}

vector<int> MFitter::get_fitdates()
{
	int udate = MEnv::Instance()->udate;
	vector<int> idates = MEnv::Instance()->idates;
	auto itU = lower_bound(begin(idates), end(idates), udate);

	vector<int> fitdates;
	int N = idates.size();
	if( N > 0 )
	{
		if( idates[0] < udate && idates[N - 1] < udate )
			fitdates = vector<int>(idates.begin(), itU);
		else if( idates[0] >= udate )
			fitdates = vector<int>(itU, idates.end());
	}
	return fitdates;
}

map<int, pair<int, int>> MFitter::getIdateOffsetNdata(const vector<int>& fitdates)
{
	map<int, pair<int, int>> mIdateOffsetNdata;
	int nTotData = 0;
	for( int idate : fitdates )
	{
		int nNewData = getNNewData(get_sig_path(sigModel_, idate, sigType_, fitDesc_));
		mIdateOffsetNdata.insert(make_pair(idate, make_pair(nTotData, nNewData)));
		nTotData += nNewData;
	}
	return mIdateOffsetNdata;
}

int MFitter::getNNewData(string path)
{
	int nNewData = 0;
	ifstream ifs(path.c_str(), ios::binary);
	if( ifs.is_open() )
	{
		hff::SignalHeader sh;
		ifs >> sh;
		if( ifs.rdstate() == 0 )
			nNewData = sh.nrows;
	}
	else
		cout << path << " is not open.\n";
	return nNewData;
}

void MFitter::read_data(int idate)
{
	int udate = MEnv::Instance()->udate;
	string model = MEnv::Instance()->model;

	read_sig_file(idate);
	read_bm_pred(idate); // Read benchmark predictions.
	calculate_fit_target(idate); // FitData.pTarget is totalTarget - bmPred.
}

void MFitter::read_sig_file(int idate)
{
	string path = get_sig_path(sigModel_, idate, sigType_, fitDesc_);
	ifstream ifs(path.c_str(), ios::binary);
	if( ifs.is_open() )
	{
		cout << "Reading " << path << endl;
		hff::SignalHeader sh;
		ifs >> sh;
		int nDataToday = sh.nrows;

		vector<int> inputIndx = get_index(sh, varInfo_.inputNames);
		vector<int> spectatorIndx = get_index(sh, varInfo_.spectatorNames);
		vector<int> targetIndx = get_index(sh, varInfo_.targetNames);
		vector<int> bmPredIndx = get_index(sh, varInfo_.bmPredNames);

		int nInputFields = fitData_.nInputFields();
		int nSpectators = fitData_.nSpectators();
		int nTargets = targetInfo_.nTargets();
		int dayOffset = fitData_.getOffset(idate);
		vTotalTargetToday_.resize(nDataToday, 0.);
		vTotalBmPredToday_.resize(nDataToday, 0.);

		// Read inputs, targets, and spectators from sig file.
		hff::Signal aSignal(sh.ncols);
		for( int r = 0; r < nDataToday && ifs.rdstate() == 0; ++r )
		{
			ifs >> aSignal;

			for( int i = 0; i < nInputFields; ++i )
				fitData_.input(i, dayOffset + r) = aSignal.v[inputIndx[i]];

			for( int i = 0; i < nSpectators; ++i )
				fitData_.spectator(i, dayOffset + r) = aSignal.v[spectatorIndx[i]];

			for( int i = 0; i < nTargets; ++i ) // Sum of targets, weighted.
				vTotalTargetToday_[r] += aSignal.v[targetIndx[i]] * targetInfo_.targetWeights[i];

			for( int i = 0; i < bmPredIndx.size(); ++i ) // Sum of bmPreds.
				vTotalBmPredToday_[r] += aSignal.v[bmPredIndx[i]];
		}
		cout << idate << " " << nDataToday << endl;
	}
	else
		cout << path << " is not open." << endl;
}

void MFitter::read_bm_pred(int idate)
{
	// Implement later.
}

void MFitter::calculate_fit_target(int idate)
{
	int dayOffset = fitData_.getOffset(idate);
	int nDataToday = fitData_.getNdata(idate);
	for( int i = 0; i < nDataToday; ++i )
		fitData_.target(dayOffset + i) = vTotalTargetToday_[i] - vTotalBmPredToday_[i];
}

vector<int> MFitter::get_index(hff::SignalHeader& sh, vector<string>& names)
{
	vector<string> namesInFile = sh.labels;
	auto nameBegin = begin(namesInFile);
	auto nameEnd = end(namesInFile);
	vector<int> vIndx;
	for( string name : names )
	{
		auto it = find(nameBegin, nameEnd, name);
		if( it != nameEnd )
		{
			int indx = it - nameBegin;
			vIndx.push_back(indx);
		}
	}
}

// beginDay() ------------------------------------------------------------------
void MFitter::beginDay()
{
}

// endDay() --------------------------------------------------------------------
void MFitter::endDay()
{
}

// endJob() --------------------------------------------------------------------
void MFitter::endJob()
{
}

void MFitter::printElapsed()
{
	int elapsed = timer_.elapsed();
	int hh = elapsed / 3600;
	int mm = elapsed % 3600 / 60;
	int ss = elapsed % 3600 % 60;

	cout << boost::format("%s %3d:%02d:%02d") % hh % mm % ss;
	cout << endl;
}

void MFitter::corr_input()
{
	cout << "Correlation ..." << endl;
	string model = MEnv::Instance()->model;
	vector<int> idates = MEnv::Instance()->idates;
	int udate = MEnv::Instance()->udate;

	//CorrInput ci(&vvInputTarget_, &vvSpectator_, debug_corr_ticker_);
	//ci.setDir(fitDir_, udate);
	//ci.stat(inputNames_, insDates, fitOffset_, model, sigType_, fitDesc_);
}

void MFitter::fit()
{
	cout << "Fitting ..." << endl;
	int udate = MEnv::Instance()->udate;

	Fitter* fitter = new BoostedDecisionTree(bdtParam_, fitData_, fitDir_, udate);
	fitter->fit(); // fit and stat.
	fitter->writeModel(fitDir_, udate); // write coef.
	delete fitter;
}

//void MFitter::analyze()
//{
//	cout << "Analyzing ..." << endl;
//	vector<int> idates = MEnv::Instance()->idates;
//	int udate = MEnv::Instance()->udate;
//
//	// Test dates.
//	//vector<int> insDates = vector<int>( idates.begin(), lower_bound(idates.begin(), idates.end(), udate) );
//	//vector<int> oosDates = vector<int>( lower_bound(idates.begin(), idates.end(), udate), idates.end() );
//
//	//DTBoost dtBoost(nTrees_, addBMtoTarget_, evQuantile_);
//	//dtBoost.setDir(fitDir_, udate);
//
//	//dtBoost.analyze(oosDates, vvInputTargetOOS_, vvSpectatorOOS_, oosOffset_, "oos", rollingModelDate_); // oos
//	//write_prediction(oosDates, vvSpectatorOOS_, oosOffset_, predDir_);
//}

void MFitter::write_prediction(vector<int>& testDates, vector<vector<float> >& vvSpectator,
	   	map<int, pair<int, int> >& mOffset, string predDir)
{
	// Write Prediction.
	vector<int> modelDates = get_modelDates(fitDir_ + "/coef");
	if( !modelDates.empty() )
	{
		// Loop test dates.
		for( vector<int>::iterator it = testDates.begin(); it != testDates.end(); ++it )
		{
			int testDate = *it;

			// find offset.
			int offset1 = mOffset[testDate].first;
			int offset2 = mOffset[testDate].second;

			char fout[1000];
			sprintf(fout, "%s\\pred%d.txt", predDir.c_str(), testDate);
			ofstream fpreds(xpf(fout).c_str());
			if( fpreds.is_open() )
			{
				fpreds << "target" << "\t" << "bmpred" << "\t" << "tbpred" << "\t"<< "sprd" <<  endl;
				char buf[400];
				for( int ic = offset1; ic < offset2; ++ic )
				{
					sprintf(buf, "%.4f\t%.4f\t%.4f\t%.4f\n",
							vvSpectator[0][ic], vvSpectator[1][ic], vvSpectator[2][ic], vvSpectator[3][ic]);
					fpreds << buf;
				}
			}
		}
	}
}

vector<string> MFitter::getConfigValuesString(const multimap<string, string>& conf, string id)
{
	vector<string> v;
	if( conf.count(id) )
	{
		auto inputs = conf.equal_range(id);
		for( auto mi = inputs.first; mi != inputs.second; ++mi )
		{
			string val = mi->second;
			v.push_back(val);
		}
	}
}

vector<float> MFitter::getConfigValuesFloat(const multimap<string, string>& conf, string id)
{
	vector<float> v;
	if( conf.count(id) )
	{
		auto inputs = conf.equal_range(id);
		for( auto mi = inputs.first; mi != inputs.second; ++mi )
		{
			float val = atof(mi->second.c_str());
			v.push_back(val);
		}
	}
}

