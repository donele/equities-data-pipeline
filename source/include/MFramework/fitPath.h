#ifndef __fitPath__
#define __fitPath__
#include <jl_lib/crossCompile.h>
#include <vector>
#include <fstream>
#include <MFramework.h>

namespace fitPath {

	// Paths.
	FUNC_DECLSPEC std::string get_sig_dir(std::string model, std::string sigType, std::string fitDesc, std::string sigFormat);
	FUNC_DECLSPEC std::string get_txt_path(std::string model, int idate, std::string sigType, std::string fitDesc = "reg");
	FUNC_DECLSPEC std::string get_sig_path(std::string model, int idate, std::string sigType, std::string fitDesc = "reg");
	FUNC_DECLSPEC std::string get_sigTxt_path(std::string model, int idate, std::string sigType, std::string fitDesc = "reg");
	FUNC_DECLSPEC std::string get_fit_dir(std::string model, std::string targetName, std::string fitDesc = "reg");
	FUNC_DECLSPEC std::string get_pred_path(std::string model, int idate, std::string targetName, std::string fitDesc = "reg", int udate = 0, bool is_oos = true);
	FUNC_DECLSPEC std::string get_predvar_path(std::string model, int idate, std::string targetName);
	FUNC_DECLSPEC std::string get_desc(std::string fitDesc);
	FUNC_DECLSPEC std::string get_weight_dir(std::string model);
	FUNC_DECLSPEC std::string get_tmWeight_dir(std::string model);
	FUNC_DECLSPEC std::vector<int> get_modelDates(std::string coefDir);
	FUNC_DECLSPEC int get_modelDate(std::string coefDir, int testDate);
	FUNC_DECLSPEC int get_idate_latest_sig(std::string dir);
	//FUNC_DECLSPEC bool valid_quote(const QuoteInfo& quote, const double medMedSprd = 0., const double minSpreadMMS = 0., const double maxSpreadMMS = 0.);
	//FUNC_DECLSPEC bool valid_trade(const TradeInfo& trade);
	//FUNC_DECLSPEC void get_mid_series(std::vector<double>& vMid1s, const std::vector<QuoteInfo>* quotes, int lagMsecs = 0, bool fill = true, bool remove_cross = false);
};

#endif