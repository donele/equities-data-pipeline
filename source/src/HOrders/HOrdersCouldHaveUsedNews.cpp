#include <HNews.h>
#include <HOrders.h>
#include <HLib/HEvent.h>
#include <HLib/HEnv.h>
#include <optionlibs/TickData.h>
#include <jl_lib.h>
//#include <jl_lib/jlutil.h>
//#include <jl_lib/mto.h>
//#include <jl_lib/GODBC.h>
#include <map>
#include <string>
#include <TFile.h>
using namespace std;

HOrdersCouldHaveUsedNews::HOrdersCouldHaveUsedNews(string moduleName, multimap<string, string>& conf)
:HModule(moduleName, true),
verbose_(0),
execType_('B'),		// (B)oth, (L), (A).
orderSchedType_(0), // 0: all. 1: scheduled. 2: asymm.
filled_(2),			// 0: not filled. 1: filled. 2: all.
crossed_(0)			// -1: bid > ask. 0: all. 1: ask >= bid.
{
	if( conf.count("execType") )
		execType_ = conf.find("execType")->second[0];
	if( conf.count("orderSchedType") )
		orderSchedType_ = atoi( conf.find("orderSchedType")->second.c_str() );
	if( conf.count("filled") )
		filled_ = atoi( conf.find("filled")->second.c_str() );
	if( conf.count("crossed") )
		crossed_ = atoi( conf.find("crossed")->second.c_str() );
	if( conf.count("verbose") )
		verbose_ = atoi( conf.find("verbose")->second.c_str() );
}

HOrdersCouldHaveUsedNews::~HOrdersCouldHaveUsedNews()
{}

void HOrdersCouldHaveUsedNews::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	TFile* f = HEnv::Instance()->outfile();
	f->cd();
	f->mkdir(moduleName_.c_str());

	dest_ = *(static_cast<const string*>(HEvent::Instance()->get("", "destination")));

	int iBin = 0;
	mCatBin_[-2] = ++iBin; // no news
	mCatBin_[-1] = ++iBin; // other news
	mCatBin_[66] = ++iBin;
	return;
}

void HOrdersCouldHaveUsedNews::beginMarket()
{
	nDay_ = 0;
	string market = HEnv::Instance()->market();

	TFile* f = HEnv::Instance()->outfile();
	f->cd();
	gDirectory->cd(moduleName_.c_str());
	gDirectory->mkdir(market.c_str());
	gDirectory->cd(market.c_str());
	gDirectory->mkdir("misc");
	gDirectory->mkdir("byCat");

	vector<int> idates = HEnv::Instance()->idates();
	int ndates = idates.size();
	int yyyymm0 = idates[0] / 100;
	int yyyymm1	= idates[ndates-1] / 100;
	int nMonths = ( yyyymm1 / 100 - yyyymm0 / 100 ) * 12 + ( yyyymm1 % 100 - yyyymm0 % 100 ) + 1;

	region_ = mto::region_long(market);

	obj_ = Objects(market, nMonths, ndates, mCatBin_, newsCatRP_);

	return;
}

void HOrdersCouldHaveUsedNews::beginDay()
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();

	++nDay_;

	msecOpen_ = mto::msecOpen(market, idate);
	msecClose_ = mto::msecClose(market, idate);
	sessions_ = Sessions(market, idate);

	return;
}

