#include <HModDataOK/HDataOK.h>
#include <HLib.h>
#include <jl_lib.h>
#include <map>
#include <string>
using namespace std;

HDataOK::HDataOK(string moduleName, multimap<string, string>& conf)
:HModule(moduleName),
useAllTickers_(false),
printOnly_(false),
verbose_(0)
{
	if( conf.count("printOnly") )
		printOnly_ = conf.find("printOnly")->second == "true";
	if( conf.count("useAllTickers") )
		useAllTickers_ = conf.find("useAllTickers")->second == "true";
	if( conf.count("verbose") )
		verbose_ = atoi( conf.find("verbose")->second.c_str() );

	set_params_default();
}

HDataOK::~HDataOK()
{}

void HDataOK::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	return;
}

void HDataOK::beginMarket()
{
	return;
}

void HDataOK::beginDay()
{
	int idate = HEnv::Instance()->idate();
	string market = HEnv::Instance()->market();

	QuoteTime today(idate, 040000, mto::tz(market));
	int idate_prev = (int)GEX::Instance()->get(market)->PrevClose(today).Date();
	int idate_week_before = (int)GEX::Instance()->get(market)->PrevClose( today - RealTime(7.0) ).Date();

	valid_symbols_.clear();
	if( "CL" != market && !useAllTickers_ )
	{
		// Select some security types from previous week.
		{
			/*string cmd = (string)" select distinct " + mto::compTicker(market) + " from stockCharacteristics "
				+ " where " + mto::selChara(market, idate_week_before, idate_prev)
				+ " and " + mto::selType(market);*/
			string cmd = (string)" select distinct " + mto::compTicker(market) + " from stockCharacteristics "
				+ " where " + mto::selChara(market, idate_week_before, idate_prev);
			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string symbol = trim( (*it)[0] );
				if( !symbol.empty() )
					valid_symbols_.insert(symbol);
			}
		}
	}

	equity_symbols_.clear();
	if( "CL" != market && !useAllTickers_ )
	{
		// Select some security types from previous week.
		{
			string cmd = (string)" select distinct " + mto::compTicker(market) + " from stockCharacteristics "
				+ " where " + mto::selChara(market, idate_week_before, idate_prev)
				+ " and " + mto::selTypeTight(market);

			vector<vector<string> > vv;
			GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
			for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
			{
				string symbol = trim( (*it)[0] );
				if( !symbol.empty() )
					equity_symbols_.insert(symbol);
			}
		}
	}

	if( "CL" != market )
		univ_tickers_ = get_univ_tickers(market, idate);

	set_params(market, idate);

	contQuote_ = OKContinuous(market, idate);
	contTrade_ = OKContinuous(market, idate);
	enoughStockQuote_ = OKEnoughStock(market, idate);
	enoughStockTrade_ = OKEnoughStock(market, idate);
	badQuotes_ = OKBadQuotes(market, idate);
	badSymbols_ = OKBadSymbols(market, idate);
	discontSymbols_ = OKDiscontinuousSymbols(market, idate);
	timeStampOrder_ = OKTimeStamp(market, idate);
	timeStampTrade_ = OKTimeStamp(market, idate);

	return;
}

void HDataOK::beginTicker(string ticker)
{
	if( valid_symbols_.empty() || valid_symbols_.count(ticker) )
	{
		int idate = HEnv::Instance()->idate();
		string market = HEnv::Instance()->market();

		bool inuniv = binary_search(univ_tickers_.begin(), univ_tickers_.end(), ticker);
		bool isEquity = binary_search(equity_symbols_.begin(), equity_symbols_.end(), ticker);

		// Read Order
		const TickSeries<OrderData>* ptsO = static_cast<const TickSeries<OrderData>*>(HEvent::Instance()->get(ticker, "orders"));
		/* timeStampOrder_.processTicker(ptsO, ticker, isEquity); */
		timeStampOrder_.processTicker(ptsO, ticker, inuniv);

		// Read Quote
		const TickSeries<QuoteInfo>* ptsQ = static_cast<const TickSeries<QuoteInfo>*>(HEvent::Instance()->get(ticker, "quotes"));
		enoughStockQuote_.processTicker(ptsQ, ticker);
		contQuote_.processTicker(ptsQ);
		badQuotes_.processTicker(ptsQ, ticker, inuniv);
		badSymbols_.processTicker(ptsQ, ticker, inuniv);
		discontSymbols_.processTicker(ptsQ, ticker, inuniv);

		// Read Trade
		const TickSeries<TradeInfo>* ptsT = static_cast<const TickSeries<TradeInfo>*>(HEvent::Instance()->get(ticker, "trades"));
		/* timeStampTrade_.processTicker(ptsT, ticker, isEquity); */
		timeStampTrade_.processTicker(ptsT, ticker, inuniv);
		enoughStockTrade_.processTicker<TradeInfo>(ptsT, ticker);
		contTrade_.processTicker(ptsT);
	}

	return;
}

