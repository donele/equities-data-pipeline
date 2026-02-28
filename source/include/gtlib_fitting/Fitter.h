#ifndef __gtlib_fitting_Fitter__
#define __gtlib_fitting_Fitter__
#include <gtlib_fitting/FitData.h>
#include <vector>

namespace gtlib {

	class Fitter {
		public:
			Fitter(){};
			Fitter(FitData* pFitData);
			virtual ~Fitter(){};
			virtual void fit() = 0;
			virtual void writeModel(std::string path, int udate0) = 0;
			virtual double pred(const std::vector<float>& input) = 0;
			virtual double pred(int iSample) = 0;
		protected:
			int nInputFields_;
			int nSamplePoints_;
			FitData* pFitData_;
	};

}
#endif