void HOrdersCouldHaveUsedNews::beginTicker(string ticker)
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();

	int N = (msecClose_ - msecOpen_)/1000;
	vector<double> cumN1s(N + 1);
	const vector<double>* valN1s = static_cast<const vector<double>*>(HEvent::Instance()->get(ticker, "valN1s"));
	if( valN1s != 0 && !valN1s->empty() )
	{
		double sumNews = 0;
		for( int n=0; n<=N; ++n )
		{
			sumNews += (*valN1s)[n];
			cumN1s[n] = sumNews;
		}
	}

	// Find the category.
	vector<int> cat1s(N + 1, -2);
	const TickSeries<QuoteInfo>* ptsN = static_cast<const TickSeries<QuoteInfo>*>(HEvent::Instance()->get(ticker, "news"));
	int ntq = ptsN->NTicks();
	const_cast<TickSeries<QuoteInfo>*>(ptsN)->StartRead();
	QuoteInfo quote;
	for( int n=0; n<ntq; ++n )
	{
		const_cast<TickSeries<QuoteInfo>*>(ptsN)->Read(&quote);
		//bool inrange = find_if(sessions.begin(), sessions.end(), bind2nd(inRange(), ms)) != sessions.end();
		//bool inrange = sessions_.inSession(quote.msecs);
		//if( inrange || include_overnight_ )
		{
			int rel = quote.bidEx;
			int msecs = quote.msecs;
			int temp_cat = quote.askEx;
			if( rel == 100 )
			{
				int cat = -999; // default.
				if( mCatBin_.count(temp_cat) )
					cat = temp_cat; // categories on the list.
				else if( cat == 67 || cat == 68 ) // earnings realated.
					cat = 66;
				else
					cat = -1; // other news.

				int indxMin = max(0, (msecs - msecOpen_)/1000);
				int indxMax = N;
				for( int i=indxMin; i<=indxMax; ++i )
				{
					if( cat1s[i] < 66 || cat1s[i] > 68 ) // earnings first.
						cat1s[i] = cat;
				}
			}
		}
	}

	const vector<MercatorOrder>* vMOrderBuy
		= static_cast<const vector<MercatorOrder>*>(HEvent::Instance()->get(ticker, "vMOrderBuy"));
	const vector<MercatorOrder>* vMOrderSell
		= static_cast<const vector<MercatorOrder>*>(HEvent::Instance()->get(ticker, "vMOrderSell"));

	if( vMOrderBuy != 0 || vMOrderSell != 0 )
	{
		vector<MercatorOrder> orders;
		select_orders( orders, vMOrderBuy );
		select_orders( orders, vMOrderSell );

		if( !orders.empty() )
			fill_hist( orders, ticker, cumN1s, cat1s );
	}

	double newsSignalDay = 0;
	if( !cumN1s.empty() )
		newsSignalDay = *cumN1s.rbegin();
	obj_.endTicker(newsSignalDay, ticker, verbose_);

	return;
}

void HOrdersCouldHaveUsedNews::endTicker(string ticker)
{
	return;
}

void HOrdersCouldHaveUsedNews::endDay()
{
	int idate = HEnv::Instance()->idate();
	obj_.endDay(idate, verbose_);

	return;
}

void HOrdersCouldHaveUsedNews::endMarket()
{
	string market = HEnv::Instance()->market();
	vector<int> idates = HEnv::Instance()->idates();

	TFile* f = HEnv::Instance()->outfile();
	f->cd(moduleName_.c_str());
	gDirectory->cd(market.c_str());

	obj_.finalize();

	obj_.p_gain_news.Write();
	obj_.p_pnl_news.Write();
	obj_.h_nord_news.Write();
	obj_.h_pnl_cat.Write();
	obj_.h_nord_cat.Write();
	obj_.p_pnl_cat.Write();
	obj_.p_gain_cat.Write();
	obj_.p_gain_sprd.Write();

	obj_.h_pnl_monthly.Write();
	obj_.h_pnl_monthly_nonews.Write();
	obj_.h_pnl_monthly_news.Write();

	f->cd(moduleName_.c_str());
	gDirectory->cd(market.c_str());
	gDirectory->cd("byCat");

	for( map<int, TH1F>::iterator it = obj_.mCatHistPnlMonthly.begin(); it != obj_.mCatHistPnlMonthly.end(); ++it )
		it->second.Write();

	for( map<int, TH1F>::iterator it = obj_.mCatHistPnlDaily.begin(); it != obj_.mCatHistPnlDaily.end(); ++it )
		it->second.Write();

	f->cd(moduleName_.c_str());
	gDirectory->cd(market.c_str());
	gDirectory->cd("misc");

	obj_.h_gain.Write();
	obj_.h_gain_nonews.Write();
	obj_.h_gain_news.Write();
	obj_.h_gain_negnews.Write();
	obj_.h_gain_posnews.Write();

	obj_.h_pnl.Write();
	obj_.h_pnl_nonews.Write();
	obj_.h_pnl_news.Write();
	obj_.h_pnl_negnews.Write();
	obj_.h_pnl_posnews.Write();

	obj_.hh_nord_gain.Write();
	obj_.hh_rat_gain.Write();

	return;
}

