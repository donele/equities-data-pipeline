#include <gtlib_fitting/FitData.h>
#include <string>
#include <map>
#include <vector>
#include <boost/format.hpp>
using namespace std;

namespace gtlib {

	FitData::FitData(const map<int, pair<int, int>>& mIdateOffsetNdata_,
			const vector<string> inputNames_,
			const vector<string> spectatorNames_)
		:mIdateOffsetNdata(mIdateOffsetNdata_),
		inputNames(inputNames_),
		spectatorNames(spectatorNames_)
	{
		nInputFields_ = inputNames.size();
		nSpectators_ = spectatorNames.size();
		nSamplePoints_ = mIdateOffsetNdata.rbegin()->second.first + mIdateOffsetNdata.rbegin()->second.second;

		pTarget = new vector<float>(nSamplePoints_, 0.);
		pBmPred = new vector<float>(nSamplePoints_, 0.);
		pInput = new vector<vector<float>>(nInputFields_, vector<float>(nSamplePoints_, 0.));
		pSpectator = new vector<vector<float>>(nSpectators_, vector<float>(nSamplePoints_, 0.));
	}

	FitData::~FitData()
	{
		delete pTarget;
		delete pBmPred;
		delete pInput;
		delete pSpectator;
	}

	void FitData::cloneTarget()
	{
		pTarget = new vector<float>(*pTarget);
	}

	int FitData::getOffset(int idate)
	{
		return mIdateOffsetNdata[idate].first;
	}

	int FitData::getNdata(int idate)
	{
		return mIdateOffsetNdata[idate].second;
	}

	vector<float> FitData::sample(int iSample)
	{
		vector<float> v(nInputFields_);
		for( int i = 0; i < nInputFields_; ++i )
			v[i] = (*pInput)[i][iSample];
		return v;
	}

	vector<float>& FitData::input(int iInput)
	{
		return (*pInput)[iInput];
	}

	float& FitData::input(int iInput, int iSample)
	{
		return (*pInput)[iInput][iSample];
	}

	float& FitData::spectator(int iSpec, int iSample)
	{
		return (*pSpectator)[iSpec][iSample];
	}

	float& FitData::target(int iSample)
	{
		return (*pTarget)[iSample];
	}

	void FitData::printReadSummary()
	{
		int ndays = mIdateOffsetNdata.size();
		auto itmBeg = mIdateOffsetNdata.begin();
		auto itmRBeg = mIdateOffsetNdata.rbegin();
		cout << boost::format("%d days from %d to %d\n") % ndays % itmBeg->first % itmRBeg->first;
		cout << boost::format("input = %d sample = %d\n") % nInputFields_ % nSamplePoints_;
	}

} // N.S. gtlib
