#include <MUtil/BiLinearModelV.h>
#include <boost/thread.hpp>
#include <boost/filesystem.hpp>
using namespace std;

BiLinearModelV::BiLinearModelV(){}

BiLinearModelV::BiLinearModelV(int nHorizon, int num_time_slices, int om_num_sig, int om_num_err_sig, double ridgeReg,
							 set<string>& uids, int pid, bool debug_wgt, int verbose)
:pid_(pid),
minPts_(0),
verbose_(verbose),
debug_wgt_(debug_wgt)
{
	// OLS with moving window, by time slices.
	olsmov_ = vector<vector<OLSmovMM> >(nHorizon, vector<OLSmovMM>(num_time_slices, OLSmovMM(om_num_sig, ridgeReg)));

	// OLS with moving window for error correction, by tickers.
	olsmovErr_ = vector<map<string, OLSmovMM> >(nHorizon);
	for( vector<map<string, OLSmovMM> >::iterator it1 = olsmovErr_.begin(); it1 != olsmovErr_.end(); ++it1 )
	{
		for( set<string>::const_iterator it2 = uids.begin(); it2 != uids.end(); ++it2 )
		{
			string uid = *it2;
			(*it1)[uid] = OLSmovMM(om_num_err_sig, ridgeReg);
		}
	}

	dir_ = xpf(".\\biLin\\" + itos(pid_) + "\\");
	ForceDirectory( dir_ );
}

void BiLinearModelV::endJob()
{
	boost::filesystem::remove_all(dir_);
}

void BiLinearModelV::weight_dir(string dir)
{
	weight_dir_ = dir;
}

void BiLinearModelV::minPts(int n)
{
	minPts_ = n;
}