void HOrdersCouldHaveUsedNews::endJob()
{
	return;
}

void HOrdersCouldHaveUsedNews::select_orders( vector<MercatorOrder>& orders, const vector<MercatorOrder>* vMOrder )
{
	for( vector<MercatorOrder>::const_iterator it = vMOrder->begin(); it != vMOrder->end(); ++it )
	{
		if( execType_ == 'B' || execType_ == it->execType )
		{
			if( orderSchedType_ == 0 || orderSchedType_ == it->orderSchedType )
			{
				if( filled_ == 2 || filled_ == it->isFilledIncl() )
					orders.push_back(*it);
			}
		}
	}
	return;
}

void HOrdersCouldHaveUsedNews::fill_hist( vector<MercatorOrder>& orders, string ticker, vector<double>& cumN1s, vector<int>& cat1s )
{
	for( vector<MercatorOrder>::iterator it = orders.begin(); it != orders.end(); ++it )
	{
		if( 0 == crossed_ || ( 1 == crossed_ && it->bid <= it->ask ) || (-1 == crossed_ && it->bid > it->ask ) )
		{
			double newsSignal = cumN1s[(it->orderMsecs - msecOpen_)/1000];
			bool isNews = fabs(newsSignal) > 1e-6;
			bool posNews = newsSignal > 1e-6;
			bool negNews = newsSignal < -1e-6;

			boost::mutex::scoped_lock lock(hist_mutex_);

			// gain per trade.
			obj_.h_gain.Fill(it->gain);

			// pnl.
			double pnl = it->gain / 10000.0 * it->qtyExec * it->price;
			double sprd = 2.0 * (it->ask - it->bid) / (it->ask + it->bid);

			int indx = (it->orderMsecs - msecOpen_)/1000;
			int cat = cat1s[indx];
			int bin = mCatBin_[cat];
			obj_.h_pnl_cat.Fill(bin - .5, pnl);
			obj_.h_nord_cat.Fill(bin - .5, 1.0);
			obj_.p_pnl_cat.Fill(bin - .5, pnl);
			obj_.p_gain_cat.Fill(bin - .5, it->gain);
			obj_.p_gain_sprd.Fill(sprd, it->gain);

			obj_.h_pnl.Fill(pnl);
			//obj_.p_pnl.Fill(1., pnl);
			obj_.pnl += pnl;
			obj_.pnlDay += pnl;
			obj_.mCatPnlMonthly[cat] += pnl;
			obj_.mCatPnlDaily[cat] += pnl;

			if( isNews )
			{
				obj_.p_rat_gain.Fill(it->gain, 1);
				obj_.h_gain_news.Fill(it->gain);
				obj_.h_pnl_news.Fill(pnl);
				obj_.pnl_news += pnl;

				obj_.p_gain_news.Fill(1., it->gain);
				obj_.p_pnl_news.Fill(1., pnl);
				obj_.h_nord_news.Fill(1);
			}
			else
			{
				obj_.p_rat_gain.Fill(it->gain, 0);
				obj_.h_gain_nonews.Fill(it->gain);
				obj_.h_pnl_nonews.Fill(pnl);
				obj_.pnl_nonews += pnl;

				obj_.p_gain_news.Fill(0., it->gain);
				obj_.p_pnl_news.Fill(0., pnl);
				obj_.h_nord_news.Fill(0);
			}

			if( negNews )
			{
				obj_.h_gain_negnews.Fill(it->gain);
				obj_.h_pnl_negnews.Fill(pnl);
				//obj_.pnl_negnews += pnl;

				obj_.p_gain_news.Fill(2., it->gain);
				obj_.p_pnl_news.Fill(2., pnl);
				obj_.h_nord_news.Fill(2);
			}
			else if( posNews )
			{
				obj_.h_gain_posnews.Fill(it->gain);
				obj_.h_pnl_posnews.Fill(pnl);
				//obj_.pnl_posnews += pnl;

				obj_.p_gain_news.Fill(3., it->gain);
				obj_.p_pnl_news.Fill(3., pnl);
				obj_.h_nord_news.Fill(3);
			}

			// number of orders vs gain.
			{
				int n = obj_.gain2n(it->gain);
				if( n >= 0 )
					++obj_.v_nord_gain[n];
			}
		}
	}
	return;
}

