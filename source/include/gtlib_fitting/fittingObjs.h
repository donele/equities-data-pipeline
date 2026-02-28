#ifndef __fittingObjs__
#define __fittingObjs__
#include <jl_lib/jlutil.h>
#include <vector>
#include <memory>

namespace gtlib {

	struct VariablesInfo {
		std::vector<std::string> inputNames;
		std::vector<std::string> targetNames;
		std::vector<std::string> bmPredNames;
		std::vector<std::string> spectatorNames;
		std::vector<float> targetWeights;
		std::vector<int> inputIndex;
		std::vector<int> targetIndex;
		std::vector<int> spectatorIndex;
	};

	struct BoostParam {
		int nTrees;
		double shrinkage;
	};

	struct DecisionTreeParam {
		int minPtsNode;
		int maxLeafNodes;
		int maxTreeLevels;
	};

	struct BoostedDecisionTreeParam {
		BoostParam bParam;
		DecisionTreeParam dtParam;
	};

	struct DTStat {
		DTStat():var(0), cut(0.), diffmax(0.), tmpXold(0.){}
		void clear();
		Acc acc;
		int var;
		double cut;
		int leftMax;
		double diffmax;
		double tmpXold;
	};

	struct DTNode {
		DTNode();
		DTNode(double mu_, double deviance_, int indnum_, int var_, double cut_);
		DTNode(int rpartNodeNum_, int level_, std::shared_ptr<DTNode> parent_);
		int indnum;
		int level;
		int var;
		int leftMax;
		int rpartNodeNum;
		double cut;
		double mu;
		double deviance;
		double tstat;
		std::shared_ptr<DTNode> left;
		std::shared_ptr<DTNode> right;
		std::shared_ptr<DTNode> parent;

		// not essential:
		double y0;
		double y1;
		double y2;
		double yy0;
		double yy1;
		double yy2;
		double diffmax;
		double tmpXold;
	};

}
#endif
