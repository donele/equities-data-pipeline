#include <jl_tickData/DBookToBBOspread.h>
#include <jl_lib/SpreadBook.h>
#include <jl_lib/InputCounter.h>
#include "optionlibs/TickData.h"
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GEX.h>
#include <vector>
#include <algorithm>
#include <string>
using namespace std;

DBookToBBOspread::DBookToBBOspread(string market, int nDivIn, int nDivOut, int iDivOut, bool uncross)
:nDivIn_(nDivIn),
nDivOut_(nDivOut),
iDivOut_(iDivOut),
verbose_(false),
uncross_(uncross),
longTicker_(mto::longTicker(market)),
lot_(1),
market_(market),
input_dir_(""),
output_dir_("")
{}

DBookToBBOspread::~DBookToBBOspread()
{}

void DBookToBBOspread::day_loop(int startDay, int lastDay)
{
	int idate = (int)GEX::Instance()->get(market_)->NextOpen( QuoteTime(startDay, 040000, mto::tz(market_)) ).Date();
	for( ; idate <= lastDay; idate = (int)GEX::Instance()->get(market_)->NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		msecOpen_ = mto::msecOpen(market_, idate);
		msecClose_ = mto::msecClose(market_, idate);

		TickStorage<QuoteInfo> tsOutQ;
		TickAccessMulti<OrderDataSpread> taO;
		InputCounter ic("#orders read:", 10);

		// n input directories.
		cout << "idate = " << idate << endl;
		for( int n=0; n<nDivIn_; ++n )
		{
			char indir [100];
			if( nDivIn_ == 1 )
				sprintf( indir, "%s", input_dir_.c_str() );
			else
				sprintf( indir, "%s\\%d", input_dir_.c_str(), n+1 );

			cout << "Input dir " << indir << endl;
			taO.AddRoot(indir, longTicker_);
		}

		// Read OrderData
		vector<string> names;
		int ntickers = 0;
		taO.GetNames(idate, &names);
		for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
		{
			string symbol = *it;
			if( !ticker_.empty() && symbol != ticker_ )
				continue;
			if( get_iDiv(symbol) != iDivOut_ )
				continue;

			TickSeries<OrderDataSpread> tsO;
			OrderDataSpread order;
			SpreadBook book(uncross_);

			ofstream ofs;
			if( verbose_ )
			{
				char buf[100];
				sprintf( buf, "orders_%d_%s.txt", idate, symbol.c_str() );
				ofs.open(buf);
			}

			taO.GetTickSeries( symbol.c_str(), idate, &tsO );
			int nTicks = tsO.NTicks();

			int n_symbol_quote = 0;
			TickSeries<QuoteInfo> tsQ;
			QuoteInfo last_quote;
			QuoteInfo quote;
			quote.askEx = mto::code(market_)[0];
			quote.bidEx = mto::code(market_)[0];
			tsO.StartRead();
			for( int u=0; u<nTicks; ++u )
			{
				tsO.Read(&order);
				++ic;
				if( verbose_ )
					ofs << order << endl;

				// update book
				if( !book.update(order) )
				{
					//cerr << idate << " " << symbol << " " << order.msecs << endl;
					//cerr << book << endl;
				}

				// update the quote
				if( book.get_quote(quote, lot_) )
				{
					if( last_quote.msecs > 0 && last_quote.msecs < quote.msecs )
					{
						tsQ.Write(last_quote);
						if( last_quote.msecs > msecOpen_ + 5*60*1000 && last_quote.msecs < msecClose_ )
							++n_symbol_quote;
					}
					last_quote = quote;
				}
			}
			if( nTicks > 0 )
			{
				tsQ.Write(last_quote);
				tsOutQ.Import(symbol, tsQ);
				++ntickers;
			}

			//if( n_symbol_quote > 0 )
			//{
			//	tsOutQ.Import(symbol, tsQ);
			//	++ntickers;
			//}
		}

		string outdir = get_outdir();
		cout << "Writing tick data at " << outdir << endl;
		cout << "#tickers: " << ntickers << endl;
		tsOutQ.WriteBIN( idate, outdir, longTicker_ );
	}

	return;
}

void DBookToBBOspread::finish()
{
	return;
}

void DBookToBBOspread::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void DBookToBBOspread::set_input_dir( string s )
{
	input_dir_ = s;
	return;
}

void DBookToBBOspread::set_output_dir( string s )
{
	output_dir_ = s;
	return;
}

void DBookToBBOspread::set_ticker( string ticker )
{
	ticker_ = ticker;
	return;
}

string DBookToBBOspread::get_outdir()
{
	char dir[100];
	if( nDivOut_ > 1 )
	{
		sprintf( dir, "%s\\%d", output_dir_.c_str(), iDivOut_ );
	}
	else if( nDivOut_ == 1 )
		sprintf( dir, "%s", output_dir_.c_str() );

	return static_cast<string>(dir);
}

int DBookToBBOspread::get_iDiv(string& s)
{
	int sum = 0;
	int sz = s.size();
	for( int i=0; i<sz; ++i )
		sum += s[i];

	return sum % nDivOut_ + 1;
}