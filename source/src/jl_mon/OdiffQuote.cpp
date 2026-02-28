#include <jl_mon/OdiffQuote.h>
#include <jl_lib/CrossStat.h>
#include <jl_lib/GODBC.h>
#include <vector>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <iterator>
#include "optionlibs/TickData.h"
#include <jl_lib.h>
#include "TFile.h"
#include "TGraph.h"
#include "TTimeStamp.h"
using namespace std;

#ifdef min
#undef min
#endif

#ifdef max
#undef max
#endif

OdiffQuote::OdiffQuote(string market, int idate, int idate_prev, bool inuniv, int sMult1, int sMult2,
					   bool ignoreOddLot, bool useMarketOpenClose)
:market_(market),
idate_(idate),
idate_prev_(idate_prev),
inuniv_(inuniv),
price_only_(false),
n_graph_written_(0),
min_nquotes_(300),
open_delay_(10),
sMult1_(sMult1),
sMult2_(sMult2),
ignoreOddLot_(ignoreOddLot),
useMarketOpenClose_(useMarketOpenClose)
{
	if( "C" == mto::region(market_) )
		latency_ = 100;
	else if( "AS" == market_ )
		latency_ = 250;
	else
		latency_ = 10;

	if( "T" == market_ || "AT" == market_ )
		open_delay_ = 40;

	msecOpen_ = mto::msecOpen(market_, idate_);
	msecPreopen_ = msecOpen_ - 60*60*1000;
	msecClose_ = mto::msecClose(market_, idate_);
	longTicker_ = mto::longTicker(market_);
	f_ = 0;
	max_nquotes_ = (msecClose_ - msecOpen_)/latency_/100.0; // breaks should be taken into account.
	hLat_ = new TH1F("hLat", "#Delta Latency (L1 - L2)", 400, -2000, 2000);
	vBreaks_ = mto::breaks(market_, 5);
	get_ticker_draw();
}

void OdiffQuote::set_params(vector<string> dir1, vector<string> dir2, string outdir, double min_price,
							bool useAllTickers, bool write_root, int n_graph, int verbose, bool price_only)
{
	dir1_ = dir1;
	dir2_ = dir2;
	outdir_ = outdir;
	min_price_ = min_price;
	useAllTickers_ = useAllTickers;
	write_root_ = write_root;
	n_graph_ = n_graph;
	verbose_ = verbose;
	price_only_ = price_only;
	get_ticker_draw();
	return;
}

