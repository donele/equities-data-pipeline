#include <MUtil/AnaObject.h>
#include <jl_lib.h>
using namespace std;

void EvObject::merge(const EvObject& rhs)
{
	if( rhs.npts > 0 )
	{
		double lhsWgt = (double)npts / (npts + rhs.npts);
		double rhsWgt = (double)rhs.npts / (npts + rhs.npts);
		npts = npts + rhs.npts;
		cbm = lhsWgt * cbm + rhsWgt * rhs.cbm;
		ebm = lhsWgt * ebm + rhsWgt * rhs.ebm;
		ofbm = lhsWgt * ofbm + rhsWgt * rhs.ofbm;
		malpredbm = lhsWgt * malpredbm + rhsWgt * rhs.malpredbm;
		ctb = lhsWgt * ctb + rhsWgt * rhs.ctb;
		etb = lhsWgt * etb + rhsWgt * rhs.etb;
		oftb = lhsWgt * oftb + rhsWgt * rhs.oftb;
		malpredtb = lhsWgt * malpredtb + rhsWgt * rhs.malpredtb;
	}
}

void MevObject::merge(const MevObject& rhs)
{
	if( rhs.ntrds > 0 )
	{
		double lhsWgt = (double)ntrds / (ntrds + rhs.ntrds);
		double rhsWgt = (double)rhs.ntrds / (ntrds + rhs.ntrds);
		thres = rhs.thres;
		mevbm = lhsWgt * mevbm + rhsWgt * rhs.mevbm;
		mbiasbm = lhsWgt * mbiasbm + rhsWgt * rhs.mbiasbm;
		ntrdsbm = ntrdsbm + rhs.ntrdsbm;
		mev = lhsWgt * mev + rhsWgt * rhs.mev;
		mbias = lhsWgt * mbias + rhsWgt * rhs.mbias;
		ntrds = ntrds + rhs.ntrds;
	}
}

void MevObjectAcc::add(const MevObject& rhs)
{
	if( rhs.ntrds > 0 )
	{
		double lhsWgt = (double)ntrds / (ntrds + rhs.ntrds);
		double rhsWgt = (double)rhs.ntrds / (ntrds + rhs.ntrds);
		thres = rhs.thres;
		mevbm = lhsWgt * mevbm + rhsWgt * rhs.mevbm;
		mbiasbm = lhsWgt * mbiasbm + rhsWgt * rhs.mbiasbm;
		ntrdsbm = ntrdsbm + rhs.ntrdsbm;
		mev = lhsWgt * mev + rhsWgt * rhs.mev;
		mbias = lhsWgt * mbias + rhsWgt * rhs.mbias;
		ntrds = ntrds + rhs.ntrds;

		++ndays;
		sumTotMEVbm += rhs.ntrdsbm * rhs.mevbm;
		sumTotMEV2bm += (rhs.ntrdsbm * rhs.mevbm) * (rhs.ntrdsbm * rhs.mevbm);
		sumTotMEV += rhs.ntrds * rhs.mev;
		sumTotMEV2 += (rhs.ntrds * rhs.mev) * (rhs.ntrds * rhs.mev);
	}
}

double MevObjectAcc::totMEVbm()
{
	double ret = 0.;
	if( ndays > 0 )
		ret = sumTotMEVbm / ndays;
	return ret;
}

double MevObjectAcc::totMEV()
{
	double ret = 0.;
	if( ndays > 0 )
		ret = sumTotMEV / ndays;
	return ret;
}

double MevObjectAcc::sharpeRatiobm()
{
	double ret = 0.;
	if( ndays > 0 )
	{
		double mean = sumTotMEVbm / ndays;
		double mean2 = sumTotMEV2bm / ndays;
		double stdev = sqrt(mean2 - mean * mean);
		if( stdev > 0. )
			ret = mean / stdev;
	}
	return ret;
}

double MevObjectAcc::sharpeRatio()
{
	double ret = 0.;
	if( ndays > 0 )
	{
		double mean = sumTotMEV / ndays;
		double mean2 = sumTotMEV2 / ndays;
		double stdev = sqrt(mean2 - mean * mean);
		if( stdev > 0. )
			ret = mean / stdev;
	}
	return ret;
}

AnaObject::AnaObject(string sprd, double cutmin, double cutmax, double evQuantile, int cutrow)
:cost_(0.),
sprd_(sprd),
cutmin_(cutmin),
cutmax_(cutmax),
cutrow_(cutrow),
evQuantile_(evQuantile)
{}

