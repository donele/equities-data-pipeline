#include <HModMon/HMon.h>
#include <HLib/HEvent.h>
#include <HLib/HEnv.h>
#include <jl_lib.h>
#include <map>
#include <string>
#include <TFile.h>
#include <TGraph.h>
#include <TTimeStamp.h>
using namespace std;

HMon::HMon(string moduleName, multimap<string, string>& conf)
:HModule(moduleName),
univ_tickers_(true),
interval_(10),
hist_margin_(30),
symbol_size_max_(100),
n_ticker_detail_(10),
n_ticker_detail_drawn_(0),
total_mean_depth_(0),
total_mean_depth_obs_(0),
total_max_depth_(0),
total_max_depth_obs_(0),
total_quotes_(0),
total_trades_(0),
total_orders_(0)
{
	if( conf.count("debug") )
		debug_ = conf.find("debug")->second == "true";
	if( conf.count("univ_tickers") )
		univ_tickers_ = conf.find("univ_tickers")->second == "true";
	if( conf.count("mon_dir") )
		mon_dir_ = xpf(conf.find("mon_dir")->second);
	if( conf.count("n_ticker_draw") )
		n_ticker_detail_ = atoi( conf.find("n_ticker_draw")->second.c_str() );
}

HMon::~HMon()
{}

void HMon::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	return;
}

void HMon::beginMarket()
{
	string market = HEnv::Instance()->market();

	if( market == "CL" )
		symbol_size_max_ = 6;

	return;
}

void HMon::beginDay()
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();

	msec_low_ = mto::msecOpen(market, idate) - hist_margin_*60*1000;
	msec_high_ = mto::msecClose(market, idate) + hist_margin_*60*1000;

	sessions_depth_ = Sessions(market, idate, 15 * 60, 5 * 60);
	cs_.reset(market, idate);

	char name[100];
	char title[200];

	int sec_begin = floor(msec_low_/1000.0);
	int sec_end = ceil(msec_high_/1000.0);
	int nbins = (sec_end - sec_begin)/(double)interval_;

	sprintf( name, "h_trade_%dsec_%d", interval_, idate );
	sprintf( title, "Number of Trades / %d Seconds [%d]", interval_, idate );
	h_trade_total_ = new TH1F(name,title, nbins, sec_begin, sec_end);

	sprintf( name, "h_volume_%dsec_%d", interval_, idate );
	sprintf( title, "Trade volume / %d Seconds [%d]", interval_, idate );
	h_volume_total_ = new TH1F(name,title, nbins, sec_begin, sec_end);

	sprintf( name, "h_quote_%dsec_%d", interval_, idate );
	sprintf( title, "Number of Quotes / %d Seconds [%d]", interval_, idate );
	h_quote_total_ = new TH1F(name,title, nbins, sec_begin, sec_end);

	sprintf( name, "h_order_%dsec_%d", interval_, idate );
	sprintf( title, "Number of Orders / %d Seconds [%d]", interval_, idate );
	h_order_total_ = new TH1F(name,title, nbins, sec_begin, sec_end);

	cs_.beginDay();

	char filename[100];
	sprintf( filename, "%s\\%s_mon_%d.root", mon_dir_.c_str(), market.c_str(), idate );
	file_ = new TFile(xpf(filename).c_str(), "recreate");
	file_->mkdir("bid_ask");

	get_ticker_detail(market, idate);

	return;
}

