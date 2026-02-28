#include <MUtil/BiLinearModelE.h>
#include <boost/thread.hpp>
#include <boost/filesystem.hpp>
using namespace std;

BiLinearModelE::BiLinearModelE(){}

BiLinearModelE::BiLinearModelE(int nHorizon, int num_time_slices, int om_num_sig, int om_num_err_sig, double ridgeReg,
							 set<string>& uids, int pid, bool debug_wgt, int verbose)
:pid_(pid),
minPts_(0),
nTimeSlices_(num_time_slices),
nTickers_(uids.size()),
lenUniv_(om_num_sig),
lenErr_(om_num_err_sig),
uids_(uids.begin(), uids.end()),
verbose_(verbose),
debug_wgt_(debug_wgt)
{
	// OLS with moving window, by time slices.
	olsmov_ = vector<OLSmovMM>(nHorizon, OLSmovMM(num_time_slices * om_num_sig, ridgeReg));

	// OLS with moving window for error correction, by tickers.
	olsmovErr_ = vector<OLSmovMM>(nHorizon, OLSmovMM(uids_.size() * om_num_err_sig, ridgeReg));

	dir_ = xpf(".\\biLin\\" + itos(pid_) + "\\");
	ForceDirectory( dir_ );
}

void BiLinearModelE::endJob()
{
	boost::filesystem::remove_all(dir_);
}

void BiLinearModelE::weight_dir(string dir)
{
	weight_dir_ = dir;
}

void BiLinearModelE::minPts(int n)
{
	minPts_ = n;
}

