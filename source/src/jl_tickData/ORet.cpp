#include <jl_tickData/ORet.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
#include <algorithm>
using namespace std;

ORet::ORet()
:verbose_(false),
debug_output_("")
{}

ORet::~ORet()
{}

void ORet::set_debug_output( string filename )
{
	verbose_ = true;
	debug_output_ = filename;
	return;
}

void ORet::fill_quote(string symbol, QuoteInfo& quote)
{
	int msecs = quote.msecs;
	if( msecs > msecOpen_ && msecs < msecClose_ )
	{
		double bid = quote.bid;
		double ask = quote.ask;

		// In case of futures, get rid of expiratioin date from the symbol and attach "_RET".
		// When calculating PANEU_RET, attach market code to distinguish cross lists.
		string symbol_ret = get_symbol_ret( symbol );

		mvMsec_[symbol_ret].push_back(msecs);
		mvBid_[symbol_ret].push_back(bid);
		mvAsk_[symbol_ret].push_back(ask);
	}

	return;
}

void ORet::calculate_return(bool average)
{
	// Divide a day into 1 second intervals.
	vector<int> vTime;
	int msec = msecOpen_;
	while( msec <= msecClose_ )
	{
		vTime.push_back(msec);
		msec += 1000;
	}
	int vts = vTime.size();
	vector<double> vPrice(vts-1);
	int vps = vPrice.size();
	const vector<double> temp_vRet;

	for( map<string, vector<double> >::const_iterator it = mvMsec_.begin(); it != mvMsec_.end(); ++it )
	{
		string symbol = it->first;
		unsigned vs = mvMsec_[symbol].size();
		vector<double>& vMsec = mvMsec_[symbol];
		vector<double>& vBid = mvBid_[symbol];
		vector<double>& vAsk = mvAsk_[symbol];

		// Find latest mid prices before each interval
		unsigned ii = 0;
		for( unsigned p=0; p<vps; ++p )
		{
			vPrice[p] = -1;
			if( ii > 0 )
				--ii;

			while( ii < vs && vMsec[ii] <= vTime[p+1] )
			{
				double bid = vBid[ii];
				double ask = vAsk[ii];

				double mid = get_mid( bid, ask );
				if( mid > 0 )
				{
					// cross (ask < bid) is allowed.
					bool valid_spread = fabs( (ask - bid)/mid ) < 0.05;
					if( valid_spread )
						vPrice[p] = mid;
				}
				++ii;
			}
		}

		mvRet_[symbol] = temp_vRet;
		vector<double>& vRet = mvRet_[symbol];
		vRet.reserve( vts );
		vRet.push_back(0); // market opening
		vRet.push_back(0); // 1 second after market opening
		bool valid_change = false;
		for( unsigned p=1; p<vps; ++p )
		{
			double ret = 0;
			bool valid_price = vPrice[p-1] > 0 && vPrice[p] > 0 && vPrice[p] != vPrice[p-1];
			if( valid_price )
			{
				ret = (vPrice[p] - vPrice[p-1])/vPrice[p-1];
				valid_change = fabs( ret ) < 0.02;
				if( !valid_change )
					ret = 0;
			}
			vRet.push_back( ret );
			double temp = *(vRet.rbegin());
		}

		vector<double>().swap(vMsec);
		vector<double>().swap(vBid);
		vector<double>().swap(vAsk);
	}

	mvMsec_.clear();
	mvBid_.clear();
	mvAsk_.clear();

	if( average )
		average_returns();

	return;
}

void ORet::average_returns()
{
	// Average the universe
	int sizeUniv = mvRet_.size();
	vAvgSecRet_.clear();
	int n = (msecClose_ - msecOpen_)/1000;
	for( int i=0; i<=n; ++i )
	{
		double totRet = 0;
		for( map<string, vector<double> >::iterator it = mvRet_.begin(); it != mvRet_.end(); ++it )
			totRet += (it->second)[i];
		double avgSecRet = 0;
		if( sizeUniv != 0 )
			avgSecRet = totRet/(double)sizeUniv;
		vAvgSecRet_.push_back( avgSecRet );
	}

	mvRet_.clear();
	return;
}

void ORet::insert_each_return( TickStorage<ReturnData>& tsR )
{
	ReturnData rd;
	for( map<string, vector<double> >::iterator it = mvRet_.begin(); it != mvRet_.end(); ++it )
	{
		string symbol = it->first;
		vector<double>& vRet = it->second;
		int msecs = msecOpen_;
		for( vector<double>::iterator it2 = vRet.begin(); it2 != vRet.end(); ++it2 )
		{
			rd.msecs = msecs;
			rd.ret = *it2;
			tsR.Insert(symbol.c_str(), rd);
			msecs += 1000;
		}
		vector<double>().swap(vRet);
	}
	mvRet_.clear();
	return;
}

void ORet::insert_average_return( TickStorage<ReturnData>& tsR, string symbol )
{
	ReturnData rd;
	int msecs = msecOpen_;
	for( vector<double>::iterator it = vAvgSecRet_.begin(); it != vAvgSecRet_.end(); ++it )
	{
		rd.msecs = msecs;
		rd.ret = *it;
		tsR.Insert(symbol.c_str(), rd);
		msecs += 1000;
	}

	return;
}

void ORet::read_back_each( std::string bin_dir, int idate, bool longTicker )
{
	return;
}

void ORet::read_back_average( std::string bin_dir, int idate, std::string symbol, bool longTicker )
{
	return;
}