void HMon::beginTicker(string ticker)
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();
	s_symbol_total_.insert(ticker);

	Book book;

	int nquote = 0;
	int ntrade = 0;
	int norder = 0;

	int ticker_sum_depth = 0;
	int ticker_depth_obs = 0;
	int ticker_max_depth = 0;

	vector<double> vSec;
	vector<double> vBid;
	vector<double> vAsk;
	vector<double> vSprd;

	vector<double> vTSec;
	vector<double> vTPrc;
	vector<double> vTSze;

	// Quotes.
	const TickSeries<QuoteInfo>* ptsQ = static_cast<const TickSeries<QuoteInfo>*>(HEvent::Instance()->get(ticker, "quotes"));
	int ntq = ptsQ->NTicks();
	const_cast<TickSeries<QuoteInfo>*>(ptsQ)->StartRead();
	QuoteInfo quote;
	for( int n=0; n<ntq; ++n )
	{
		const_cast<TickSeries<QuoteInfo>*>(ptsQ)->Read(&quote);
		if( quote.msecs > msec_low_ && quote.msecs < msec_high_ )
		{
			double sec = (double)(quote.msecs)/1000.0;
			double bid = quote.bid;
			double ask = quote.ask;
			double sprd = 2.0 * (ask - bid) / (ask + bid);

			h_quote_total_->Fill(sec);
			++nquote;

			vSec.push_back(sec);
			vBid.push_back(bid);
			vAsk.push_back(ask);
			vSprd.push_back(sprd);

			// crosses.
			if( sessions_depth_.inSession(quote.msecs) )
				cs_.add_quote(quote);
		}
	}

	// Trades.
	const TickSeries<TradeInfo>* ptsT = static_cast<const TickSeries<TradeInfo>*>(HEvent::Instance()->get(ticker, "trades"));
	int ntt = ptsT->NTicks();
	const_cast<TickSeries<TradeInfo>*>(ptsT)->StartRead();
	TradeInfo trade;
	for( int n=0; n<ntt; ++n )
	{
		const_cast<TickSeries<TradeInfo>*>(ptsT)->Read(&trade);
		if( trade.msecs > msec_low_ && trade.msecs < msec_high_ )
		{
			double sec = (double)(trade.msecs)/1000.0;
			h_trade_total_->Fill(sec);
			h_volume_total_->Fill(sec, trade.qty);
			++ntrade;

			vTSec.push_back(sec);
			vTPrc.push_back(trade.price);
			vTSze.push_back(trade.qty);
		}
	}

	// Orders.
	const TickSeries<OrderData>* ptsO = static_cast<const TickSeries<OrderData>*>(HEvent::Instance()->get(ticker, "orders"));
	int nto = ptsO->NTicks();
	const_cast<TickSeries<OrderData>*>(ptsO)->StartRead();
	OrderData order;
	int last_msecs = 0;
	for( int n=0; n<nto; ++n )
	{
		const_cast<TickSeries<OrderData>*>(ptsO)->Read(&order);

		static QuoteInfo quote;
		book.update(order);

		if( order.msecs > msec_low_ && order.msecs < msec_high_ )
		{
			double sec = (double)(order.msecs)/1000.0;
			h_order_total_->Fill(sec);
			++norder;
		}

		if( sessions_depth_.inSession(order.msecs) && order.msecs > last_msecs && book.get_quote(quote) )
		{
			double depth = (book.get_bid_depth() + book.get_ask_depth())/2.0;
			if( depth > 0 )
			{
				if( ticker_max_depth < depth )
					ticker_max_depth = depth;
				if( depth < 200 )
				{
					ticker_sum_depth += depth;
					++ticker_depth_obs;
				}
			}
		}

		last_msecs = order.msecs;
	}

	plot_bid_ask(ticker, idate, vSec, vBid, vAsk, vSprd, vTSec, vTPrc, vTSze);

	if( ntrade > 0 )
	{
		m_symbol_trade_.insert(make_pair(ticker, ntrade));
		total_trades_ += ntrade;
	}
	if( nquote > 0 )
	{
		m_symbol_quote_.insert(make_pair(ticker, nquote));
		total_quotes_ += nquote;
	}
	if( norder > 0 )
	{
		m_symbol_order_.insert(make_pair(ticker, norder));
		total_orders_ += norder;
	}

	if( ticker_depth_obs > 100 )
	{
		double ticker_mean_depth = ticker_sum_depth / ticker_depth_obs;
		total_mean_depth_ += ticker_mean_depth;
		++total_mean_depth_obs_;
		total_max_depth_ += ticker_max_depth;
		++total_max_depth_obs_;
	}

	cs_.endTicker();
	cs_.beginTicker();

	return;
}

