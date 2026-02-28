#include <MUtil/BiLinearModel.h>
#include <boost/thread.hpp>
#include <boost/filesystem.hpp>
#include <boost/date_time/gregorian/gregorian.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
using namespace std;

BiLinearModel::BiLinearModel(){}

BiLinearModel::BiLinearModel(int nHorizon, int num_time_slices, int om_num_sig, int om_num_err_sig, double ridgeRegUniv, double ridgeRegSS,
							 set<string>& uids, int pid, bool debug_wgt, int verbose)
:pid_(pid),
minPts_(0),
num_time_slices_(num_time_slices),
verbose_(verbose),
debug_wgt_(debug_wgt),
remove_covmat_(true)
{
	// OLS with moving window, by time slices.
	olsmov_ = vector<vector<OLSmovMM> >(nHorizon, vector<OLSmovMM>(num_time_slices, OLSmovMM(om_num_sig, ridgeRegUniv)));

	// OLS with moving window for error correction, by tickers.
	olsmovErr_ = vector<unordered_map<string, OLSmovMM> >(nHorizon);
	for( auto it1 = olsmovErr_.begin(); it1 != olsmovErr_.end(); ++it1 )
	{
		for( auto it2 = uids.begin(); it2 != uids.end(); ++it2 )
		{
			string uid = *it2;
			(*it1)[uid] = OLSmovMM(om_num_err_sig, ridgeRegSS);
		}
	}

	string bilin_dir = xpf(".\\biLin");
	dir_ = xpf(bilin_dir + "\\" + itos(pid_) + "\\");
	ForceDirectory( dir_ );

	// Remove old cov's from other jobs.
	namespace fs = boost::filesystem;
	namespace gr = boost::gregorian;
	namespace dt = boost::date_time;
	namespace pt = boost::posix_time;
	fs::path dir(bilin_dir);

	if( fs::is_directory( dir ) ) // directory 'biLin'
	{
		fs::directory_iterator end_iter;
		for( fs::directory_iterator itd(dir); itd != end_iter; ++itd ) // Loop the directories under 'biLin'
		{
#ifdef _WIN32
			string filename = itd->path().filename();
#else
			string filename = itd->path().filename().string();
#endif
			if( is_number(filename) && fs::is_directory(itd->path()) ) // Directories that are PID's of previous jobs.
			{
				time_t t = fs::last_write_time(*itd);
				pt::ptime lastAccessTime = pt::from_time_t(t);

				// Compare
				gr::days dd(1);
				pt::ptime nowTime(pt::second_clock::local_time());
				pt::ptime refTime = nowTime - dd;
				if( lastAccessTime < refTime ) // if older than a day, delete the directory.
					fs::remove_all(*itd);
			}
		}
	}
}

void BiLinearModel::endJob()
{
	if( remove_covmat_ )
		boost::filesystem::remove_all(dir_);
}

void BiLinearModel::weight_dir(string dir)
{
	weight_dir_ = dir;
}

void BiLinearModel::minPts(int n)
{
	minPts_ = n;
}

void BiLinearModel::set_verbose()
{
	verbose_ = 1;
}

