#include <MUtil/hff.h>
#include <MUtil.h>
#include <optionlibs/TickData.h>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

namespace hff {

	IndexFilter::IndexFilter(string model, vector<string> names_, int horizon_, int targetLag_, int length_)
		:names(names_),
		myTitle(""),
		fitDays(20),
		length(length_),
		horizon(horizon_),
		targetLag(targetLag_),
		skip(300)
	{
		for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
			clip.push_back( filtClip(*it) );

		for( vector<string>::const_iterator it = names.begin(); it != names.end(); ++it )
		{
			if( myTitle.empty() )
				myTitle += *it;
			else
				myTitle += xpf(";") + *it;
		}
		myTitle += xpf(";") + itos(horizon);
		myTitle += xpf(";") + itos(targetLag);
		myTitle += xpf(";") + itos(length);
	}

	int filtClip(string name)
	{
		int clip = 10000;
		if( name.find("RET") != string::npos )
			clip = 5;
		else if( "PANEU_SIG" == name )
			clip = 2500;
		return clip;
	}

	string IndexFilter::title() const
	{
		return myTitle;
	}

	LinearModel::LinearModel(string model)
		:exploratoryDelay(1),
		minSpreadMMS(0.),
		maxSpreadMMS(0.),
		gridInterval(30),
		nSlices(13),
		nSig(64),
		nErrSig(16),
		minPts(0),
		minPtsTm(0),
		nHorizon(0),
		sampleDelay(1),
		useShortMrets(false),
		writeCompTicker(false),
		allowCross(false),
		nTrees(0),
		modelNumber(0),
		minNrowsParam(500),
		transientMsecs(5),
		om_bin_sample_freq(30),
		om_txt_sample_freq(600),
		tm_bin_sample_freq(300),
		tm_txt_sample_freq(300),
		num_time_slices(13),
		om_univ_fit_days_(30),
		om_err_fit_days_(30),
		om_use_tm_input(false),
		use_pred_index(true),
		use_etf_filter(false),
		use_us_arca_trade_event(true)
	{
		mCode = model.substr(1, 1);
		market = hff::markets(model)[0];
		markets = hff::markets(model);
		openMsecs = mto::msecOpen(market, 0);
		closeMsecs = mto::msecClose(market);
		n1sec = (closeMsecs - openMsecs) / 1000 + 1;
		gpts = (n1sec - 1) / gridInterval + 1;
		minPts = 0.4 * om_err_fit_days_ * (n1sec - 1) / 30;
		minPtsTm = 0.4 * om_err_fit_days_ * (n1sec - 1) / 300;
		useom = vector<int>(hff::om_num_sig_, 1);
		useomErr = vector<int>(hff::om_num_err_sig_, 1);
		useom[52] = 0;
		useom[53] = 0;
		useom[54] = 0;
		useom[55] = 0;
		useom[60] = 0;
		useom[61] = 0;

		string model02 = model.substr(0, 2);
		string region = model.substr(0, 1);

		if( model.substr(0, 1) == "E" )
			mCode = "E";
		else if( model.substr(0, 2) == "US" )
			mCode = "U";
		else if( model.substr(0, 2) == "UF" )
			mCode = "F";
		else if( model.substr(0, 2) == "UE" )
			mCode = "X";
		else if( model.substr(0, 1) == "C" )
			mCode = "J";
		else if( "KR" == model02 )
			mCode = "K";

		if( model.substr(0, 2) == "US" )
			minNrowsParam = 2650;
		else if( model.substr(0, 2) == "UF" )
			minNrowsParam = 150;
		else if( model.substr(0, 1) == "E" )
			minNrowsParam = 500;
		else if( model.substr(0, 1) == "C" )
			minNrowsParam = 3500;
		else if( "MJ" == model02 || "SS" == model02 )
			minNrowsParam = 50;

		if( "EU" == model02 )
			writeCompTicker = true;
		if( "AT" == model02 || "AH" == model02 || "AG" == model02 )
		{
			// lunch time adjust.
			if( "AT" == model02 )
			{
				minPts *= 4.5 / 6.;
				minPtsTm *= 4.5 / 6.;
			}
			else if( "AH" == model02 )
			{
				minPts *= 4. / 5.5;
				minPtsTm *= 4. / 5.5;
			}
			else if( "AG" == model02 )
			{
				minPts *= 6.5 / 8.;
				minPtsTm *= 6.5 / 8.;
			}

			// half.
			minPts *= 0.5;
			minPtsTm *= 0.5;
		}

		if( "US" == model02 || "UF" == model02 || "CA" == model02 || "E" == model.substr(0, 1) )
			allowCross = true;

		// Backward compatibility.
		if( "EU" == model02 )
		{
			minPts *= 6.5 / 8.5;
			minPtsTm *= 6.5 / 8.5;
		}
		else if( "SS" == model02 )
		{
			minPts *= 6.5 / (6.0 + 55./60.);
			minPtsTm *= 6.5 / (6.0 + 55./60.);
		}

		if( "US" == model02 )
			modelNumber = 101;
		else if( "UF" == model02 )
			modelNumber = 115;
		else if( "UE" == model02 )
			modelNumber = 120;
		else if( "CA" == model02 )
			modelNumber = 105;
		else if( "EU" == model02 )
			modelNumber = 107;
		else if( "AT" == model02 )
			modelNumber = 110;
		else if( "AH" == model02 )
			modelNumber = 112;
		else if( "AS" == model02 )
			modelNumber = 113;
		else if( "KR" == model02 )
			modelNumber = 114;
		else if( "MJ" == model02 )
			modelNumber = 117;
		else if( "AG" == model02 )
			modelNumber = 118;
		else if( "AW" == model02 )
			modelNumber = 119;

		vector<string> eu_ecns;
		eu_ecns.push_back("ET");
		eu_ecns.push_back("EG");
		eu_ecns.push_back("EH");

		vector<string> ca_ecns;
		ca_ecns.push_back("CC");
		ca_ecns.push_back("CH");
		if( 0 ) // Pure is taken out since 20130402.
			ca_ecns.push_back("CP");

		vector<string> us_dests;
		us_dests.push_back("UP");
		us_dests.push_back("UQ");
		us_dests.push_back("UN");
		us_dests.push_back("UC");
		us_dests.push_back("UD");
		us_dests.push_back("UJ");

		if( "EU" == model02 )
			ecns = eu_ecns;
		else if( "CA" == model02 )
			ecns = ca_ecns;
		else if( "US" == model02 || "UF" == model02 )
			ecns = us_dests;
		else if( model.size() > 2 && model.substr(0, 3) == "ASX" )
			ecns.push_back("AX");

		nTrees = 30;
	}