void HDataOK::endTicker(string ticker)
{
	return;
}

void HDataOK::endDay()
{
	string market = HEnv::Instance()->market();
	int idate = HEnv::Instance()->idate();

	string message = "";

	// Continuous.
	string message_quote = "";
	bool contQuote = contQuote_.isGood(message_quote, min_count_quote_, max_gap_length_quote_, max_gap_length_sum_quote_, "Q");

	string message_trade = "";
	bool contTrade = true;
	if( "CL" != market )
		contTrade = contTrade_.isGood(message_trade, min_count_trade_, max_gap_length_trade_, max_gap_length_sum_trade_, "T");

	if( !message_quote.empty() )
		append_message( message, message_quote );
	else if( !message_trade.empty() )
		append_message( message, message_trade );

	// Bad Quotes.
	string message_cq = "";
	bool goodQuotes = badQuotes_.isGood(message_cq, max_badQuote_length_, max_badQuote_rat_);

	if( !message_cq.empty() )
		append_message( message, message_cq );

	// Bad Symbols.
	string message_cs = "";
	bool goodSymbols = badSymbols_.isGood(message_cs, max_msecs_single_cross_, max_msecs_ticker_cross_, max_frac_bad_ticker_, max_frac_cross_time_);

	if( !message_cs.empty() )
		append_message( message, message_cs );

	// Discontinuous symbols.
	string message_lg = "";
	bool goodLargestGap = discontSymbols_.isGood(message_lg, max_discontinuous_tickers_, max_discontinuous_tickers_rat_);

	if( !message_lg.empty() && message.find("No data") == string::npos )
		append_message( message, message_lg );

	// Enough Stock.
	string message_esQuote = "";
	bool esQuote = enoughStockQuote_.isGood(message_esQuote, min_symbol_quote_, minSymbol_minQuote_, minQuote_, "Q");

	string message_esTrade = "";
	bool esTrade = enoughStockTrade_.isGood(message_esTrade, min_symbol_trade_, minSymbol_minTrade_, minTrade_, "T");

	if( !message_esQuote.empty() )
		append_message( message, message_esQuote );
	else if( !message_esTrade.empty() )
		append_message( message, message_esTrade );

	// Time Stamp.
	string message_timeStamp_order = "";
	string message_timeStamp_trade = "";
	bool tsOrder = timeStampOrder_.isGood(message_timeStamp_order, "O");
	bool tsTrade = timeStampTrade_.isGood(message_timeStamp_trade, "T");

	if( !message_timeStamp_order.empty() )
		append_message( message, message_timeStamp_order );
	if( !message_timeStamp_trade.empty() )
		append_message( message, message_timeStamp_trade );

	// Data OK
	bool qc = contQuote && contTrade && goodQuotes && goodSymbols && goodLargestGap && tsOrder && tsTrade;
	bool es	= esQuote && esTrade;
	int dataOK = qc && es;
	// set Hongkong data bad, due to the trading hour change since March 2011
	/*
	if ( market == "AH" && idate >= 20110307 )
	{
		dataOK = 0;
		message = "1800 s gap 12:00";
	}
	*/
	
	/* Brazil data is set bad starting 20130906, due to bugs in parsing PUMA data. */
	/*
	if( market == "SS" && idate >= 20130906 )
	{
		dataOK = 0;
		message = "Order data is bad.";
	}
	*/
	// Print.
	char buf[400];
	sprintf( buf, "%s %d: %d %d %d %d %d %d %d %d, %d, [%d]\n", market.c_str(), idate,
		contQuote, contTrade, goodQuotes, goodSymbols, goodLargestGap, esQuote, esTrade, tsOrder, tsTrade, dataOK );
	cout << buf;
	if( !message.empty() )
		cout << "REMARK: " << message << "\n";

	// Write database.
	if( !printOnly_ )
	{
		if( "CJ" == market )
			write_db_CJ( market, idate, qc, es, dataOK, message );
		else if( "CL" == market )
			write_db_CL( market, idate, dataOK, message );
		else
			write_db( market, idate, qc, es, dataOK, message );
		cout << "tickdataok table is updated.\n";
	}

	return;
}

