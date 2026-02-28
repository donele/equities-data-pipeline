#include <jl_bin/BinTSETradeQuote.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <jl_lib/Book.h>
#include <map>
#include <string>
#include <limits.h>
using namespace std;

BinTSETradeQuote::BinTSETradeQuote(string market, int idate, int yesterday, string indir, string outdir)
:BinTSEBase(market, idate, yesterday, indir, outdir),
uintMax_( (unsigned int)UINT_MAX ),
verbose_(false)
{
	get_file_list();
	if( "T" == market_ || "AT" == market_ )
		prc_fac_ = 0.01;
	else if( "H" == market_ || "AH" == market_ )
		prc_fac_ = 1.0;
}

BinTSETradeQuote::~BinTSETradeQuote()
{}

void BinTSETradeQuote::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinTSETradeQuote::get_file_list()
{
	char inpath[400];
	if( "T" == market_ || "AT" == market_ )
	{
		// yesterday's file
		{
			string fileHeader = "";
			if( yesterday_ < 20070700 || (idate_ > 20070900 && idate_ < 20071200) )
				fileHeader = "Ronin_TYO_Equities";
			else if( yesterday_ < 20070900 )
				fileHeader = "Ronin_TYO";
			sprintf( inpath, "%s\\TradeQuote\\%d\\%02d\\%s_TradeQuote_%d.csv",
				input_dir_.c_str(), yesterday_/10000, yesterday_%10000/100, fileHeader.c_str(), yesterday_ );
			files_.push_back(inpath);
		}

		// today's file
		{
			string fileHeader = "";
			if( idate_ < 20070700 || (idate_ > 20070900 && idate_ < 20071200) )
				fileHeader = "Ronin_TYO_Equities";
			else if( yesterday_ < 20070900 )
				fileHeader = "Ronin_TYO";
			sprintf( inpath, "%s\\TradeQuote\\%d\\%02d\\%s_TradeQuote_%d.csv",
				input_dir_.c_str(), idate_/10000, idate_%10000/100, fileHeader.c_str(), idate_ );
			files_.push_back(inpath);
		}
	}
	else if( "H" == market_ || "AH" == market_ )
	{
		// Today(in UTC)'s file
		{
			string fileHeader = "";
			if( idate_ >= 20070301 && idate_ <= 20071231 )
				fileHeader = "RoninCapital_HKG_Equities";
			else if( idate_ >= 20080101 && idate_ <= 20080231 )
				fileHeader = "RoninCapitalPt2_HKG_Equities";

			sprintf( inpath, "%s\\TradeQuote\\Tranche1\\%d\\%02d\\%s_TradeQuote_Tranche1_%d.csv",
				input_dir_.c_str(), idate_/10000, idate_%10000/100, fileHeader.c_str(), idate_ );
			files_.push_back(inpath);

			sprintf( inpath, "%s\\TradeQuote\\Tranche2\\%d\\%02d\\%s_TradeQuote_Tranche2_%d.csv",
				input_dir_.c_str(), idate_/10000, idate_%10000/100, fileHeader.c_str(), idate_ );
			files_.push_back(inpath);
		}
	}

	return;
}

