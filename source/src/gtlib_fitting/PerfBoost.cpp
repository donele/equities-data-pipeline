#include <gtlib_fitting/PerfBoost.h>
#include <gtlib_fitting/DecisionTree.h>
using namespace std;

namespace gtlib {

	PerfBoost::PerfBoost(string statDir, int nSample)
		:lastTree_(0)
	{
		pred_.resize(nSample);
		sprintf(filename_, xpf("%s\\perf.txt").c_str(), statDir.c_str());
	}

	void PerfBoost::run(vector<DecisionTree*>& dts, vector<double>& wts, int iTree,
			FitData& originalFitData, FitData& boostFitData)
	{
		// RMS of residual target.
		double sumResid2 = 0.;
		int nSample = pred_.size();
		for( int ic = 0; ic < nSample; ++ic )
		{
			double target = boostFitData.target(ic);
			sumResid2 += target * target;
		}
		double fitResidRMS = 0.;
		if( nSample > 0 )
			fitResidRMS = sqrt( sumResid2 / nSample );

		int fitPts = nSample;

		// Deviance of the most recent tree.
		double treeDeviance = 0.;

		if( iTree > 0 )
			treeDeviance = dts[iTree - 1]->get_deviance();

		double wgt = 0.;
		if( iTree > 0 )
			wgt = wts[iTree - 1];

		// pred.
		Acc accResid;
		Corr corr;
		for( int ic = 0; ic < nSample; ++ic )
		{
			if( iTree > 0 )
			{
				for( int it = lastTree_; it < iTree; ++it )
					pred_[ic] += dts[it]->pred(ic) * wgt;
			}
			double pred = pred_[ic];
			double target = originalFitData.target(ic);
			corr.add(pred, target);
			accResid.add(target - pred);
		}
		double fitRMS = accResid.RMS();
		double fitCorr = corr.corr();

		lastTree_ = iTree;

		char buf[1000];
		ofstream ofs;
		if( iTree == 0 )
		{
			ofs.open(filename_);
			sprintf(buf, "%3s %9s %9s %10s %9s %9s %10s %9s %9s\n", "i", "tarRMS", "treeDev", "fitPts", "fitRMS", "fitCorr");
			ofs << buf;
		}
		else
			ofs.open(filename_, ios::app);

		sprintf(buf, "%3d %9.5f %9.5f %10d %9.5f %9.5f %10d %9.5f %9.5f\n", iTree, fitResidRMS, treeDeviance, fitPts, fitRMS, fitCorr);
		ofs << buf;
	}

} // N.S. gtlib
