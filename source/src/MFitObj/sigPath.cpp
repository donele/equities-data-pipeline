#include <MFitObj/sigPath.h>
//#include <MFramework.h>
#include <boost/filesystem.hpp>
using namespace std;
//using namespace hff;

namespace sigPath {

	// ---------------------------------------------------------------
	// Paths.
	// ---------------------------------------------------------------
//
//	string get_txt_path(string model, int idate, string sigType, string fitDesc)
//	{
//		string desc = get_desc(fitDesc);
//		char outdir[400];
//		sprintf( outdir, "%s\\%s\\txtSig%s\\%s", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str(), desc.c_str(), sigType.c_str() );
//		boost::filesystem::create_directories(xpf(outdir));
//
//		string mCode = MEnv::Instance()->linearModel().mCode;
//		string filename = "sigTB" + itos(idate) + mCode + sigType + ".txt";
//		string path = (string)outdir + "\\" + filename;
//		return path;
//	}
//
//	string get_sig_path(string model, int idate, string sigType, string fitDesc)
//	{
//		string desc = get_desc(fitDesc);
//		char outdir[400];
//		sprintf( outdir, "%s\\%s\\binSig%s\\%s", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str(), desc.c_str(), sigType.c_str() );
//		boost::filesystem::create_directories(outdir);
//
//		string mCode = MEnv::Instance()->linearModel().mCode;
//		string filename = "sig" + itos(idate) + mCode + sigType + ".bin";
//		string path = (string)outdir + "\\" + filename;
//		return path;
//	}
//
//	string get_sigTxt_path(string model, int idate, string sigType, std::string fitDesc)
//	{
//		string desc = get_desc(fitDesc);
//		char outdir[400];
//		sprintf( outdir, "%s\\%s\\binSig%s\\%s", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str(), desc.c_str(), sigType.c_str() );
//		boost::filesystem::create_directories(outdir);
//
//		string mCode = MEnv::Instance()->linearModel().mCode;
//		string filename = "sig" + itos(idate) + mCode + sigType + ".txt";
//		string path = (string)outdir + "\\" + filename;
//		return path;
//	}
//
//	string get_fit_dir(string model, string targetName, string fitDesc)
//	{
//		string desc = get_desc(fitDesc);
//		char outdir[800];
//		sprintf( outdir, "%s\\%s\\fit%s\\%s", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str(), desc.c_str(), targetName.c_str() );
//		return outdir;
//	}
//
//	string get_pred_path(string model, int idate, string targetName, string fitDesc, int udate, bool is_oos)
//	{
//		string desc = get_desc(fitDesc);
//		string ext = is_oos ? "" : "Ins";
//		char outdir[800];
//		if( udate == 0 )
//			udate = get_modelDate( get_fit_dir(model, targetName, fitDesc) + "\\coef", idate );
//
//		sprintf( outdir, "%s\\%s\\fit%s\\%s\\stat_%d\\preds%s", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str(), desc.c_str(), targetName.c_str(), udate, ext.c_str() );
//		boost::filesystem::create_directories(outdir);
//
//		string filename = "pred" + itos(idate) + ".txt";
//		string path = (string)outdir + "\\" + filename;
//		return path;
//	}
//
//	string get_predvar_path(string model, int idate, string targetName)
//	{
//		char outdir[400];
//		sprintf( outdir, "%s\\%s\\statVar\\%s\\preds", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str(), targetName.c_str() );
//		boost::filesystem::create_directories(outdir);
//
//		string filename = "pred" + itos(idate) + ".txt";
//		string path = (string)outdir + "\\" + filename;
//		return path;
//	}
//
//	string get_desc(string fitDesc)
//	{
//		string desc = (fitDesc == "reg") ? "" : fitDesc;
//		if( !desc.empty() )
//			desc[0] = toupper(desc[0]);
//		return desc;
//	}
//
//	string get_weight_dir(string model)
//	{
//		char outdir[400];
//		sprintf( outdir, "%s\\%s\\weight", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str() );
//		return outdir;
//	}
//
//	string get_tmWeight_dir(string model)
//	{
//		char outdir[400];
//		sprintf( outdir, "%s\\%s\\tmWeight", MEnv::Instance()->hffit_base_dir().c_str(), model.c_str() );
//		return outdir;
//	}
//
//	vector<int> get_modelDates(string coefDir)
//	{
//		namespace fs = boost::filesystem;
//		fs::path dir(coefDir);
//
//		if( !fs::exists( dir ) )
//			cout << dir << " does not exist.\n";
//
//		vector<int> modelDates;
//		if( fs::is_directory( dir ) )
//		{
//			fs::directory_iterator end_iter;
//			for( fs::directory_iterator itd(dir); itd != end_iter; ++itd )
//			{
//#ifdef _WIN32
//				string filename = itd->path().filename();
//#else
//				string filename = itd->path().filename().string();
//#endif
//				if( filename.size() == 16 )
//				{
//					int idate = atoi(filename.substr(4, 8).c_str());
//					modelDates.push_back(idate);
//				}
//			}
//		}
//
//		sort(modelDates.begin(), modelDates.end());
//		return modelDates;
//	}
//
//	int get_modelDate(string coefDir, int testDate)
//	{
//		vector<int> modelDates = get_modelDates(coefDir);
//		int modelDate = 0;
//		for( vector<int>::iterator it = modelDates.begin(); it != modelDates.end(); ++it )
//		{
//			if( *it <= testDate )
//				modelDate = *it;
//		}
//		return modelDate;
//	}
//
//	void get_mid_series(vector<double>& vMid1s, const vector<QuoteInfo>* quotes, int lagMsecs, bool fill, bool remove_cross)
//	{
//		int nQuotes = quotes->size();
//		const hff::LinearModel& linMod = MEnv::Instance()->linearModel();
//
//		// Lag the quotes.
//		vector<QuoteInfo> laggedQuotes;
//		laggedQuotes.reserve(nQuotes);
//		int tnQuotes = 0;   // need to drop quotes after the close
//		while ( (tnQuotes < nQuotes) && (((*quotes)[tnQuotes].msecs - linMod.openMsecs) * 0.001 < linMod.n1sec - 1) )
//		{
//			laggedQuotes.push_back( (*quotes)[tnQuotes] );
//			laggedQuotes[tnQuotes].msecs -= lagMsecs;
//			++tnQuotes;
//		}
//
//		// Initialize with -1.
//		vMid1s = vector<double>(linMod.n1sec, -1.);
//
//		double firstMidQt = 0.;
//		for( int i = 0; i < tnQuotes; ++i )
//		{
//			int msecs = laggedQuotes[i].msecs;
//
//			// Quotes after the market open.
//			if( msecs + lagMsecs >= linMod.openMsecs )
//			{
//				// msecs [0, 999] written to t = 1 sec. [1000, 1999] to 2, etc.
//				int index1s = (msecs - linMod.openMsecs) / 1000 + 1;
//				if( index1s < 0 )
//					index1s = 0;
//
//				// Write mid if valid, 0 otherwise.
//				const QuoteInfo& quote_p = laggedQuotes[i];
//				if( (!remove_cross || quote_p.ask > quote_p.bid) && valid_quote(quote_p) )
//				{
//					double mid = .5 * (quote_p.ask + quote_p.bid);
//					vMid1s[index1s] = mid;
//					if( firstMidQt == 0. )
//						firstMidQt = mid;
//				}
//				else
//					vMid1s[index1s] = 0.;
//			}
//		}
//
//		// Replace -1's.
//		{
//			int indx = 0;
//			for( ; indx < linMod.n1sec; ++indx )
//			{
//				if( vMid1s[indx] > 0. )
//					break;
//			}
//			for( ; indx < linMod.n1sec; ++indx )
//			{
//				if( vMid1s[indx] < 0. )
//					vMid1s[indx] = vMid1s[indx - 1];
//			}
//		}
//
//		// Replace 0's.
//		if( fill )
//		{
//			int indx = 0;
//
//			// Before the first valid quote.
//			for( ; indx < linMod.n1sec; ++indx )
//			{
//				if( vMid1s[indx] <= 0. )
//					vMid1s[indx] = firstMidQt;
//				else
//					break;
//			}
//
//			// After the first valid quote.
//			for( ; indx < linMod.n1sec; ++indx )
//			{
//				if( vMid1s[indx] <= 0. )
//					vMid1s[indx] = vMid1s[indx - 1];
//			}
//		}
//	}
//
//	bool valid_quote(const QuoteInfo& quote, const double medMedSprd, const double minSpreadMMS, const double maxSpreadMMS)
//	{
//		double mid = .5 * (quote.ask + quote.bid);
//		bool valid_size = quote.bidSize > 0 && quote.askSize > 0;
//		bool valid_price = mid > min_price_;
//
//		double sprd = basis_pts_ * (quote.ask - quote.bid) / mid;
//		bool valid_sprd = false;
//		if( medMedSprd == 0. )
//			valid_sprd = fabs(sprd) <= skip_qt_;
//		else
//		{
//			bool valid_sprd_lower = (minSpreadMMS == 0.) ? sprd > -skip_qt_ : sprd > basis_pts_ * minSpreadMMS * medMedSprd;
//			bool valid_sprd_upper = (maxSpreadMMS == 0.) ? sprd < skip_qt_ : sprd < basis_pts_ * maxSpreadMMS * medMedSprd;
//			valid_sprd = valid_sprd_lower && valid_sprd_upper;
//		}
//		//bool valid_sprd = (medMedSprd == 0.) ? (fabs(sprd) <= skip_qt_) : sprd > -2. * medMedSprd && (sprd < skip_qt_ || sprd < 5. * medMedSprd);
//
//		bool valid = valid_size && valid_sprd && valid_price;
//		//bool valid = quote.bidSize > 0 && quote.askSize > 0 && fabs(sprd) <= skip_qt_ && mid > min_price_ /*&& quote.ask - quote.bid > 0.00005*/;
//		return valid;
//	}
//
//	//bool valid_quote(const vector<QuoteInfo>* quotes, const vector<int>& vQindx1s, int secFrom)
//	//{
//	//	if( secFrom >= 0 )
//	//	{
//	//		int qIndx = vQindx1s[secFrom];
//	//		if( qIndx >= 0 )
//	//			return valid_quote((*quotes)[qIndx]);
//	//	}
//	//	return false;
//	//}
//
//	bool valid_trade(const TradeInfo& trade)
//	{
//		return trade.msecs > 0 && trade.price > 0. && trade.qty > 0;
//	}
}