void BiLinearModelE::beginDay(int idate)
{
	// Get ready for the next day.
	for( vector<OLSmovMM>::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // horizons.
		it->beginDay();
	for( vector<OLSmovMM>::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // horizons.
		it->beginDay();
	sIdate_.insert(idate);
}

void BiLinearModelE::endDay(int idate, int idateFirstUniv, int idateFirstErr)
{
	// Remove the old files.
	for( set<int>::iterator it = sIdate_.begin(); it != sIdate_.end(); )
	{
		if( *it < idateFirstUniv && *it < idateFirstErr)
		{
			// remove the file.
			string filename = xpf(dir_ + "\\" + itos(*it) + ".cov");
			remove(filename.c_str());

			sIdate_.erase(it++);
		}
		else
			++it;
	}

	if( !sIdate_.empty() )
	{
		// Write the covariances.
		//int idate_prev = *(sIdate_.rbegin());
		int idate_prev = idate;
		string filename = xpf(dir_ + "\\" + itos(idate_prev) + ".cov");

		ofstream ofs;
		ofs.open(filename.c_str());

		for( vector<OLSmovMM>::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // horizons.
			it->saveCorrsBlock(ofs, lenUniv_);
		for( vector<OLSmovMM>::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // horizons.
			it->saveCorrsBlock(ofs, lenErr_);
	}

	// Calculate the coefficients.
	if( !sIdate_.empty() )
	{
		// Initialize.
		for( vector<OLSmovMM>::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // horizons.
			it->initOLS();
		for( vector<OLSmovMM>::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // horizons.
			it->initOLS();

		// Read the corrs.
		for( set<int>::iterator itd = sIdate_.begin(); itd != sIdate_.end(); ++itd )
		{
			int this_date = *itd;
			string filename = xpf(dir_ + "\\" + itos(this_date) + ".cov");
			ifstream ifs(filename.c_str());

			if( ifs.is_open() )
			{
				for( vector<OLSmovMM>::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // horizons.
					it->loadCorrsBlock(ifs, lenUniv_, this_date >= idateFirstUniv);
				for( vector<OLSmovMM>::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // horizons.
					it->loadCorrsBlock(ifs, lenErr_, this_date >= idateFirstErr);
			}
		}

		// Calculate.
		for( vector<OLSmovMM>::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // horizons.
			it->getCoeffs(true, false, verbose_);
		for( vector<OLSmovMM>::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // horizons.
		{
			if( it->nPts() >= minPts_ )
				it->getCoeffs(true, false, verbose_);
			else if( debug_wgt_ )
				cout << "0\t" << it->nPts() << "\t" << minPts_ << endl;
		}
	}
}

void BiLinearModelE::write_weights(int idate)
{
	// Write weights.
	if( !weight_dir_.empty() )
	{
		boost::filesystem::create_directories(weight_dir_);

		char wfilename[200];
		sprintf(wfilename, "%s\\weight%d.txt", weight_dir_.c_str(), idate);
		ofstream ofs(xpf(wfilename).c_str());

		int nHorizon = olsmov_.size();
		ofs << nHorizon << "\t" << nTimeSlices_ << "\t" << lenUniv_ << endl;

		for( vector<OLSmovMM>::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // horizons.
		{
			vector<float> coeffs = it->getOLS().copyCoeffs();
			for( int i = 0; i < nTimeSlices_; ++i )
			{
				for( int j = i * lenUniv_; j < (i + 1) * lenUniv_; ++j )
				{
					if( j == i * lenUniv_ )
						ofs << coeffs[j];
					else
						ofs << "\t" << coeffs[j];
				}
				ofs << "\n";
			}
		}

		ofs << nTickers_ << "\t" << lenErr_ << endl;

		for( vector<OLSmovMM>::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // horizons.
		{
			vector<float> coeffs = it->getOLS().copyCoeffs();
			for( int i = 0; i < nTickers_; ++i )
			{
				ofs << uids_[i];
				for( int j = i * lenErr_; j < (i + 1) * lenErr_; ++j )
					ofs << "\t" << coeffs[j];
				ofs << "\n";
			}
		}
		ofs << flush;
	}
}

void BiLinearModelE::update(int iT, int timeIdx, vector<float>& v, double target)
{
	int offset = timeIdx * lenUniv_;
	olsmov_[iT].add(v, target, offset);
}

void BiLinearModelE::updateErr(int iT, string uid, vector<float>& v, double target)
{
	int offset = get_index(uid) * lenErr_;
	olsmovErr_[iT].add(v, target, offset);
}

double BiLinearModelE::pred(int iT, int timeIdx, vector<float>& v)
{
	double pr = 0.;
	int offset = timeIdx * lenUniv_;
	pr = olsmov_[iT].getOLS().pred(v, offset);
	return pr;
}

double BiLinearModelE::predIndex(int iT, int timeIdx, vector<float> v)
{
	for( int i = 0; i < hff::om_num_basic_sig_; ++i )
	{
		if( i != 4 && i != 5 && i != 6 && i != 7 && i != 12 && i != 13 )
			v[i] = 0.;
	}

	double pr = 0.;
	int offset = timeIdx * lenUniv_;
	pr = olsmov_[iT].getOLS().pred(v, offset);
	return pr;
}

double BiLinearModelE::predErr(int iT, string uid, vector<float>& v)
{
	double prErr = 0.;
	int offset = get_index(uid) * lenErr_;
	prErr = olsmovErr_[iT].getOLS().pred(v, offset);
	return prErr;
}

double BiLinearModelE::predErrIndex(int iT, string uid, vector<float> v)
{
	for( int i = 0; i < hff::om_num_basic_sig_; ++i )
	{
		if( i != 4 && i != 5 && i != 6 && i != 7 && i != 12 && i != 13 )
			v[i] = 0.;
	}

	double prErr = 0.;
	int offset = get_index(uid) * lenErr_;
	prErr = olsmovErr_[iT].getOLS().pred(v, offset);
	return prErr;
}

int BiLinearModelE::get_index(string uid)
{
	int index = -1;
	vector<string>::iterator it = find(uids_.begin(), uids_.end(), uid);
	if( it != uids_.end() )
		index = distance(uids_.begin(), it);
	return index;
}
