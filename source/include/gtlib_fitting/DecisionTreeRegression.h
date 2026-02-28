#ifndef __DecisionTreeRegression__
#define __DecisionTreeRegression__
#include <gtlib_fitting/DecisionTree.h>
#include <gtlib_fitting/fittingObjs.h>
#include <vector>
#include <string>

namespace gtlib {

	class DecisionTreeRegression: public DecisionTree {
		public:
			DecisionTreeRegression(){};
			DecisionTreeRegression(DecisionTreeParam decisionTreeParam, FitData* pFitData);
			DecisionTreeRegression(std::vector<std::string>::iterator& itFrom, std::vector<std::string>::iterator itTo);
			virtual ~DecisionTreeRegression(){};
			virtual void fit();
			virtual void writeModel(std::string path, int udate);
			virtual double pred(int iSample);
			virtual double pred(const std::vector<float>& input);
			virtual double get_deviance();
			virtual void deviance_improvement(std::vector<double>& stats);
		private:
			std::shared_ptr<DTNode> make_node(const std::vector<std::vector<std::string>>& lines, int& cnt);
			bool fit_node_create(int& start, int& end);
			double traverse_mu(std::shared_ptr<DTNode> pnode, const std::vector<float>& input);
			void traverse_deviance(std::shared_ptr<DTNode> pnode, double& sumDeviance, int& npts);
			void traverse_improvement(std::shared_ptr<DTNode> pnode, std::vector<double>& stats);
			void fit_node_stat(const int start, const int end);
			void fit_node_cut(const int start, const int end);
			void fit_node_cut_input(int ir, const int start, const int end);
			void fit_node_cut_recombine(int in, const int start, const int end);
			double TnodeCutFn(const Acc& acc, const Acc& accTot, int cutpts, int weirdFactor);
	};

}

#endif
