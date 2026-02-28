#include <jl_tickData/Tob2Nbbo.h>
#include <string>
#include <map>
#include <jl_lib/jlutil.h>
using namespace std;

Tob2Nbbo::Tob2Nbbo(string ticker, int idate)
:ticker_(ticker),
idate_(idate),
msecs_(0)
{}

void Tob2Nbbo::add_book(string book, vqi itBegin, vqi itEnd)
{
	// Two adjacent iterators for each book.
	mIters_.insert( make_pair(book, make_pair(itEnd, itBegin)) );
	mEnds_.insert( make_pair(book, itEnd) );

	return;
}

bool Tob2Nbbo::advance()
{
	// Find the books with the next Quote at the closest future.
	multimap<int, string> mTimeBook;
	map<string, pair<vqi, vqi> >::iterator it;
	for( it = mIters_.begin(); it != mIters_.end(); ++it )
	{
		string book = it->first;
		vqi it2 = it->second.second;
		vqi itE = mEnds_[book];
		if( it2 != itE )
			mTimeBook.insert( make_pair(it2->msecs, book) );
	}

	if( !mTimeBook.empty() )
	{
		int msecs = mTimeBook.begin()->first;
		multimap<int, string>::iterator itm;
		multimap<int, string>::iterator upperBound = mTimeBook.upper_bound(msecs);

		// Advance the iterators for the books.
		for( itm = mTimeBook.begin(); itm != upperBound; ++itm )
		{
			string book = itm->second;
			vqi& it1 = mIters_[book].first;
			vqi& it2 = mIters_[book].second;
			it1 = it2++;
		}

		msecs_ = msecs;
		return true;
	}

	return false;
}

bool Tob2Nbbo::update_quote()
{
	QuoteInfo qBid;
	QuoteInfo qAsk;

	// Loop over the books and find the best quote.
	map<string, pair<vqi, vqi> >::iterator it;
	for( it = mIters_.begin(); it != mIters_.end(); ++it )
	{
		string book = it->first;
		vqi it1 = it->second.first;
		vqi itE = mEnds_[book];
		if( it1 != itE )
		{
			QuoteInfo& tobQuote = *(it1);

			// Update bid.
			update_bid(qBid, tobQuote);

			// Update ask.
			update_ask(qAsk, tobQuote);
		}
	}

	// Combine two sides.
	QuoteInfo nbboQuote;
	nbboQuote.ask = qAsk.ask;
	nbboQuote.askEx = qAsk.askEx;
	nbboQuote.askSize= qAsk.askSize;
	nbboQuote.bid = qBid.bid;
	nbboQuote.bidEx = qBid.bidEx;
	nbboQuote.bidSize = qBid.bidSize;

	// If there is any change, update and return true.
	bool changed = false;
	if( fabs(nbboQuote.bid - quote_.bid) > ltmb_ || nbboQuote.bidSize != quote_.bidSize || nbboQuote.bidEx != quote_.bidEx
		|| fabs(nbboQuote.ask - quote_.ask) > ltmb_ || nbboQuote.askSize != quote_.askSize || nbboQuote.askEx != quote_.askEx )
	{
		changed = true;
		quote_.ask = nbboQuote.ask;
		quote_.askEx = nbboQuote.askEx;
		quote_.askSize= nbboQuote.askSize;
		quote_.bid = nbboQuote.bid;
		quote_.bidEx = nbboQuote.bidEx;
		quote_.bidSize = nbboQuote.bidSize;
		quote_.msecs = msecs_;
	}
	return changed;
}

QuoteInfo Tob2Nbbo::get_quote()
{
	return quote_;
}

void Tob2Nbbo::update_bid( QuoteInfo& qBid, QuoteInfo& tobQuote )
{
	if( tobQuote.bid > ltmb_ // new price is valid.
		&& ( qBid.bid < ltmb_ // old price is not valid.
			|| tobQuote.bid - qBid.bid > ltmb_ // new price is better.
			|| (fabs(tobQuote.bid - qBid.bid) < ltmb_ && tobQuote.bidSize > qBid.bidSize) // prices are same, new size is better.
			|| (fabs(tobQuote.bid - qBid.bid) < ltmb_ && tobQuote.bidSize == qBid.bidSize && tobQuote.msecs < qBid.msecs) // same price and size, but earlier.
			)
		)
	{
		qBid.msecs = tobQuote.msecs;
		qBid.bid = tobQuote.bid;
		qBid.bidSize = tobQuote.bidSize;
		qBid.bidEx = tobQuote.bidEx;
	}

	return;
}

void Tob2Nbbo::update_ask( QuoteInfo& qAsk, QuoteInfo& tobQuote )
{
	if( tobQuote.ask > ltmb_ // new price is valid.
		&& ( qAsk.ask < ltmb_ // old price is not valid.
			|| qAsk.ask - tobQuote.ask > ltmb_ // new price is better.
			|| (fabs(qAsk.ask - tobQuote.ask) < ltmb_ && tobQuote.askSize > qAsk.askSize) // prices are same, new size is better.
			|| (fabs(tobQuote.ask - qAsk.ask) < ltmb_ && tobQuote.askSize == qAsk.askSize && tobQuote.msecs < qAsk.msecs) // same price and size, but earlier.
			)
		)
	{
		qAsk.msecs = tobQuote.msecs;
		qAsk.ask = tobQuote.ask;
		qAsk.askSize = tobQuote.askSize;
		qAsk.askEx = tobQuote.askEx;
	}

	return;
}