void OdiffQuote::compare()
{
	cout << "source #1" << endl;
	TickAccessMulti<QuoteInfo> ta1;
	for( vector<string>::iterator it = dir1_.begin(); it != dir1_.end(); ++it )
	{
		cout << *it << endl;
		ta1.AddRoot(*it, longTicker_);
	}

	cout << "source #2" << endl;
	TickAccessMulti<QuoteInfo> ta2;
	for( vector<string>::iterator it = dir2_.begin(); it != dir2_.end(); ++it )
	{
		cout << *it << endl;
		ta2.AddRoot(*it, longTicker_);
	}

	// get the names.
	vector<string> names1;
	ta1.GetNames(idate_, &names1);
	names1 = mto::compTickers(names1, market_);
	int n1 = names1.size();
	sort(names1.begin(), names1.end());

	vector<string> names2;
	ta2.GetNames(idate_, &names2);
	names2 = mto::compTickers(names2, market_);
	int n2 = names2.size();
	sort(names2.begin(), names2.end());

	if( n1 < 1 || n2 < 1 )
		return;

	vector<string> equity_names;
	vector<string> univ_names;
	get_equity_names_sorted(equity_names); // loop up db and get the list of equity types.
	get_univ_names_sorted(univ_names); // loop up db and get the list of equity types.

	// tickers to be used.
	vector<string> tickers;
	if( useAllTickers_  )
	{
		for( vector<string>::iterator it = names1.begin(); it != names1.end(); ++it )
		{
			string symbol = *it;
			if( binary_search(names2.begin(), names2.end(), symbol) )
				tickers.push_back(symbol);
		}
		cout << tickers.size() << endl;
	}
	else if( inuniv_ )
	{
		for( vector<string>::iterator it = names1.begin(); it != names1.end(); ++it )
		{
			string symbol = *it;
			if( binary_search(univ_names.begin(), univ_names.end(), symbol)
				&& binary_search(names2.begin(), names2.end(), symbol) )
				tickers.push_back(symbol);
		}
	}
	else if( equity_names.empty() )
	{
		for( vector<string>::iterator it = names1.begin(); it != names1.end(); ++it )
		{
			string symbol = *it;
			if( binary_search(names2.begin(), names2.end(), symbol) )
				tickers.push_back(symbol);
		}
	}
	else
	{
		for( vector<string>::iterator it = names1.begin(); it != names1.end(); ++it )
		{
			string symbol = *it;
			if( binary_search(equity_names.begin(), equity_names.end(), symbol)
				&& binary_search(names2.begin(), names2.end(), symbol) )
				tickers.push_back(symbol);
		}
	}

	// create root file.
	if( write_root_ )
	{
		char filename[100];
		sprintf( filename, "%s\\%s_%d.root", outdir_.c_str(), market_.c_str(), idate_ );
		f_ = new TFile(xpf(filename).c_str(), "recreate");
	}

	// loop over the names.
	loop_names(ta1, ta2, tickers, univ_names);

	double prcAgreeAll = 0;
	double sizeAgreeAll = 0;
	double prcAgreeGood = 0;
	double sizeAgreeGood = 0;
	double rAllPrc = 0;
	double rAllSize = 0;
	double rGoodPrc = 0;
	double rGoodSize = 0;
	if( bbocomp_.nTotalAll > 0 )
	{
		prcAgreeAll = (double)bbocomp_.nPrcAgreeAll / bbocomp_.nTotalAll;
		sizeAgreeAll = (double)bbocomp_.nSizeAgreeAll / bbocomp_.nTotalAll;
	}
	if( bbocomp_.nTotalGood > 0 )
	{
		prcAgreeGood = (double)bbocomp_.nPrcAgreeGood / bbocomp_.nTotalGood;
		sizeAgreeGood = (double)bbocomp_.nSizeAgreeGood / bbocomp_.nTotalGood;
	}
	if( bbocomp_.nAll > 0 )
	{
		rAllPrc = (double)bbocomp_.nAllPrc / bbocomp_.nAll;
		rAllSize = (double)bbocomp_.nAllSize / bbocomp_.nAll;
	}
	if( bbocomp_.nGood > 0 )
	{
		rGoodPrc = (double)bbocomp_.nGoodPrc / bbocomp_.nGood;
		rGoodSize = (double)bbocomp_.nGoodSize / bbocomp_.nGood;
	}

	if( write_root_ )
	{
		int dataOK = mto::dataOK(market_, idate_)?1:0;

		TH1F* h_agree = new TH1F("h_agree", "", 9, 0, 9);
		h_agree->SetBinContent(1, dataOK);
		h_agree->SetBinContent(2, prcAgreeAll);
		h_agree->SetBinContent(3, sizeAgreeAll);
		h_agree->SetBinContent(4, prcAgreeGood);
		h_agree->SetBinContent(5, sizeAgreeGood);
		h_agree->SetBinContent(6, rAllPrc);
		h_agree->SetBinContent(7, rAllSize);
		h_agree->SetBinContent(8, rGoodPrc);
		h_agree->SetBinContent(9, rGoodSize);
		h_agree->GetXaxis()->SetBinLabel(1, "dataOK");
		h_agree->GetXaxis()->SetBinLabel(2, "prcAgreeAll");
		h_agree->GetXaxis()->SetBinLabel(3, "sizeAgreeAll");
		h_agree->GetXaxis()->SetBinLabel(4, "prcAgreeGood");
		h_agree->GetXaxis()->SetBinLabel(5, "sizeAgreeGood");
		h_agree->GetXaxis()->SetBinLabel(6, "prcAgreeAllBAComb");
		h_agree->GetXaxis()->SetBinLabel(7, "sizeAgreeAllBAComb");
		h_agree->GetXaxis()->SetBinLabel(8, "prcAgreeGoodBAComb");
		h_agree->GetXaxis()->SetBinLabel(9, "sizeAgreeGoodBAComb");
		h_agree->Write();
		delete h_agree;

		hLat_->Write();
		f_->Close();
		delete f_;
	}

	char buf[200];

	int examinedInUniv = 0;
	vector<double> nDiffUniv;
	for( map<string, struct SymbolStat>::iterator it = m_symbol_stat_.begin(); it != m_symbol_stat_.end(); ++it )
	{
		string symbol = it->first;
		bool inUniv = binary_search(univ_names.begin(), univ_names.end(), symbol);
		if( inUniv )
		{
			++examinedInUniv;
			if( it->second.ndiffTot > 0 )
				nDiffUniv.push_back(it->second.ndiffTot);
		}

		if( 6 == verbose_ && it->second.ntotal > 0 )
		{
			double ratAgree = (it->second.ntotal - it->second.ndiffTot) / it->second.ntotal;
			string symbol = it->first;
			char uni = inUniv?'U':'N';
			printf("%c%10s\t%d\t%d\t%d\n", uni, symbol.c_str(),
				it->second.ndiffPrc, it->second.ndiffTot, it->second.ntotal);
		}
	}
	fflush(stdout);
	double mean_ndiff = 0;
	double median_ndiff = 0;
	double ndsize = nDiffUniv.size();
	if( ndsize > 0 )
	{
		sort(nDiffUniv.begin(), nDiffUniv.end());
		mean_ndiff = accumulate(nDiffUniv.begin(), nDiffUniv.end(), 0.0)/ndsize;
		median_ndiff = nDiffUniv[ndsize/2.0];
	}

	cout << market_ << "\t" << idate_ << endl;
	cout << m_symbol_stat_.size() << " tickers examined." << endl;
	cout << examinedInUniv << " examined are inUniverse." << endl;
	cout << ndsize << " examined inUniv tickers had one or more disagreements." << endl;
	cout << "\t#disagreement mean = " << mean_ndiff << " median = " << median_ndiff << endl;

	cout << endl;

	sprintf(buf, "price agree %7.1f%% (all mid-liquid tickers)\n", prcAgreeAll*100);
	cout << buf;
	sprintf(buf, "size agree %8.1f%% (all mid-liquid tickers)\n", sizeAgreeAll*100);
	cout << buf;
	sprintf(buf, "price agree %7.1f%% (not much crossed mid-liquid tickers)\n", prcAgreeGood*100);
	cout << buf;
	sprintf(buf, "size agree %8.1f%% (not much crossed mid-liquid tickers)\n", sizeAgreeGood*100);
	cout << buf;
	cout << " counting bid and ask " << endl;
	sprintf(buf, "price agree %7.1f%% (all mid-liquid tickers)\n", rAllPrc*100);
	cout << buf;
	sprintf(buf, "size agree %8.1f%% (all mid-liquid tickers)\n", rAllSize*100);
	cout << buf;
	sprintf(buf, "price agree %7.1f%% (not much crossed mid-liquid tickers)\n", rGoodPrc*100);
	cout << buf;
	sprintf(buf, "size agree %8.1f%% (not much crossed mid-liquid tickers)\n", rGoodSize*100);
	cout << buf;
	
	sprintf(buf, "latency mean = %d +/- %d", (int)(hLat_->GetMean()), (int)(hLat_->GetRMS()));
	cout << buf;
	cout << endl;

	return;
}

