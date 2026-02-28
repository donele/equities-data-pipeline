#include "optionlibs/TickData.h"
#include <jl_tickData/DokLive.h>
#include <jl_tickData/OOKlive.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

DokLive::DokLive( string market, bool bbo, bool book, bool comb, bool test, bool useAllTickers )
:test_(test),
bbo_(bbo),
book_(book),
comb_(comb),
useAllTickers_(useAllTickers),
do_quoteRat_(true),
market_(market),
longTicker_(mto::longTicker(market)),
n_ticker_min_(1),
min_symbol_trade_(0),
min_symbol_quote_(0),
nsymbol_xtrade_(0),
nsymbol_xquote_(0),
xtrade_(0),
xquote_(0),
interval_(10), // seconds
interval_trade_(10),
max_gap_length_(100), // seconds
max_badQuote_length_(200),
max_frac_bad_ticker_(0.1),
max_frac_cross_time_(1e-4),
max_msecs_single_cross_(0),
max_msecs_ticker_cross_(0),
bin_dir_("")
{}

DokLive::~DokLive()
{}

void DokLive::day_loop( int startDay, int lastDay )
{
	Exchange ex(mto::ex(market_));
	QuoteTime today(startDay, 040000, mto::tz(market_));
	int idate = (int)ex.NextOpen(today).Date();
	int idate_prev = (int)ex.PrevClose(today).Date();
	for(; idate <= lastDay; idate = (int)ex.NextOpen( QuoteTime(idate, 200000, mto::tz(market_)) ).Date() )
	{
		set_params(idate);
		set<string> valid_symbols;

		if( !useAllTickers_ )
		{
			// Equity type securities from previous day.
			{
				string cmd = (string)" select " + mto::ts(market_) + " from stockCharacteristics "
					+ " where " + mto::selChara(market_, idate_prev)
					+ " and " + mto::selType(market_);
				vector<vector<string> > vv;
				GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);
				for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
				{
					string symbol = trim( (*it)[0] );
					if( !symbol.empty() )
						valid_symbols.insert(symbol);
				}
			}

			// Equity type securities from QAI.
			if( valid_symbols.empty() )
			{
				//if( mto::region(market_) == "E" || mto::region(market_) == "A" || mto::regino(market_) == "M" )
				if( mto::isInternational(market_) )
				{
					string cmd = (string)"SELECT i.Ticker "
						+ " FROM GPrcval v inner join Gprcinfo2 i on v.Code = i.Code "
						+ " where " + mto::selInfo(market_)
						+ " and " + mto::selVal(market_)
						+ " and " + mto::selType(market_)
						+ " and v.Date_ = " + itoq(idate_prev);
					vector<vector<string> > vv;
					GODBC::Instance()->get("qai")->ReadTable(cmd, &vv);
					for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
					{
						string symbol = trim( (*it)[0] );

						if( idate_prev <= 20080404 && ("H" == market_ || "AH" == market_ ) )
							symbol = HK_4digit(symbol);

						if( !symbol.empty() )
							valid_symbols.insert(symbol);
					}
				}
			}
		}

		// Inuniverse from chara.
		vector<string> tickers_inuniverse;
		{
			string cmd = (string)" select " + mto::ts(market_) + " from stockCharacteristics "
				+ " where " + mto::selChara(market_, idate)
				+ " and inUniverse = 1 ";
			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd, &vv);

			for(vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string ticker = trim((*it)[0]);
				if( !ticker.empty() )
					tickers_inuniverse.push_back(ticker);
			}
			sort(tickers_inuniverse.begin(), tickers_inuniverse.end());
		}

		bool do_trade = comb_ || bbo_;
		OOKlive* ook = new OOKlive(market_, interval_, interval_trade_, do_trade, do_quoteRat_, idate, tickers_inuniverse);
		set_valid_symbols(valid_symbols);

		ook->require_nsymbol_trade( min_symbol_trade_ );
		ook->require_nsymbol_quote( min_symbol_quote_ );
		ook->require_nsymbol_xtrade( nsymbol_xtrade_, xtrade_ );
		ook->require_nsymbol_xquote( nsymbol_xquote_, xquote_ );
		ook->set_max_gap_length( max_gap_length_ );
		ook->set_max_badQuote_length( max_badQuote_length_ );
		ook->set_max_frac_bad_ticker( max_frac_bad_ticker_ );
		ook->set_max_frac_cross_time( max_frac_cross_time_ );
		ook->set_max_msecs_single_cross( max_msecs_single_cross_ );
		ook->set_max_msecs_ticker_cross( max_msecs_ticker_cross_ );

		bool data = read_binary( bin_dir_, idate, ook, longTicker_, n_ticker_min_ );
		if( !test_ )
		{
			int qc = 0;
			int es = 0;
			int dataOK = 0;
			string message = "";
			if( data )
			{
				qc = ook->get_quoteContinuous();
				es = ook->get_enoughStock();
				if( 1 == qc && 1 == es )
					dataOK = 1;

				string temp_message = ook->get_message();
				int size_message = temp_message.size();
				if( size_message <= 50 )
					message = temp_message;
				else
					message = temp_message.substr(0, 48) + "..";
			}
			else
				message = "Error reading tick data.";

			// Manual adjusts.
			if( "EL" == market_ && idate == 20081103 && book_ )
			{
				dataOK = 0;
				message = "missing data";
			}

			if( "CP" == market_ && idate == 20090507 )
				dataOK = 0;

			if( "EZ" == market_ && idate >= 20091116 && idate <= 20091120 ) // one sided book.
				dataOK = 0;

			if( comb_ )
			{
				write_db_main( idate, qc, es, dataOK, (string)"");
				write_db_book( idate, dataOK, message);
			}
			else
			{
				if( bbo_ )
					write_db_main( idate, qc, es, dataOK, message);
				else if( book_ )
					write_db_book( idate, dataOK, message);
			}
		}

		delete ook;
	}

	return;
}

