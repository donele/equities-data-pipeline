#include <MFramework/MEnv.h>
#include <string>
#include <vector>
using namespace std;

MEnv* MEnv::instance_ = nullptr;

MEnv* MEnv::Instance()
{
	static MEnv::Cleaner cleaner;
	if( instance_ == nullptr )
		instance_ = new MEnv();
	return instance_;
}

MEnv::Cleaner::~Cleaner() {
	delete MEnv::instance_;
	MEnv::instance_ = nullptr;
}

MEnv::MEnv()
{
	initialize();
}

void MEnv::initialize()
{
	multiThreadModule = false;
	multiThreadTicker = false;
	nMaxThreadTicker = 4;
	udate = 0;
	//iMarketRep = 0;
	//marketRep = 1;
	loopingOrder = "mdt";
	sourceFlag = "";
	markets.clear();
	hffit_base_dir.clear();
	idates.clear();
	midates.clear();
	tickersDebug.clear();
	tickers.clear();
	market = "";
	model = "";
	nTickerMax = max_int_;
	idate = 0;
	d1 = 0;
	d2 = 0;
	linearModel = hff::LinearModel();
	nonLinearModel = hff::NonLinearModel();
	futSigPar = FutSigPar();
}

bool MEnv::multiThread() const
{
	return multiThreadTicker || multiThreadModule;
}