void OdiffQuote::loop_names(TickAccessMulti<QuoteInfo>& ta1, TickAccessMulti<QuoteInfo>& ta2,
							vector<string>& tickers, vector<string>& univ_names)
{
	TickSeries<QuoteInfo> series1;
	TickSeries<QuoteInfo> series2;
	for( vector<string>::iterator it = tickers.begin(); it != tickers.end(); ++it )
	{
		string symbol = *it;

		ta1.GetTickSeries( symbol.c_str(), idate_, &series1 );
		int nt1 = series1.NTicks();

		ta2.GetTickSeries( symbol.c_str(), idate_, &series2 );
		int nt2 = series2.NTicks();

		vector<QuoteInfo> vq1;
		vector<QuoteInfo> vq2;
		CrossStat cs1(market_, idate_);
		CrossStat cs2(market_, idate_);

		fill_quotes( vq1, series1, cs1, sMult1_ );
		fill_quotes( vq2, series2, cs2, sMult2_ );
		bool good_ticker = cs1.get_max_cross() < 1000 && cs1.get_n_cross() < 100
			&& cs2.get_max_cross() < 1000 && cs2.get_n_cross() < 100;

		bool inUniv = binary_search(univ_names.begin(), univ_names.end(), symbol);
		compare_quotes(vq1, vq2, good_ticker, inUniv, symbol);
	}
	return;
}

