#include <MUtil/modelDef.h>
using namespace std;

namespace hff {

	vector<string> markets(string model)
	{
		vector<string> markets;

		if( model.size() >= 2 )
		{
			string model02 = model.substr(0, 2);

			if( "EU" == model02 )
			{
				markets.push_back("EA");
				markets.push_back("EB");
				markets.push_back("EI");
				markets.push_back("EP");
				markets.push_back("EF");
				markets.push_back("EL");
				markets.push_back("ED");
				markets.push_back("EM");
				markets.push_back("EZ");
				markets.push_back("EO");
				markets.push_back("EX");
				markets.push_back("EC");
				markets.push_back("EW");
				markets.push_back("EY");
			}
			else if( "KR" == model02 )
			{
				markets.push_back("AK");
				markets.push_back("AQ");
			}
			else if( "CA" == model02 )
				markets.push_back("CJ");
			else if( "US" == model02 || "UF" == model02 )
				markets.push_back("US");
			else if( "ASX" == model )
				markets.push_back("AS");
			else
				markets.push_back(model02);
		}
		return markets;
	}

	IndexFilters::IndexFilters(string model_, bool use_etf_filter_)
		:model(model_),
		use_etf_filter(use_etf_filter_)
	{}

	void IndexFilters::addHorizon(int horiz, int lag)
	{
		string model02 = model.substr(0, 2);

		if( "EX" == model || "EU" == model02 )
		{
			vector<string> names1;
			names1.push_back("PANEU_RET"); // target.
			names1.push_back("PANEU_RET"); // predictor.
			filters.push_back(IndexFilter(model, names1, horiz, lag, 300));
		}
		else if( "KR" == model02 || "AK" == model02 || "AQ" == model02 )
		{
			string name = "KR_RET";
			vector<string> names1;
			names1.push_back(name);
			names1.push_back(name);
			filters.push_back(IndexFilter(model, names1, horiz, lag, 300));
		}
		else if( "AX" == model02 )
		{
			string name = "S_RET";
			vector<string> names1;
			names1.push_back(name);
			names1.push_back(name);
			filters.push_back(IndexFilter(model, names1, horiz, lag, 300));
		}
		else if( "A" == model.substr(0, 1) || "M" == model.substr(0, 1) )
		{
			string name = model.substr(1, 1) + "_RET";
			vector<string> names1;
			names1.push_back(name);
			names1.push_back(name);
			filters.push_back(IndexFilter(model, names1, horiz, lag, 300));
		}
		else if( "S" == model.substr(0, 1) )
		{
			string name = model.substr(0, 2) + "_RET";
			vector<string> names1;
			names1.push_back(name);
			names1.push_back(name);
			filters.push_back(IndexFilter(model, names1, horiz, lag, 300));
		}
		else if( "C" == model.substr(0, 1) )
		{
			vector<string> names1;
			names1.push_back("TSX_RET");
			names1.push_back("TSX_RET");
			filters.push_back(IndexFilter(model, names1, horiz, lag, 300));

			vector<string> names2;
			names2.push_back("TSX_RET");
			names2.push_back("SXF_RET");
			filters.push_back(IndexFilter(model, names2, horiz, lag, 300));
		}
		else if( "US" == model02 || "UF" == model02 )
		{
			if( use_etf_filter )
			{
				vector<string> names1;
				names1.push_back("SPX_RET");
				names1.push_back("SPX_RET");
				filters.push_back(IndexFilter(model, names1, horiz, lag, 100));

				vector<string> names2;
				names2.push_back("SPX_RET");
				names2.push_back("SPY_RET");
				filters.push_back(IndexFilter(model, names2, horiz, lag, 100));

				vector<string> names3;
				names3.push_back("LCX_RET");
				names3.push_back("LCX_RET");
				filters.push_back(IndexFilter(model, names3, horiz, lag, 300));

				vector<string> names4;
				names4.push_back("LCX_RET");
				names4.push_back("SPY_RET");
				filters.push_back(IndexFilter(model, names4, horiz, lag, 100));

				vector<string> names5;
				names5.push_back("SPX_RET");
				names5.push_back("IWY_RET");
				filters.push_back(IndexFilter(model, names5, horiz, lag, 300));

				vector<string> names6;
				names6.push_back("LCX_RET");
				names6.push_back("IWY_RET");
				filters.push_back(IndexFilter(model, names6, horiz, lag, 300));
			}
			else
			{
				vector<string> names1;
				names1.push_back("SPX_RET");
				names1.push_back("SPX_RET");
				filters.push_back(IndexFilter(model, names1, horiz, lag, 100));

				vector<string> names2;
				names2.push_back("SPX_RET");
				names2.push_back("ES_RET");
				filters.push_back(IndexFilter(model, names2, horiz, lag, 100));

				vector<string> names3;
				names3.push_back("LCX_RET");
				names3.push_back("LCX_RET");
				filters.push_back(IndexFilter(model, names3, horiz, lag, 100));

				vector<string> names4;
				names4.push_back("LCX_RET");
				names4.push_back("ES_RET");
				filters.push_back(IndexFilter(model, names4, horiz, lag, 300));

				vector<string> names5;
				names5.push_back("SPX_RET");
				names5.push_back("ER2_RET");
				filters.push_back(IndexFilter(model, names5, horiz, lag, 100));

				vector<string> names6;
				names6.push_back("LCX_RET");
				names6.push_back("ER2_RET");
				filters.push_back(IndexFilter(model, names6, horiz, lag, 300));

				//vector<string> names7;
				//names7.push_back("LCX_RET");
				//names7.push_back("LCX_RET");
				//filters.push_back(IndexFilter(model, names7, 300, horiz + lag, 100));
			}
		}
	}

	int minDataOK(string model)
	{
		int minDataOK = 1;
		if( "EU" == model.substr(0, 2) )
			minDataOK = 10;
		return minDataOK;
	}
}