void BinTSETradeQuote::make_bin()
{
	map<string, TickSeries<QuoteInfo> > m_tsQ; // ticker - TickSeries<QuoteInfo>
	map<string, TickSeries<TradeInfo> > m_tsT; // ticker - TickSeries<TradeInfo>

	for( vector<string>::iterator it = files_.begin(); it != files_.end(); ++it )
	{
		ifstream ifs( (*it).c_str() );
		if( ifs.is_open() )
		{
			cout << " BinTSETradeQuote reading file " << *it << endl;
			TickSeries<QuoteInfo>* tsQ;
			TickSeries<TradeInfo>* tsT;

			int nlines = 0;
			double power = 0;
			string last_ticker = "";
			while( !ifs.eof() )
			{
				string line;
				vector<string> split_line;
				getline(ifs, line);
				if( ++nlines == pow(2.0,power) )
				{
					cout << " reading line #" << nlines << endl;
					++power;
				}

				//split_line = Alg::string_split_keep_null(line,',');
				split_line = splitN(line,',');
				int line_size = split_line.size();
				if( line_size >= 16 )
				{
					//vector<string> ric_split = Alg::string_split(split_line[0], '.');
					vector<string> ric_split = split(split_line[0], '.');

					if( ric_split.size() == 2 )
					{
						string ticker = ric_split[0];
						string exch = ric_split[1];
						if( is_ticker(ticker) && exch == RICexch_ )
						{
							if( ticker != last_ticker )
							{
								tsQ = &(m_tsQ[ticker]);
								tsT = &(m_tsT[ticker]);
								last_ticker = ticker;
							}
							fill_tickSeries( split_line, ticker, tsQ, tsT );
						}
					}
				}
			}
			ifs.close();
		}
	}

	if( m_tsQ.size() > 100 )
	{
		TickStorage<QuoteInfo> tStoQuote;
		TickStorage<TradeInfo> tStoTrade;

		// ticker loop to add TickSeries to TickStorage
		for( map<string, TickSeries<QuoteInfo> >::iterator it = m_tsQ.begin();
			it != m_tsQ.end(); ++it )
		{
			string ticker = it->first;

			TickSeries<QuoteInfo>& tsQ = m_tsQ[ticker];
			TickSeries<TradeInfo>& tsT = m_tsT[ticker];

			if( m_tsQ.size() > 10 )
			{
				tStoQuote.Import(ticker, tsQ);
				tStoTrade.Import(ticker, tsT);
			}
		}

		tStoQuote.WriteBIN( idate_, output_dir_ + "\\quote_test" );
		tStoQuote.Clear();

		tStoTrade.WriteBIN( idate_, output_dir_ );
		tStoTrade.Clear();
	}

	return;
}

void BinTSETradeQuote::fill_tickSeries( vector<string>& v, string ticker,
	TickSeries<QuoteInfo>* tsQ, TickSeries<TradeInfo>* tsT)
{
	string type = v[4];
	int idate = get_idate( v[1] );

	if( (type == "Quote" || type == "Trade") && (idate == idate_ || idate == yesterday_) )
	{
		int idate = get_idate( v[1] );
		int msecs = get_msecs( idate, v[2] );
		if( msecs >= 0 && msecs < 24*60*60*1000 )
		{
			string qual = v[17];
			if( type == "Quote" && qual.empty() )
			{
				QuoteInfo quote = *(tsQ->LastTick());
/*
				quote.bidSize = atoi( v[11].c_str() );
				if( quote.bidSize > 0 )
					quote.bid = atof( v[10].c_str() ) * prc_fac_; // YEN -> 100YEN

				quote.askSize = atoi( v[15].c_str() );
				if( quote.askSize > 0 )
					quote.ask = atof( v[14].c_str() ) * prc_fac_;
				if( quote.ask == 0 )
					quote.ask = 10000000;
					*/

				if( !v[10].empty() )
					quote.bid = atof( v[10].c_str() ) * prc_fac_; // YEN -> 100YEN
				if( !v[11].empty() )
					quote.bidSize = atoi( v[11].c_str() );
				if( !v[14].empty() )
					quote.ask = atof( v[14].c_str() ) * prc_fac_;
				if( !v[15].empty() )
					quote.askSize = atoi( v[15].c_str() );
				if( quote.ask == 0 )
					quote.ask = 10000000;

				if( quote.bidSize > 0 || quote.askSize > 0 )
				{
					quote.msecs = msecs;
					quote.bidEx = market_[0];
					quote.askEx = market_[0];
					quote.quflags = 0;

					tsQ->Write(quote);
				}
			}
			else if( type == "Trade" )
			{
				double price = atof( v[6].c_str() ) * prc_fac_;
				int volume = atoi( v[7].c_str() );

				if( price > 0 && volume > 0 )
				{
					TradeInfo trade;
					trade.msecs = msecs;
					trade.qty = volume;
					trade.price = price;
					trade.flags = market_[0];

					tsT->Write(trade);
				}
			}
		}
	}

	return;
}