	void LinearModel::addHorizon(int horizon, int lag)
	{
		vHorizonLag.push_back(make_pair(horizon, lag));
		++nHorizon;
	}

	void LinearModel::set_idate(int idate) const
	{
		openMsecs = mto::msecOpen(market, idate);
		closeMsecs = mto::msecClose(market, idate);
		n1sec = (closeMsecs - openMsecs) / 1000 + 1;
		gpts = (n1sec - 1) / gridInterval + 1;
	}

	void LinearModel::om_univ_fit_days(int n)
	{
		om_univ_fit_days_ = n;
	}

	void LinearModel::om_err_fit_days(int n)
	{
		om_err_fit_days_ = n;
		minPts = 0.4 * n * n1sec / 30;
		minPtsTm = 0.4 * n * n1sec / 300;
	}

	int LinearModel::om_univ_fit_days() const
	{
		return om_univ_fit_days_;
	}

	int LinearModel::om_err_fit_days() const
	{
		return om_err_fit_days_;
	}

	NonLinearModel::NonLinearModel(string model, const LinearModel& linMod)
		:maxHorizon(0),
		nHorizon(0),
		nTrees(0)
	{
		vHorizonLag = linMod.vHorizonLag;
		nHorizon = vHorizonLag.size();

		for( vector<pair<int, int> >::iterator it = vHorizonLag.begin(); it != vHorizonLag.end(); ++it )
			if( it->first + it->second > maxHorizon )
				maxHorizon = it->first + it->second;

		nTrees = 0;
		string model02 = model.substr(0, 2);
		if( "AS" == model02 )
			nTrees = 45;
		else if( "US" == model02 )
			nTrees = 100;
		else if( "UF" == model02 )
			nTrees = 45;
		else if( "C" == model.substr(0, 1) )
			nTrees = 45;
		else if( "EU" == model02 )
			nTrees = 65;
		else if( "AT" == model02 )
			nTrees = 65;
		else if( "AH" == model02 )
			nTrees = 65;
		else if( "KR" == model02 )
			nTrees = 100;
		else if( "MJ" == model02 )
			nTrees = 25;
		else if( "SS" == model02 )
			nTrees = 25;
	}