AnaObject::AnaObject(const AnaObject& rhs)
{
	*this = rhs;
}

AnaObject& AnaObject::operator=(const AnaObject& rhs)
{
	if( this != &rhs )
	{
		sprd_ = rhs.sprd_;
		cutrow_ = rhs.cutrow_;
		cost_ = rhs.cost_;
		cutmin_ = rhs.cutmin_;
		cutmax_ = rhs.cutmax_;
		evQuantile_ = rhs.evQuantile_;
	}
	return *this;
}

string AnaObject::sprd()
{
	return sprd_;
}

void AnaObject::setThres(vector<double> vthres)
{
	vthres_ = vthres;
}

void AnaObject::addThres(double thres)
{
	vthres_.push_back(thres);
}

void AnaObject::setMarket(string market)
{
	cost_ = mto::fee_bpt(market);
}

void AnaObject::beginDay(int idate, vector<vector<float> >& vv, int offset1, int offset2)
{
	if( !vv.empty() && !vv[0].empty() )
	{
		int nrow = vv.size();
		int ncol = vv[0].size();

		// By default, read everything.
		if( offset2 == 0 )
			offset2 = ncol;

		// Reduce memory reallocation.
		vector<float> vTarget(nrow / 2);
		vector<float> vBmpred(nrow / 2);
		vector<float> vPred(nrow / 2);
		vector<float> vCost(nrow / 2);

		// Loop input data.
		int cnt = 0;
		for( int col = offset1; col < offset2; ++col, ++cnt )
		{
			// Cut on the spread.
			if( vv[cutrow_][col] >= cutmin_ && vv[cutrow_][col] < cutmax_ )
			{
				vTarget.push_back( vv[0][col] );
				vBmpred.push_back( vv[1][col] );
				vPred.push_back( vv[2][col] );
				vCost.push_back( 0.5 * vv[3][col] + cost_ );
			}
		}

		// Calculate.
		AnaStatDay statDay;

		statDay.ev.npts = vTarget.size();
		statDay.ev.cbm = corr(vTarget, vBmpred);
		statDay.ev.ctb = corr(vTarget, vPred);
		stat_large_pred(vTarget, vBmpred, vCost, statDay.ev.ebm, statDay.ev.ofbm, statDay.ev.malpredbm);
		stat_large_pred(vTarget, vPred, vCost, statDay.ev.etb, statDay.ev.oftb, statDay.ev.malpredtb);

		for( vector<double>::iterator it = vthres_.begin(); it != vthres_.end(); ++it )
		{
			MevObject mevObj;
			mevObj.thres = *it;

			stat_sumMev(vTarget, vBmpred, vCost, mevObj.mevbm, mevObj.mbiasbm, mevObj.ntrdsbm, mevObj.thres);
			stat_sumMev(vTarget, vPred, vCost, mevObj.mev, mevObj.mbias, mevObj.ntrds, mevObj.thres);
			statDay.vmev.push_back(mevObj);
		}

		boost::mutex::scoped_lock lock(private_mutex_);
		mIdateStat_[idate] = statDay;
	}
}

void AnaObject::write_header(ofstream& ofs)
{
	ofs << "date" << "\tsprd"
		<< "\tcbm" << "\tctb" << "\tebm" << "\tetb" << "\tofbm" << "\toftb" << "\tmalpredbm" << "\tmalpredtb"
		<< "\tnpts" << "\tnTrees"
		<< "\tsumMEVbm" << "\tsumMEV" << "\tsumBiasbm" << "\tsumBias" << "\tnTradablebm" << "\tnTradable" << "\n";
}

void AnaObject::write_by_date(ofstream& ofs, int idate, double thres, int iTree)
{
	if( mIdateStat_.count(idate) )
	{
		const EvObject& ev = mIdateStat_[idate].ev;
		const MevObject& mev = get_mevObject(idate, thres);

		char buf[2000];
		sprintf(buf, "%d\t%s\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t"
			"%d\t%d\t%.4f\t%.4f\t%.4f\t%.4f\t%d\t%d\n",
			idate, sprd_.c_str(), ev.cbm, ev.ctb, ev.ebm, ev.etb, ev.ofbm, ev.oftb, ev.malpredbm, ev.malpredtb,
			ev.npts, iTree, mev.mevbm, mev.mev, mev.mbiasbm, mev.mbias, mev.ntrdsbm, mev.ntrds);
		ofs << buf;
	}
}

