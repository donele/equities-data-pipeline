#include <gtlib_fitting/Fitter.h>
using namespace std;

namespace gtlib {

		Fitter::Fitter(FitData* pFitData)
			:nInputFields_(pFitData->nInputFields()),
			nSamplePoints_(pFitData->nSamplePoints()),
			pFitData_(pFitData)
		{}

} // N.S. gtlib
