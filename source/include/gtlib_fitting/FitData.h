#ifndef __gtlib_fitting_FitData__
#define __gtlib_fitting_FitData__
#include <jl_lib/jlutil.h>
#include <vector>
#include <memory>

namespace gtlib {

	class FitData {
		public:
			FitData(){}
			FitData(const std::map<int, std::pair<int, int>>& mIdateOffsetNdata_,
					const std::vector<std::string> inputNames_,
					const std::vector<std::string> spectatorNames_);
			~FitData();
			void cloneTarget();

			int nInputFields(){return nInputFields_;}
			int nSpectators(){return nSpectators_;}
			int nSamplePoints(){return nSamplePoints_;}
			int getOffset(int idate);
			int getNdata(int idate);
			std::vector<float> sample(int iInput);
			std::vector<float>& input(int iInput);
			float& input(int iInput, int iSample);
			float& spectator(int iInput, int iSample);
			float& target(int iSample);
			void printReadSummary();
		private:
			int nInputFields_;
			int nSpectators_;
			int nSamplePoints_;
			std::vector<std::string> inputNames;
			std::vector<std::string> spectatorNames;
			std::map<int, std::pair<int, int>> mIdateOffsetNdata;

			std::vector<float>* pTarget;
			std::vector<float>* pBmPred;;
			std::vector<std::vector<float>>* pInput;
			std::vector<std::vector<float>>* pSpectator;
	};

}
#endif