void AnaObject::write_summary_test(ofstream& ofs)
{
	ofs << sprd_ << "\n";
	char buf[1000];

	// Stats based on the bottom and top 1% predictions.
	EvObject evMean;
	for( map<int, AnaStatDay>::iterator it = mIdateStat_.begin(); it != mIdateStat_.end(); ++it )
	{
		const EvObject& ev = it->second.ev;
		evMean.merge(ev);
	}
	ofs << "cbm" << "\tctb" << "\tebm" << "\tetb" << "\tofbm" << "\toftb" << "\tmalpredbm" << "\tmalpredtb" << "\n";
	sprintf(buf, "%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\n",
		evMean.cbm, evMean.ctb, evMean.ebm, evMean.etb, evMean.ofbm, evMean.oftb, evMean.malpredbm, evMean.malpredtb);
	ofs << buf;

	// sumMEV.
	ofs << "thres" << "\tsumMEVbm" << "\tsumMEV" << "\tsumBiasbm" << "\tsumBias" << "\tnTradablebm" << "\tnTradable"
		<< "\ttotMEVbm" << "\ttotMEV" << "\tshrpRatbm" << "\tshrpRat" << "\n";
	for( int iThres = 0; iThres < vthres_.size(); ++iThres )
	{
		double thres = vthres_[iThres];
		MevObjectAcc mevMean;
		//int ndays = 0;
		for( map<int, AnaStatDay>::iterator it = mIdateStat_.begin(); it != mIdateStat_.end(); ++it )
		{
			if( it->second.vmev.size() > iThres )
			{
				const MevObject& mev = it->second.vmev[iThres];
				mevMean.add(mev);
				//++ndays;
			}
		}
		double totMEVbm = mevMean.totMEVbm();
		double totMEV = mevMean.totMEV();
		double sharpeRatbm = mevMean.sharpeRatiobm();
		double sharpeRat = mevMean.sharpeRatio();
		//double totMEVbm = 0.;
		//double totMEV = 0.;
		//if( ndays > 0 )
		//{
		//	totMEVbm = mevMean.mevbm * mevMean.ntrdsbm / ndays;
		//	totMEV = mevMean.mev * mevMean.ntrds / ndays;
		//}
		sprintf(buf, "%.2f\t%.4f\t%.4f\t%.4f\t%.4f\t%d\t%d\t%.1f\t%.1f\t%.4f\t%.4f\n",
			thres, mevMean.mevbm, mevMean.mev, mevMean.mbiasbm, mevMean.mbias, mevMean.ntrdsbm, mevMean.ntrds, totMEVbm, totMEV, sharpeRatbm, sharpeRat);
		ofs << buf;
	}
}

void AnaObject::write_by_tree_header(ofstream& ofs)
{
	ofs << "sprd" << "\tnTree" << "\tcbm" << "\tctb" << "\tebm" << "\tetb" << "\tofbm" << "\toftb" << "\tmalpredbm" << "\tmalpredtb"
		<< "\tthres" << "\tsumMEVbm" << "\tsumMEV" << "\tsumBiasbm" << "\tsumBias" << "\tnTradablebm" << "\tnTradable"
		<< "\ttotMEVbm" << "\ttotMEV" << "\tshrpRat" << "\n";
}

void AnaObject::write_by_tree(ofstream& ofs, int iTree)
{
	// Stats based on the bottom and top 1% predictions.
	EvObject evMean;
	for( map<int, AnaStatDay>::iterator it = mIdateStat_.begin(); it != mIdateStat_.end(); ++it )
	{
		const EvObject& ev = it->second.ev;
		evMean.merge(ev);
	}

	char buf[1000];
	sprintf(buf, "%1s\t%3d\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t%.4f\t",
		sprd_.c_str(), iTree, evMean.cbm, evMean.ctb, evMean.ebm, evMean.etb, evMean.ofbm, evMean.oftb, evMean.malpredbm, evMean.malpredtb);
	ofs << buf;

	// sumMEV.
	print_sumMEV(ofs, 0);
}

void AnaObject::write_by_thres_header(ofstream& ofs)
{
	ofs << "sprd" << "\tnTrees" << "\tthres" << "\tsumMEVbm" << "\tsumMEV" << "\tsumBiasbm" << "\tsumBias" << "\tnTradablebm" << "\tnTradable"
		<< "\ttotMEVbm" << "\ttotMEV" << "\tshrpRat" << "\n";
}

