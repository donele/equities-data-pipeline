#include <jl_mon/Ostat.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include "TH1.h"
#include "TH2.h"
#include "TFile.h"
#include "TGraph.h"
#include "TGraphErrors.h"
#include "TTimeStamp.h"
#include <string>
#include <map>
#include <algorithm>
using namespace std;

OStat::OStat()
{}

OStat::OStat(string market, int date, vector<int>& interval, int ntickers, string out_dir, int extra_view)
:market_(market),
date_(date),
extra_view_(extra_view),
msec_low_(mto::msecOpen(market) - extra_view_*60*1000),
msec_high_(mto::msecClose(market, date) + extra_view_*60*1000),
msec_depth_low_(mto::msecOpen(market) + 15*60*1000),
msec_depth_high_(mto::msecClose(market, date) - 5*60*1000),
n_ticker_bid_ask_(ntickers),
n_ticker_bid_ask_drawn_(0),
minRelevance_(75),
out_dir_(out_dir),
trade_(0),
quote_(0),
order_(0),
ticker_sum_depth_(0),
ticker_depth_obs_(0),
ticker_max_depth_(0),
total_mean_depth_(0),
total_mean_depth_obs_(0),
total_max_depth_(0),
total_max_depth_obs_(0),
total_quotes_(0),
total_trades_(0),
total_orders_(0)
{
	x_ = interval[0];

	sec_open_15min_ = ceil(mto::msecOpen(market_)/1000.0 + 15*60);
	sec_begin_ = floor(msec_low_/1000.0);
	sec_end_ = ceil(msec_high_/1000.0);
	n_xsec_trading_ = (sec_end_ - sec_begin_)/(double)x_;

	char name[100];
	char title[200];

	sprintf( name, "h_trade_%dsec_%d", x_, date );
	sprintf( title, "Number of Trades / %d Seconds [%d]", x_, date );
	h_trade_xsec_ = new TH1F(name,title, n_xsec_trading_, sec_begin_, sec_end_);

	sprintf( name, "h_volume_%dsec_%d", x_, date );
	sprintf( title, "Trade volume / %d Seconds [%d]", x_, date );
	h_volume_xsec_ = new TH1F(name,title, n_xsec_trading_, sec_begin_, sec_end_);

	sprintf( name, "h_quote_%dsec_%d", x_, date );
	sprintf( title, "Number of Quotes / %d Seconds [%d]", x_, date );
	h_quote_xsec_ = new TH1F(name,title, n_xsec_trading_, sec_begin_, sec_end_);

	sprintf( name, "h_order_%dsec_%d", x_, date );
	sprintf( title, "Number of Orders / %d Seconds [%d]", x_, date );
	h_order_xsec_ = new TH1F(name,title, n_xsec_trading_, sec_begin_, sec_end_);

	h_depth_mean_ = new TH1F("h_depth_mean", "avg book depth", 100, 0, 100);
	h_depth_max_ = new TH1F("h_depth_max", "max book depth", 100, 0, 200);

	cs_.reset(market_, date);

	char filename[100];
	sprintf( filename, "%s\\%s_mon_%d.root", out_dir_.c_str(), market_.c_str(), date_ );
	file_ = new TFile(filename, "recreate");
	file_->mkdir("bid_ask");
}

OStat::~OStat()
{}

void OStat::fill_trade(string& symbol, TradeInfo& trade)
{
	if( trade.msecs > msec_low_ && trade.msecs < msec_high_ )
	{
		s_symbol_total_.insert(symbol);
		double sec = (double)(trade.msecs)/1000.0;
		h_trade_xsec_->Fill(sec);
		h_volume_xsec_->Fill(sec, trade.qty);
		++trade_;

		vTSec_.push_back(sec);
		vTPrc_.push_back(trade.price);
		vTSze_.push_back(trade.qty);
	}

	return;
}

void OStat::fill_quote(string& symbol, QuoteInfo& quote)
{
	if( quote.msecs > msec_low_ && quote.msecs < msec_high_ )
	{
		s_symbol_total_.insert(symbol);
		double sec = (double)(quote.msecs)/1000.0;
		double bid = quote.bid;
		double ask = quote.ask;
		double sprd = 2.0 * (ask - bid) / (ask + bid);

		h_quote_xsec_->Fill(sec);
		++quote_;

		vSec_.push_back(sec);
		vBid_.push_back(bid);
		vAsk_.push_back(ask);
		vSprd_.push_back(sprd);

		// crosses after more than 15 minutes from the open.
		if( sec > sec_open_15min_ )
			cs_.add_quote(quote);
	}

	return;
}