void OdiffQuote::get_equity_names_sorted(vector<string>& equity_names)
{
	// Equity type securities from previous day.
	{
		string sel_chara = "";
		if( isECN(market_) ) // ECNs.
			sel_chara = mto::selChara(idate_prev_);
		else
			sel_chara = mto::selChara(market_, idate_prev_);

		string cmd = (string)" select " + mto::compTicker(market_) + " from stockCharacteristics "
			+ " where " + sel_chara
			+ " and " + mto::selType(market_)
			+ " order by " + mto::ts(market_);
		vector<vector<string> > vv;
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string symbol = trim( (*it)[0] );
			if( !symbol.empty() )
				equity_names.push_back(symbol);
		}
	}

	if( equity_names.empty() )
	{
		if( mto::isInternational(market_) )
		{
			string selInfoVal = "";
			if( isECN_EU(market_) )
			{
				selInfoVal = (string)"("
											+ mto::selInfo("EA") + " or "
											+ mto::selInfo("EB") + " or "
											+ mto::selInfo("EI") + " or "
											+ mto::selInfo("EP") + " or "
											+ mto::selInfo("EF") + " or "
											+ mto::selInfo("EL") + " or "
											+ mto::selInfo("ED") + " or "
											+ mto::selInfo("EM") + " or "
											+ mto::selInfo("EZ") + " or "
											+ mto::selInfo("EO") + " or "
											+ mto::selInfo("EX") + " or "
											+ mto::selInfo("EC") + " or "
											+ mto::selInfo("EW") + " or "
											+ mto::selInfo("EY")
											+ ") and ("
											+ mto::selVal("EA") + " or "
											+ mto::selVal("EB") + " or "
											+ mto::selVal("EI") + " or "
											+ mto::selVal("EP") + " or "
											+ mto::selVal("EF") + " or "
											+ mto::selVal("EL") + " or "
											+ mto::selVal("ED") + " or "
											+ mto::selVal("EM") + " or "
											+ mto::selVal("EZ") + " or "
											+ mto::selVal("EO") + " or "
											+ mto::selVal("EX") + " or "
											+ mto::selVal("EC") + " or "
											+ mto::selVal("EW") + " or "
											+ mto::selVal("EY")
											+ ")";
			}
			else
				selInfoVal = mto::selInfo(market_) + " and " + mto::selVal(market_);

			string cmd = (string)"SELECT i.Ticker "
				+ " FROM GPrcval v inner join Gprcinfo2 i on v.Code = i.Code "
				+ " where " + selInfoVal
				+ " and " + mto::selType(market_)
				+ " and v.Date_ = " + itoq(idate_prev_)
				+ " order by i.ticker ";
			vector<vector<string> > vv;
			GODBC::Instance()->get("qai")->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string symbol = trim( (*it)[0] );
				if( !symbol.empty() )
					equity_names.push_back(symbol);
			}
		}
	}
	if( !equity_names.empty() )
		sort(equity_names.begin(), equity_names.end());
	cout << equity_names.size() << " equity type symbols are found from the previous trading day." << endl;
	return;
}

void OdiffQuote::get_univ_names_sorted(vector<string>& univ_names)
{
	// inUniverse tickers from previous day.
	{
		string sectypeExcluded = "";
		if( "U" == mto::region(market_) )
			sectypeExcluded = " and secType != 'P' and secType != 'F' ";
		string cmd = (string)" select " + mto::compTicker(market_) + " from stockCharacteristics "
			+ " where " + mto::selChara(market_, idate_prev_)
			+ " and " + mto::selType(market_)
			+ " and inUniverse = 1 "
			+ sectypeExcluded
			+ " order by " + mto::ts(market_);
		vector<vector<string> > vv;
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
		{
			string symbol = trim( (*it)[0] );
			if( !symbol.empty() )
				univ_names.push_back(symbol);
		}
	}
	if( !univ_names.empty() )
		sort(univ_names.begin(), univ_names.end());
	cout << univ_names.size() << " tickers are found inUniverse." << endl;
	return;
}

void OdiffQuote::fill_quotes( vector<QuoteInfo>& vq, TickSeries<QuoteInfo>& series, CrossStat& cs, int sMult )
{
	cs.beginTicker();

	QuoteInfo quote;
	series.StartRead();
	int nt = series.NTicks();
	for( int i=0; i<nt; ++i )
	{
		series.Read(&quote);
		if( useMarketOpenClose_ )
		{
			if( quote.msecs > msecPreopen_ && quote.msecs < msecClose_ )
			{
				quote.bidSize *= sMult;
				quote.askSize *= sMult;
				vq.push_back(quote);
				if( quote.msecs > msecOpen_ + open_delay_*60*1000 )
					cs.add_quote(quote);
			}
		}
		else
		{
			quote.bidSize *= sMult;
			quote.askSize *= sMult;
			vq.push_back(quote);
			if( quote.msecs > msecOpen_ + open_delay_*60*1000 )
				cs.add_quote(quote);
		}
	}
	cs.endTicker();
	
	return;
}

