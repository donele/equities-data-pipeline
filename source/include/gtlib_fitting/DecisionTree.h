#ifndef __DecisionTree__
#define __DecisionTree__
#include <gtlib_fitting/fittingObjs.h>
#include <gtlib_fitting/Fitter.h>
#include <gtlib_fitting/FitData.h>
#include <memory>
#include <vector>

namespace gtlib {

	class DecisionTree: public Fitter {
		public:
			DecisionTree();
			DecisionTree(DecisionTreeParam decisionTreeParam, FitData* pFitData);
			virtual ~DecisionTree();
			virtual double get_deviance() = 0;
			virtual void deviance_improvement(std::vector<double>& stats) = 0;
			void dump(std::ofstream& ofs, int iTree, double weight);
		protected:
			std::vector<int> viNode_;
			std::vector<Acc> vAcc_;
			std::vector<std::vector<DTStat> > vvStat_;
			int maxNodes_;
			int minPtsNode_;
			int maxTreeLevels_;
			std::shared_ptr<DTNode> pRoot_;
			std::vector<std::shared_ptr<DTNode>> nodes_;
			std::vector<std::vector<int>> sortedIndex_;

			void dump_node(std::ofstream& ofs, std::shared_ptr<DTNode> z, int iTree, double weight);
			void sortInput(int iThread, int nThreadMax);
	};

}

#endif
