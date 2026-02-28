#include <jl_bin/BinReuterBook.h>
#include "optionlibs/TickData.h"
#include <jl_lib/InputCounter.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/mto.h>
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

BinReuterBook::BinReuterBook(string market, int idate, int yesterday)
:BinReuterBase(market, idate, yesterday, "MarketDepth"),
uintMax_( (unsigned int)UINT_MAX ),
verbose_(false),
size_mult_(1.0),
idate_(idate)
{
	if( "AT" == market_ || "AK" == market_ || "AQ" == market_ )
		prc_mult_ = 100;
	else
		prc_mult_ = 10000;
  if ( "AW" == market_ )
    size_mult_ = 1000;
}

BinReuterBook::~BinReuterBook()
{}

void BinReuterBook::set_verbose( bool v )
{
	verbose_ = v;
	return;
}

void BinReuterBook::make_bin()
{
	// For markets that trade through a GMT day, e.g. Tokyo Stock Exchange and Australian
	// Stock Exchange that provide Market Depth data, all market depth records are zero
	// filled at exactly 00:00:00. When the next update to the depth fields are received
	// anytime after this time, those fields are displayed in their appropriate slots
	// while the memory of the previous values is lost. m_recovered is set to 1 when the
	// market depth information becomes available after GMT 00:00:00.

	map<string, vector<string> > m_last_line;
	map<string, Book> m_book;
	map<string, TickSeries<OrderData> > m_tsO; // ticker - TickSeries<OrderData>
	map<string, TickSeries<QuoteInfo> > m_tsQ; // ticker - TickSeries<QuoteInfo>

	for( vector<string>::iterator it = files_.begin(); it != files_.end(); ++it )
	{
		ifstream ifs( (*it).c_str() );
		if( ifs.is_open() )
		{
			cout << " BinReuterBook reading file " << *it << endl;
			InputCounter ic("line", 10);
			Book* book = 0;
			TickSeries<OrderData>* tsO = 0;
			TickSeries<QuoteInfo>* tsQ = 0;
			vector<string>* last_line = 0;

			while( !ifs.eof() )
			{        
				string line;
				vector<string> split_line;
				getline(ifs, line);
				++ic;

				split_line = splitN_Reuter(line,',');
				int line_size = split_line.size();
				if( line[0] == '#' ) // first line.
				{
					vector<string>::iterator itBegin = split_line.begin();
					vector<string>::iterator itEnd = split_line.end();
         
					vector<string>::iterator itBid = find(itBegin, itEnd, "L1-BidPrice");
					iBid_ = distance(itBegin, itBid);

					vector<string>::iterator itAsk = find(itBegin, itEnd, "L1-AskPrice");
					bid_ask_offset_ = distance(itBid, itAsk);

					nField_ = iBid_ - 1 + bid_ask_offset_ * 2 * 10;
				}
				else if( line_size >= nField_ )
				{
					string type = split_line[4];
					if( type == "Market Depth" )
					{
						string ric = split_line[0];
						string ticker = rh_->RICToTicker(ric);
					
						if( !ticker.empty() )
						{							
							if( m_book.find(ticker) == m_book.end() )
								m_book[ticker] = Book();
							book = &(m_book[ticker]);
							tsO = &(m_tsO[ticker]);
							tsQ = &(m_tsQ[ticker]);
							last_line = &(m_last_line[ticker]); // if split_line is incomplete, update the last_line. A line is incomplete if any price or size from level 1 to 5 is empty.
							fill_tickSeries( split_line, *last_line, book, tsO, tsQ );
						}
					}
				}	
			}
			ifs.close();
		}
	}

	cout << "Writing tick data" << endl;
	cout << "order #tickers " << m_tsO.size() << endl;
	cout << "quote #tickers " << m_tsQ.size() << endl;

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

	tStoOrder.WriteBIN( idate_, output_dir(), longTicker_ );
	tStoQuote.WriteBIN( idate_, output_dir(), longTicker_ );
	tStoOrder.Clear();
	tStoQuote.Clear();

	return;
}