void OdiffQuote::compare_quotes( vector<QuoteInfo>& vq1, vector<QuoteInfo>& vq2,
			bool good_ticker, bool inUniv, string symbol)
{
	vector<double> q1x;
	vector<double> q1bid;
	vector<double> q1ask;
	vector<double> q1bidSize;
	vector<double> q1askSize;
	vector<double> q1sprd;
	vector<int> q1bidEx;
	vector<int> q1askEx;
	for( vector<QuoteInfo>::iterator it = vq1.begin(); it != vq1.end(); ++it )
	{
		q1x.push_back(it->msecs / 1000.0);
		q1bid.push_back(it->bid);
		q1ask.push_back(it->ask);
		q1bidSize.push_back(it->bidSize);
		q1askSize.push_back(it->askSize);
		q1sprd.push_back(it->ask - it->bid);
		q1bidEx.push_back(it->bidEx);
		q1askEx.push_back(it->askEx);
	}

	vector<double> q2x;
	vector<double> q2bid;
	vector<double> q2ask;
	vector<double> q2bidSize;
	vector<double> q2askSize;
	vector<double> q2sprd;
	vector<int> q2bidEx;
	vector<int> q2askEx;
	for( vector<QuoteInfo>::iterator it = vq2.begin(); it != vq2.end(); ++it )
	{
		q2x.push_back(it->msecs / 1000.0);
		q2bid.push_back(it->bid);
		q2ask.push_back(it->ask);
		q2bidSize.push_back(it->bidSize);
		q2askSize.push_back(it->askSize);
		q2sprd.push_back(it->ask - it->bid);
		q2bidEx.push_back(it->bidEx);
		q2askEx.push_back(it->askEx);
	}

	if( !q1x.empty() && !q2x.empty() )
	{
		//int inUniv = binary_search(univ_names.begin(), univ_names.end(), symbol)?1:0;
		int q1Size = q1x.size();
		int q2Size = q2x.size();

		double price = 0;
		if( q1Size > 0 )
			price = q1bid[q1Size/2];

		bool inSample = false;
		if( useAllTickers_ || ( q1Size > 100 && q2Size > 100 && q1Size < max_nquotes_ && q2Size < max_nquotes_ && price > min_price_ ) )
			inSample = true;

		if( inSample )
			update_latency(q1x, q1bid, q1ask, q1bidSize, q1askSize, q2x, q2bid, q2ask, q2bidSize, q2askSize);

		int ndiffPrc = 0;
		int ndiffTot = 0;
		int ntotal = 0;
		vector<double> diffX;
		vector<double> diffBid;
		vector<double> diffAsk;
		vector<double> diffBidSize;
		vector<double> diffAskSize;

		int temp_tmin = max( *(q1x.begin()), *(q2x.begin()) );
		int tmin = max( double(temp_tmin), msecOpen_/1000.0 );
		int tmax = max( *(q1x.rbegin()), *(q2x.rbegin()) );
		for( int t=tmin; t<tmax; t += 100 )
		{
			// check if t is not in breaks.
			bool is_break = find_if(vBreaks_.begin(), vBreaks_.end(), bind2nd(inRange(), t*1000)) != vBreaks_.end();
			if( !is_break )
			{
				int q1Indx = distance( q1x.begin(), get_lower_bound( q1x.begin(), q1x.end(), t ));
				int q2Indx = distance( q2x.begin(), get_lower_bound( q2x.begin(), q2x.end(), t ));

				double q1t = 0;
				double q2t = 0;
				double q1b = 0;
				double q2b = 0;
				double q1a = 0;
				double q2a = 0;
				double q1bs = 0;
				double q2bs = 0;
				double q1as = 0;
				double q2as = 0;
				int q1bx = 0;
				int q1ax = 0;
				int q2bx = 0;
				int q2ax = 0;

				if( q1Indx >= 0 && q1Size > q1Indx )
				{
					q1t = q1x[q1Indx];
					q1b = q1bid[q1Indx];
					q1a = q1ask[q1Indx];
					q1bs = q1bidSize[q1Indx];
					q1as = q1askSize[q1Indx];
					q1bx = q1bidEx[q1Indx];
					q1ax = q1askEx[q1Indx];
				}

				if( q2Indx >= 0 && q2Size > q2Indx )
				{
					q2t = q2x[q2Indx];
					q2b = q2bid[q2Indx];
					q2a = q2ask[q2Indx];
					q2bs = q2bidSize[q2Indx];
					q2as = q2askSize[q2Indx];
					q2bx = q2bidEx[q2Indx];
					q2ax = q2askEx[q2Indx];
				}

				diffX.push_back(t);
				diffBid.push_back( q1b - q2b );
				diffAsk.push_back( q1a - q2a );
				diffBidSize.push_back( q1bs - q2bs );
				diffAskSize.push_back( q1as - q2as );

				bool valid_values = true;
				if( ignoreOddLot_ )
				{
					if( q1bs < 100 - 1e-4 || q1as < 100 - 1e-4 || q2bs < 100 - 1e-4 || q2as < 100 - 1e-4 )
						valid_values = false;
					else
					{
						q1bs = ceil(q1bs/100 - 0.5) * 100;
						q1as = ceil(q1as/100 - 0.5) * 100;
						q2bs = ceil(q2bs/100 - 0.5) * 100;
						q2as = ceil(q2as/100 - 0.5) * 100;
					}
				}

				if( inSample && valid_values )
				{
					//bool good_ticker = cs1.get_max_cross() < 1000 && cs2.get_max_cross() < 1000
					//					&& cs1.get_n_cross() < 100 && cs2.get_n_cross() < 100;
					bool good_bid_price = fabs(q1b - q2b) < 1e-4;
					bool good_ask_price = fabs(q1a - q2a) < 1e-4;
					bool good_bid_size = fabs(q1bs - q2bs) < 1e-4;
					bool good_ask_size = fabs(q1as - q2as) < 1e-4;
					bool good_timing = fabs(q1t - q2t) < 2.0;
					bool good_agree = good_bid_price && good_ask_price && good_bid_size && good_ask_size && good_timing;

					update_comparison( good_bid_price, good_ask_price, good_bid_size, good_ask_size,
						good_timing, good_ticker );

					++ntotal;
					if( !good_agree )
					{
						++ndiffTot;
						if( !good_bid_price || !good_ask_price )
							++ndiffPrc;
					}
					if( q1Indx >= 0 && q1Size > q1Indx && q2Indx >= 0 && q2Size > q2Indx )
					{
						if( ( 1 == verbose_ && !good_agree )
							|| ( 2 == verbose_ && (!good_bid_price || !good_ask_price) )
							|| ( 3 == verbose_ && (!good_bid_size || !good_ask_size) )
							|| ( 4 == verbose_ && (!good_bid_price || !good_ask_price) && good_bid_size && good_ask_size )
							|| ( 5 == verbose_ && (!good_bid_size || !good_ask_size) && good_bid_price && good_ask_price )
							|| ( 7 == verbose_ && good_bid_size && good_ask_size && good_bid_price && good_ask_price && !good_timing )
							)
						{
							char univ = 'N';
							if( inUniv )
								univ = 'U';
							int msec = t*1000;

							char buf1[1000];
							sprintf(buf1, "%c %8s %10.3f %4d%9.2f %11.4f %11.4f %9.2f %4d",
								univ, symbol.c_str(), q1x[q1Indx],
								q1bx, q1bs, q1b, q1a, q1as, q1ax);
							cout << buf1 << endl;

							char buf2[1000];
							sprintf(buf2, "%2c %8s %10.3f %4d%9.2f %11.4f %11.4f %9.2f %4d %10.3f",
								univ, symbol.c_str(), q2x[q2Indx],
								q2bx, q2bs, q2b, q2a, q2as, q2ax, q2x[q2Indx]-q1x[q1Indx]);
							cout << buf2 << endl;
						}
					}
				}
			}
		}

		if( inSample )
			m_symbol_stat_.insert( make_pair(symbol, SymbolStat(inUniv, ndiffTot, ndiffPrc, ntotal)) );

		if( write_root_ && n_graph_written_ <= n_graph_ && (useAllTickers_ || (s_ticker_draw_.count(symbol) || s_ticker_draw_.empty())) )
		{
			write_root( symbol, q1x, q1bid, q1ask, q1bidSize, q1askSize, q1sprd,
				q2x, q2bid, q2ask, q2bidSize, q2askSize, q2sprd,
				diffX, diffBid, diffAsk, diffBidSize, diffAskSize );
			++n_graph_written_;
		}
	}

	return;
}

