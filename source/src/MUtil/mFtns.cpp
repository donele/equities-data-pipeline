#include <MUtil/mFtns.h>
#include <jl_lib/jlutil.h>
#include <boost/filesystem.hpp>
using namespace std;

namespace mFtns {

	void get_mid_series(vector<double>& vMid1s, const vector<QuoteInfo>* quotes, int openMsecs, int closeMsecs, int lagMsecs, bool fill, bool remove_cross)
	{
		int nQuotes = quotes->size();
		int n1sec = (closeMsecs - openMsecs) / 1000 + 1;

		// Lag the quotes.
		vector<QuoteInfo> laggedQuotes;
		laggedQuotes.reserve(nQuotes);
		int tnQuotes = 0;   // need to drop quotes after the close
		while ( (tnQuotes < nQuotes) && (((*quotes)[tnQuotes].msecs - openMsecs) * 0.001 < n1sec - 1) )
		{
			laggedQuotes.push_back( (*quotes)[tnQuotes] );
			laggedQuotes[tnQuotes].msecs -= lagMsecs;
			++tnQuotes;
		}

		// Initialize with -1.
		vMid1s = vector<double>(n1sec, -1.);

		double firstMidQt = 0.;
		for( int i = 0; i < tnQuotes; ++i )
		{
			int msecs = laggedQuotes[i].msecs;

			// Quotes after the market open.
			if( msecs + lagMsecs >= openMsecs )
			{
				// msecs [0, 999] written to t = 1 sec. [1000, 1999] to 2, etc.
				int index1s = (msecs - openMsecs) / 1000 + 1;
				if( index1s < 0 )
					index1s = 0;

				// Write mid if valid, 0 otherwise.
				const QuoteInfo& quote_p = laggedQuotes[i];
				if( (!remove_cross || quote_p.ask > quote_p.bid) && valid_quote(quote_p) )
				{
					double mid = .5 * (quote_p.ask + quote_p.bid);
					vMid1s[index1s] = mid;
					if( firstMidQt == 0. )
						firstMidQt = mid;
				}
				else
					vMid1s[index1s] = 0.;
			}
		}

		// Replace -1's.
		{
			int indx = 0;
			for( ; indx < n1sec; ++indx )
			{
				if( vMid1s[indx] > 0. )
					break;
			}
			for( ; indx < n1sec; ++indx )
			{
				if( vMid1s[indx] < 0. )
					vMid1s[indx] = vMid1s[indx - 1];
			}
		}

		// Replace 0's.
		if( fill )
		{
			int indx = 0;

			// Before the first valid quote.
			for( ; indx < n1sec; ++indx )
			{
				if( vMid1s[indx] <= 0. )
					vMid1s[indx] = firstMidQt;
				else
					break;
			}

			// After the first valid quote.
			for( ; indx < n1sec; ++indx )
			{
				if( vMid1s[indx] <= 0. )
					vMid1s[indx] = vMid1s[indx - 1];
			}
		}
	}

	bool valid_quote(const QuoteInfo& quote, const double medMedSprd, const double minSpreadMMS, const double maxSpreadMMS)
	{
		double min_price = 0.01;
		double skip_qt = 500.;
		double mid = .5 * (quote.ask + quote.bid);
		bool valid_size = quote.bidSize > 0 && quote.askSize > 0;
		bool valid_price = mid > min_price;

		double sprd = basis_pts_ * (quote.ask - quote.bid) / mid;
		bool valid_sprd = false;
		if( medMedSprd == 0. )
			valid_sprd = fabs(sprd) <= skip_qt;
		else
		{
			bool valid_sprd_lower = (minSpreadMMS == 0.) ? sprd > -skip_qt : sprd > basis_pts_ * minSpreadMMS * medMedSprd;
			bool valid_sprd_upper = (maxSpreadMMS == 0.) ? sprd < skip_qt : sprd < basis_pts_ * maxSpreadMMS * medMedSprd;
			valid_sprd = valid_sprd_lower && valid_sprd_upper;
		}
		//bool valid_sprd = (medMedSprd == 0.) ? (fabs(sprd) <= skip_qt_) : sprd > -2. * medMedSprd && (sprd < skip_qt_ || sprd < 5. * medMedSprd);

		bool valid = valid_size && valid_sprd && valid_price;
		//bool valid = quote.bidSize > 0 && quote.askSize > 0 && fabs(sprd) <= skip_qt_ && mid > min_price_ /*&& quote.ask - quote.bid > 0.00005*/;
		return valid;
	}

	//bool valid_quote(const vector<QuoteInfo>* quotes, const vector<int>& vQindx1s, int secFrom)
	//{
	//	if( secFrom >= 0 )
	//	{
	//		int qIndx = vQindx1s[secFrom];
	//		if( qIndx >= 0 )
	//			return valid_quote((*quotes)[qIndx]);
	//	}
	//	return false;
	//}

	bool valid_trade(const TradeInfo& trade)
	{
		return trade.msecs > 0 && trade.price > 0. && trade.qty > 0;
	}
}