void HMon::endTicker(string ticker)
{
	return;
}

void HMon::endDay()
{
	int idate = HEnv::Instance()->idate();
	cs_.endDay();

	char name[100];
	char title[200];

	int n1 = 0;
	vector<double> x1;
	vector<double> y1;
	cs_.get_eff_maxCross(n1, x1, y1);
	if( n1 == 0 )
	{
		n1 = 1;
		x1 = vector<double>(1);
		y1 = vector<double>(1);
	}
	TGraph gr_eff_max(n1, &x1[0], &y1[0]);
	sprintf( name, "gr_eff_max_%d", idate );
	sprintf( title, "Ticker Efficiency vs. Max Cross Tolerance (sec.) [%d]", idate );
	gr_eff_max.SetName(name);
	gr_eff_max.SetTitle(title);

	int n2 = 0;
	vector<double> x2;
	vector<double> y2;
	cs_.get_eff_sumCross(n2, x2, y2);
	if( n2 == 0 )
	{
		n2 = 1;
		x2 = vector<double>(1);
		y2 = vector<double>(1);
	}
	TGraph gr_eff_sum(n2, &x2[0], &y2[0]);
	sprintf( name, "gr_eff_sum_%d", idate );
	sprintf( title, "Ticker Efficiency vs. Sum Cross Tolerance (sec.) [%d]", idate );
	gr_eff_sum.SetName(name);
	gr_eff_sum.SetTitle(title);

	double avg_depth = 0;
	if( total_mean_depth_obs_ > 1 )
		avg_depth = total_mean_depth_ / total_mean_depth_obs_;
	double max_depth = 0;
	if( total_max_depth_obs_ > 1 )
		max_depth = total_max_depth_ / total_max_depth_obs_;
	sprintf( name, "h_stat_%d", idate );
	sprintf( title, "stats %d", idate );
	TH1F h_stat( name, title, 5, 0, 5);
	h_stat.GetXaxis()->SetBinLabel(1, "avg book depth");
	h_stat.GetXaxis()->SetBinLabel(2, "total quotes");
	h_stat.GetXaxis()->SetBinLabel(3, "total trades");
	h_stat.GetXaxis()->SetBinLabel(4, "total orders");
	h_stat.GetXaxis()->SetBinLabel(5, "max book depth");
	h_stat.SetBinContent(1, avg_depth );
	h_stat.SetBinContent(2, total_quotes_ );
	h_stat.SetBinContent(3, total_trades_ );
	h_stat.SetBinContent(4, total_orders_ );
	h_stat.SetBinContent(5, max_depth );

//
// h_n_symbols
//
	sprintf( name, "h_n_symbol_%d", idate );
	sprintf( title, "Number of Symbols %d", idate );
	TH1F h_n_symbols( name, title, 5, 0, 5 );

	h_n_symbols.SetBinContent(1,s_symbol_total_.size());
	h_n_symbols.SetBinContent(2,m_symbol_quote_.size());
	h_n_symbols.SetBinContent(3,m_symbol_trade_.size());
	h_n_symbols.SetBinContent(4,m_symbol_order_.size());
	h_n_symbols.SetBinContent(5,cs_.get_n_crossed_tickers());

	h_n_symbols.GetXaxis()->SetBinLabel(1,"Total");
	h_n_symbols.GetXaxis()->SetBinLabel(2,"Valid Quote > 0");
	h_n_symbols.GetXaxis()->SetBinLabel(3,"Trade > 0");
	h_n_symbols.GetXaxis()->SetBinLabel(4,"Order > 0");
	h_n_symbols.GetXaxis()->SetBinLabel(5,"Crossed");

//
// Construct h_trade_symbol from m_symbol_trade_.
//
	int power_max = 0;
	sprintf( name, "h_trade_symbol_%d", idate );
	sprintf( title, "Number of Trades / stock [%d]", idate );
	power_max = 0;
	for( map<string, int>::const_iterator it = m_symbol_trade_.begin(); it != m_symbol_trade_.end(); ++it )
	{
		int power = log10((double)it->second);
		if( power_max < power )
			power_max = power;
	}
	TH1F h_trade_symbol(name, title, power_max+1, 0, power_max+1);
	for( map<string, int>::const_iterator it = m_symbol_trade_.begin(); it != m_symbol_trade_.end(); ++it )
	{
		int val = it->second;
		h_trade_symbol.Fill( log10((double)val) );
	}

//
// Construct h_quote_symbol from m_symbol_quote_.
//
	sprintf( name, "h_quote_symbol_%d", idate );
	sprintf( title, "Number of Quotes / stock [%d]", idate );
	power_max = 0;
	for( map<string, int>::const_iterator it = m_symbol_quote_.begin(); it != m_symbol_quote_.end(); ++it )
	{
		int power = log10((double)it->second);
		if( power_max < power )
			power_max = power;
	}
	TH1F h_quote_symbol(name,title,power_max+1,0,power_max+1);
	for( map<string, int>::const_iterator it = m_symbol_quote_.begin(); it != m_symbol_quote_.end(); ++it )
	{
		int val = it->second;
		h_quote_symbol.Fill( log10((double)val) );
	}

//
// Construct h_order_symbol from m_symbol_order_.
//
	sprintf( name, "h_order_symbol_%d", idate );
	sprintf( title, "Number of Orders / stock [%d]", idate );
	power_max = 0;
	for( map<string, int>::const_iterator it = m_symbol_order_.begin(); it != m_symbol_order_.end(); ++it )
	{
		int power = log10((double)it->second);
		if( power_max < power )
			power_max = power;
	}
	TH1F h_order_symbol(name,title,power_max+1,0,power_max+1);
	for( map<string, int>::const_iterator it = m_symbol_order_.begin(); it != m_symbol_order_.end(); ++it )
	{
		int val = it->second;
		h_order_symbol.Fill( log10((double)val) );
	}

//
//  write.
//

	file_->cd();
	/*Cannot get the time right.
	h_trade_total_->GetXaxis()->SetTimeDisplay(1);
	h_volume_total_->GetXaxis()->SetTimeDisplay(1);
	h_quote_total_->GetXaxis()->SetTimeDisplay(1);
	h_order_total_->GetXaxis()->SetTimeDisplay(1);
	*/

	h_trade_total_->GetXaxis()->SetTimeFormat("%H:%M");
	h_volume_total_->GetXaxis()->SetTimeFormat("%H:%M");
	h_quote_total_->GetXaxis()->SetTimeFormat("%H:%M");
	h_order_total_->GetXaxis()->SetTimeFormat("%H:%M");

	TTimeStamp dh(idate/10000, idate/100%100, idate%100, 0, 0, 0);
	h_trade_total_->GetXaxis()->SetTimeOffset(dh.GetSec());
	h_volume_total_->GetXaxis()->SetTimeOffset(dh.GetSec());
	h_quote_total_->GetXaxis()->SetTimeOffset(dh.GetSec());
	h_order_total_->GetXaxis()->SetTimeOffset(dh.GetSec());

	h_trade_total_->Write();
	h_volume_total_->Write();
	h_quote_total_->Write();
	h_order_total_->Write();

	gr_eff_max.Write();
	gr_eff_sum.Write();

	h_n_symbols.Write();
	h_trade_symbol.Write();
	h_quote_symbol.Write();
	h_order_symbol.Write();
	h_stat.Write();

	//h_depth_mean_->Write();
	//h_depth_max_->Write();

	reset();
	return;
}

