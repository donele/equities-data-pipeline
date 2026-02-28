#include <jl_bin/BinReuterTradeQuote.h>
#include "optionlibs/TickData.h"
#include <jl_lib.h>
#include <map>
#include <string>
#include <algorithm>
#include <limits.h>
using namespace std;

BinReuterTradeQuote::BinReuterTradeQuote(string market, int idate, int yesterday, bool future)
:BinReuterBase(market, idate, yesterday, "TradeQuote", future),
prc_fac_(1.0), 
size_fac_(1.0),
uintMax_( (unsigned int)UINT_MAX ),
verbose_(false)
{
	if( "AT" == market_ || "AK" == market_ || "AQ" == market_ )
		prc_fac_ = 0.01;
	if( "AW" == market_ )
		size_fac_ = 1000;
}

BinReuterTradeQuote::~BinReuterTradeQuote()
{}

void BinReuterTradeQuote::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinReuterTradeQuote::make_bin()
{
	map<string, TickSeries<QuoteInfo> > m_tsQ; // ticker - TickSeries<QuoteInfo>
	map<string, TickSeries<TradeInfo> > m_tsT; // ticker - TickSeries<TradeInfo>

	for( vector<string>::iterator it = files_.begin(); it != files_.end(); ++it )
	{
		ifstream ifs( (*it).c_str() );
		if( ifs.is_open() )
		{
			cout << " BinReuterTradeQuote reading file " << *it << endl;
			InputCounter ic("line", 10);
			TickSeries<QuoteInfo>* tsQ;
			TickSeries<TradeInfo>* tsT;

			while( !ifs.eof() )
			{
				string line;
				vector<string> split_line;
				getline(ifs, line);
				++ic;

				split_line = splitN_Reuter(line,',');
				int line_size = split_line.size();
				if( line[0] == '#' ) // fitst line
				{
					vector<string>::iterator itBegin = split_line.begin();
					vector<string>::iterator itEnd = split_line.end();

					vector<string>::iterator itTrade = find(itBegin, itEnd, "Price");
					iTrade_ = distance(itBegin, itTrade);
					vector<string>::iterator itBid = find(itBegin, itEnd, "Bid Price");
					iBid_ = distance(itBegin, itBid);
					vector<string>::iterator itAsk = find(itBegin, itEnd, "Ask Price");
					iAsk_ = distance(itBegin, itAsk);
					vector<string>::iterator itQual = find(itBegin, itEnd, "Qualifiers");
					iQual_ = distance(itBegin, itQual);
				}
				else if( line_size > iQual_ )
				{
					string type = split_line[4];
					if(type == "Quote" || type == "Trade")
					{
						string ric = split_line[0];
						string ticker = "";

						if( future_ )
						{
							int ric_size = ric.size();
							//int future_base_size = future_base_.size();
							//if( future_base_ == ric.substr(0, ric_size - 2) )
							if( ric_size > future_base_size_ && future_base_ == ric.substr(0, future_base_size_) )
								ticker = ric;
						}
						else
						{
							ticker = rh_->RICToTicker(ric);
						}
						if( !ticker.empty() )
						{							
							tsQ = &(m_tsQ[ticker]);
							tsT = &(m_tsT[ticker]);
							fill_tickSeries( split_line, ticker, tsQ, tsT );
						}
					}
				}
			}
			ifs.close();
		}
	}

	if( m_tsQ.size() > 0 )
	{
		cout << "Writing tick data at " << output_dir() << endl;
		cout << "quote #tickers " << m_tsQ.size() << endl;
		cout << "trade #tickers " << m_tsT.size() << endl;

		TickStorage<QuoteInfo> tStoQuote;
		TickStorage<TradeInfo> tStoTrade;

		// ticker loop to add TickSeries to TickStorage
		for( map<string, TickSeries<QuoteInfo> >::iterator it = m_tsQ.begin();
			it != m_tsQ.end(); ++it )
		{
			string ticker = it->first;

			TickSeries<QuoteInfo>& tsQ = m_tsQ[ticker];
			TickSeries<TradeInfo>& tsT = m_tsT[ticker];

			if( m_tsQ.size() > 0 )
			{
				tStoQuote.Import(ticker, tsQ);
				tStoTrade.Import(ticker, tsT);
			}
		}

		if( future_ )
		{
			tStoQuote.WriteBIN( idate_, output_dir(), longTicker_ );
			tStoQuote.Clear();
		}
		else
		{
			tStoQuote.WriteBIN( idate_, output_dir() + "\\quote_test", longTicker_ );
			tStoQuote.Clear();
		}

		tStoTrade.WriteBIN( idate_, output_dir(), longTicker_ );
		tStoTrade.Clear();
	}

	return;
}

void BinReuterTradeQuote::fill_tickSeries( vector<string>& v, string ticker,
	TickSeries<QuoteInfo>* tsQ, TickSeries<TradeInfo>* tsT)
{
	string type = v[4];
	int idate = get_idate( v[1] );

	if( idate == idate_ || idate == yesterday_ )
	{
		int idate = get_idate( v[1] );
		int msecs = get_msecs( idate, v[2] );
		if( msecs >= 0 && msecs < 24*60*60*1000 )
		{
			string qual = v[iQual_];
			if( type == "Quote" )
			{
				QuoteInfo quote = *(tsQ->LastTick());

				if( !v[iBid_].empty() )
					quote.bid = atof( v[iBid_].c_str() ) * prc_fac_;
				if( !v[iBid_+1].empty() )
					quote.bidSize = atoi( v[iBid_ + 1].c_str() ) * size_fac_;
				if( !v[iAsk_].empty() )
					quote.ask = atof( v[iAsk_].c_str() ) * prc_fac_;
				if( !v[iAsk_+1].empty() )
					quote.askSize = atoi( v[iAsk_ + 1].c_str() ) * size_fac_;
				if( quote.ask == 0 )
					quote.ask = 10000000;

				if( quote.bidSize > 0 || quote.askSize > 0 )
				{
					quote.msecs = msecs;
					quote.bidEx = mto::code(market_)[0];
					quote.askEx = mto::code(market_)[0];
					quote.quflags = 0;

					tsQ->Write(quote);
				}
			}
			else if( type == "Trade" ) 
			{
				double price = atof( v[iTrade_].c_str() ) * prc_fac_;
				int volume = atoi( v[iTrade_ + 1].c_str() ) * size_fac_;
				if ( qual.c_str() == "Odd Lot Trade" ) volume = volume/size_fac_;

				if( price > 0 && volume > 0 )
				{
					TradeInfo trade;
					trade.msecs = msecs;
					trade.qty = volume;
					trade.price = price;
					trade.flags = mto::code(market_)[0];

					tsT->Write(trade);
				}
			}
		}
	}
	return;
}