#ifndef __BoostedDecisionTree__
#define __BoostedDecisionTree__
#include <gtlib_fitting/DecisionTree.h>
#include <gtlib_fitting/fittingObjs.h>
#include <string>
#include <vector>
#include <memory>

namespace gtlib {

	class BoostedDecisionTree: public DecisionTree {
		public:
			BoostedDecisionTree();
			BoostedDecisionTree(BoostedDecisionTreeParam param, FitData& pFitData, std::string fitDir, int udate);
			virtual ~BoostedDecisionTree();
			virtual void fit();
			virtual void writeModel(std::string path, int udate);
			virtual double pred(const std::vector<float>& input);
			virtual double pred(int iSample);
			virtual double get_deviance() {return 0.;}
			virtual void deviance_improvement(std::vector<double>& stats) {return;}
			void stat(std::vector<std::string>& inputNames);
			void write_trees(std::string dbname, std::string tablename, std::string mCode, int udate);
		private:
			int udate_;
			int ntrees_;
			double shrinkage_;
			std::string fitDir_;
			std::string statDir_;
			std::vector<DecisionTree*> vpTrees_;
			FitData* pOriginalFitData_;
			std::vector<double> wts_;

			FitData* makeBoostFitData(FitData& orignialFitData);
			void calcResiduals(int i);
			void fitTree(int i);
	};
}

#endif

