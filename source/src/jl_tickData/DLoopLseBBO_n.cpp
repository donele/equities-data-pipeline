#include <jl_tickData/DLoopLseBBO_n.h>
#include <jl_lib/Book.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <vector>
#include <string>
using namespace std;

DLoopLseBBO_n::DLoopLseBBO_n()
:n_(0),
exCode_(0),
verbose_(false),
input_dir_(""),
output_dir_("")
{}

DLoopLseBBO_n::~DLoopLseBBO_n()
{}

void DLoopLseBBO_n::set_n(int n)
{
	n_ = n;
	return;
}

void DLoopLseBBO_n::day_loop(int startDay, int lastDay)
{
	Exchange ex("GB");
	QuoteTime today(startDay, 040000, "GMT");
	int idate = (int)ex.NextOpen(today).Date();
	while( idate <= lastDay )
	{
		TickStorage<QuoteInfo> tsOutQ;
		TickStorage<TradeInfo> tsOutT;
		TickStorage<OrderData> tsOutO;

		int nisin_q0 = 0;
		int nisin_q10 = 0;
		int nisin_t0 = 0;
		int nquote_total = 0;
		int ntrade_total = 0;
		int nquote_inverted = 0;
		int nquote_nosprd = 0;
		int msec0810 = 8*60*60*1000 + 10*60*1000;
		int msec1630 = 16*60*60*1000 + 30*60*1000;

		// loop n times
		ofstream ofsSumm( ("summary_lse_quote_" + itos(idate) + ".txt").c_str() );
		for( int n=0; n<n_; ++n )
		{
			char indir [100];
			sprintf( indir, "%s_%d", input_dir_.c_str(), n+1 );
			vector<string> names;

			// Read OrderData
			TickAccess<OrderData> taO( indir, true );
			taO.GetNames(idate, &names);
			nisin_q0 += names.size();
			for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
			{
				string symbol = *it;
				int n_symbol_quote = 0;
				int n_symbol_inverted = 0;
				int n_symbol_nosprd = 0;

				TickSeries<OrderData> tsO;
				QuoteInfo quote;
				quote.askEx = exCode_;
				quote.bidEx = exCode_;
				OrderData order;
				Book book;

				taO.GetTickSeries( symbol.c_str(), idate, &tsO );
				int nTicks = tsO.NTicks();
				tsO.StartRead();
				QuoteInfo last_quote;
				for( int u=0; u<nTicks; ++u )
				{
					tsO.Read(&order);

					// update book
					if( !book.update(order) )
					{
						//cerr << idate << " " << symbol << " " << order.msecs << endl;
						//cerr << book << endl;
					}

					// update the quote
					if( book.get_quote(quote) )
					{
						if( last_quote.msecs > 0 && last_quote.msecs < quote.msecs )
						{
							if( last_quote.bid > 0 && last_quote.ask > 0 &&
								last_quote.ask < 99999999 )
							{
								tsOutQ.Insert( symbol, last_quote );
								++nquote_total;
								++n_symbol_quote;
								if( last_quote.msecs > msec0810 && last_quote.msecs < msec1630 )
								{
									if( last_quote.bid > last_quote.ask )
										++n_symbol_inverted;
									else if( last_quote.bid == last_quote.ask )
										++n_symbol_nosprd;
								}
							}
						}
						last_quote = quote;
					}
				}

				if( n_symbol_quote > 10 )
					++nisin_q10;

				// update the combined order book
				tsOutO.Append( symbol, tsO );
				ofsSumm << "DLoopLseBBO_n: " << symbol << " " << idate << " nTicks " << nTicks
					<< " inverted " << n_symbol_inverted << " nosprd " << n_symbol_nosprd << endl;
				nquote_inverted += n_symbol_inverted;
				nquote_nosprd += n_symbol_nosprd;
			}

			// Read TradeData
			TickAccess<TradeInfo> taT( indir, true );
			taT.GetNames(idate, &names);
			nisin_t0 += names.size();
			for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
			{
				TickSeries<TradeInfo> tsT;
				string symbol = *it;
				taT.GetTickSeries( symbol.c_str(), idate, &tsT );
				int nticks = tsT.NTicks();
				ntrade_total += nticks;
				tsOutT.Append( symbol, tsT );
			}
		}

		ofsSumm << " total #quote " << nquote_total << endl;
		ofsSumm << " #quote inverted " << nquote_inverted << endl;
		ofsSumm << " #quote zerosprd " << nquote_nosprd << endl;
		ofsSumm << " total #trade " << ntrade_total << endl;
		ofsSumm << " #isin " << nisin_q0 << endl;
		ofsSumm << " #isin (#quotes > 10) " << nisin_q10 << endl;
		ofsSumm << " #isin (#trades > 0 ) " << nisin_t0 << endl;

		tsOutQ.WriteBIN( idate, output_dir_, true );
		tsOutT.WriteBIN( idate, output_dir_, true );
		tsOutO.WriteBIN( idate, output_dir_, true );

		QuoteTime today(idate, 200000, "GMT");
		idate = (int)ex.NextOpen(today).Date();
	}

	return;
}

void DLoopLseBBO_n::finish()
{
	return;
}

void DLoopLseBBO_n::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void DLoopLseBBO_n::set_input_dir( string s )
{
	input_dir_ = s;
	return;
}

void DLoopLseBBO_n::set_output_dir( string s )
{
	output_dir_ = s;
	return;
}

void DLoopLseBBO_n::set_exCode( int code )
{
	exCode_ = code;
	return;
}