	void NonLinearModel::addHorizon(int horizon, int lag)
	{
		vHorizonLag.push_back(make_pair(horizon, lag));
		++nHorizon;
	}

	bool CharaContainer::getCharaInfo(string market, int idate, string uid, CharaInfo& chara) const
	{
		auto itm = mMktIdtTkr.find(market);
		if( itm != mMktIdtTkr.end() )
		{
			auto itd = itm->second.find(idate);
			if( itd != itm->second.end() )
			{
				auto itu = itd->second.find(uid);
				if( itu != itd->second.end() )
				{
					chara = itu->second;
					return true;
				}
			}
		}
		return false;
	}

	void CharaContainer::deleteOlder(string market, int idate)
	{
		auto& mIdtTkr = mMktIdtTkr[market];
		for( auto it = begin(mIdtTkr); it != end(mIdtTkr); )
		{
			if( it->first < idate )
				mIdtTkr.erase(it++);
			else
				++it;
		}
	}

	bool CharaContainer::exists(string market, int idate)
	{
		return mMktIdtTkr[market].count(idate);
	}

	unordered_map<string, hff::CharaInfo>& CharaContainer::createAndReturn(string market, int idate)
	{
		mMktIdtTkr[market][idate] = unordered_map<string, hff::CharaInfo>();
		return mMktIdtTkr[market][idate];
	}

	StateInfo::StateInfo(const LinearModel& linMod, const NonLinearModel& nonLinMod)
	{
		init_vars();

		sig1 = vector<float>(hff::om_num_basic_sig_);
		sig10 = vector<float>(hff::tm_num_basic_sig_);
		sigBook = vector<float>(hff::max_book_sigs_);
		target = vector<float>(nonLinMod.nHorizon);
		targetUH = vector<float>(nonLinMod.nHorizon);
		pred = vector<float>(nonLinMod.nHorizon);
		predIndex = vector<float>(linMod.nHorizon);
		sigIndex1 = vector<float>(linMod.nHorizon);
		sigIndex2 = vector<float>(linMod.nHorizon);
		sigIndex3 = vector<float>(linMod.nHorizon);
		sigIndex4 = vector<float>(linMod.nHorizon);
		sigIndex5 = vector<float>(linMod.nHorizon);
		sigIndex6 = vector<float>(linMod.nHorizon);
		predErr = vector<float>(nonLinMod.nHorizon);
		predVar = vector<float>(linMod.nHorizon);
		om = vector<float>(hff::om_num_sig_);
		omErr = vector<float>(hff::om_num_err_sig_);
		targetErr = vector<float>(nonLinMod.nHorizon);
		tm = vector<float>(hff::tm_num_sig_);
	}

	void StateInfo::init(const LinearModel& linMod, const NonLinearModel& nonLinMod)
	{
		init_vars();
		init_arrays(linMod, nonLinMod);
	}