HOrdersCouldHaveUsedNews::Objects::Objects(string market, int nMonths, int nDays, map<int, int>& mCatBin_, NewsCatRP& newsCatRP)
:nbinsGain(10),
nBinMonth(1),
nBinDay(1),
idate_prev(0),
pnlDay(0),
pnl(0),
pnl_news(0),
pnl_nonews(0)
{
	char name[100];
	char title[200];

	// Gain per trade.
	sprintf(name, "h_gain_%s", market.c_str());
	sprintf(title, "Gain %s", market.c_str());
	h_gain = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_gain_nonews_%s", market.c_str());
	sprintf(title, "Gain, orders without news %s", market.c_str());
	h_gain_nonews = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_gain_news_%s", market.c_str());
	sprintf(title, "Gain, orders with news %s", market.c_str());
	h_gain_news = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_gain_negnews_%s", market.c_str());
	sprintf(title, "Gain, orders with negative news %s", market.c_str());
	h_gain_negnews = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_gain_posnews_%s", market.c_str());
	sprintf(title, "Gain, orders with positive news %s", market.c_str());
	h_gain_posnews = TH1F(name, title, 100, -1000, 1000);

	// Pnl per order.
	sprintf(name, "h_pnl_%s", market.c_str());
	sprintf(title, "pnl %s", market.c_str());
	h_pnl = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_pnl_nonews_%s", market.c_str());
	sprintf(title, "pnl, orders without news %s", market.c_str());
	h_pnl_nonews = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_pnl_news_%s", market.c_str());
	sprintf(title, "pnl, orders with news %s", market.c_str());
	h_pnl_news = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_pnl_negnews_%s", market.c_str());
	sprintf(title, "pnl, orders with negative news %s", market.c_str());
	h_pnl_negnews = TH1F(name, title, 100, -1000, 1000);

	sprintf(name, "h_pnl_posnews_%s", market.c_str());
	sprintf(title, "pnl, orders with positive news %s", market.c_str());
	h_pnl_posnews = TH1F(name, title, 100, -1000, 1000);

	// Pnl by month.
	sprintf(name, "h_pnl_monthly_%s", market.c_str());
	sprintf(title, "Monthly pnl %s", market.c_str());
	h_pnl_monthly = TH1F(name, title, nMonths, 0, nMonths);

	sprintf(name, "h_pnl_monthly_nonews_%s", market.c_str());
	sprintf(title, "Monthly pnl, tickers without news %s", market.c_str());
	h_pnl_monthly_nonews = TH1F(name, title, nMonths, 0, nMonths);

	sprintf(name, "h_pnl_monthly_news_%s", market.c_str());
	sprintf(title, "Monthly pnl, tickers with news %s", market.c_str());
	h_pnl_monthly_news = TH1F(name, title, nMonths, 0, nMonths);

	// Pnl by month by cat.
	for( map<int, int>::iterator it = mCatBin_.begin(); it != mCatBin_.end(); ++it )
	{
		int iCat = it->first;
		sprintf(name, "n_pnlM_cat_%d", iCat);
		string sCat = (iCat >= 0)? newsCatRP.i2cat(iCat): ( (iCat == -1)? "other news": "no news");
		sprintf(title, "Monthly pnl, %s", sCat.c_str());
		mCatHistPnlMonthly[iCat] = TH1F(name, title, nMonths, 0, nMonths);
	}

	// Pnl by day by cat.
	for( map<int, int>::iterator it = mCatBin_.begin(); it != mCatBin_.end(); ++it )
	{
		int iCat = it->first;
		sprintf(name, "n_pnlD_cat_%d", iCat);
		string sCat = (iCat >= 0)? newsCatRP.i2cat(iCat): ( (iCat == -1)? "other news": "no news");
		sprintf(title, "Daily pnl, %s", sCat.c_str());
		mCatHistPnlDaily[iCat] = TH1F(name, title, nDays, 0, nDays);
	}

	binxGain.push_back(-10000);
	binxGain.push_back(-100);
	binxGain.push_back(-50);
	binxGain.push_back(-30);
	binxGain.push_back(-15);
	binxGain.push_back(0);
	binxGain.push_back(15);
	binxGain.push_back(30);
	binxGain.push_back(50);
	binxGain.push_back(100);
	binxGain.push_back(10000);

	v_nord_gain = vector<double>(nbinsGain);

	sprintf(name, "h_nord_gain_%s", market.c_str());
	sprintf(title, "Number of orders vs. gain %s", market.c_str());
	h_nord_gain = TH1F(name, title, nbinsGain, &binxGain[0]);

	sprintf(name, "h_nord_news_%s", market.c_str());
	sprintf(title, "Number of orders vs. news %s", market.c_str());
	h_nord_news = TH1F(name, title, 4, 0, 4);
	h_nord_news.GetXaxis()->SetBinLabel(1, "no news");
	h_nord_news.GetXaxis()->SetBinLabel(2, "is news");
	h_nord_news.GetXaxis()->SetBinLabel(3, "neg news");
	h_nord_news.GetXaxis()->SetBinLabel(4, "pos news");

	int nCat = mCatBin_.size();

	sprintf(name, "h_pnl_cat_%s", market.c_str());
	sprintf(title, "Cum Pnl vs. News Category %s", market.c_str());
	h_pnl_cat = TH1F(name, title, nCat, 0, nCat);

	sprintf(name, "h_nord_cat_%s", market.c_str());
	sprintf(title, "Number of order vs. News Category %s", market.c_str());
	h_nord_cat = TH1F(name, title, nCat, 0, nCat);

	sprintf(name, "p_pnl_cat_%s", market.c_str());
	sprintf(title, "Avg Pnl vs. News Category %s", market.c_str());
	p_pnl_cat = TProfile(name, title, nCat, 0, nCat);

	sprintf(name, "p_gain_cat_%s", market.c_str());
	sprintf(title, "Avg Gain vs. News Category %s", market.c_str());
	p_gain_cat = TProfile(name, title, nCat, 0, nCat);

	sprintf(name, "p_gain_sprd_%s", market.c_str());
	sprintf(title, "Avg Gain vs. Spread %s", market.c_str());
	p_gain_sprd = TProfile(name, title, 20, -0.0001, 0.0001);
	p_gain_sprd.SetBit(TH1::kCanRebin);

	for( map<int, int>::iterator it = mCatBin_.begin(); it != mCatBin_.end(); ++it )
	{
		int iCat = it->first;
		int iBin = it->second;
		string sCat = (iCat >= 0)? newsCatRP.i2cat(iCat): ( (iCat == -1)? "other news": "no news");

		h_pnl_cat.GetXaxis()->SetBinLabel(iBin, sCat.c_str() );
		h_nord_cat.GetXaxis()->SetBinLabel(iBin, sCat.c_str() );
		p_pnl_cat.GetXaxis()->SetBinLabel(iBin, sCat.c_str() );
		p_gain_cat.GetXaxis()->SetBinLabel(iBin, sCat.c_str() );
	}

	sprintf(name, "p_rat_gain_%s", market.c_str());
	sprintf(title, "News Ratio Gain %s", market.c_str());
	p_rat_gain = TProfile(name, title, nbinsGain, &binxGain[0]);

	sprintf(name, "p_gain_news_%s", market.c_str());
	sprintf(title, "Average Gain vs. news %s", market.c_str());
	p_gain_news = TProfile(name, title, 4, 0, 4); // no news, is news, negative news, positive news.
	p_gain_news.GetXaxis()->SetBinLabel(1, "no news");
	p_gain_news.GetXaxis()->SetBinLabel(2, "is news");
	p_gain_news.GetXaxis()->SetBinLabel(3, "neg news");
	p_gain_news.GetXaxis()->SetBinLabel(4, "pos news");

	sprintf(name, "p_pnl_news_%s", market.c_str());
	sprintf(title, "Average Pnl vs. news %s", market.c_str());
	p_pnl_news = TProfile(name, title, 4, 0, 4); // no news, is news, negative news, positive news.
	p_pnl_news.GetXaxis()->SetBinLabel(1, "no news");
	p_pnl_news.GetXaxis()->SetBinLabel(2, "is news");
	p_pnl_news.GetXaxis()->SetBinLabel(3, "neg news");
	p_pnl_news.GetXaxis()->SetBinLabel(4, "pos news");
}