void HDataOK::endMarket()
{
	return;
}

void HDataOK::endJob()
{
	return;
}

void HDataOK::set_params_default()
{
	min_symbol_quote_ = 10000;
	min_symbol_trade_ = 10000;
	minSymbol_minQuote_ = 10000;
	minSymbol_minTrade_ = 10000;
	minQuote_ = 10000;
	minTrade_ = 10000;
	min_count_quote_ = 2;
	min_count_trade_ = 1;
	max_gap_length_quote_ = 100;
	max_gap_length_trade_ = 200;
	max_gap_length_sum_quote_ = 100;
	max_gap_length_sum_trade_ = 200;
	//max_badQuote_length_ = 40000; // no cut by default.
	max_badQuote_length_ = 600;
	max_badQuote_rat_ = 0.9;
	// max_frac_bad_ticker_ = 0.1;
	max_frac_bad_ticker_ = 0.05;
	max_frac_cross_time_ = 1e-4;
	max_msecs_single_cross_ = 0;
	max_msecs_ticker_cross_ = 0;
	max_discontinuous_tickers_ = 10000; // By default, don't apply this cut.
	max_discontinuous_tickers_rat_ = 1.0; // By default, don't apply this cut.
}

void HDataOK::set_params(string market, int idate)
{
	set_params_default();
	/*
	if( "MJ" != market && "AQ" != market && idate < 20091000 )
	{
		cerr << "Use old code for the old days.\n";
		exit(6);
	}
	*/


	if( "EA" == market )
	{
		if( idate >= 20090626 ) // live feed
		{
			min_symbol_quote_ = 200;
			min_symbol_trade_ = 170;

			minQuote_ = 800;
			minSymbol_minQuote_ = 80;
			minTrade_ = 25;
			minSymbol_minTrade_ = 60;

			//max_frac_bad_ticker_ = 0.15;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EB" == market )
	{
		if( idate >= 20090626 ) // live feed
		{
			min_symbol_quote_ = 100;
			min_symbol_trade_ = 90;

			minQuote_ = 100;
			minSymbol_minQuote_ = 40;
			minTrade_ = 30;
			minSymbol_minTrade_ = 40;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;

			//max_gap_length_trade_ = 80;
			max_frac_cross_time_ = 5e-3;
		}
		else
			exit(1);
	}
	else if( "EI" == market )
	{
		if( idate >= 20090626 ) // live feed
		{
			min_symbol_quote_ = 30;
			min_symbol_trade_ = 25;

			minQuote_ = 100;
			minSymbol_minQuote_ = 20;
			minTrade_ = 20;
			minSymbol_minTrade_ = 20;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;

			max_frac_cross_time_ = 5e-3;
		}
		else
			exit(1);
	}
	else if( "EP" == market )
	{
		if( idate >= 20090626 ) // live feed
		{
			min_symbol_quote_ = 750;
			min_symbol_trade_ = 600;

			minQuote_ = 800;
			minSymbol_minQuote_ = 240;
			minTrade_ = 20;
			minSymbol_minTrade_ = 240;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EF" == market )
	{
		if( idate >= 20090626 ) // live feed
		{
			min_symbol_quote_ = 400;
			min_symbol_trade_ = 300;

			minQuote_ = 200;
			minSymbol_minQuote_ = 180;
			minTrade_ = 20;
			minSymbol_minTrade_ = 180;

			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
			max_msecs_ticker_cross_=1;
			//if ( idate >= 20110801 )
			//	max_discontinuous_tickers_ = 20;
		}
		else
			exit(1);
	}
	else if( "EL" == market )
	{
		max_badQuote_length_ = 300;

		if( idate >= 20090101 ) // live feed
		{
			min_symbol_quote_ = 1000;
			min_symbol_trade_ = 800;

			minQuote_ = 1600;
			minSymbol_minQuote_ = 400;
			minTrade_ = 30;
			minSymbol_minTrade_ = 400;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "ED" == market )
	{
		if( idate >= 20090626 ) // Quanthouse
		{
			min_symbol_quote_ = 100;
			min_symbol_trade_ = 100;

			minQuote_ = 100;
			minSymbol_minQuote_ = 70;
			minTrade_ = 30;
			minSymbol_minTrade_ = 60;

			//max_frac_bad_ticker_ = 0.4;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EM" == market )
	{
		if( idate >= 20090626 ) // Quanthouse
		{
			min_symbol_quote_ = 250;
			min_symbol_trade_ = 250;

			minQuote_ = 400;
			minSymbol_minQuote_ = 120;
			minTrade_ = 30;
			minSymbol_minTrade_ = 120;

			//max_frac_bad_ticker_ = 0.3;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EZ" == market )
	{
		if( idate > 20090626 ) // Quanthouse data
		{
			min_symbol_quote_ = 380;
			min_symbol_trade_ = 300;

			minQuote_ = 800;
			minSymbol_minQuote_ = 90;
			minTrade_ = 20;
			minSymbol_minTrade_ = 90;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;

			max_gap_length_sum_quote_ = 200;
			max_gap_length_sum_trade_ = 400;
		}
		else
			exit(1);
	}
	else if( "EO" == market )
	{
		if( idate >= 20090626 ) // Quanthouse
		{
			min_symbol_quote_ = 170;
			min_symbol_trade_ = 130;

			minQuote_ = 100;
			minSymbol_minQuote_ = 50;
			minTrade_ = 30;
			minSymbol_minTrade_ = 50;

			//max_frac_bad_ticker_ = 0.3;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EX" == market )
	{
		if( idate >= 20090626 ) // Quanthouse data
		{
			min_symbol_quote_ = 25;
			min_symbol_trade_ = 25;

			minQuote_ = 800;
			minSymbol_minQuote_ = 25;
			minTrade_ = 30;
			minSymbol_minTrade_ = 25;

			//max_frac_bad_ticker_ = 0.3;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EC" == market )
	{
		//max_discontinuous_tickers_ = 20;

		if( idate >= 20090626 ) // Quanthouse data
		{
			min_symbol_quote_ = 140;
			min_symbol_trade_ = 90;

			minQuote_ = 100;
			minSymbol_minQuote_ = 30;
			minTrade_ = 30;
			minSymbol_minTrade_ = 30;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EW" == market )
	{
		//max_discontinuous_tickers_ = 20;

		if( idate >= 20090626 ) // Quanthouse data
		{
			min_symbol_quote_ = 240;
			min_symbol_trade_ = 220;

			minQuote_ = 100;
			minSymbol_minQuote_ = 100;
			minTrade_ = 30;
			minSymbol_minTrade_ = 100;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "EY" == market )
	{
		//max_discontinuous_tickers_ = 20;

		if( idate >= 20090626 ) // Quanthouse data
		{
			min_symbol_quote_ = 100;
			min_symbol_trade_ = 80;

			minQuote_ = 100;
			minSymbol_minQuote_ = 40;
			minTrade_ = 20;
			minSymbol_minTrade_ = 40;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "ET" == market ) // Turquoise
	{
		max_badQuote_length_ = 40000; // turn off for ecns
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20080901 && idate < 20091117) // Historical Reuters data
		{
			min_symbol_quote_ = 200;
			min_symbol_trade_ = 200;

			minQuote_ = 200;
			minSymbol_minQuote_ = 150;
			minTrade_ = 20;
			minSymbol_minTrade_ = 150;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else if ( idate >= 20091117 ) // live QH data
		{
			min_symbol_quote_ = 500;
			min_symbol_trade_ = 400;

			minQuote_ = 200;
			minSymbol_minQuote_ = 400;
			minTrade_ = 20;
			minSymbol_minTrade_ = 200;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
			
			// European ECNs set shorter gap length
			max_gap_length_quote_ = 50;
			max_gap_length_trade_ = 50;
			max_gap_length_sum_quote_ = 100;
			max_gap_length_sum_trade_ = 100;
		}
		else
			exit(1);
	}
	else if( "EH" == market ) // EU Chi-X
	{
		max_badQuote_length_ = 40000; // turn off for ecns
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20081103 ) // Downloaded from the exchange
		{
			min_symbol_quote_ = 500;
			min_symbol_trade_ = 400;

			minQuote_ = 200;
			minSymbol_minQuote_ = 35;
			minTrade_ = 20;
			minSymbol_minTrade_ = 50;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;

			// European ECNs set shorter gap length
			max_gap_length_quote_ = 50;
			max_gap_length_trade_ = 50;
			max_gap_length_sum_quote_ = 100;
			max_gap_length_sum_trade_ = 100;
		}
		else
			exit(1);
	}
	else if( "EG" == market ) // EU BATS
	{
		max_badQuote_length_ = 40000; // turn off for ecns
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20081101 && idate < 20081201)
		{
			min_symbol_quote_ = 100;
			min_symbol_trade_ = 50;

			minQuote_ = 200;
			minSymbol_minQuote_ = 100;
			minTrade_ = 20;
			minSymbol_minTrade_ = 50;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else if( idate >= 20081201 && idate <= 20091231 )
		{
			min_symbol_quote_ = 300;
			min_symbol_trade_ = 200;

			minQuote_ = 200;
			minSymbol_minQuote_ = 200;
			minTrade_ = 20;
			minSymbol_minTrade_ = 100;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else if( idate >= 20100101 )
		{
			min_symbol_quote_ = 500;
			min_symbol_trade_ = 400;

			minQuote_ = 200;
			minSymbol_minQuote_ = 35;
			minTrade_ = 20;
			minSymbol_minTrade_ = 50;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;

			// European ECNs set shorter gap length
			max_gap_length_quote_ = 50;
			max_gap_length_trade_ = 50;
			max_gap_length_sum_quote_ = 100;
			max_gap_length_sum_trade_ = 100;
		}

		else
			exit(1);
	}
	else if( "AT" == market ) // Tokyo
	{
		if( idate >= 20090626 ) // live data
		{
			min_symbol_quote_ = 2000;
			min_symbol_trade_ = 2000;

			minQuote_ = 100;
			minSymbol_minQuote_ = 1200;
			minTrade_ = 20;
			minSymbol_minTrade_ = 1400;

			//max_frac_bad_ticker_ = 0.3;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 100000;
		}
		else
			exit(1);
	}
	else if( "AH" == market ) // Hong Kong
	{
		if( idate >= 20090626 ) // live data
		{
			min_symbol_quote_ = 500;
			min_symbol_trade_ = 500;

			minQuote_ = 200;
			minSymbol_minQuote_ = 250;
			minTrade_ = 20;
			minSymbol_minTrade_ = 400;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		else
			exit(1);
	}
	else if( "AS" == market ) // Sydney
	{
		if( idate >= 20090626 ) // live data
		{
			min_symbol_quote_ = 1100;
			min_symbol_trade_ = 600;

			minQuote_ = 100;
			minSymbol_minQuote_ = 300;
			minTrade_ = 30;
			minSymbol_minTrade_ = 350;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;

			if( (idate >= 20100226 && idate < 20100513) || (idate >= 20101111 && idate <= 20110220) ) // Reuters Data  
			{
				min_symbol_quote_ = 450;
				min_symbol_trade_ = 450;
				minQuote_ = 100;
				minSymbol_minQuote_ = 250;
		  		minTrade_ = 30;
				minSymbol_minTrade_ = 250;

				max_frac_bad_ticker_ = 0.1;
		  		max_msecs_single_cross_ = 1000;
				//max_msecs_ticker_cross_ = 10000;
				max_msecs_ticker_cross_ = 20000;
				max_frac_cross_time_ = 5e-3;
			}
		}
		else
			exit(1);
	}
	else if( "AX" == market ) // Chi-X Australia
	{
		max_badQuote_length_ = 40000; // turn off for ecns
		min_symbol_quote_ = 500;
		min_symbol_trade_ = 350;

		minQuote_ = 100;
		minSymbol_minQuote_ = 250;
		minTrade_ = 30;
		minSymbol_minTrade_ = 250;

		//max_frac_bad_ticker_ = 0.1;
		max_msecs_single_cross_ = 1000;
		max_msecs_ticker_cross_ = 10000;
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;

		if( idate < 20131001 ) // still in the raming period
		{
			min_symbol_quote_ = 200;
			min_symbol_trade_ = 200;

			minQuote_ = 100;
			minSymbol_minQuote_ = 180;
			minTrade_ = 30;
			minSymbol_minTrade_ = 180;
		}
	}
	else if( "AG" == market ) // Singapore
	{
		if( idate >= 20080101 ) // Reuters historical data
		{
			min_symbol_quote_ = 60;
			min_symbol_trade_ = 100;

			minQuote_ = 200;
			minSymbol_minQuote_ = 15;
			minTrade_ = 20;
			minSymbol_minTrade_ = 40;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		else
			exit(1);
	}
	else if( "AK" == market ) // Korean main market
	{
		if( idate >= 20080101 ) // Reuters historical data
		{
			min_symbol_quote_ = 550;
			min_symbol_trade_ = 550;

			minQuote_ = 200;
			minSymbol_minQuote_ = 300;
			minTrade_ = 20;
			minSymbol_minTrade_ = 500;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		else
			exit(1);
	}
	else if( "AQ" == market ) // Korean venture market
	{
		if( idate >= 20080101 && idate <= 20100107) // Reuters historical data
		{
			min_symbol_quote_ = 800;
			min_symbol_trade_ = 800;
			
			minQuote_ = 200;
			minSymbol_minQuote_ = 400;
			minTrade_ = 20;
			minSymbol_minTrade_ = 800;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		else if ( idate >= 20100108) // Reuters historical data
		{
			min_symbol_quote_ = 550;
			min_symbol_trade_ = 550;
			
			minQuote_ = 200;
			minSymbol_minQuote_ = 400;
			minTrade_ = 20;
			minSymbol_minTrade_ = 600;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		else
			exit(1);
	}
	else if( "AW" == market ) // Taiwan
	{
		if( idate >= 20080101 ) // Reuters historical data
		{
			min_symbol_quote_ = 600;
			min_symbol_trade_ = 600;

			//minQuote_ = 200;
			minQuote_ = 150;
			//minSymbol_minQuote_ = 400;
			minSymbol_minQuote_ = 300;
			minTrade_ = 5;
			minSymbol_minTrade_ = 200;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "CJ" == market )
	{
		if( idate >= 20090626 ) // live data
		{
			min_symbol_quote_ = 2000;
			min_symbol_trade_ = 1800;

			minQuote_ = 100;
			minSymbol_minQuote_ = 600;
			minTrade_ = 30;
			minSymbol_minTrade_ = 500;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "CL" == market ) // Montreal futures data.
	{
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20090626 )
		{
			min_symbol_quote_ = 5;
			min_symbol_trade_ = 0;

			minQuote_ = 5;
			minSymbol_minQuote_ = 2;
			minTrade_ = 0;
			minSymbol_minTrade_ = 0;

			max_gap_length_quote_ = 1000;
			max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "CC" == market ) // Canadian ECN Chi-X
	{
		max_badQuote_length_ = 40000; // turn off for ecns
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20090626 )
		{
			min_symbol_quote_ = 400;
			min_symbol_trade_ = 300;

			minQuote_ = 100;
			minSymbol_minQuote_ = 300;
			minTrade_ = 20;
			minSymbol_minTrade_ = 100;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "CH" == market ) // Canadian ECN Alpha
	{
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20090626 )
		{
			max_badQuote_length_ = 40000; // turn off for ecns
			min_symbol_quote_ = 600;
			min_symbol_trade_ = 400;

			minQuote_ = 100;
			minSymbol_minQuote_ = 200;
			minTrade_ = 20;
			minSymbol_minTrade_ = 140;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;
		}
		else
			exit(1);
	}
	else if( "CO" == market ) // Canadian ECN Omega
	{
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20090626 )
		{
			min_symbol_quote_ = 100;
			min_symbol_trade_ = 20;

			minQuote_ = 100;
			minSymbol_minQuote_ = 5;
			minTrade_ = 5;
			minSymbol_minTrade_ = 5;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;

			max_gap_length_quote_ = 6000;
			max_gap_length_trade_ = 12000;
			max_gap_length_sum_quote_ = 6000;
			max_gap_length_sum_trade_ = 12000;
		}
		else
			exit(1);
	}
	else if( "CP" == market ) // Canadian ECN Pure
	{
		max_discontinuous_tickers_ = 100;
		max_discontinuous_tickers_rat_ = 0.5;
		if( idate >= 20090626 )
		{
			min_symbol_quote_ = 700;
			min_symbol_trade_ = 300;

			minQuote_ = 100;
			minSymbol_minQuote_ = 200;
			minTrade_ = 5;
			minSymbol_minTrade_ = 100;

			//max_frac_bad_ticker_ = 0.2;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 2000;

			max_gap_length_quote_ = 200;
			max_gap_length_trade_ = 400;
			max_gap_length_sum_quote_ = 200;
			max_gap_length_sum_trade_ = 400;
		}
		else
			exit(1);
	}
	else if( "MJ" == market ) // South Africa.
	{
		if( idate >= 20080101 && idate < 20100317) // historical Reuters data
		{
			min_symbol_quote_ = 150;
			min_symbol_trade_ = 150;

			minQuote_ = 100;
			minSymbol_minQuote_ = 80;
			minTrade_ = 20;
			minSymbol_minTrade_ = 80;

			max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		// live data
		else if( idate >= 20100317 ) // live data
		{
			min_symbol_quote_ = 300;
			min_symbol_trade_ = 200;

			minQuote_ = 100;
			minSymbol_minQuote_ = 130;
			minTrade_ = 20;
			minSymbol_minTrade_ = 100;

			//max_frac_bad_ticker_ = 0.1;
			max_msecs_single_cross_ = 1000;
			max_msecs_ticker_cross_ = 10000;
		}
		else
			exit(1);
	}
	else if ( "SS" == market ) // Brazil
	{
		min_symbol_quote_ = 150;
		min_symbol_trade_ = 150;

		minQuote_ = 100;
		minSymbol_minQuote_ = 80;
		minTrade_ = 20;
		minSymbol_minTrade_ = 80;

		//max_frac_bad_ticker_ = 0.1;
		max_msecs_single_cross_ = 1000;
		max_msecs_ticker_cross_ = 10000;
	}

	return;
}

void HDataOK::write_db( string market, int idate, int qc, int es, int dataOK, string& message)
{
	bool canadianECN = "C" == mto::region(market) && isECN(market);
	if( mto::isInternational(market) || canadianECN )
	{
		//read from table
		vector<vector<string> > records;
		string cmd0 = (string)"select idate from tickDataOK "
			+ " where idate = " + itos(idate)
			+ " and market = " + quoteN(mto::code(market));
		GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd0, &records);

		if( 0 == records.size() )
		{
			// insert into tickDataOK
			string cmd0 = (string)"insert into tickDataOK "
				+ " (idate, market, quoteContinuous, enoughStock, dataOK, bookdataok, remark) "
				+ " VALUES (" + itos(idate) + ", "
				+ quoteN(mto::code(market)) + ", "
				+ itos(qc) + ", "
				+ itos(es) + ", "
				+ itos(dataOK) + ", "
				+ itos(dataOK) + ", "
				+ quoteN(dbTruncate50(message)) + ")";
			GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd0.c_str());
		}
		else
		{
			// update tickDataOK
			string cmd0 = (string)"update tickDataOK "
				+ " set quoteContinuous = " + itos(qc) + ", "
				+ " enoughStock = " + itos(es) + ", "
				+ " dataOK = " + itos(dataOK) + ", "
				+ " bookdataOK = " + itos(dataOK) + ", "
				+ " remark = " + quoteN(dbTruncate50(message)) + ", "
				+ " bookremark = null"
				+ " where idate = " + itos(idate)
				+ " and market = " + quoteN(mto::code(market));
			GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd0.c_str());
		}
	}

	return;
}


void HDataOK::write_db_CJ( string market, int idate, int qc, int es, int dataOK, string& message)
{
	string messageAdd = "";
	if( !message.empty() )
		messageAdd = (string)"[J] " + message;

	//read from table
	vector<vector<string> > vv;
	string cmd0 = (string)"select futurecontinuous from tickDataOK "
		+ " where idate = " + itos(idate)
		+ " and market = 'J'";
	GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd0, &vv);
	int fc = -999;
	if( !vv.empty() && !vv[0].empty() )
		fc = atoi(vv[0][0].c_str());

	if( 0 == vv.size() ) // insert.
	{
		// insert into tickDataOK
		string cmd0 = (string)"insert into tickDataOK "
			+ " (idate, market, quoteContinuous, enoughStock, bookdataok, remark) "
			+ " VALUES (" + itos(idate) + ", "
			+ quoteN(mto::code(market)) + ", "
			+ itos(qc) + ", "
			+ itos(es) + ", "
			+ itos(dataOK) + ", "
			+ quoteN(dbTruncate50(messageAdd)) + ")";
		GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd0.c_str());
	}
	else // update
	{
		char cmd[1000];
		sprintf(cmd, "select remark from tickdataok \
					 where idate = %d \
					 and market = 'J'",
					 idate
					 );
		vector<vector<string> > vv;
		GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
		string messagePrev = "";
		if( !vv.empty() && !vv[0].empty() )
			messagePrev = select_message(vv[0][0], "[L]");
		string messageTotal = combine_messages(messagePrev, messageAdd);

		if( fc == 1 ) // futures data is good.
		{
			char cmd[1000];
			sprintf(cmd, "update tickdataok \
						set quotecontinuous = %d, \
						enoughstock = %d, \
						dataok = %d, \
						bookdataok = %d, \
						remark = '%s', \
						bookremark = null \
						where idate = %d \
						and market = 'J'",
						qc,
						es,
						dataOK,
						dataOK,
						dbTruncate50(messageTotal).c_str(),
						idate
						);
			GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd);
		}
		else // futures data is bad.
		{
			char cmd[1000];
			sprintf(cmd, "update tickdataok \
						set quotecontinuous = %d, \
						enoughstock = %d, \
						dataok = 0, \
						bookdataok = %d, \
						remark = '%s', \
						bookremark = null \
						where idate = %d \
						and market = 'J'",
						qc,
						es,
						dataOK,
						dbTruncate50(messageTotal).c_str(),
						idate
						);
			GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd);
		}
	}

	return;
}

void HDataOK::write_db_CL( string market, int idate, int dataOK, string& message)
{
	string messageAdd = "";
	if( !message.empty() )
		messageAdd = (string)"[L] " + message;

	//read from table
	vector<vector<string> > vv;
	string cmd0 = (string)"select quotecontinuous, enoughstock from tickDataOK "
		+ " where idate = " + itos(idate)
		+ " and market = 'J'";
	GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd0, &vv);
	int stockOK = -999;
	if( !vv.empty() && !vv[0].empty() )
		stockOK = atoi(vv[0][0].c_str()) * atoi(vv[0][1].c_str());

	if( 0 == vv.size() ) // insert.
	{
		// insert into tickDataOK
		string cmd0 = (string)"insert into tickDataOK "
			+ " (idate, market, futurecontinuous, remark) "
			+ " VALUES (" + itos(idate) + ", "
			+ quoteN(mto::code(market)) + ", "
			+ itos(dataOK) + ", "
			+ quoteN(dbTruncate50(messageAdd)) + ")";
		GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd0.c_str());
	}
	else // update
	{
		char cmd[1000];
		sprintf(cmd, "select remark from tickdataok \
					 where idate = %d \
					 and market = 'J'",
					 idate
					 );
		vector<vector<string> > vv;
		GODBC::Instance()->get(mto::hf(market))->ReadTable(cmd, &vv);
		string messagePrev = "";
		if( !vv.empty() && !vv[0].empty() )
			messagePrev = select_message(vv[0][0], "[J]");
		string messageTotal = combine_messages(messagePrev, messageAdd);

		if( stockOK == 1 ) // stocks data is good.
		{
			char cmd[1000];
			sprintf(cmd, "update tickdataok \
						set futurecontinuous = %d, \
						dataok = %d, \
						remark = '%s', \
						bookremark = null \
						where idate = %d \
						and market = 'J'",
						dataOK,
						dataOK,
						dbTruncate50(messageTotal).c_str(),
						idate
						);
			GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd);
		}
		else // stocks data is bad.
		{
			char cmd[1000];
			sprintf(cmd, "update tickdataok \
						set futurecontinuous = %d, \
						dataok = 0, \
						remark = '%s', \
						bookremark = null \
						where idate = %d \
						and market = 'J'",
						dataOK,
						dbTruncate50(messageTotal).c_str(),
						idate
						);
			GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd);
		}
	}
	return;
}

string HDataOK::select_message(string message, string sel)
{
	string ret = "";
	int posFrom = message.find(sel);
	if( posFrom != string::npos )
	{
		int posTo = message.find("[", posFrom + 1);
		if( posTo != string::npos )
			ret = message.substr(posFrom, posTo - posFrom);
		else
		{
			int messageSize = message.size();
			ret = message.substr(posFrom, messageSize - posFrom);
		}
	}

	return ret;
}

string HDataOK::combine_messages(string m1, string m2)
{
	string ret = "";
	if( !m1.empty() && !m2.empty() )
		ret = m1 + " " + m2;
	else if( !m1.empty() )
		ret = m1;
	else if( !m2.empty() )
		ret = m2;
	return ret;
}

void HDataOK::append_message(string& message0, string message1)
{
	if( !message1.empty() )
	{
		if( message0.empty() )
			message0 = message1;
		else
			message0 += ", " + message1;
	}
	return;
}

string HDataOK::dbTruncate50(string m)
{
	string message_db = "";
	int size_message = m.size();
	if( size_message <= 50 )
		message_db = m;
	else
		message_db = m.substr(0, 48) + "..";
	return message_db;
}