	void StateInfo::init_vars()
	{
		msso = 0;
		timeFrac = 0.;
		mqut = 0.;
		absSprd = 0.;
		sprd = 0.;
		bid = 0.;
		ask = 0.;
		bsize = 0.;
		asize = 0.;
		maxbsize = 0;
		maxasize = 0;
		maxbsize2 = 0;
		maxasize2 = 0;
		mretp5 = 0.;
		mret1 = 0.;
		mret5 = 0.;
		mret15 = 0.;
		mret30 = 0.;
		mret60 = 0.;
		mret120 = 0.;
		mret300 = 0.;
		mret600 = 0.;
		mret1200 = 0.;
		mret2400 = 0.;
		mret4800 = 0.;
		mret300L = 0.;
		mret600L = 0.;
		mret1200L = 0.;
		mret2400L = 0.;
		mret4800L = 0.;
		voluMom600 = 0.;
		voluMom3600 = 0.;
		mretOpen = 0.;
		quimMax2 = 0.;
		intraVoluMom = 0.;
		relativeHiLo = 0.;
		midCwap = 0.;
		midVwap = 0.;
		midCwap600 = 0.;
		midVwap600 = 0.;
		mI600 = 0.;
		mI3600 = 0.;
		mIIntra = 0.;
		mI5 = 0.;
		mI15 = 0.;
		mI30 = 0.;
		mI60 = 0.;
		mI120 = 0.;
		mI300 = 0.;
		ltrade = 0.;
		qIm5 = 0.;
		hiloLag1 = 0.;
		hiloLag2 = 0.;
		hilo900 = 0.;
		bollinger300 = 0.;
		bollinger900 = 0.;
		bollinger1800 = 0.;
		bollinger3600 = 0.;
		tsinceq = 0;
		tsincet = 0;
		isExp = 0.;
		tsincen = 24*60*60*1000.;
		tlastq = 0;
		tlastt = 0;
		//newsIdx = 0.;
		//isNews = 0;
		//isENews = 0;
		//mocSig = 0.;
		fIm1 = 0.;
		fIm2 = 0.;
		fillImbTm10 = 0.;
		fillImbTm5 = 0.;
		fillImbT = 0.;
		fillImbTp1 = 0.;
		indxPredWS1 = 0.;
		indxPredWS2 = 0.;
		indxPred1Adj = 0.;
		indxPred2Adj = 0.;
		indxPred1Sprd = 0.;
		indxPred2Sprd = 0.;
		news = 0.;
		newsSenti = 0.;
		newsVol = 0.;
		dswmdsTop = 0.;
		dswmds = 0.;
		dswmdp = 0.;
		eventARCA = 0.;
		eventNSDQ = 0.;
		eventNYSE = 0.;
		eventBATS = 0.;
		eventEDGX = 0.;
		eventEDGA = 0.;
		eventTakeRatMkt = -99999.;
		eventTakeRatTot = -99999.;
		bidDepth900 = 0.;
		askDepth900 = 0.;
		bestPostTrade = 0.;
		sipDiffMid = -99999.;
		sipDiffSide = -99999.;
		validq = 0;
		validt = 0;
		valid = 0;
		validTm = 0;
		tobOK = 0;
		sampleType = 0;
		bidPersists = 1;
		askPersists = 1;
		target1ResH = 0.;
		target60Intra = 0.;
		targetClose = 0.;
		targetNextClose = 0.;
		target10Err = 0.;
		target60IntraUH = 0.;
		targetCloseUH = 0.;
		targetNextCloseUH = 0.;
		pr1 = 0.;
		pr1err = 0.;
		bmpred = 0.;
		gptOK = 0;
	}