void BiLinearModel::beginDay(int idate)
{
	// Get ready for today.
	for( auto it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
		for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
			it2->beginDay();
	for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
		for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
			it2->second.beginDay();
	sIdate_.insert(idate);
}

void BiLinearModel::endDay(int idate, int idateFirstUniv, int idateFirstErr)
{
	// Remove the cov old files.
	if( remove_covmat_ )
	{
		for( auto it = sIdate_.begin(); it != sIdate_.end(); )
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
	}

	if( !sIdate_.empty() )
	{
		// Write the corrs of the previous day.
		int idate_prev = idate;
		string filename = xpf(dir_ + "\\" + itos(idate_prev) + ".cov");

		ofstream ofs;
		ofs.open(filename.c_str());

		for( auto it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
			for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->saveCorrs(ofs);
		for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
			for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->second.saveCorrs(ofs);
	}

	// Calculate the coefficients.
	if( !sIdate_.empty() )
	{
		// Initialize.
		for( auto it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
			for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->initOLS();
		for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
			for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				it2->second.initOLS();

		// Read the corrs.
		for( auto itd = sIdate_.begin(); itd != sIdate_.end(); ++itd )
		{
			int this_date = *itd;
			string filename = xpf(dir_ + "\\" + itos(this_date) + ".cov");
			ifstream ifs(filename.c_str());

			if( ifs.is_open() )
			{
				for( auto it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
					for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
						it2->loadCorrs(ifs, this_date >= idateFirstUniv);
				for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
					for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
						it2->second.loadCorrs(ifs, this_date >= idateFirstErr);
			}
		}

		// Calculate.
		bool multh_thread_calc_coeffs = false; // Doesn't hurt, doesn't improve.
		if( multh_thread_calc_coeffs )
			calculate_coeffs();
		else
		{
			for( auto it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
				for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				{
					if( verbose_ )
						cout << "Univ ";
					it2->getCoeffs(true, false, verbose_);
				}
			for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
				for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				{
					if( it2->second.nPts() >= minPts_ )
					{
						if( verbose_ )
							cout << it2->first << " ";
						it2->second.getCoeffs(true, false, verbose_);
						if( debug_wgt_ )
							cout << "1 " << it2->first << "\t" << it2->second.nPts() << "\t" << minPts_ << endl;
					}
					else if( debug_wgt_ )
						cout << "0 " << it2->first << "\t" << it2->second.nPts() << "\t" << minPts_ << endl;
				}
		}
	}
}

void BiLinearModel::calculate_coeffs()
{
	boost::thread_group threads;

	int N = olsmov_.size();
	for( int i = 0; i < N; ++i )
		threads.create_thread(boost::bind(&BiLinearModel::calculate_coeffs_univ, this, i));

	int Nerr = olsmovErr_.size();
	for( int i = 0; i < Nerr; ++i )
		threads.create_thread(boost::bind(&BiLinearModel::calculate_coeffs_err, this, i));

	threads.join_all();
}

void BiLinearModel::calculate_coeffs_univ(int i)
{
	for( auto it2 = olsmov_[i].begin(); it2 != olsmov_[i].end(); ++it2 )
		it2->getCoeffs(true, false, verbose_);
}

void BiLinearModel::calculate_coeffs_err(int i)
{
	for( auto it2 = olsmovErr_[i].begin(); it2 != olsmovErr_[i].end(); ++it2 )
	{
		if( it2->second.nPts() >= minPts_ )
			it2->second.getCoeffs(true, false, verbose_);
	}
}

void BiLinearModel::write_weights(int idate, bool check_valid)
{
	// Write weights.
	if( !check_valid || valid_weights() )
	{
		if( !weight_dir_.empty() )
		{
			boost::filesystem::create_directories(weight_dir_);

			char wfilename[200];
			sprintf(wfilename, "%s\\weight%d.txt", weight_dir_.c_str(), idate);
			ofstream ofs(xpf(wfilename).c_str());

			int nHorizon = olsmov_.size();
			int length = (num_time_slices_ > 0) ? olsmov_[0][0].getOLS().length() : 0;
			ofs << nHorizon << "\t" << num_time_slices_ << "\t" << length << endl;

			for( auto it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
				for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
					it2->write_coeffs(ofs);

			int nTickers = olsmovErr_[0].size();
			int lengthErr = olsmovErr_[0].begin()->second.getOLS().length();
			ofs << nTickers << "\t" << lengthErr << endl;

			for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
				for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
				{
					ofs << it2->first << "\t";
					it2->second.write_coeffs(ofs);
				}
		}
	}
	else
		cerr << "Abort writing weights for " << idate << "\n";
}

bool BiLinearModel::valid_weights()
{
	double totUniv = 0.;
	double okUniv = 0.;
	for( vector<vector<OLSmovMM> >::iterator it = olsmov_.begin(); it != olsmov_.end(); ++it ) // by time slices.
		for( vector<OLSmovMM>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
		{
			++totUniv;
			if( it2->getOLS().valid_coeffs() )
				++okUniv;
		}

	double totErr = 0.;
	double okErr = 0.;
	for( auto it = olsmovErr_.begin(); it != olsmovErr_.end(); ++it ) // by tickers.
		for( auto it2 = it->begin(); it2 != it->end(); ++it2 )
		{
			++totErr;
			if( it2->second.getOLS().valid_coeffs() )
				++okErr;
		}

	bool validUniv = olsmov_.empty() || olsmov_[0].empty() || okUniv > totUniv * .2;
	bool validErr = olsmovErr_.empty() || okErr > totErr * .2;
	bool valid = validUniv && validErr;
	if( !valid )
		cout << okUniv << "\t" << totUniv << "\t" << okErr << "\t" << totErr << endl;
	return valid;
}

void BiLinearModel::update(int iT, int timeIdx, vector<float>& v, double target)
{
	olsmov_[iT][timeIdx].add(v, target);
}

void BiLinearModel::updateErr(int iT, string uid, vector<float>& v, double target)
{
	olsmovErr_[iT][uid].add(v, target);
}

double BiLinearModel::pred(int iT, int timeIdx, vector<float>& v)
{
	double pr = 0.;
	if( timeIdx < num_time_slices_ )
		pr = olsmov_[iT][timeIdx].getOLS().pred(v);
	return pr;
}

double BiLinearModel::predIndex(int iT, int timeIdx, vector<float> v)
{
	for( int i = 0; i < hff::om_num_basic_sig_; ++i )
	{
		if( i != 4 && i != 5 && i != 6 && i != 7 && i != 12 && i != 13 )
			v[i] = 0.;
	}

	double pr = 0.;
	if( timeIdx < num_time_slices_ )
		pr = olsmov_[iT][timeIdx].getOLS().pred(v);
	return pr;
}

double BiLinearModel::predErr(int iT, string uid, vector<float>& v)
{
	double prErr = olsmovErr_[iT][uid].getOLS().pred(v);
	return prErr;
}

double BiLinearModel::predErrIndex(int iT, string uid, vector<float> v)
{
	for( int i = 0; i < hff::om_num_basic_sig_; ++i )
	{
		if( i != 4 && i != 5 && i != 6 && i != 7 && i != 12 && i != 13 )
			v[i] = 0.;
	}

	double prErr = olsmovErr_[iT][uid].getOLS().pred(v);
	return prErr;
}
