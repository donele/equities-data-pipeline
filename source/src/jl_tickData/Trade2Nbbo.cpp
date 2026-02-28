#include <jl_tickData/Trade2Nbbo.h>
#include <string>
#include <map>
#include <jl_lib/jlutil.h>
using namespace std;

Trade2Nbbo::Trade2Nbbo(string ticker, int idate)
:ticker_(ticker),
idate_(idate)
{}

void Trade2Nbbo::add_book(string book, vti itBegin, vti itEnd)
{
	// Two adjacent iterators for each book.
	mIters_.insert( make_pair(book, make_pair(itEnd, itBegin)) );
	mEnds_.insert( make_pair(book, itEnd) );

	return;
}

bool Trade2Nbbo::advance()
{
	// Find the books with the next Trade at the closest future.
	multimap<int, string> mTimeBook;
	map<string, pair<vti, vti> >::iterator it;
	for( it = mIters_.begin(); it != mIters_.end(); ++it )
	{
		string book = it->first;
		vti it2 = it->second.second;
		vti itE = mEnds_[book];
		if( it2 != itE )
			mTimeBook.insert( make_pair(it2->msecs, book) );
	}

	// Advance an iterator.
	if( !mTimeBook.empty() )
	{
		multimap<int, string>::iterator itb = mTimeBook.begin();
		int msecs = mTimeBook.begin()->first;
		string book = itb->second;

		vti& it1 = mIters_[book].first;
		vti& it2 = mIters_[book].second;
		it1 = it2++;

		trade_ = *(it1);
		return true;
	}

	return false;
}

TradeInfo Trade2Nbbo::get_trade()
{
	return trade_;
}