	void StateInfo::init_arrays(const LinearModel& linMod, const NonLinearModel& nonLinMod)
	{
		std::fill(sig1.begin(), sig1.end(), 0.);
		std::fill(sig10.begin(), sig10.end(), 0.);
		std::fill(sigBook.begin(), sigBook.end(), 0.);
		std::fill(target.begin(), target.end(), 0.);
		std::fill(targetUH.begin(), targetUH.end(), 0.);
		std::fill(pred.begin(), pred.end(), 0.);
		std::fill(predIndex.begin(), predIndex.end(), 0.);
		std::fill(sigIndex1.begin(), sigIndex1.end(), 0.);
		std::fill(sigIndex2.begin(), sigIndex2.end(), 0.);
		std::fill(sigIndex3.begin(), sigIndex3.end(), 0.);
		std::fill(sigIndex4.begin(), sigIndex4.end(), 0.);
		std::fill(sigIndex5.begin(), sigIndex5.end(), 0.);
		std::fill(sigIndex6.begin(), sigIndex6.end(), 0.);
		std::fill(predErr.begin(), predErr.end(), 0.);
		std::fill(predVar.begin(), predVar.end(), 0.);
		std::fill(om.begin(), om.end(), 0.);
		std::fill(omErr.begin(), omErr.end(), 0.);
		std::fill(targetErr.begin(), targetErr.end(), 0.);
		std::fill(tm.begin(), tm.end(), 0.);

		//memset((void*)(&sig1[0]), 0, hff::om_num_basic_sig_ * sizeof(float));
		//memset((void*)(&sig10[0]), 0, hff::tm_num_basic_sig_ * sizeof(float));
		//memset((void*)(&sigBook[0]), 0, hff::max_book_sigs_ * sizeof(float));
		//if( nonLinMod.nHorizon > 0 )
		//	memset((void*)(&target[0]), 0, nonLinMod.nHorizon * sizeof(float));
		//if( nonLinMod.nHorizon > 0 )
		//	memset((void*)(&targetUH[0]), 0, nonLinMod.nHorizon * sizeof(float));
		////memset((void*)(&sigNews[0]), 0, hff::maxNewsSigs_ * sizeof(float));
		//if( linMod.nHorizon > 0 )
		//	memset((void*)(&pred[0]), 0, nonLinMod.nHorizon * sizeof(float));
		//if( linMod.nHorizon > 0 )
		//	memset((void*)(&predIndex[0]), 0, linMod.nHorizon * sizeof(float));
		//if( linMod.nHorizon > 0 )
		//{
		//	memset((void*)(&sigIndex1[0]), 0, linMod.nHorizon * sizeof(float));
		//	memset((void*)(&sigIndex2[0]), 0, linMod.nHorizon * sizeof(float));
		//	memset((void*)(&sigIndex3[0]), 0, linMod.nHorizon * sizeof(float));
		//	memset((void*)(&sigIndex4[0]), 0, linMod.nHorizon * sizeof(float));
		//	memset((void*)(&sigIndex5[0]), 0, linMod.nHorizon * sizeof(float));
		//	memset((void*)(&sigIndex6[0]), 0, linMod.nHorizon * sizeof(float));
		//}
		//if( linMod.nHorizon > 0 )
		//	memset((void*)(&predErr[0]), 0, nonLinMod.nHorizon * sizeof(float));
		//if( linMod.nHorizon > 0 )
		//	memset((void*)(&predVar[0]), 0, linMod.nHorizon * sizeof(float));
		//memset((void*)(&om[0]), 0, hff::om_num_sig_ * sizeof(float));
		//memset((void*)(&omErr[0]), 0, hff::om_num_err_sig_ * sizeof(float));
		//if( nonLinMod.nHorizon > 0 )
		//	memset((void*)(&targetErr[0]), 0, nonLinMod.nHorizon * sizeof(float));
		//memset((void*)(&tm[0]), 0, hff::tm_num_sig_ * sizeof(float));
	}

	SigC::SigC(const LinearModel& linMod, const NonLinearModel& nonLinMod)
	{
		init_vars();

		int maxGpts = linMod.gpts;
		if( linMod.market == "AH" )
			maxGpts += (30 * 60) / linMod.gridInterval;
		sI = vector<StateInfo>(maxGpts, StateInfo(linMod, nonLinMod));
	}