void OdiffQuote::write_root( string symbol, vector<double>& q1x, vector<double>& q1bid, vector<double>& q1ask,
							vector<double>& q1bidSize, vector<double>& q1askSize, vector<double>& q1sprd,
		vector<double>& q2x, vector<double>& q2bid, vector<double>& q2ask,
		vector<double>& q2bidSize, vector<double>& q2askSize, vector<double>& q2sprd,
		vector<double>& diffX, vector<double>& diffBid, vector<double>& diffAsk,
		vector<double>& diffBidSize, vector<double>& diffAskSize )
{
	// Bid, Ask, Spread
	TGraph* gr1B = new TGraph( q1x.size(), &q1x[0], &q1bid[0] );
	TGraph* gr1A = new TGraph( q1x.size(), &q1x[0], &q1ask[0] );
	TGraph* gr1S = new TGraph( q1x.size(), &q1x[0], &q1sprd[0] );
	TGraph* gr2B = new TGraph( q2x.size(), &q2x[0], &q2bid[0] );
	TGraph* gr2A = new TGraph( q2x.size(), &q2x[0], &q2ask[0] );
	TGraph* gr2S = new TGraph( q2x.size(), &q2x[0], &q2sprd[0] );

	// Copy of Bid, Ask, Spread
	TGraph* gr1B2 = (TGraph*)(gr1B->Clone("gr1B2"));
	TGraph* gr1A2 = (TGraph*)(gr1A->Clone("gr1A2"));
	TGraph* gr2B2 = (TGraph*)(gr2B->Clone("gr2B2"));
	TGraph* gr2A2 = (TGraph*)(gr2A->Clone("gr2A2"));

	// BidSize, AskSize
	TGraph* gr1BS = new TGraph( q1x.size(), &q1x[0], &q1bidSize[0] );
	TGraph* gr1AS = new TGraph( q1x.size(), &q1x[0], &q1askSize[0] );
	TGraph* gr2BS = new TGraph( q2x.size(), &q2x[0], &q2bidSize[0] );
	TGraph* gr2AS = new TGraph( q2x.size(), &q2x[0], &q2askSize[0] );

	set_min_max(gr1B);
	set_min_max(gr1A);
	set_min_max(gr1S);
	set_min_max(gr2B);
	set_min_max(gr2A);
	set_min_max(gr2S);
	set_min_max(gr1B2);
	set_min_max(gr1A2);
	set_min_max(gr2B2);
	set_min_max(gr2A2);
	set_min_max(gr1BS);
	set_min_max(gr1AS);
	set_min_max(gr2BS);
	set_min_max(gr2AS);

	// Differences in Bid, Ask, BidSize, AskSize
	int n = diffX.size();
	if( n == 0 )
	{
		n = 1;
		diffX = vector<double>(1);
		diffBid = vector<double>(1);
		diffAsk = vector<double>(1);
		diffBidSize = vector<double>(1);
		diffAskSize = vector<double>(1);
	}
	TGraph* grDB = new TGraph( diffX.size(), &diffX[0], &diffBid[0] );
	TGraph* grDA = new TGraph( diffX.size(), &diffX[0], &diffAsk[0] );
	TGraph* grDBS = new TGraph( diffX.size(), &diffX[0], &diffBidSize[0] );
	TGraph* grDAS = new TGraph( diffX.size(), &diffX[0], &diffAskSize[0] );

	// Names
	gr1B->SetName("gr1B");
	gr1A->SetName("gr1A");
	gr1S->SetName("gr1S");
	gr2B->SetName("gr2B");
	gr2A->SetName("gr2A");
	gr2S->SetName("gr2S");

	gr1BS->SetName("gr1BS");
	gr1AS->SetName("gr1AS");
	gr2BS->SetName("gr2BS");
	gr2AS->SetName("gr2AS");

	grDB->SetName("grDB");
	grDA->SetName("grDA");
	grDBS->SetName("grDBS");
	grDAS->SetName("grDAS");

	// pointer to all the graphs.
	const static int N = 18;
	TGraph* gr_all[N] = {gr1B, gr1A, gr1S, gr2B, gr2A, gr2S, gr1B2, gr1A2, gr2B2, gr2A2, gr1BS, gr1AS, gr2BS, gr2AS, grDB, grDA, grDBS, grDAS};

	TTimeStamp dh(idate_/10000, idate_/100%100, idate_%100, 0, 0, 0);
	for( int i=0; i<N; ++i )
	{
		/* Cannot get the time right.
		gr_all[i]->GetXaxis()->SetTimeDisplay(1);
		*/
		gr_all[i]->GetXaxis()->SetTimeFormat("%H:%M");
		gr_all[i]->GetXaxis()->SetTimeOffset(dh.GetSec());
	}

	// Write
	string dir = symbol;
	{
		int i = dir.find("/");
		if( i > 0 )
			dir.replace(i, 1, "_");
	}
	{
		int i = dir.find(":");
		if( i > 0 )
			dir.replace(i, 1, "_");
	}
	f_->mkdir(dir.c_str());
	f_->cd(dir.c_str());
	for( int i=0; i<N; ++i )
		gr_all[i]->Write();
	f_->cd();

	delete gr1B;
	delete gr1A;
	delete gr1S;
	delete gr2B;
	delete gr2A;
	delete gr2S;

	delete gr1B2;
	delete gr1A2;
	delete gr2B2;
	delete gr2A2;

	delete gr1BS;
	delete gr1AS;
	delete gr2BS;
	delete gr2AS;

	delete grDB;
	delete grDA;
	delete grDBS;
	delete grDAS;

	return;
}

