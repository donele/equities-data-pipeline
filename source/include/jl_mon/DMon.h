#ifndef __DMon__
#define __DMon__
#include "optionlibs/TickData.h"
#include <jl_mon/DMon.h>
#include <jl_tickData/DayCounter.h>
#include <jl_lib/OneDayStat.h>
#include <jl_lib/mto.h>
#include <string>
#include <vector>
#include <set>
#include <iterator>
#include <algorithm>

template <class statType>
class __declspec(dllexport) DMon {
public:
	DMon();
	DMon( std::string market, std::string quote_dir, std::string trade_dir, std::string out_dir,
		std::vector<int>& interval, int extra_view, int startDay, int lastDay );
	~DMon();

	void run(int ntickers);

private:
	std::string market_;
	std::string quote_dir_;
	std::string trade_dir_;
	std::string out_dir_;
	std::vector<int> interval_;
	int extra_view_;
	int startDay_;
	int lastDay_;
	bool longIsin_;
	int nTickerMin_;
	int symbolSizeMax_;
};

template <class statType>
DMon<statType>::DMon()
{}

template <class statType>
DMon<statType>::DMon( std::string market, std::string quote_dir, std::string trade_dir, std::string out_dir,
		std::vector<int>& interval, int extra_view, int startDay, int lastDay )
:market_(market),
quote_dir_(quote_dir),
trade_dir_(trade_dir),
out_dir_(out_dir),
interval_(interval),
extra_view_(extra_view),
startDay_(startDay),
lastDay_(lastDay),
longIsin_(mto::longTicker(market)),
nTickerMin_(1),
symbolSizeMax_(100)
{
	if( market_ == "mnx" )
	{
		nTickerMin_ = 1;
		symbolSizeMax_ = 6;
	}
}

template <class statType>
void DMon<statType>::run(int ntickers)
{
	Exchange ex(mto::ex(market_));
	int idate = (int)ex.NextOpen( QuoteTime(startDay_, 040000, mto::tz(market_)) ).Date();
	for( ; idate <= lastDay_; idate = (int)ex.NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		std::vector<std::string> names;

		// Names from Quote binary
		QuoteInfo quote;
		TickAccess<QuoteInfo> taQ(quote_dir_.c_str(), longIsin_);
		cout << " quote dir " << quote_dir_ << endl;
		TickSeries<QuoteInfo> tsQ;
		std::set<std::string> names_quote;
		taQ.GetNames(idate, &names);
		for( std::vector<std::string>::const_iterator it = names.begin(); it != names.end(); ++it )
		{
			string symbol = (*it);
			if( symbol.size() > symbolSizeMax_ )
				continue;
			names_quote.insert(symbol);
		}
		if( names_quote.empty() )
			break;

		// Names from Trade binary
		TradeInfo trade;
		TickAccess<TradeInfo> taT(trade_dir_.c_str(), longIsin_);
		cout << " trade dir " << trade_dir_ << endl;
		TickSeries<TradeInfo> tsT;
		std::set<std::string> names_trade;
		taT.GetNames(idate, &names);
		for( std::vector<std::string>::const_iterator it = names.begin(); it != names.end(); ++it )
		{
			string symbol = (*it);
			if( symbol.size() > symbolSizeMax_ )
				continue;
			names_trade.insert(symbol);
		}

		// Names from Order book binary
		OrderData order;
		TickAccess<OrderData> taO(quote_dir_.c_str(), longIsin_);
		cout << " order dir " << quote_dir_ << endl;
		TickSeries<OrderData> tsO;
		std::set<std::string> names_order;
		taO.GetNames(idate, &names);
		for( std::vector<std::string>::const_iterator it = names.begin(); it != names.end(); ++it )
		{
			string symbol = (*it);
			if( symbol.size() > symbolSizeMax_ )
				continue;
			names_order.insert(symbol);
		}

		// Union of the names
		std::set<std::string> names_all;
		std::set<std::string> names_quote_trade;

		std::set_union(names_quote.begin(), names_quote.end(),
			names_trade.begin(), names_trade.end(),
			inserter(names_quote_trade, names_quote_trade.begin()) );

		std::set_union(names_order.begin(), names_order.end(),
			names_quote_trade.begin(), names_quote_trade.end(),
			inserter(names_all, names_all.begin()) );
		int nsize = names_all.size();

		std::cout << market_ << " " << idate << " quote "
			<< names_quote.size() << " trade " << names_trade.size() << " order " << names_order.size() << " total "
			<< nsize << std::endl;

		if( nsize < nTickerMin_ )
			continue; // Not enoutgh tickers. Go to the next day.

		OneDayStat* ods = new statType(market_, idate, interval_, ntickers, out_dir_, extra_view_);

		for( std::set<std::string>::const_iterator it = names_all.begin(); it != names_all.end(); ++it )
		{
			std::string bin_symbol = (*it);
			std::string new_symbol = bin_symbol;

			// Read Trade binary
			taT.GetTickSeries( bin_symbol.c_str(), idate, &tsT );
			int nTticks = tsT.NTicks();
			tsT.StartRead();
			for( int u=0; u<nTticks; ++u )
			{
				tsT.Read(&trade);
				ods->fill_trade( new_symbol, trade );
			}

			// Read Quote binary
			taQ.GetTickSeries( bin_symbol.c_str(), idate, &tsQ );
			int nQticks = tsQ.NTicks();
			tsQ.StartRead();
			for( int u=0; u<nQticks; ++u )
			{
				tsQ.Read(&quote);
				ods->fill_quote( new_symbol, quote );
			}

			// Read Order binary
			taO.GetTickSeries( bin_symbol.c_str(), idate, &tsO );
			int nOticks = tsO.NTicks();
			tsO.StartRead();
			for( int u=0; u<nOticks; ++u )
			{
				tsO.Read(&order);
				ods->fill_order( new_symbol, order );
			}

			ods->finish_name( new_symbol );
		}

		ods->finish_day();
		ods->~OneDayStat();
	} // day loop
}

template <class statType>
DMon<statType>::~DMon()
{}

#endif