	SigC::~SigC()
	{
		vector<StateInfo>().swap(sI);
	}

	void SigC::init(const LinearModel& linMod, const NonLinearModel& nonLinMod)
	{
		init_vars();
		init_si(linMod, nonLinMod);
	}

	void SigC::init(const LinearModel& linMod, const NonLinearModel& nonLinMod, int n)
	{
		init_vars();
		init_si(linMod, nonLinMod, n);
	}

	void SigC::init(const LinearModel& linMod, const NonLinearModel& nonLinMod, const vector<int>& vMsso)
	{
		init_vars();
		init_si(linMod, nonLinMod, vMsso);
	}

	void SigC::init_vars()
	{
		ticker = "";
		avgDlyVolume = 0.;
		avgDlyVolat = 0.;
		adjPrevClose = 0.;
		medSprd = 0.;
		medNquotes = 0.;
		medNtrades = 0.;
		medNbooktrades = 0.;
		prevDayVolume = 0.;
		prevDayVolat = 0.;
		mretIntraLag1 = 0.;
		hiloQAI = 0.;
		hiloLag1Open = 0.;
		hiloLag1Rat = 0.;
		hiLag1 = 0.;
		loLag1 = 0.;
		mretIntraLag2 = 0.;
		hiloQAI2 = 0.;
		hiloLag2Open = 0.;
		hiloLag2Rat = 0.;
		hiLag2 = 0.;
		loLag2 = 0.;
		mretONLag1 = 0.;
		closeNextCloseRet = 0.;
		//dayok = 0;
		firstMidQt = 0.;
		firstQtGpt = 0;
		sprdOpen = 0.;
		fxRate = 1.;
		logVolu = 0.;
		logPrice = 0.;
		logMedSprd = 0.;
		//logDolVolu = 0.;
		//logDolPrice = 0.;
		northRST = 0.;
		northTRD = 0.;
		northBP = 0.;
		isSecTypeF = 0.;
		//minTick = min_tick_default_;
		tarON = 0.;
		exchangeChar = "";
		sectype = "";
		exchange = 0.;
		isSecTypeF = 0.;
	}

	void SigC::init_si(const LinearModel& linMod, const NonLinearModel& nonLinMod)
	{
		if( sI.size() != linMod.gpts )
			sI.resize(linMod.gpts, StateInfo(linMod, nonLinMod));

		for( vector<StateInfo>::iterator it = sI.begin(); it != sI.end(); ++it )
			it->init(linMod, nonLinMod);
	}

	void SigC::init_si(const LinearModel& linMod, const NonLinearModel& nonLinMod, int n)
	{
		sI.resize(n, StateInfo(linMod, nonLinMod));
		//sI.reserve(n, StateInfo(linMod, nonLinMod));
		//sI.clear();
		for( vector<StateInfo>::iterator it = sI.begin(); it != sI.end(); ++it )
			it->init(linMod, nonLinMod);
	}

	void SigC::init_si(const LinearModel& linMod, const NonLinearModel& nonLinMod, const vector<int>& vMsso)
	{
		sI.resize(vMsso.size(), StateInfo(linMod, nonLinMod));
		int indx = 0;
		for( vector<StateInfo>::iterator it = sI.begin(); it != sI.end(); ++it, ++indx )
		{
			it->init(linMod, nonLinMod);
			it->msso = vMsso[indx];
		}
	}

	StateInfoH::StateInfoH(const StateInfo& sI)
		:gptOK(sI.gptOK),
		target(sI.target),
		target60Intra(sI.target60Intra),
		targetClose(sI.targetClose),
		targetNextClose(sI.targetNextClose)
	{
	}

