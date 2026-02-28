#ifndef __gtlib_fitting_PerfBoost___
#define __gtlib_fitting_PerfBoost___
#include <gtlib_fitting/fittingObjs.h>
#include <gtlib_fitting/FitData.h>
#include <vector>
#include <memory>

namespace gtlib {

	class DecisionTree;
	class PerfBoost {
		public:
			PerfBoost(){}
			PerfBoost(std::string statDir, int nSample);
			void run(std::vector<DecisionTree*>& dts, std::vector<double>& wgts, int iTree,
					FitData& originalFitData, FitData& boostFitData);

		private:
			int lastTree_;
			char filename_[1000];
			std::vector<float> pred_;
	};

}
#endif