void HMon::endMarket()
{
	return;
}

void HMon::endJob()
{
	return;
}

void HMon::plot_bid_ask(string ticker, int idate, vector<double>& vSec, vector<double>& vBid, vector<double>& vAsk, vector<double>& vSprd,
		vector<double>& vTSec, vector<double>& vTPrc, vector<double>& vTSze)
{
	if( n_ticker_detail_drawn_ < n_ticker_detail_ && (s_ticker_detail_.count(ticker) || s_ticker_detail_.empty()) )
	{
		file_->cd();
		file_->cd("bid_ask");

		char name[100];

		if( vSec.empty() )
		{
			vSec = vector<double>(1);
			vBid = vector<double>(1);
			vAsk = vector<double>(1);
			vSprd = vector<double>(1);
		}

		TGraph* grBid = new TGraph( vSec.size(), &vSec[0], &vBid[0] );
		sprintf( name, "gr_bid_%s_%d", ticker.c_str(), idate );
		grBid->SetName(name);

		TGraph* grAsk = new TGraph( vSec.size(), &vSec[0], &vAsk[0] );
		sprintf( name, "gr_ask_%s_%d", ticker.c_str(), idate );
		grAsk->SetName(name);

		TGraph* grSprd = new TGraph( vSec.size(), &vSec[0], &vSprd[0] );
		sprintf( name, "gr_spd_%s_%d", ticker.c_str(), idate );
		grSprd->SetName(name);

		if( vTSec.empty() )
		{
			vTSec = vector<double>(1);
			vTPrc = vector<double>(1);
			vTSze = vector<double>(1);
		}

		TGraph* grTPrc = new TGraph( vTSec.size(), &vTSec[0], &vTPrc[0] );
		sprintf( name, "gr_tprc_%s_%d", ticker.c_str(), idate );
		grTPrc->SetName(name);

		TGraph* grTSze = new TGraph( vTSec.size(), &vTSec[0], &vTSze[0] );
		sprintf( name, "gr_tsze_%s_%d", ticker.c_str(), idate );
		grTSze->SetName(name);

		// Maximum and minimum for drawing
		double prc_min = 0;
		double prc_max = 0;
		if( !vBid.empty() && !vAsk.empty() )
			find_prc_min_max(prc_min, prc_max, vBid, vAsk);
		else if( !vTPrc.empty() )
			find_min_max(prc_min, prc_max, vTPrc);

		double prc_margin = fabs(prc_max - prc_min) * 0.2;
		prc_min -= prc_margin;
		prc_max += prc_margin;

		sort(vSprd.begin(), vSprd.end());
		double sprd_min = 0;
		double sprd_max = 0;
		if( !vSprd.empty() )
		{
			if( vSprd[0] < 0 )
			{
				sprd_min = vSprd[vSprd.size() * 0.03];
				sprd_max = vSprd[vSprd.size() * 0.97];
				double sprd_margin = fabs(sprd_max - sprd_min) * 0.2;
				sprd_min -= sprd_margin;
				sprd_max += sprd_margin * 4;
			}
			else
			{
				sprd_max = vSprd[vSprd.size() * 0.95] * 1.8;
			}
		}

		grBid->SetMinimum(prc_min);
		grBid->SetMaximum(prc_max);
		grAsk->SetMinimum(prc_min);
		grAsk->SetMaximum(prc_max);
		grSprd->SetMinimum(sprd_min);
		grSprd->SetMaximum(sprd_max);

		// Use time axis
		// Cannot get the time right.
		//grBid->GetXaxis()->SetTimeDisplay(1);
		//grAsk->GetXaxis()->SetTimeDisplay(1);
		//grSprd->GetXaxis()->SetTimeDisplay(1);
		//grTPrc->GetXaxis()->SetTimeDisplay(1);
		//grTSze->GetXaxis()->SetTimeDisplay(1);

		grBid->GetXaxis()->SetTimeFormat("%H:%M");
		grAsk->GetXaxis()->SetTimeFormat("%H:%M");
		grSprd->GetXaxis()->SetTimeFormat("%H:%M");
		grTPrc->GetXaxis()->SetTimeFormat("%H:%M");
		grTSze->GetXaxis()->SetTimeFormat("%H:%M");

		TTimeStamp dh(idate/10000, idate/100%100, idate%100, 0, 0, 0);
		grBid->GetXaxis()->SetTimeOffset(dh.GetSec());
		grAsk->GetXaxis()->SetTimeOffset(dh.GetSec());
		grSprd->GetXaxis()->SetTimeOffset(dh.GetSec());
		grTPrc->GetXaxis()->SetTimeOffset(dh.GetSec());
		grTSze->GetXaxis()->SetTimeOffset(dh.GetSec());

		// Write
		grBid->Write();
		grAsk->Write();
		grSprd->Write();
		grTPrc->Write();
		grTSze->Write();

		// Delete
		delete grBid;
		delete grAsk;
		delete grSprd;
		delete grTPrc;
		delete grTSze;

		++n_ticker_detail_drawn_;
	}

	return;
}