	SigH::SigH(const SigC& sig, string ticker_)
		:ticker(ticker_),
		//dayok(sig.dayok),
		northBP(0.),
		northTRD(0.),
		northRST(0.),
		tarON(sig.tarON),
		inUnivFit(sig.inUnivFit)
	{
		int N = sig.sI.size();
		sIH = vector<StateInfoH>(N);
		for( int k = 0; k < N; ++k )
			sIH[k] = StateInfoH(sig.sI[k]);
	}

	float SigH::get_hedged_target(int sec, int len, int lag) const
	{
		float ret = 0.;
		int iSecMax = sIH.size();
		for( int iSec = sec + lag; iSec < sec + len + lag && iSec < iSecMax - 1; ++iSec )
			ret += sIH[iSec].target[0];
		return ret;
	}

	bool SigHLess::operator()(const SigH& lhs, const SigH& rhs) const
	{
		if( lhs.ticker < rhs.ticker )
			return true;
		return false;
	}

	void SignalHeader::print(ostream& os)
	{
		vector<string>::iterator itBeg = labels.begin();
		for( vector<string>::iterator it = itBeg; it != labels.end(); ++it )
		{
			if( it != itBeg )
				os << "\t";
			os << *it;
		}
		os << "\t";
	}

	void Signal::print(ostream& os)
	{
		char buf[100];
		vector<float>::iterator vBeg = v.begin();
		for( vector<float>::iterator it = vBeg; it != v.end(); ++it )
		{
			if( it != vBeg )
				os << "\t";
			sprintf(buf, "%.6f", *it);
			os << buf;
		}
		os << "\n";
	}
}

ostream& operator <<(ostream& os, const hff::SignalHeader& obj)
{
	os.write( (char*)&obj.nrows, sizeof(int) );
	os.write( (char*)&obj.ncols, sizeof(int) );

	int len = 0;
	for( vector<string>::const_iterator it = obj.labels.begin(); it != obj.labels.end(); ++it )
		len += it->size();
	os.write( (char*)&len, sizeof(int) );

	vector<string>::const_iterator itBeg = obj.labels.begin();
	char comma = ',';
	for( vector<string>::const_iterator it = itBeg; it != obj.labels.end(); ++it )
	{
		char clabel[100];
		sprintf(clabel, "%s", it->c_str());
		int lsize = it->size();
		if( it != itBeg )
			os.write( (char*)&comma, sizeof(char) );
		os.write( (char*)&clabel, lsize * sizeof(char) );
	}

	return os;
}

ostream& operator <<(ostream& os, const hff::Signal& obj)
{
	for( vector<float>::const_iterator it = obj.v.begin(); it != obj.v.end(); ++it )
	{
		float v = *it;
		os.write( (char*)&v, sizeof(float) );
	}
	return os;
}

istream& operator >>(istream& is, hff::SignalHeader& obj)
{
	is.read( (char*)&obj.nrows, sizeof(int) );
	is.read( (char*)&obj.ncols, sizeof(int) );

	long long int len = 0;
	is.read( (char*)&len, sizeof(len) );

	vector<char> str;
	str.resize(len);
	is.read(&str[0], len);

	obj.labels.clear();
	vector<char>::iterator itFrom = str.begin();
	vector<char>::iterator itEnd = str.end();
	vector<char>::iterator itTo = itFrom;
	while( itTo != itEnd )
	{
		itTo = find(itFrom, itEnd, ',');
		string label = string(itFrom, itTo).c_str(); // Drop '\0' if exists.
		obj.labels.push_back(label);
		if( itEnd != itTo )
			itFrom = itTo + 1;
	}

	return is;
}

istream& operator >>(istream& is, hff::Signal& obj)
{
	obj.v.clear();
	obj.v.resize(obj.ncols);
	is.read( (char*)&obj.v[0], obj.ncols * sizeof(float) );

	return is;
}

istream& operator >>(istream& is, hff::Prediction& obj)
{
	obj.v.clear();
	obj.v.resize(obj.ncols);
	for( int i = 0; i < obj.ncols; ++i )
		is >> obj.v[i];

	return is;
}