void OStat::fill_order(string& symbol, OrderData& order)
{
	static int last_msecs = 0;
	static QuoteInfo quote;

	book_.update(order);

	if( order.msecs > msec_depth_low_ && order.msecs < msec_depth_high_ && order.msecs > last_msecs && book_.get_quote(quote) )
	{
		double depth = (book_.get_bid_depth() + book_.get_ask_depth())/2.0;
		if( depth > 0 )
		{
			if( ticker_max_depth_ < depth )
				ticker_max_depth_ = depth;
			if( depth < 200 )
			{
				ticker_sum_depth_ += depth;
				++ticker_depth_obs_;
			}
		}
	}

	if( order.msecs > msec_low_ && order.msecs < msec_high_ )
	{
		s_symbol_total_.insert(symbol);
		double sec = (double)(order.msecs)/1000.0;
		h_order_xsec_->Fill(sec);
		++order_;
	}

	last_msecs = order.msecs;
	return;
}

void OStat::finish_name( string& symbol )
{
	plot_bid_ask(symbol);

	if( trade_ > 0 )
	{
		m_symbol_trade_.insert(make_pair(symbol, trade_));
		total_trades_ += trade_;
	}
	if( quote_ > 0 )
	{
		m_symbol_quote_.insert(make_pair(symbol, quote_));
		total_quotes_ += quote_;
	}
	if( order_ > 0 )
	{
		m_symbol_order_.insert(make_pair(symbol, order_));
		total_orders_ += order_;
	}

	if( ticker_depth_obs_ > 100 )
	{
		double ticker_mean_depth = ticker_sum_depth_ / ticker_depth_obs_;
		total_mean_depth_ += ticker_mean_depth;
		++total_mean_depth_obs_;
		total_max_depth_ += ticker_max_depth_;
		++total_max_depth_obs_;
		h_depth_mean_->Fill(ticker_mean_depth);
		h_depth_max_->Fill(ticker_max_depth_);
	}

	ticker_sum_depth_ = 0;
	ticker_depth_obs_ = 0;
	ticker_max_depth_ = 0;

	trade_ = 0;
	quote_ = 0;
	order_ = 0;

	vSec_.clear();
	vBid_.clear();
	vAsk_.clear();
	vSprd_.clear();

	vTSec_.clear();
	vTPrc_.clear();
	vTSze_.clear();

	cs_.endTicker();
	cs_.beginTicker();

	book_.clear();

	return;
}

