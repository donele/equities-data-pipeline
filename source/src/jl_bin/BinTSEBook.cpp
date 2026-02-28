#include <jl_bin/BinTSEBook.h>
#include "optionlibs/TickData.h"
#include <jl_lib/jlutil.h>
#include <jl_lib/Book.h>
#include <map>
#include <vector>
#include <string>
#include <iterator>
#include <ostream>
#include <algorithm>
#include <functional>
#include <limits.h>
using namespace std;

BinTSEBook::BinTSEBook(string market, int idate, int yesterday, string indir, string outdir)
:BinTSEBase(market, idate, yesterday, indir, outdir),
uintMax_( (unsigned int)UINT_MAX ),
verbose_(false)
{
	get_file_list();
	if( "T" == market_ || "AT" == market_ )
		prc_mult_ = 100;
	else if( "H" == market_ || "AH" == market_ )
		prc_mult_ = 10000;
}

BinTSEBook::~BinTSEBook()
{}

void BinTSEBook::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinTSEBook::get_file_list()
{
	// Asian data is dated in UTC. Therefore a trading day is divided into two files.

	char inpath[400];
	if( "T" == market_ || "AT" == market_ )
	{
		// Yesterday(in UTC)'s file should be pushed back first.
		{
			string fileHeader = "";
			if( yesterday_ < 20070700 || (idate_ > 20070900 && idate_ < 20071200) )
				fileHeader = "Ronin_TYO_Equities";
			else if( yesterday_ < 20070900 )
				fileHeader = "Ronin_TYO";

			sprintf( inpath, "%s\\MarketDepth\\%d\\%02d\\%s_MarketDepth_%d.csv",
				input_dir_.c_str(), yesterday_/10000, yesterday_%10000/100, fileHeader.c_str(), yesterday_ );
			files_.push_back(inpath);
		}

		// Today(in UTC)'s file
		{
			string fileHeader = "";
			if( idate_ < 20070700 || (idate_ > 20070900 && idate_ < 20071200) )
				fileHeader = "Ronin_TYO_Equities";
			else if( idate_ < 20070900 )
				fileHeader = "Ronin_TYO";

			sprintf( inpath, "%s\\MarketDepth\\%d\\%02d\\%s_MarketDepth_%d.csv",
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

			sprintf( inpath, "%s\\MarketDepth\\Tranche1\\%d\\%02d\\%s_MarketDepth_Tranche1_%d.csv",
				input_dir_.c_str(), idate_/10000, idate_%10000/100, fileHeader.c_str(), idate_ );
			files_.push_back(inpath);

			sprintf( inpath, "%s\\MarketDepth\\Tranche2\\%d\\%02d\\%s_MarketDepth_Tranche2_%d.csv",
				input_dir_.c_str(), idate_/10000, idate_%10000/100, fileHeader.c_str(), idate_ );
			files_.push_back(inpath);
		}
	}

	return;
}

void BinTSEBook::make_bin()
{
	//vector<string> files;
	//get_file_list(files, market, idate_


	// For markets that trade through a GMT day, e.g. Tokyo Stock Exchange and Australian
	// Stock Exchange that provide Market Depth data, all market depth records are zero
	// filled at exactly 00:00:00. When the next update to the depth fields are received
	// anytime after this time, those fields are displayed in their appropriate slots
	// while the memory of the previous values is lost. m_recovered is set to 1 when the
	// market depth information becomes available after GMT 00:00:00.
	map<string, int> m_recovered;

	map<string, vector<string> > m_last_line;
	map<string, Book> m_book;
	map<string, TickSeries<OrderData> > m_tsO; // ticker - TickSeries<OrderData>
	map<string, TickSeries<QuoteInfo> > m_tsQ; // ticker - TickSeries<QuoteInfo>

	for( vector<string>::iterator it = files_.begin(); it != files_.end(); ++it )
	{
		ifstream ifs( (*it).c_str() );
		if( ifs.is_open() )
		{
			cout << " BinTSEBook reading file " << *it << endl;
			Book* book;
			TickSeries<OrderData>* tsO;
			TickSeries<QuoteInfo>* tsQ;
			vector<string>* last_line;
			int* recovered = 0;

			int nlines = 0;
			double power = 0;
			string last_ticker = "";
			while( !ifs.eof() )
			{
				string line;
				vector<string> split_line;
				getline(ifs, line);
				if( ++nlines == pow(2.0, power) )
				{
					cout << " reading line #" << nlines << endl;
					++power;
				}

				//split_line = Alg::string_split_keep_null(line,',');
				split_line = splitN(line,',');
				int line_size = split_line.size();
				if( line_size >= 64 )
				{
					//vector<string> ric_split = Alg::string_split(split_line[0], '.');
					vector<string> ric_split = splitN(split_line[0], '.');
					if( ric_split.size() == 2 )
					{
						string ticker = ric_split[0];
						string exch = ric_split[1];
						if( is_ticker(ticker) && exch == RICexch_ )
						//if( is_ticker(ticker) && exch == RICexch_ && ticker == "2117" )
						{
							if( ticker != last_ticker )
							{
								if( m_book.find(ticker) == m_book.end() )
								{
									m_book[ticker] = Book();
								}
								book = &(m_book[ticker]);
								tsO = &(m_tsO[ticker]);
								tsQ = &(m_tsQ[ticker]);
								last_line = &(m_last_line[ticker]);
								recovered = &(m_recovered[ticker]);

								last_ticker = ticker;
							}
							fill_tickSeries( split_line, *last_line, book, tsO, tsQ, recovered );
						}
					}
				}
			}
			ifs.close();
		}
	}

	if( m_tsO.size() > 100 && m_tsQ.size() > 100 ) // number of tickers > 100
	{
		TickStorage<OrderData> tStoOrder;
		TickStorage<QuoteInfo> tStoQuote;

		// ticker loop to add TickSeries to TickStorage
		for( map<string, TickSeries<OrderData> >::iterator it = m_tsO.begin();
			it != m_tsO.end(); ++it )
		{
			string ticker = it->first;

			TickSeries<OrderData>& tsO = it->second;
			TickSeries<QuoteInfo>& tsQ = m_tsQ[ticker];

			if( tsQ.NTicks() > 10 )
			{
				tStoOrder.Import(ticker, tsO);
				tStoQuote.Import(ticker, tsQ);
			}
		}

		tStoOrder.WriteBIN( idate_, output_dir_ );
		tStoQuote.WriteBIN( idate_, output_dir_ );
		tStoOrder.Clear();
		tStoQuote.Clear();
	}

	return;
}

void BinTSEBook::fill_tickSeries( vector<string>& v, vector<string>& last_line, Book* oldBook,
		TickSeries<OrderData>* tsO, TickSeries<QuoteInfo>* tsQ, int* recovered )
{
	string type = v[4];
	unsigned idate = get_idate( v[1] );

	if( type == "Market Depth" && (idate == idate_ || idate == yesterday_ ) )
	{
		int msecs = get_msecs( idate, v[2] );
		bool pre_open = msecs < msecOpen_;

		if( msecs > 0 && msecs < 24*60*60*1000 )
		{
			// update
			Book newBook = get_orderbook( v, last_line, pre_open, recovered );
			vector<OrderData> orderDiff = oldBook->get_book_diff( newBook, msecs );
			vector<QuoteInfo> quotes = update_book( oldBook, orderDiff );

			// add orders
			if( !orderDiff.empty() )
			{
				for( vector<OrderData>::iterator it = orderDiff.begin(); it != orderDiff.end(); ++it )
					tsO->Write(*it);
			}

			// add quotes
			if( !quotes.empty() )
			{
				for( vector<QuoteInfo>::iterator it = quotes.begin(); it != quotes.end(); ++it )
					tsQ->Write(*it);
			}
		}
	}

	return;
}

Book BinTSEBook::get_orderbook( vector<string>& this_line, vector<string>& last_line,
							   bool pre_open, int* recovered )
{
	// if pre-open,
	//    don't use the last book, but keep updating the last book. (1)
	// if post-open, flag is off and new book is not complete(prices and sizes not empty up to 5 levels),
	//    use the last book (2) and update the last book. (3)
	// if post-open, flag is off and new book is complete,
	//    don't use the last book, don't update the last book, and set the flag on. (4)
	// if post-open and flag is on,
	//    don't use the last book and don't update the last book.

	const int level = 5;
	bool complete = book_complete(this_line, level);

	vector<string> v;
	if( !pre_open && *recovered == 0 && !complete && !last_line.empty() ) // (2)
	{
		v = last_line;

		// update v with this_line
		for( int i=5; i<=60; i+=6 )
		{
			if( !this_line[i].empty() )
				v[i] = this_line[i];
			if( !this_line[i+1].empty() )
				v[i+1] = this_line[i+1];
			if( !this_line[i+3].empty() )
				v[i+3] = this_line[i+3];
			if( this_line.size() > i+4 && !this_line[i+4].empty() )
				v[i+4] = this_line[i+4];
		}
	}
	else
		v = this_line;

	// Read
	map<unsigned, unsigned> bidvol;
	map<unsigned, unsigned> askvol;
	for( int i=5; i<=60; i+=6 )
	{
		double bid = atof( v[i].c_str() );
		int bidSize = atoi( v[i+1].c_str() );
		double ask = atof( v[i+3].c_str() );
		int askSize = 0;
		if( v.size() > i+4 )
			askSize = atoi( v[i+4].c_str() );

		if( bid > 0 && bidSize > 0 )
		{
			if( bid > 42949672 )
			{
				cerr << " price " << bid << " will cause overflow of unsigned." << endl;
				//exit(4);
			}
			else
				bidvol[ceil(bid*prc_mult_-0.5)] = bidSize;
		}
		if( ask > 0 && askSize > 0 )
		{
			if( ask > 42949672 )
			{
				cerr << " price " << ask << " will cause overflow of unsigned." << endl;
				//exit(4);
			}
			else
				askvol[ceil(ask*prc_mult_-0.5)] = askSize;
		}
	}

	// update the last book (1) (3)
	if( pre_open || (!pre_open && *recovered == 0 && !complete) )
	{
		last_line = v;
	}

	// Set recovered.
	if( !pre_open && *recovered == 0 && complete ) // (4)
	{
		*recovered = 1;
	}

	Book book(bidvol, askvol);
	return book;
}

bool BinTSEBook::book_complete( vector<string>& v, int level )
{
	for( int i=5; i<=5+(level-1)*6; i+=6 )
	{
		if( v.size() > i+4 && !v[i].empty() &&
			!v[i+1].empty() && !v[i+3].empty() && !v[i+4].empty() )
		{
			continue;
		}
		else
			return false;
	}

	return true;
}

vector<QuoteInfo> BinTSEBook::update_book( Book* book, vector<OrderData>& orders )
{
	vector<QuoteInfo> quotes;

	QuoteInfo quote;
	quote.bidEx = market_[0];
	quote.askEx = market_[0];
	book->get_quote( quote );
	for( vector<OrderData>::iterator it = orders.begin(); it != orders.end(); ++it )
	{
		book->update( *it );
		if( book->get_quote(quote) )
		{
			if( quotes.empty() ) // return one quote at most.
				quotes.push_back(quote);
			else
				quotes[0] = quote;
		}
	}

	return quotes;
}