void DokLive::set_params(int idate)
{
	if( isECN(market_ ) )
		do_quoteRat_ = false;

	if( comb_ || bbo_ )
	{
		bin_dir_ = mto::bindir(market_, idate);

		if( "EA" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 65;
				min_symbol_quote_ = 65;
				nsymbol_xtrade_ = 50;
				nsymbol_xquote_ = 45;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_ = 20;
				interval_trade_ = 20;
			}
			else if( idate >= 20080407 && (idate < 20081006 || idate > 20081010) ) // live feed
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 120;
				nsymbol_xtrade_ = 60;
				nsymbol_xquote_ = 70;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081006 ) // live feed during the meltdown
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 120;
				nsymbol_xtrade_ = 60;
				nsymbol_xquote_ = 70;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EB" == market_ )
		{
			max_badQuote_length_ = 2000;
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 35;
				min_symbol_quote_ = 35;
				nsymbol_xtrade_ = 25;
				nsymbol_xquote_ = 15;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_ = 20;
				interval_trade_ = 40;
			}
			else if( idate >= 20080407 && (idate < 20081006 || idate > 20081010) ) // live feed
			{
				min_symbol_trade_ = 80;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 40;
				nsymbol_xquote_ = 40;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 40;
				max_frac_cross_time_ = 5e-3;
			}
			else if( idate >= 20081006 ) // live feed during the meltdown
			{
				min_symbol_trade_ = 80;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 40;
				nsymbol_xquote_ = 40;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 100000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 40;
				max_frac_cross_time_ = 5e-3;
			}
			else
				exit(1);
		}
		else if( "EI" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 13;
				min_symbol_quote_ = 13;
				nsymbol_xtrade_ = 10;
				nsymbol_xquote_ = 10;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_ = 40;
				interval_trade_ = 80;
			}
			else if( idate >= 20080407 & (idate < 20081006 || idate > 20081010) ) // live feed
			{
				min_symbol_trade_ = 25;
				min_symbol_quote_ = 25;
				nsymbol_xtrade_ = 15;
				nsymbol_xquote_ = 15;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_ = 20;
				interval_trade_ = 60;
				max_frac_cross_time_ = 5e-3;
			}
			else if( idate >= 20081006 ) // live feed during the meltdown
			{
				min_symbol_trade_ = 25;
				min_symbol_quote_ = 25;
				nsymbol_xtrade_ = 15;
				nsymbol_xquote_ = 15;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 300000;
				max_msecs_ticker_cross_ = 300000;

				interval_ = 20;
				interval_trade_ = 60;
				max_frac_cross_time_ = 5e-3;
			}
			else
				exit(1);
		}
		else if( "EP" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 230;
				min_symbol_quote_ = 230;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 170;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( (idate >= 20080407 && idate < 20081006) || (idate > 20081010 & idate < 20090505) ) // live feed
			{
				min_symbol_trade_ = 450;
				min_symbol_quote_ = 500;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081006 && idate <= 20081010 ) // live feed during the meltdown
			{
				min_symbol_trade_ = 450;
				min_symbol_quote_ = 500;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 100000;
				max_msecs_ticker_cross_ = 300000;
			}
			else if( idate >= 20090505 )
			{
				min_symbol_trade_ = 420;
				min_symbol_quote_ = 450;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 150;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 100000;
				max_msecs_ticker_cross_ = 300000;
			}
			else
				exit(1);
		}
		else if( "EF" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 300;
				min_symbol_quote_ = 300;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080407 ) // live feed
			{
				min_symbol_trade_ = 360;
				min_symbol_quote_ = 400;
				nsymbol_xtrade_ = 180;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EL" == market_ )
		{
			if( idate >= 20060301 && idate <= 20070531 ) // order book data
			{
				min_symbol_trade_ = 700;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 300;
				nsymbol_xquote_ = 300;
				xtrade_ = 80;
				xquote_ = 300;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20070601 && idate <= 20071031 ) // order book data (2)
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 900;
				nsymbol_xtrade_ = 300;
				nsymbol_xquote_ = 300;
				xtrade_ = 200;
				xquote_ = 600;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20071101 && (idate < 20081006 || idate > 20081010) ) // live feed
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 400;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081006 ) // live feed during the meltdown
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 400;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 100000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "ED" == market_ )
		{
			if( idate >= 20070401 && idate < 20081222 ) // Reuters historical
			{
				min_symbol_trade_ = 90;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 70;
				nsymbol_xquote_ = 60;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.4;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081222 ) // Quanthouse
			{
				min_symbol_trade_ = 80;
				min_symbol_quote_ = 80;
				nsymbol_xtrade_ = 60;
				nsymbol_xquote_ = 40;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.4;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EM" == market_ )
		{
			if( idate >= 20070401 && idate < 20081222 ) // Reuters historical
			{
				min_symbol_trade_ = 200;
				min_symbol_quote_ = 200;
				nsymbol_xtrade_ = 160;
				nsymbol_xquote_ = 100;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081222 ) // Quanthouse
			{
				min_symbol_trade_ = 250;
				min_symbol_quote_ = 250;
				nsymbol_xtrade_ = 160;
				nsymbol_xquote_ = 110;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EZ" == market_ )
		{
			max_badQuote_length_ = 1500;

			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_trade_ = 160;
				min_symbol_quote_ = 160;
				nsymbol_xtrade_ = 70;
				nsymbol_xquote_ = 60;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 20;
			}
			else if( idate >= 20080725 && idate < 20080900 ) // Quanthouse data
			{
				min_symbol_trade_ = 200;
				min_symbol_quote_ = 250;
				nsymbol_xtrade_ = 75;
				nsymbol_xquote_ = 130;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 20;
			}
			else if( idate > 20080900 ) // Quanthouse data
			{
				min_symbol_trade_ = 180;
				min_symbol_quote_ = 220;
				nsymbol_xtrade_ = 75;
				nsymbol_xquote_ = 100;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 20;
			}
			else
				exit(1);
		}
		else if( "EO" == market_ )
		{
			if( idate >= 20070401 && idate < 20081222 ) // Reuters historical
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 100;
				nsymbol_xtrade_ = 60;
				nsymbol_xquote_ = 40;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081222 ) // Quanthouse
			{
				min_symbol_trade_ = 150;
				min_symbol_quote_ = 150;
				nsymbol_xtrade_ = 60;
				nsymbol_xquote_ = 35;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EX" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_trade_ = 20;
				min_symbol_quote_ = 20;
				nsymbol_xtrade_ = 20;
				nsymbol_xquote_ = 20;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_trade_ = 30;
				min_symbol_quote_ = 30;
				nsymbol_xtrade_ = 30;
				nsymbol_xquote_ = 30;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EC" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 100;
				nsymbol_xtrade_ = 55;
				nsymbol_xquote_ = 35;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				max_badQuote_length_ = 500;

				min_symbol_trade_ = 100;
				min_symbol_quote_ = 100;
				nsymbol_xtrade_ = 20;
				nsymbol_xquote_ = 20;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EW" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_trade_ = 250;
				min_symbol_quote_ = 250;
				nsymbol_xtrade_ = 120;
				nsymbol_xquote_ = 100;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_trade_ = 250;
				min_symbol_quote_ = 250;
				nsymbol_xtrade_ = 120;
				nsymbol_xquote_ = 90;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EY" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_trade_ = 90;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 50;
				nsymbol_xquote_ = 35;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_trade_ = 80;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 45;
				nsymbol_xquote_ = 35;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "ET" == market_ ) // Turquoise
		{
			if( idate >= 20090709 )
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 1000;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 600;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EH" == market_ ) // EU Chi-X
		{
			if( idate >= 20081103 ) // Downloaded from the exchange
			{
				min_symbol_trade_ = 400;
				min_symbol_quote_ = 500;
				nsymbol_xtrade_ = 50;
				nsymbol_xquote_ = 35;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "AT" == market_ ) // Tokyo
		{
			if( idate >= 20061201 && idate <= 20071131 ) // historical data
			{
				min_symbol_trade_ = 2300;
				min_symbol_quote_ = 2300;
				nsymbol_xtrade_ = 1000;
				nsymbol_xquote_ = 800;
				xtrade_ = 100;
				xquote_ = 500;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20071200 && idate <= 20080430 ) // historical data (2)
			{
				min_symbol_trade_ = 1700;
				min_symbol_quote_ = 1700;
				nsymbol_xtrade_ = 1000;
				nsymbol_xquote_ = 800;
				xtrade_ = 100;
				xquote_ = 500;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20070501 && idate < 20080900 ) // live data (2) better quality
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 1500;
				nsymbol_xquote_ = 1200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
				//max_frac_cross_time_ = 5e-3;
			}
			else if( idate >= 20080900 && (idate < 20081006 || idate > 20081010) ) // live data (3)
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 1500;
				nsymbol_xquote_ = 1200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
				//max_frac_cross_time_ = 5e-3;
			}
			else if( idate >= 20081006 ) // live data during the meltdown
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 1500;
				nsymbol_xquote_ = 1200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 5*60*1000 + 10*1000;
				max_msecs_ticker_cross_ = 5*60*1000 + 10*1000;
				max_frac_cross_time_ = 5e-3;
			}
			else
				exit(1);
		}
		else if( "AH" == market_ ) // Hong Kong
		{
			if( idate >= 20070301 && idate <= 20090227 ) // historical data
			{
				min_symbol_trade_ = 600;
				min_symbol_quote_ = 600;
				nsymbol_xtrade_ = 280;
				nsymbol_xquote_ = 160;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20090302 ) // live data
			{
				min_symbol_trade_ = 500;
				min_symbol_quote_ = 500;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AS" == market_ ) // Sydney
		{
			if( idate > 20070401 && idate < 20080311 ) // Reuters historical
			{
				min_symbol_trade_ = 700;
				min_symbol_quote_ = 700;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20080311 && idate < 20080723) // live data
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20080723 && idate < 20081200 ) // live data (2)
			{
				min_symbol_trade_ = 600;
				min_symbol_quote_ = 600;
				nsymbol_xtrade_ = 300;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20081200 ) // live data (3)
			{
				min_symbol_trade_ = 550;
				min_symbol_quote_ = 550;
				nsymbol_xtrade_ = 300;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AG" == market_ ) // Singapore
		{
			if( idate >= 20070401 ) // Reuters historical data
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 60;
				nsymbol_xtrade_ = 40;
				nsymbol_xquote_ = 15;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AK" == market_ ) // Korea main market
		{
			if( idate >= 20070401 ) // Reuters historical data
			{
				min_symbol_trade_ = 600;
				min_symbol_quote_ = 600;
				nsymbol_xtrade_ = 500;
				nsymbol_xquote_ = 300;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AQ" == market_ ) // Korea venture market
		{
			if( idate >= 20070401 ) // Reuters historical data
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 800;
				nsymbol_xquote_ = 400;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "CC" == market_ ) // Canadian ECN Chi-X
		{
			if( idate >= 20090217 )
			{
				min_symbol_trade_ = 200;
				min_symbol_quote_ = 250;
				nsymbol_xtrade_ = 70;
				nsymbol_xquote_ = 80;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.4;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 2000;

				interval_ = 20;
				interval_trade_ = 40;
			}
			else
				exit(1);
		}
		else if( "CH" == market_ ) // Canadian ECN Alpha
		{
			if( idate >= 20090901 )
			{
				min_symbol_trade_ = 300;
				min_symbol_quote_ = 600;
				nsymbol_xtrade_ = 120;
				nsymbol_xquote_ = 120;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 2000;
			}
			else
				exit(1);
		}
		else if( "CO" == market_ ) // Canadian ECN Omega
		{
			if( idate >= 20090217 )
			{
				min_symbol_trade_ = 15;
				min_symbol_quote_ = 60;
				nsymbol_xtrade_ = 0;
				nsymbol_xquote_ = 0;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 2000;

				interval_ = 3000;
				interval_trade_ = 6000;
			}
			else
				exit(1);
		}
		else if( "CP" == market_ ) // Canadian ECN Pure
		{
			if( idate >= 20090217 )
			{
				min_symbol_trade_ = 150;
				min_symbol_quote_ = 300;
				nsymbol_xtrade_ = 30;
				nsymbol_xquote_ = 80;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 2000;

				interval_ = 100;
				interval_trade_ = 200;
			}
			else
				exit(1);
		}
		else
			exit(1);
	}
	else if( book_ )
	{
		bin_dir_ = mto::bindirBook(market_, idate);

		if( "EA" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 120;
				nsymbol_xtrade_ = 70;
				nsymbol_xquote_ = 70;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080407 ) // live feed
			{
				min_symbol_trade_ = 100;
				min_symbol_quote_ = 120;
				nsymbol_xtrade_ = 70;
				nsymbol_xquote_ = 70;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EB" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 80;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 40;
				nsymbol_xquote_ = 40;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 20;
			}
			else if( idate >= 20080407 ) // live feed
			{
				min_symbol_trade_ = 80;
				min_symbol_quote_ = 90;
				nsymbol_xtrade_ = 40;
				nsymbol_xquote_ = 40;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_trade_ = 20;
			}
			else
				exit(1);
		}
		else if( "EI" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 25;
				min_symbol_quote_ = 25;
				nsymbol_xtrade_ = 15;
				nsymbol_xquote_ = 15;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_ = 20;
				interval_trade_ = 60;
			}
			else if( idate >= 20080407 ) // live feed
			{
				min_symbol_trade_ = 25;
				min_symbol_quote_ = 25;
				nsymbol_xtrade_ = 15;
				nsymbol_xquote_ = 15;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;

				interval_ = 20;
				interval_trade_ = 60;
			}
			else
				exit(1);
		}
		else if( "EP" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 450;
				min_symbol_quote_ = 550;
				nsymbol_xtrade_ = 250;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.15;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080407 && idate < 20090505 ) // live feed
			{
				min_symbol_trade_ = 450;
				min_symbol_quote_ = 500;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.15;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20090505 )
			{
				min_symbol_trade_ = 420;
				min_symbol_quote_ = 450;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 150;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 100000;
				max_msecs_ticker_cross_ = 300000;
			}
			else
				exit(1);
		}
		else if( "EF" == market_ )
		{
			if( idate >= 20070401 && idate < 20080407 ) // Reuters historical
			{
				min_symbol_trade_ = 480;
				min_symbol_quote_ = 520;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080407 ) // live feed
			{
				min_symbol_trade_ = 480;
				min_symbol_quote_ = 520;
				nsymbol_xtrade_ = 200;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EL" == market_ )
		{
			if( idate >= 20060301 && idate <= 20071031 ) // historical L2
			{
				min_symbol_trade_ = 700;
				min_symbol_quote_ = 700;
				nsymbol_xtrade_ = 300;
				nsymbol_xquote_ = 260;
				xtrade_ = 20;
				xquote_ = 200;
			}
			else if( idate >= 20071101 ) // live feed
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 500;
				nsymbol_xquote_ = 400;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "ED" == market_ )
		{
			if( idate >= 20070401 && idate < 20081222 ) // Reuters historical
			{
				min_symbol_quote_ = 90;
				nsymbol_xquote_ = 60;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.4;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081222 ) // Quanthouse
			{
				min_symbol_quote_ = 80;
				nsymbol_xquote_ = 40;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.4;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EM" == market_ )
		{
			if( idate >= 20070401 && idate < 20081222 ) // Reuters historical
			{
				min_symbol_quote_ = 200;
				nsymbol_xquote_ = 100;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081222 ) // Quanthouse
			{
				min_symbol_quote_ = 200;
				nsymbol_xquote_ = 100;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EZ" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_quote_ = 160;
				nsymbol_xquote_ = 70;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_quote_ = 220;
				nsymbol_xquote_ = 100;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EO" == market_ )
		{
			if( idate >= 20070401 && idate < 20081222 ) // Reuters historical
			{
				min_symbol_quote_ = 100;
				nsymbol_xquote_ = 35;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20081222 )
			{
				min_symbol_quote_ = 100;
				nsymbol_xquote_ = 35;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EX" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_quote_ = 20;
				nsymbol_xquote_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_quote_ = 30;
				nsymbol_xquote_ = 30;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EC" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_quote_ = 100;
				nsymbol_xquote_ = 40;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				max_badQuote_length_ = 500;

				min_symbol_quote_ = 100;
				nsymbol_xquote_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EW" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_quote_ = 240;
				nsymbol_xquote_ = 90;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_quote_ = 250;
				nsymbol_xquote_ = 80;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "EY" == market_ )
		{
			if( idate >= 20070401 && idate < 20080725 ) // Reuters historical
			{
				min_symbol_quote_ = 90;
				nsymbol_xquote_ = 40;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else if( idate >= 20080725 ) // Quanthouse data
			{
				min_symbol_quote_ = 90;
				nsymbol_xquote_ = 35;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 100000;
			}
			else
				exit(1);
		}
		else if( "AT" == market_ ) // Tokyo
		{
			if( idate >= 20061201 && idate <= 20071131 ) // historical data
			{
				min_symbol_trade_ = 2300;
				min_symbol_quote_ = 2300;
				nsymbol_xtrade_ = 1000;
				nsymbol_xquote_ = 800;
				xtrade_ = 100;
				xquote_ = 500;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20071201 && idate <= 20080430 ) // historical data (2)
			{
				min_symbol_trade_ = 1700;
				min_symbol_quote_ = 1700;
				nsymbol_xtrade_ = 1000;
				nsymbol_xquote_ = 800;
				xtrade_ = 100;
				xquote_ = 500;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20071201 && idate < 20080311 ) // live data (1)
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 1500;
				nsymbol_xquote_ = 1300;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 300000;
				max_msecs_ticker_cross_ = 600000;
				max_frac_cross_time_ = 5e-3;
			}
			else if( idate >= 20080311 && (idate < 20081006 || idate > 20081010) ) // live data (2)
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 1500;
				nsymbol_xquote_ = 1200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
				max_frac_cross_time_ = 5e-3;
			}
			else if( idate >= 20081006 ) // live data during the meltdown
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 1500;
				nsymbol_xquote_ = 1200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.3;
				max_msecs_single_cross_ = 5*60*1000 + 10*1000;
				max_msecs_ticker_cross_ = 5*60*1000 + 10*1000;
				max_frac_cross_time_ = 5e-3;
			}
			else
				exit(1);
		}
		else if( "AH" == market_ ) // Hong Kong
		{
			if( idate >= 20070301 && idate <= 20090227 ) // historical data
			{
				min_symbol_trade_ = 600;
				min_symbol_quote_ = 600;
				nsymbol_xtrade_ = 280;
				nsymbol_xquote_ = 160;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20090302 ) // live data
			{
				min_symbol_trade_ = 500;
				min_symbol_quote_ = 500;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AS" == market_ ) // Sydney
		{
			if( idate > 20070401 && idate < 20080311 ) // Reuters historical
			{
				min_symbol_trade_ = 700;
				min_symbol_quote_ = 700;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20080311 && idate < 20080723) // live data
			{
				min_symbol_trade_ = 800;
				min_symbol_quote_ = 800;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 250;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else if( idate >= 20080723 ) // live data (2)
			{
				min_symbol_trade_ = 650;
				min_symbol_quote_ = 650;
				nsymbol_xtrade_ = 400;
				nsymbol_xquote_ = 200;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AG" == market_ ) // Singapore
		{
			if( idate >= 20070401) // Reuters historical data
			{
				min_symbol_quote_ = 60;
				nsymbol_xquote_ = 15;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
		}
		else if( "AK" == market_ ) // Korea main market
		{
			if( idate >= 20070401 ) // Reuters historical data
			{
				min_symbol_quote_ = 600;
				nsymbol_xquote_ = 300;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		else if( "AQ" == market_ ) // Korea venture market
		{
			if( idate >= 20070401 ) // Reuters historical data
			{
				min_symbol_quote_ = 800;
				nsymbol_xquote_ = 400;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.1;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 10000;
			}
			else
				exit(1);
		}
		/*
		else if( "CJ" == market_ ) // Toronto Level-2 book
		{
			if( idate >= 20070726 ) // live data
			{
				min_symbol_trade_ = 2000;
				min_symbol_quote_ = 2000;
				nsymbol_xtrade_ = 900;
				nsymbol_xquote_ = 600;
				xtrade_ = 20;
				xquote_ = 200;

				max_frac_bad_ticker_ = 0.2;
				max_msecs_single_cross_ = 1000;
				max_msecs_ticker_cross_ = 2000;
			}
			else
				exit(1);
		}*/
		else
			exit(1);
	}

	return;
}

void DokLive::write_db_main( int idate, int qc, int es, int dataOK, const string& message)
{
	//if( mto::region(market_) == "E" || mto::region(market_) == "A" || mto::region(market_) == "M"
	if( mto::isInternational(market_)
		|| "CC" == market_ || "CH" == market_ || "CO" == market_ || "CP" == market_ )
	{
		//read from table
		vector<vector<string> > records;
		string cmd0 = (string)"select idate from tickDataOK "
			+ " where idate = " + itos(idate)
			+ " and market = " + quoteN(mto::code(market_));
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

		if( 0 == records.size() )
		{
			// insert into tickDataOK
			string cmd0 = (string)"insert into tickDataOK "
				+ " (idate, market, quoteContinuous, enoughStock, dataOK, remark) "
				+ " VALUES (" + itos(idate) + ", "
				+ quoteN(mto::code(market_)) + ", "
				+ itos(qc) + ", "
				+ itos(es) + ", "
				+ itos(dataOK) + ", "
				+ quoteN(message) + ")";
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd0.c_str());
		}
		else
		{
			// update tickDataOK
			string cmd0 = (string)"update tickDataOK "
				+ " set quoteContinuous = " + itos(qc) + ", "
				+ " enoughStock = " + itos(es) + ", "
				+ " dataOK = " + itos(dataOK) + ", "
				+ " remark = " + quoteN(message)
				+ " where idate = " + itos(idate)
				+ " and market = " + quoteN(mto::code(market_));
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd0.c_str());
		}
	}

	return;
}

void DokLive::write_db_book( int idate, int dataOK, const string& message)
{
	if( ("T" == market_ || "AT" == market_) && idate >= 20080418 && idate <= 20080502 )
		dataOK = 0;
	if( ("S" == market_ || "AS" == market_) && idate >= 20080422 && idate <= 20080502 )
		dataOK = 0;

	//if( mto::region(market_) == "E" || mto::region(market_) == "A" || mto::region(market_) == "M"
	if( mto::isInternational(market_)
		|| "CC" == market_ || "CH" == market_ || "CO" == market_ || "CP" == market_ )
	{
		//read from table
		vector<vector<string> > records;
		string cmd0 = (string)"select idate from tickDataOK "
			+ " where idate = " + itos(idate);
		GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmd0, &records);

		if( 0 == records.size() )
		{
			// insert into tickDataOK
			string cmd0 = (string)"insert into tickDataOK "
				+ " (idate, bookDataOK, bookRemark) "
				+ " VALUES (" + itos(idate) + ", "
				+ itos(dataOK) + ", "
				+ quoteN(message) + ") ";
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd0.c_str());
		}
		else
		{
			// update tickDataOK
			string cmd0 = (string)"update tickDataOK "
				+ " set bookDataOK = " + itos(dataOK) + ", "
				+ " bookRemark = " + quoteN(message)
				+ " where idate = " + itos(idate)
				+ " and market = " + quoteN(mto::code(market_));
			GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd0.c_str());
		}
	}

	return;
}