void OdiffQuote::update_latency(vector<double>& q1x, vector<double>& q1bid, vector<double>& q1ask,
							vector<double>& q1bidSize, vector<double>& q1askSize,
		vector<double>& q2x, vector<double>& q2bid, vector<double>& q2ask,
		vector<double>& q2bidSize, vector<double>& q2askSize)
{
	int q1Size = q1x.size();
	for( int q1Indx = 0; q1Indx < q1Size; ++q1Indx )
	{
		double q1t = q1x[q1Indx];

		// Find q2 index within q1 time +/- 2 secs.
		vector<double>::iterator iq2_b = lower_bound(q2x.begin(), q2x.end(), q1t - 2);
		vector<double>::iterator iq2_e = upper_bound(q2x.begin(), q2x.end(), q1t + 2);
		int q2Indx_b = distance(q2x.begin(), iq2_b);
		int q2Indx_e = distance(q2x.begin(), iq2_e);

		double latency = 3600000; // msecs
		for( int q2Indx = q2Indx_b; q2Indx < q2Indx_e; ++q2Indx )
		{
			bool agree_bid_price = fabs(q1bid[q1Indx] - q2bid[q2Indx]) < 1e-4;
			bool agree_ask_price = fabs(q1ask[q1Indx] - q2ask[q2Indx]) < 1e-4;
			bool agree_bid_size = fabs(q1bidSize[q1Indx] - q2bidSize[q2Indx]) < 1e-4;
			bool agree_ask_size = fabs(q1askSize[q1Indx] - q2askSize[q2Indx]) < 1e-4;
			if( (price_only_ && agree_bid_price && agree_ask_price ) || (agree_bid_price && agree_ask_price && agree_bid_size && agree_ask_size) )
			{
				double q2t = q2x[q2Indx];
				double lat = (q1t - q2t) * 1000.0; // msecs
				if( fabs(lat) < fabs(latency) )
					latency = lat;
			}
		}
		if( latency < 3600000 )
			hLat_->Fill(latency);
	}
	return;
}

