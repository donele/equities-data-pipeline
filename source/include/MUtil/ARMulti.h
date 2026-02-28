#ifndef __ARMulti__
#define __ARMulti__
#include <optionlibs/TickData.h>
#include <vector>
#include <MUtil.h>
#include <jl_lib.h>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC ARMulti {
public:
	ARMulti(){}
	ARMulti(int nSeries, int filterLen, int horizon = 1, int targetLag = 0);
	ARMulti(std::string path);

	void add(int iSer1, int iSer2, int lag, double v1, double v2);
	void add(const hff::IndexFilter& filter, std::vector<const std::vector<ReturnData>*>& vp);

	std::vector<std::vector<float> > getCoeffs(std::string target = "sum", int verbose = 0);
	std::vector<std::vector<float> >& coeffs();
	float pred(std::vector<std::vector<float> >& v);

private:
	int nSeries_;
	int nPredictors_;
	int filterLen_;
	int horizon_;
	int targetLag_;
	std::vector<std::vector<std::vector<Corr> > > corrs_; // nSeries x lagMax.
	std::vector<std::vector<float> > coeffs_;
	friend FUNC_DECLSPEC std::ostream& operator <<(std::ostream& os, const ARMulti& obj);
	friend FUNC_DECLSPEC std::istream& operator >>(std::istream& is, ARMulti& obj);
};

#endif