void OStat::plot_bid_ask(string symbol)
{
	if( n_ticker_bid_ask_drawn_ < n_ticker_bid_ask_ )
	{
		file_->cd();
		file_->cd("bid_ask");

		if( vSec_.empty() )
		{
			vSec_ = vector<double>(1);
			vBid_ = vector<double>(1);
			vAsk_ = vector<double>(1);
			vSprd_ = vector<double>(1);
		}

		char name[100];

		TGraph* grBid = new TGraph( vSec_.size(), &vSec_[0], &vBid_[0] );
		sprintf( name, "gr_bid_%s_%d", symbol.c_str(), date_ );
		grBid->SetName(name);

		TGraph* grAsk = new TGraph( vSec_.size(), &vSec_[0], &vAsk_[0] );
		sprintf( name, "gr_ask_%s_%d", symbol.c_str(), date_ );
		grAsk->SetName(name);

		TGraph* grSprd = new TGraph( vSec_.size(), &vSec_[0], &vSprd_[0] );
		sprintf( name, "gr_spd_%s_%d", symbol.c_str(), date_ );
		grSprd->SetName(name);

		if( vTSec_.empty() )
		{
			vTSec_ = vector<double>(1);
			vTPrc_ = vector<double>(1);
			vTSze_ = vector<double>(1);
		}

		TGraph* grTPrc = new TGraph( vTSec_.size(), &vTSec_[0], &vTPrc_[0] );
		sprintf( name, "gr_tprc_%s_%d", symbol.c_str(), date_ );
		grTPrc->SetName(name);

		TGraph* grTSze = new TGraph( vTSec_.size(), &vTSec_[0], &vTSze_[0] );
		sprintf( name, "gr_tsze_%s_%d", symbol.c_str(), date_ );
		grTSze->SetName(name);

		// Maximum and minimum for drawing
		double prc_min = 0;
		double prc_max = 0;
		if( !vBid_.empty() && !vAsk_.empty() )
			find_prc_min_max(prc_min, prc_max, vBid_, vAsk_);
		else if( !vTPrc_.empty() )
			find_min_max(prc_min, prc_max, vTPrc_);

		double prc_margin = fabs(prc_max - prc_min) * 0.2;
		prc_min -= prc_margin;
		prc_max += prc_margin;

		sort(vSprd_.begin(), vSprd_.end());
		double sprd_min = 0;
		double sprd_max = 0;
		if( !vSprd_.empty() )
		{
			if( vSprd_[0] < 0 )
			{
				sprd_min = vSprd_[vSprd_.size() * 0.03];
				sprd_max = vSprd_[vSprd_.size() * 0.97];
				double sprd_margin = fabs(sprd_max - sprd_min) * 0.2;
				sprd_min -= sprd_margin;
				sprd_max += sprd_margin * 4;
			}
			else
			{
				sprd_max = vSprd_[vSprd_.size() * 0.95] * 1.8;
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

		TTimeStamp dh(date_/10000, date_/100%100, date_%100, 0, 0, 0);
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

		++n_ticker_bid_ask_drawn_;
	}

	return;
}

void OStat::finish_day()
{
	cs_.endDay();

	char name[100];
	char title[200];

	TGraph* gr_eff_max = 0;
	{
		int n = 0;
		vector<double> x;
		vector<double> y;
		cs_.get_eff_maxCross(n, x, y);
		if( n == 0 )
		{
			n = 1;
			x = vector<double>(1);
			y = vector<double>(1);
		}
		gr_eff_max = new TGraph(n, &x[0], &y[0]);
		sprintf( name, "gr_eff_max_%d", date_ );
		sprintf( title, "Ticker Efficiency vs. Max Cross Tolerance (sec.) [%d]", date_ );
		gr_eff_max->SetName(name);
		gr_eff_max->SetTitle(title);
	}

	TGraph* gr_eff_sum = 0;
	{
		int n = 0;
		vector<double> x;
		vector<double> y;
		cs_.get_eff_sumCross(n, x, y);
		if( n == 0 )
		{
			n = 1;
			x = vector<double>(1);
			y = vector<double>(1);
		}
		gr_eff_sum = new TGraph(n, &x[0], &y[0]);
		sprintf( name, "gr_eff_sum_%d", date_ );
		sprintf( title, "Ticker Efficiency vs. Sum Cross Tolerance (sec.) [%d]", date_ );
		gr_eff_sum->SetName(name);
		gr_eff_sum->SetTitle(title);
	}

	double avg_depth = 0;
	if( total_mean_depth_obs_ > 1 )
		avg_depth = total_mean_depth_ / total_mean_depth_obs_;
	double max_depth = 0;
	if( total_max_depth_obs_ > 1 )
		max_depth = total_max_depth_ / total_max_depth_obs_;
	sprintf( name, "h_stat_%d", date_ );
	sprintf( title, "stats %d", date_ );
	TH1F* h_stat = new TH1F( name, title, 5, 0, 5);
	h_stat->GetXaxis()->SetBinLabel(1, "avg book depth");
	h_stat->GetXaxis()->SetBinLabel(2, "total quotes");
	h_stat->GetXaxis()->SetBinLabel(3, "total trades");
	h_stat->GetXaxis()->SetBinLabel(4, "total orders");
	h_stat->GetXaxis()->SetBinLabel(5, "max book depth");
	h_stat->SetBinContent(1, avg_depth );
	h_stat->SetBinContent(2, total_quotes_ );
	h_stat->SetBinContent(3, total_trades_ );
	h_stat->SetBinContent(4, total_orders_ );
	h_stat->SetBinContent(5, max_depth );

//
// h_n_symbols_
//
	sprintf( name, "h_n_symbol_%d", date_ );
	sprintf( title, "Number of Symbols %d", date_ );
	h_n_symbols_ = new TH1F( name, title, 5, 0, 5 );

	h_n_symbols_->SetBinContent(1,s_symbol_total_.size());
	h_n_symbols_->SetBinContent(2,m_symbol_quote_.size());
	h_n_symbols_->SetBinContent(3,m_symbol_trade_.size());
	h_n_symbols_->SetBinContent(4,m_symbol_order_.size());
	h_n_symbols_->SetBinContent(5,cs_.get_n_crossed_tickers());

	h_n_symbols_->GetXaxis()->SetBinLabel(1,"Total");
	h_n_symbols_->GetXaxis()->SetBinLabel(2,"Valid Quote > 0");
	h_n_symbols_->GetXaxis()->SetBinLabel(3,"Trade > 0");
	h_n_symbols_->GetXaxis()->SetBinLabel(4,"Order > 0");
	h_n_symbols_->GetXaxis()->SetBinLabel(5,"Crossed");

//
// Construct h_trade_symbol from m_symbol_trade_.
//
	int power_max = 0;
	sprintf( name, "h_trade_symbol_%d", date_ );
	sprintf( title, "Number of Trades / stock [%d]", date_ );
	power_max = 0;
	for( map<string, int>::const_iterator it = m_symbol_trade_.begin(); it != m_symbol_trade_.end(); ++it )
	{
		int power = log10((double)it->second);
		if( power_max < power )
			power_max = power;
	}
	TH1F* h_trade_symbol = new TH1F(name,title,power_max+1,0,power_max+1);
	for( map<string, int>::const_iterator it = m_symbol_trade_.begin(); it != m_symbol_trade_.end(); ++it )
	{
		int val = it->second;
		h_trade_symbol->Fill( log10((double)val) );
	}

//
// Construct h_quote_symbol from m_symbol_quote_.
//
	sprintf( name, "h_quote_symbol_%d", date_ );
	sprintf( title, "Number of Quotes / stock [%d]", date_ );
	power_max = 0;
	for( map<string, int>::const_iterator it = m_symbol_quote_.begin(); it != m_symbol_quote_.end(); ++it )
	{
		int power = log10((double)it->second);
		if( power_max < power )
			power_max = power;
	}
	TH1F* h_quote_symbol = new TH1F(name,title,power_max+1,0,power_max+1);
	for( map<string, int>::const_iterator it = m_symbol_quote_.begin(); it != m_symbol_quote_.end(); ++it )
	{
		int val = it->second;
		h_quote_symbol->Fill( log10((double)val) );
	}

//
// Construct h_order_symbol from m_symbol_order_.
//
	sprintf( name, "h_order_symbol_%d", date_ );
	sprintf( title, "Number of Orders / stock [%d]", date_ );
	power_max = 0;
	for( map<string, int>::const_iterator it = m_symbol_order_.begin(); it != m_symbol_order_.end(); ++it )
	{
		int power = log10((double)it->second);
		if( power_max < power )
			power_max = power;
	}
	TH1F* h_order_symbol = new TH1F(name,title,power_max+1,0,power_max+1);
	for( map<string, int>::const_iterator it = m_symbol_order_.begin(); it != m_symbol_order_.end(); ++it )
	{
		int val = it->second;
		h_order_symbol->Fill( log10((double)val) );
	}

//
// Create the root file and write.
//
	file_->cd();

	/*Cannot get the time right.
	h_trade_xsec_->GetXaxis()->SetTimeDisplay(1);
	h_volume_xsec_->GetXaxis()->SetTimeDisplay(1);
	h_quote_xsec_->GetXaxis()->SetTimeDisplay(1);
	h_order_xsec_->GetXaxis()->SetTimeDisplay(1);
	*/

	h_trade_xsec_->GetXaxis()->SetTimeFormat("%H:%M");
	h_volume_xsec_->GetXaxis()->SetTimeFormat("%H:%M");
	h_quote_xsec_->GetXaxis()->SetTimeFormat("%H:%M");
	h_order_xsec_->GetXaxis()->SetTimeFormat("%H:%M");

	TTimeStamp dh(date_/10000, date_/100%100, date_%100, 0, 0, 0);
	h_trade_xsec_->GetXaxis()->SetTimeOffset(dh.GetSec());
	h_volume_xsec_->GetXaxis()->SetTimeOffset(dh.GetSec());
	h_quote_xsec_->GetXaxis()->SetTimeOffset(dh.GetSec());
	h_order_xsec_->GetXaxis()->SetTimeOffset(dh.GetSec());

	h_trade_xsec_->Write();
	h_volume_xsec_->Write();
	h_quote_xsec_->Write();
	h_order_xsec_->Write();

	gr_eff_max->Write();
	gr_eff_sum->Write();

	h_n_symbols_->Write();
	h_trade_symbol->Write();
	h_quote_symbol->Write();
	h_order_symbol->Write();
	h_stat->Write();
	h_depth_mean_->Write();
	h_depth_max_->Write();

	delete h_n_symbols_;
	delete h_trade_xsec_;
	delete h_volume_xsec_;
	delete h_quote_xsec_;
	delete h_order_xsec_;

	delete h_trade_symbol;
	delete h_quote_symbol;
	delete h_order_symbol;
	delete gr_eff_max;
	delete gr_eff_sum;
	delete h_stat;
	delete h_depth_mean_;
	delete h_depth_max_;

	file_->Close();

	return;
}

void OStat::find_prc_min_max(double& prc_min, double& prc_max, vector<double>& bid, vector<double>& ask)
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

void OStat::find_min_max(double& prc_min, double& prc_max, vector<double>& v)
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