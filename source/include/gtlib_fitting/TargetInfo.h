#ifndef __gtlib_fitting_TargetInfo__
#define __gtlib_fitting_TargetInfo__
#include <jl_lib/jlutil.h>
#include <vector>
#include <memory>

namespace gtlib {

	struct TargetInfo {
		TargetInfo(){}
		TargetInfo(std::vector<std::string> tn, std::vector<float> tw, std::vector<std::string> bpn);
		int nTargets();
		int maxHorizon();
		std::string fullTargetName();
		std::vector<std::string> targetNames;
		std::vector<float> targetWeights;
		std::vector<std::string> bmPredNames;
	};

}
#endif