void BiLinearModelV::beginDay(int idate, int idateFirstUniv, int idateFirstErr)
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
		// Write the corrs of the previous day.
		int idate_prev = *(sIdate_.rbegin());
		string filename = xpf(dir_ + "\\" + itos(idate_prev) + ".cov");

		ofstream ofs;
		ofs.open(filename.c_str());

		for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
			for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->saveCorrs(ofs);
		for( vector<map<string, OLSmovMM> >::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
			for( map<string, OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->second.saveCorrs(ofs);
	}

	// Calculate the coefficients.
	if( !sIdate_.empty() )
	{
		// Initialize.
		for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
			for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->initOLS();
		for( vector<map<string, OLSmovMM> >::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
			for( map<string, OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->second.initOLS();

		// Read the corrs.
		for( set<int>::iterator itd = sIdate_.begin(); itd != sIdate_.end(); ++itd )
		{
			int this_date = *itd;
			string filename = xpf(dir_ + "\\" + itos(this_date) + ".cov");
			ifstream ifs(filename.c_str());

			if( ifs.is_open() )
			{
				for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
					for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
						it2->loadCorrs(ifs, this_date >= idateFirstUniv);
				for( vector<map<string, OLSmovMM> >::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
					for( map<string, OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
						it2->second.loadCorrs(ifs, this_date >= idateFirstErr);
			}
		}

		// Calculate.
		bool multh_thread_calc_coeffs = false; // Doesn't hurt, doesn't improve.
		if( multh_thread_calc_coeffs )
			calculate_coeffs();
		else
		{
			for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
				for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
					it2->getCoeffs(true, false, verbose_);
			for( vector<map<string, OLSmovMM> >::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
				for( map<string, OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
				{
					if( it2->second.nPts() >= minPts_ )
					{
						it2->second.getCoeffs(true, false, verbose_);
						if( debug_wgt_ )
							cout << "1 " << it2->first << "\t" << it2->second.nPts() << "\t" << minPts_ << endl;
					}
					else if( debug_wgt_ )
						cout << "0 " << it2->first << "\t" << it2->second.nPts() << "\t" << minPts_ << endl;
				}
		}

		if( 0 && debug_wgt_ )
		{
			char filename[100];
			sprintf(filename, "wts_%d.txt", idate); 
			ofstream ofs(filename);
			for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
				for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
				{
					const vector<float>& coeffs = it2->getOLS().copyCoeffs();
					for( vector<float>::const_iterator itc = coeffs.begin(); itc != coeffs.end(); ++itc )
						ofs << *itc << endl;
				}
		}
	}

	// Get ready for today.
	for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
		for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
			it2->beginDay();
	for( vector<map<string, OLSmovMM> >::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
		for( map<string, OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
			it2->second.beginDay();
	sIdate_.insert(idate);
}

void BiLinearModelV::calculate_coeffs()
{
	boost::thread_group threads;

	int N = olsmov_.size();
	for( int i = 0; i < N; ++i )
		threads.create_thread(boost::bind(&BiLinearModelV::calculate_coeffs_univ, this, i));

	int Nerr = olsmovErr_.size();
	for( int i = 0; i < Nerr; ++i )
		threads.create_thread(boost::bind(&BiLinearModelV::calculate_coeffs_err, this, i));

	threads.join_all();
}

void BiLinearModelV::calculate_coeffs_univ(int i)
{
	for( vector<OLSmovMM>::iterator it2 = olsmov_[i].begin(); it2 != olsmov_[i].end(); ++it2 )
		it2->getCoeffs(true, false, verbose_);
}

void BiLinearModelV::calculate_coeffs_err(int i)
{
	for( map<string, OLSmovMM>::iterator it2 = olsmovErr_[i].begin(); it2 != olsmovErr_[i].end(); ++it2 )
	{
		if( it2->second.nPts() >= minPts_ )
			it2->second.getCoeffs(true, false, verbose_);
	}
}

void BiLinearModelV::write_weights(int idate)
{
	// Write weights.
	if( !weight_dir_.empty() )
	{
		boost::filesystem::create_directories(weight_dir_);

		char wfilename[200];
		sprintf(wfilename, "%s\\weight%d.txt", weight_dir_.c_str(), idate);
		ofstream ofs(xpf(wfilename).c_str());

		int nHorizon = olsmov_.size();
		int nTimeSlice = olsmov_[0].size();
		int length = olsmov_[0][0].getOLS().length();
		ofs << nHorizon << "\t" << nTimeSlice << "\t" << length << endl;

		for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
			for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
			{
				it2->getOLS().write_coeffs(ofs);
			}

		int nTickers = olsmovErr_[0].size();
		int lengthErr = olsmovErr_[0].begin()->second.getOLS().length();
		ofs << nTickers << "\t" << lengthErr << endl;

		for( vector<map<string, OLSmovMM> >::iterator it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
			for( map<string, OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
			{
				ofs << it2->first << "\t";
				it2->second.getOLS().write_coeffs(ofs);
			}
	}
}

void BiLinearModelV::update(int iT, int timeIdx, vector<float>& v, double target)
{
	olsmov_[iT][timeIdx].add(v, target);
}

void BiLinearModelV::updateErr(int iT, string uid, vector<float>& v, double target)
{
	olsmovErr_[iT][uid].add(v, target);
}

double BiLinearModelV::pred(int iT, int timeIdx, vector<float>& v)
{
	double pr = olsmov_[iT][timeIdx].getOLS().pred(v);
	return pr;
}

double BiLinearModelV::predIndex(int iT, int timeIdx, vector<float> v)
{
	for( int i = 0; i < hff::om_num_basic_sig_; ++i )
	{
		if( i != 4 && i != 5 && i != 6 && i != 7 && i != 12 && i != 13 )
			v[i] = 0.;
	}

	double pr = olsmov_[iT][timeIdx].getOLS().pred(v);
	return pr;
}

double BiLinearModelV::predErr(int iT, string uid, vector<float>& v)
{
	double prErr = olsmovErr_[iT][uid].getOLS().pred(v);
	return prErr;
}

double BiLinearModelV::predErrIndex(int iT, string uid, vector<float> v)
{
	for( int i = 0; i < hff::om_num_basic_sig_; ++i )
	{
		if( i != 4 && i != 5 && i != 6 && i != 7 && i != 12 && i != 13 )
			v[i] = 0.;
	}

	double prErr = olsmovErr_[iT][uid].getOLS().pred(v);
	return prErr;
}