void HMon::find_prc_min_max(double& prc_min, double& prc_max, vector<double>& bid, vector<double>& ask)
{
	double bid_min = 0;
	double bid_max = 0;
	double ask_min = 0;
	double ask_max = 0;

	find_min_max(bid_min, bid_max, bid);
	find_min_max(ask_min, ask_max, ask);

	prc_min = min(bid_min, ask_min);
	prc_max = max(bid_max, ask_max);

	return;
}

void HMon::find_min_max(double& prc_min, double& prc_max, vector<double>& v)
{
	sort(v.begin(), v.end());
	double median = v[v.size()/2];
	double lb = median * 0.85;
	double ub = median * 1.15;
	if( v.size() > 3 )
	{
		for( vector<double>::iterator it = v.begin(); it != v.end() && v.size() > 3; )
		{
			double val = *it;
			if( val < lb || val > ub )
				it = v.erase(it);
			else
				++it;
		}
	}
	prc_min = v[v.size() * 0.03];
	prc_max = v[v.size() * 0.97];
	return;
}

void HMon::reset()
{
	delete h_trade_total_;
	delete h_volume_total_;
	delete h_quote_total_;
	delete h_order_total_;

	file_->Close();
	delete file_;

	symbol_size_max_ = 100;
	n_ticker_detail_drawn_ = 0;

	total_mean_depth_ = 0;
	total_mean_depth_obs_ = 0;
	total_max_depth_ = 0;
	total_max_depth_obs_ = 0;
	total_quotes_ = 0;
	total_trades_ = 0;
	total_orders_ = 0;

	s_symbol_total_.clear();

	m_symbol_trade_.clear();
	m_symbol_quote_.clear();
	m_symbol_order_.clear();
	return;
}

void HMon::get_ticker_detail(string market, int idate)
{	
	s_ticker_detail_.clear();
	if( univ_tickers_ )
	{
		int idate_prev = (int)GEX::Instance()->get(market)->PrevClose(QuoteTime(idate, 040000, mto::tz(market))).Date();
		vector<vector<string> > vv;
		char cmd[1000];
		sprintf(cmd, "select %s from stockcharacteristics \
					 where %s and medntrades is not null and close_ is not null \
					 order by medntrades desc, close_ desc",
					 mto::compTicker(market).c_str(),
					 mto::selChara(market, idate_prev).c_str());
		GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
		if( !vv.empty() )
		{
			int n = 0;
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end() && n < n_ticker_detail_; ++it, ++n )
			{
				string ticker = trim((*it)[0]);
				s_ticker_detail_.insert(ticker);
			}
		}
	}
	return;
}
