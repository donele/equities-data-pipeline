#ifndef __fitObj__
#define __fitObj__
#include <vector>
#include <string>
#include <jl_lib/crossCompile.h>

struct CLASS_DECLSPEC InputTarget {
	std::vector<std::vector<float> > vvInput;
	std::vector<float> vTarget;
	std::vector<int> vIdate;
	std::vector<int> vIdateOffset;
};

struct CLASS_DECLSPEC TargetPred {
	std::vector<float> vTarget;
	std::vector<float> vPred;
	std::vector<int> vIdate;
	std::vector<int> vIdateOffset;
};

#endif