void AnaObject::write_by_thres(ofstream& ofs, int iTree)
{
	// Stats based on the bottom and top 1% predictions.
	EvObject evMean;
	for( map<int, AnaStatDay>::iterator it = mIdateStat_.begin(); it != mIdateStat_.end(); ++it )
	{
		const EvObject& ev = it->second.ev;
		evMean.merge(ev);
	}

	// sumMEV.
	for( int iThres = 0; iThres < vthres_.size(); ++iThres )
	{
		ofs << sprd_ << "\t" << iTree << "\t";
		print_sumMEV(ofs, iThres);
	}
}

void AnaObject::print_sumMEV(ofstream& ofs, int iThres)
{
	double thres = vthres_[iThres];
	Acc accPnl;
	MevObject mevMean;
	int ndays = 0;
	for( map<int, AnaStatDay>::iterator it = mIdateStat_.begin(); it != mIdateStat_.end(); ++it )
	{
		if( it->second.vmev.size() > iThres )
		{
			const MevObject& mev = it->second.vmev[iThres];
			mevMean.merge(mev);
			accPnl.add(mev.mev * mev.ntrds);
			++ndays;
		}
	}
	double avgMEVbm = 0.;
	double avgMEV = 0.;
	int avgNtrdsbm = 0;
	int avgNtrds = 0;
	if( ndays > 0 )
	{
		avgMEVbm = mevMean.mevbm * mevMean.ntrdsbm / ndays;
		//avgMEV = mevMean.mev * mevMean.ntrds / ndays;
		avgMEV = accPnl.sum / ndays;
		avgNtrdsbm = (double)mevMean.ntrdsbm / ndays;
		avgNtrds = (double)mevMean.ntrds / ndays;
	}
	double shrpRat = 0.;
	if( accPnl.stdev() > 0 )
		shrpRat = accPnl.mean() / accPnl.stdev();
	char buf[1000];
	sprintf(buf, "%.2f\t%.4f\t%.4f\t%.4f\t%.4f\t%d\t%d\t%.1f\t%.1f\t%.2f\n",
		thres, mevMean.mevbm, mevMean.mev, mevMean.mbiasbm, mevMean.mbias, avgNtrdsbm, avgNtrds, avgMEVbm, avgMEV, shrpRat);
	ofs << buf;
}

void AnaObject::stat_large_pred(vector<float>& target, vector<float>& pred, vector<float>& cost, double& ev, double& of, double& malpred)
{
	int N = pred.size();
	vector<int> vindx(pred.size());
	gsl_heapsort_index<int, float>(vindx, pred);
	int binSize = evQuantile_ * N;

	EconVal econVal;
	if( binSize > 0 && binSize < N )
	{
		for( int i = 0; i < binSize; ++i )
		{
			int iBottom = vindx[i];
			int iTop = vindx[N - i - 1];
			econVal.addBottom(target[iBottom], pred[iBottom]);
			econVal.addTop(target[iTop], pred[iTop]);
		}
		ev = econVal.econVal();
		of = econVal.bias();
		malpred = econVal.malpred();
	}
}

void AnaObject::stat_sumMev(vector<float>& target, vector<float>& pred, vector<float>& cost, double& mev, double& mbias, int& ntrds, double thres)
{
	Acc accTar;
	Acc accPred;

	int N = target.size();
	for( int i = 0; i < N; ++i )
	{
		double t = target[i];
		double p = pred[i];
		double c = cost[i];

		if( p > c + thres )
		{
			accTar.add(t - c);
			accPred.add(p - c);
		}
		else if( -p > c + thres )
		{
			accTar.add(-t - c);
			accPred.add(-p - c);
		}
	}

	mev = accTar.mean();
	mbias = accPred.mean() - mev;
	ntrds = accTar.n;
}

const MevObject& AnaObject::get_mevObject(int idate, double thres)
{
	if( mIdateStat_.count(idate) )
	{
		vector<MevObject>& vmev = mIdateStat_[idate].vmev;
		for( vector<MevObject>::iterator it = vmev.begin(); it != vmev.end(); ++it )
		{
			if( fabs(it->thres - thres) < 1e-6 )
				return *it;
		}
	}
	return MevObject();
}
