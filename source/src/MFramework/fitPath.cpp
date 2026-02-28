#include <MFramework/fitPath.h>
#include <MFramework.h>
#include <boost/filesystem.hpp>
using namespace std;
using namespace hff;

namespace fitPath {

	// ---------------------------------------------------------------
	// Paths.
	// ---------------------------------------------------------------

	string get_sig_dir(string model, string sigType, string fitDesc, string sigFormat)
	{
		string desc = get_desc(fitDesc);
		char dir[400];
		sprintf( dir, "%s\\%s\\%sSig%s\\%s", MEnv::Instance()->hffit_base_dir.c_str(), model.c_str(), sigFormat.c_str(), desc.c_str(), sigType.c_str() );
		boost::filesystem::create_directories(xpf(dir));
		return xpf(dir);
	}

	string get_txt_path(string model, int idate, string sigType, string fitDesc)
	{
		string dir = get_sig_dir(model, sigType, fitDesc, "txt");
		string mCode = MEnv::Instance()->linearModel.mCode;
		string filename = "sigTB" + itos(idate) + mCode + sigType + ".txt";
		string path = xpf((string)dir + "\\" + filename);
		return path;
	}

	string get_sig_path(string model, int idate, string sigType, string fitDesc)
	{
		string dir = get_sig_dir(model, sigType, fitDesc, "bin");
		string mCode = MEnv::Instance()->linearModel.mCode;
		string filename = "sig" + itos(idate) + mCode + sigType + ".bin";
		string path = xpf((string)dir + "\\" + filename);
		return path;
	}

	string get_sigTxt_path(string model, int idate, string sigType, std::string fitDesc)
	{
		string dir = get_sig_dir(model, sigType, fitDesc, "bin");
		string mCode = MEnv::Instance()->linearModel.mCode;
		string filename = "sig" + itos(idate) + mCode + sigType + ".txt";
		string path = xpf((string)dir + "\\" + filename);
		return path;
	}

	string get_fit_dir(string model, string targetName, string fitDesc)
	{
		string desc = get_desc(fitDesc);
		char outdir[800];
		sprintf( outdir, "%s\\%s\\fit%s\\%s", MEnv::Instance()->hffit_base_dir.c_str(), model.c_str(), desc.c_str(), targetName.c_str() );
		return xpf(outdir);
	}

	string get_pred_path(string model, int idate, string targetName, string fitDesc, int udate, bool is_oos)
	{
		string desc = get_desc(fitDesc);
		string ext = is_oos ? "" : "Ins";
		char outdir[800];
		// 20150507. If udate is 0, preds are written to stat_0.
		//if( udate == 0 )
			//udate = get_modelDate( get_fit_dir(model, targetName, fitDesc) + xpf("\\coef"), idate );

		sprintf( outdir, "%s\\%s\\fit%s\\%s\\stat_%d\\preds%s", MEnv::Instance()->hffit_base_dir.c_str(), model.c_str(), desc.c_str(), targetName.c_str(), udate, ext.c_str() );
		boost::filesystem::create_directories(xpf(outdir));

		string filename = "pred" + itos(idate) + ".txt";
		string path = xpf((string)outdir + "\\" + filename);
		return path;
	}

	string get_predvar_path(string model, int idate, string targetName)
	{
		char outdir[400];
		sprintf( outdir, "%s\\%s\\statVar\\%s\\preds", MEnv::Instance()->hffit_base_dir.c_str(), model.c_str(), targetName.c_str() );
		boost::filesystem::create_directories(xpf(outdir));

		string filename = "pred" + itos(idate) + ".txt";
		string path = xpf((string)outdir + "\\" + filename);
		return path;
	}

	string get_desc(string fitDesc)
	{
		string desc = (fitDesc == "reg") ? "" : fitDesc;
		if( !desc.empty() )
			desc[0] = toupper(desc[0]);
		return desc;
	}

	string get_weight_dir(string model)
	{
		char outdir[400];
		sprintf( outdir, "%s\\%s\\weight", MEnv::Instance()->hffit_base_dir.c_str(), model.c_str() );
		return xpf(outdir);
	}

	string get_tmWeight_dir(string model)
	{
		char outdir[400];
		sprintf( outdir, "%s\\%s\\tmWeight", MEnv::Instance()->hffit_base_dir.c_str(), model.c_str() );
		return xpf(outdir);
	}

	vector<int> get_modelDates(string coefDir)
	{
		namespace fs = boost::filesystem;
		fs::path dir(coefDir);

		if( !fs::exists( dir ) )
			cout << dir << " does not exist.\n";

		vector<int> modelDates;
		if( fs::is_directory( dir ) )
		{
			fs::directory_iterator end_iter;
			for( fs::directory_iterator itd(dir); itd != end_iter; ++itd )
			{
#ifdef _WIN32
				string filename = itd->path().filename();
#else
				string filename = itd->path().filename().string();
#endif
				if( filename.size() == 16 )
				{
					int idate = atoi(filename.substr(4, 8).c_str());
					modelDates.push_back(idate);
				}
			}
		}

		sort(modelDates.begin(), modelDates.end());
		return modelDates;
	}

	int get_modelDate(string coefDir, int testDate)
	{
		vector<int> modelDates = get_modelDates(coefDir);
		int modelDate = 0;
		for( vector<int>::iterator it = modelDates.begin(); it != modelDates.end(); ++it )
		{
			if( *it <= testDate )
				modelDate = *it;
		}
		return modelDate;
	}

	int get_idate_latest_sig(string sigDir)
	{
		namespace fs = boost::filesystem;
		fs::path dir(sigDir);

		if( !fs::exists( dir ) )
			cout << dir << " does not exist.\n";

		int idate_latest = 0;
		if( fs::is_directory( dir ) )
		{
			fs::directory_iterator end_iter;
			for( fs::directory_iterator itd(dir); itd != end_iter; ++itd )
			{
#ifdef _WIN32
				string filename = itd->path().filename();
#else
				string filename = itd->path().filename().string();
#endif
				int N = filename.size();
				int pos0 = filename.find("20");
				if( pos0 != string::npos && N >= pos0 + 8 )
				{
					int idate = atoi(filename.substr(pos0, 8).c_str());
					if( idate > 20000000 && idate < 21000000 && idate > idate_latest )
						idate_latest = idate;
				}
			}
		}

		return idate_latest;
	}
}
