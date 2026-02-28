#include <gtlib_fitting/BoostedDecisionTree.h>
#include <gtlib_fitting/DecisionTreeRegression.h>
#include <gtlib_fitting/PerfBoost.h>
#include <memory>
#include <algorithm>
#include <boost/format.hpp>
using namespace std;

namespace gtlib {

	BoostedDecisionTree::BoostedDecisionTree()
		:udate_(0)
	{}

	BoostedDecisionTree::BoostedDecisionTree(BoostedDecisionTreeParam param, FitData& fitData, string fitDir, int udate)
		:ntrees_(param.bParam.nTrees),
		shrinkage_(param.bParam.shrinkage),
		fitDir_(fitDir),
		udate_(udate)
	{
		statDir_ = fitDir + "/stat_" + to_string(udate);
		wts_.resize(ntrees_);

		pOriginalFitData_ = &fitData;
		pFitData_ = makeBoostFitData(fitData);

		for( int i = 0; i < ntrees_; ++i )
			vpTrees_.push_back(new DecisionTreeRegression(param.dtParam, pFitData_));
	}

	BoostedDecisionTree::~BoostedDecisionTree()
	{
		for( int i = 0; i < ntrees_; ++i )
			delete vpTrees_[i];
	}

	FitData* BoostedDecisionTree::makeBoostFitData(FitData& originalFitData)
	{
		auto p = new FitData(originalFitData); // Shallow copy of FitData.
		p->cloneTarget();
		return p;
	}

	void BoostedDecisionTree::fit()
	{
		PerfBoost perf(statDir_, nSamplePoints_);
		for( int iTree = 0; iTree < ntrees_; ++iTree )
		{
			cout << "iTree " << iTree << endl;

			if( iTree > 0 )
				calcResiduals(iTree);

			// performance.
			if( iTree % 5 == 0 || iTree == ntrees_ - 1 )
				perf.run(vpTrees_, wts_, iTree, *pOriginalFitData_, *pFitData_);

			// Fit.
			vpTrees_[iTree]->fit();
			wts_[iTree] = shrinkage_;
		}

		// Dump.
		string filename = boost::str(boost::format("%s/coef/coef%d.txt") % fitDir_ % udate_);
		ofstream ofs(filename.c_str());

		char buf[1000];
		sprintf(buf, "%4s %7s %3s %12s %10s %10s %15s\n", "num", "weight", "var", "varCut<", "nPts", "mu", "deviance");
		ofs << buf;

		for( int iTree = 0; iTree < ntrees_; ++iTree )
			vpTrees_[iTree]->dump(ofs, iTree, wts_[iTree]);
	}

	void BoostedDecisionTree::calcResiduals(int iTree)
	{
		// Subtract prediction of vpTrees_[iTree - 1] from the target.
		for( int ic = 0; ic < nSamplePoints_; ++ic )
		{
			double pred = vpTrees_[iTree - 1]->pred(ic);
			double wgt = wts_[iTree - 1];
			pFitData_->target(ic) -= pred * wgt;
		}
	}

	void BoostedDecisionTree::writeModel(string path, int udate)
	{
	}

	double BoostedDecisionTree::pred(const vector<float>& input)
	{
		return 0.;
	}

	double BoostedDecisionTree::pred(int iSample)
	{
		return 0.;
	}

	void BoostedDecisionTree::stat(vector<string>& inputNames)
	{
		//int nInput = pFitData_->nInputFields;
		vector<vector<double> > stats(ntrees_ + 1, vector<double>(nInputFields_));

		// Calculate.
		for( int it = 0; it < ntrees_; ++it )
			vpTrees_[it]->deviance_improvement(stats[it]);

		// Normalize.
		for( int it = 0; it < ntrees_; ++it )
			for( int ic = 0; ic < nInputFields_; ++ic )
				stats[ntrees_][ic] += stats[it][ic] / ntrees_;

		for( int it = 0; it < ntrees_ + 1; ++it )
			for( int ic = 0; ic < nInputFields_; ++ic )
				stats[it][ic] = sqrt(stats[it][ic]);

		for( int it = 0; it < ntrees_ + 1; ++it )
		{
			double maxElem = *max_element(stats[it].begin(), stats[it].end());
			for( int ic = 0; ic < nInputFields_; ++ic )
				stats[it][ic] = 100. * stats[it][ic] / maxElem;
		}

		// Write.
		//char filename[1000];
		//sprintf(filename, "%s\\stat.txt", statDir_.c_str());
		//ofstream ofs(xpf(filename).c_str());
		string filename = boost::str(boost::format("%s/stat.txt") % statDir_);
		ofstream ofs(filename.c_str());

		// first row.
		ofs << "    ";
		for( vector<string>::iterator it = inputNames.begin(); it != inputNames.end(); ++it )
			ofs << " " << *it;
		ofs << "\n";

		// other rows.
		for( int it = 0; it < ntrees_ + 1; ++it )
		{
			char rowLabel[10];
			if( it == ntrees_ )
				sprintf(rowLabel, " mu");
			else
				sprintf(rowLabel, "%3d", it);
			ofs << rowLabel;

			for( int ic = 0; ic < nInputFields_; ++ic )
			{
				char buf[10];
				sprintf(buf, " %6.2f", stats[it][ic]);
				ofs << buf;
			}
			ofs << "\n";
		}
	}

} // N.S. gtlib