void OdiffQuote::update_comparison(bool good_bid_price, bool good_ask_price, bool good_bid_size, bool good_ask_size,
				bool good_timing, bool good_ticker )
{
	good_timing = true;

	// Count if Bid and Ask are good.
	++bbocomp_.nAll;
	if( good_bid_price && good_ask_price && good_timing )
		++bbocomp_.nAllPrc;
	if( good_bid_size && good_ask_size && good_timing )
		++bbocomp_.nAllSize;
	if( good_ticker )
	{
		++bbocomp_.nGood;
		if( good_bid_price && good_ask_price && good_timing )
			++bbocomp_.nGoodPrc;
		if( good_bid_size && good_ask_size && good_timing )
			++bbocomp_.nGoodSize;
	}

	// Count Bid and Ask separately.
	++++bbocomp_.nTotalAll;
	if( good_bid_price && good_timing )
		++bbocomp_.nPrcAgreeAll;
	if( good_ask_price && good_timing )
		++bbocomp_.nPrcAgreeAll;
	if( good_bid_size && good_timing )
		++bbocomp_.nSizeAgreeAll;
	if( good_ask_size && good_timing )
		++bbocomp_.nSizeAgreeAll;

	if( good_ticker )
	{
		++++bbocomp_.nTotalGood;
		if( good_bid_price && good_timing )
			++bbocomp_.nPrcAgreeGood;
		if( good_ask_price && good_timing )
			++bbocomp_.nPrcAgreeGood;
		if( good_bid_size && good_timing )
			++bbocomp_.nSizeAgreeGood;
		if( good_ask_size && good_timing )
			++bbocomp_.nSizeAgreeGood;
	}
	
	return;
}

vector<double>::iterator OdiffQuote::get_lower_bound( vector<double>::iterator it1,
														vector<double>::iterator it2, double t )
{
	if( *it1 > t )
		return it1;
	double lastVal = 0;
	for( vector<double>::iterator it = it1; it < it2; ++it )
	{
		double val = *it;
		if( it > it1 && lastVal <= t && val > t )
			return --it;
		lastVal = val;
	}
	return it2;
}

void OdiffQuote::get_ticker_draw()
{
	s_ticker_draw_.clear();
	int idate_prev = (int)GEX::Instance()->get(market_)->PrevClose(QuoteTime(idate_, 040000, mto::tz(market_))).Date();
	vector<vector<string> > vv;
	char cmd[1000];
	sprintf(cmd, "select %s from stockcharacteristics "
		" where %s and medntrades is not null and close_ is not null "
		" order by medntrades desc, close_ desc",
		mto::compTicker(market_).c_str(),
		mto::selChara(market_, idate_prev).c_str());
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
	if( !vv.empty() )
	{
		int n = 0;
		for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end() && n < n_graph_; ++it, ++n )
		{
			string ticker = trim((*it)[0]);
			s_ticker_draw_.insert(ticker);
		}
	}
	return;
}

void OdiffQuote::set_min_max(TGraph* gr)
{
	double N = gr->GetN();
	double* y = gr->GetY();
	vector<double> vy(N);
	for( int i=0; i<N; ++i )
		vy[i] = y[i];
	sort(vy.begin(), vy.end());

	double grmin = vy[0.05 * N];
	double grmax = vy[N - 0.05 * N];
	double margin = 0.1 * fabs(grmax - grmin);
	grmin -= margin * 2;
	grmax += margin * 4;
	if( grmin < 0 )
		grmin = 0;
	gr->SetMinimum(grmin);
	gr->SetMaximum(grmax);

	return;
}