void HOrdersCouldHaveUsedNews::Objects::finalize()
{
	fill_hist(h_nord_gain, v_nord_gain);
	hh_nord_gain = resizeBins(h_nord_gain);
	hh_rat_gain = resizeBins(p_rat_gain);

	h_pnl_monthly.SetBinContent(nBinMonth, pnl);
	h_pnl_monthly_news.SetBinContent(nBinMonth, pnl_news);
	h_pnl_monthly_nonews.SetBinContent(nBinMonth, pnl_nonews);

	for( map<int, TH1F>::iterator it = mCatHistPnlMonthly.begin(); it != mCatHistPnlMonthly.end(); ++it )
		it->second.SetBinContent(nBinMonth, mCatPnlMonthly[it->first]);

	return;
}

void HOrdersCouldHaveUsedNews::Objects::endTicker(double newsSignalDay, string ticker, int verbose)
{
	int idate = HEnv::Instance()->idate();
	if( verbose > 1 )
	{
		printf("%d %s pnl = %.1f\n", idate, ticker.c_str(), pnlDay);
		cout.flush();
	}
	return;
}

void HOrdersCouldHaveUsedNews::Objects::endDay(int idate, int verbose)
{
	if( verbose > 0 )
	{
		printf("%d pnl = %.1f\n", idate, pnlDay);
		cout.flush();
	}

	char binTitle[100];
	{
		for( map<int, TH1F>::iterator it = mCatHistPnlDaily.begin(); it != mCatHistPnlDaily.end(); ++it )
		{
			it->second.SetBinContent(nBinDay, mCatPnlDaily[it->first]);
			sprintf(binTitle, "%d", idate);
			it->second.GetXaxis()->SetBinLabel(nBinDay, binTitle);
		}

		for( map<int, double>::iterator it = mCatPnlDaily.begin(); it != mCatPnlDaily.end(); ++it )
			it->second = 0;

		++nBinDay;
	}

	int mm_prev = idate_prev / 100 % 100;
	int mm = idate / 100 % 100;
	if( idate_prev > 0 && mm_prev != mm )
	{
		h_pnl_monthly.SetBinContent(nBinMonth, pnl);
		h_pnl_monthly_news.SetBinContent(nBinMonth, pnl_news);
		h_pnl_monthly_nonews.SetBinContent(nBinMonth, pnl_nonews);

		for( map<int, TH1F>::iterator it = mCatHistPnlMonthly.begin(); it != mCatHistPnlMonthly.end(); ++it )
		{
			it->second.SetBinContent(nBinMonth, mCatPnlMonthly[it->first]);
			sprintf(binTitle, "%d", idate_prev/100);
			it->second.GetXaxis()->SetBinLabel(nBinMonth, binTitle);
		}

		pnl = 0;
		pnl_news = 0;
		pnl_nonews = 0;

		for( map<int, double>::iterator it = mCatPnlMonthly.begin(); it != mCatPnlMonthly.end(); ++it )
			it->second = 0;

		++nBinMonth;
	}
	idate_prev = idate;
	pnlDay = 0;
	return;
}

TH1F HOrdersCouldHaveUsedNews::Objects::resizeBins(TH1& hist)
{
	char name[100];
	char title[200];
	sprintf(name, "h%s", hist.GetName());
	sprintf(title, "%s", hist.GetTitle());

	int n = hist.GetNbinsX();
	TH1F ret(name, title, n, -n/2, n/2);
	for( int i=0; i<n; ++i )
		ret.SetBinContent(i+1, hist.GetBinContent(i+1));

	return ret;
}

void HOrdersCouldHaveUsedNews::Objects::fill_hist(TH1F& hist, vector<double>& v)
{
	int N = v.size();
	for( int i=0; i<N; ++i )
		hist.SetBinContent(i+1, v[i]);
	return;
}

int HOrdersCouldHaveUsedNews::Objects::gain2n(double gain)
{
	int ret = -1;
	for( int i=0; i<nbinsGain; ++i )
	{
		if( binxGain[i] <= gain && gain < binxGain[i+1] )
		{
			ret = i;
			break;
		}
	}
	return ret;
}