void BinReuterBook::fill_tickSeries( vector<string>& v, vector<string>& last_line, Book* oldBook,
		TickSeries<OrderData>* tsO, TickSeries<QuoteInfo>* tsQ )
{
	string type = v[4];
	unsigned idate = get_idate( v[1] );

	// Asian data may have a time stamp from a day before in GMT.
	if( idate == idate_ || idate == yesterday_ )
	{
		// msecs is the time since today 00:00AM, local time.
		int msecs = get_msecs( idate, v[2] );
		bool pre_open = msecs < msecOpen_;

		// make sure that the data is for today (local time).
		if( msecs > 0 && msecs < 24*60*60*1000 )
		{
			// update
			if( valid_line(v) )
			{
				Book newBook = get_orderbook( v, last_line, pre_open );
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
	}
	return;
}

bool BinReuterBook::valid_line( vector<string>& v )
{
	int v_size = v.size();
	vector<double> vBid;
	vector<double> vAsk;
	for( int i = iBid_; i <= nField_ - (bid_ask_offset_ * 2); i += (bid_ask_offset_ * 2) )
	{
		double bid = atof( v[i].c_str() );
		int bidSize = atoi( v[i + 1].c_str() );
		double ask = atof( v[i + bid_ask_offset_].c_str() );
		int askSize = 0;
		if( v_size > i+4 )
			askSize = atoi( v[i + bid_ask_offset_ + 1].c_str() );

		if( bid > 0 && bidSize > 0 )
			vBid.push_back(bid);
		if( ask > 0 && askSize > 0 )
			vAsk.push_back(ask);
	}

	vector<double>::iterator vBid_end = vBid.end();
	for( vector<double>::iterator it = vBid.begin(); it != vBid_end && (it+1) != vBid_end; ++it )
		if( (*it) <= (*(it+1)) )
			return false;

	vector<double>::iterator vAsk_end = vAsk.end();
	for( vector<double>::iterator it = vAsk.begin(); it != vAsk_end && (it+1) != vAsk_end; ++it )
		if( (*it) >= (*(it+1)) )
			return false;

	return true;
}

Book BinReuterBook::get_orderbook( vector<string>& this_line, vector<string>& last_line,
							   bool pre_open )
{
	// if pre-open:
  //    Do no update from last_line. Assign this_line to last_line. (1)
	// if post-open, flag is off, and new book is not complete(prices and sizes not empty up to 5 levels):
	//    use the last book (2) and update the last book. (3)
	// if post-open, flag is off, and new book is complete:
	//    don't use the last book, don't update the last book, and set the flag on. (4)
	// if post-open, and flag is on:
	//    don't use the last book and don't update the last book.

	const int level = 5;
	bool complete = book_complete(this_line, level);

	vector<string> v;
	if( !pre_open && !complete && !last_line.empty() ) // (2)
	{
		v = last_line;

		// update v with this_line
		for( int i = iBid_; i <= nField_ - (bid_ask_offset_ * 2); i += (bid_ask_offset_ * 2) )
		{
			if( !this_line[i].empty() )
				v[i] = this_line[i];
			if( !this_line[i + 1].empty() )
				v[i + 1] = this_line[i + 1];
			if( !this_line[i + bid_ask_offset_].empty() )
				v[i + bid_ask_offset_] = this_line[i + bid_ask_offset_];
			if( this_line.size() > i+4 && !this_line[i + bid_ask_offset_ + 1].empty() )
				v[i + bid_ask_offset_ + 1] = this_line[i + bid_ask_offset_ + 1];
		}
	}
	else
		v = this_line;

	// Read
	int v_size = v.size();
	map<unsigned, unsigned> bidvol;
	map<unsigned, unsigned> askvol;
	for( int i = iBid_; i <= nField_ - (bid_ask_offset_ * 2); i += (bid_ask_offset_ * 2) )
	{
		double bid = atof( v[i].c_str() );
		int bidSize = atoi( v[i + 1].c_str() ) * size_mult_;
		double ask = atof( v[i + bid_ask_offset_].c_str() );
		int askSize = 0;
		if( v_size > i + bid_ask_offset_ + 1 )
			askSize = atoi( v[i + bid_ask_offset_ + 1].c_str() ) * size_mult_;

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
  // last book always needs to be updated, in case of incomplete line in the middile of the day
  last_line = v;

	Book book(bidvol, askvol);
	return book;
}

bool BinReuterBook::book_complete( vector<string>& v, int level )
{
  // A line is complete if all the prices and sizes from level-1 to level-5 are not empty.

	for( int i = iBid_; i <= iBid_ + (level-1) * (bid_ask_offset_ * 2); i += (bid_ask_offset_ * 2) )
	{
		if( v.size() > i + bid_ask_offset_ + 1 && !v[i].empty() &&
			!v[i + 1].empty() && !v[i + bid_ask_offset_].empty() && !v[i + bid_ask_offset_ + 1].empty() )
		{
			continue;
		}
		else
			return false;
	}
	return true;
}

vector<QuoteInfo> BinReuterBook::update_book( Book* book, vector<OrderData>& orders )
{
	vector<QuoteInfo> quotes;

	QuoteInfo quote;
	quote.bidEx = mto::code(market_)[0];
	quote.askEx = mto::code(market_)[0];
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
