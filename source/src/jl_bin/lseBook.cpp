#include <jl_bin/lseBook.h>
#include "optionlibs/TickData.h"
#include <iostream>
using namespace std;

namespace lseBook
{
	OrderBookEntry::OrderBookEntry(unsigned idate_, unsigned msecs_,
					unsigned msgNum_, string code_, unsigned char bs_, unsigned char action_,
					unsigned price_, unsigned volume_executed_, unsigned volume_left_)
	:idate(idate_),
	msecs(msecs_),
	msgNum(msgNum_),
	code(code_),
	bs(bs_),
	action(action_),
	price(price_),
	volume_executed(volume_executed_),
	volume_left(volume_left_)
	{}

	bool OrderBookEntryLess::operator()(const OrderBookEntry& lhs, const OrderBookEntry& rhs) const
	{
		// See page 7 of "London Stock Exchange Service Delivery, Historic OrderBook
		// Rebuild Data Description and Guidance notes Version 7.0".
		if( lhs.idate < rhs.idate )
			return true;
		else if( lhs.idate > rhs.idate )
			return false;
		else if( lhs.msecs < rhs.msecs )
			return true;
		else if( lhs.msecs > rhs.msecs )
			return false;
		else if( lhs.msgNum < rhs.msgNum )
			return true;
		else if( lhs.msgNum > rhs.msgNum )
			return false;
		else if( lhs.code < rhs.code )
			return true;
		else if( lhs.code > rhs.code )
			return false;
		else if( !is_history(lhs.action) && is_history(rhs.action) )
			return true;
		else if( is_history(lhs.action) && !is_history(rhs.action) )
			return false;
		else if( is_history(lhs.action) && is_history(rhs.action) && lhs.volume_left > rhs.volume_left )
			return true;
		else if( is_history(lhs.action) && is_history(rhs.action) && lhs.volume_left < rhs.volume_left )
			return false;

		return false;
	}

	bool OrderBookEntryLess::is_history( const unsigned char a ) const
	{
		return 'D' == a || 'E' == a || 'P' == a || 'M' == a || 'T' == a;
	}

	bool OrderBookEntryCodeEqual::operator()(const string& lhs, const OrderBookEntry& rhs) const
	{
		return lhs == rhs.code;
	}

	bool OrderBookEntryPriceLess::operator()(const OrderBookEntry& lhs, const unsigned& rhs) const
	{
		return lhs.price < rhs;
	}

	bool OrderBookEntryIsTrade::operator()(const OrderBookEntry& obj) const
	{
		unsigned char action = obj.action;
		return 'P' == action || 'M' == action;
	}

	TradeReportEntry::TradeReportEntry(int idate_, int msecs_,
					int msgNum_, double price_, int volume_)
	:idate(idate_),
	msecs(msecs_),
	msgNum(msgNum_),
	price(price_),
	volume(volume_)
	{}

	bool TradeReportEntryLess::operator()(const TradeReportEntry& lhs, const TradeReportEntry& rhs) const
	{
		// See page 7 of "London Stock Exchange Service Delivery, Historic OrderBook
		// Rebuild Data Description and Guidance notes Version 7.0".
		if( lhs.idate < rhs.idate )
			return true;
		else if( lhs.idate > rhs.idate )
			return false;
		else if( lhs.msecs < rhs.msecs )
			return true;
		else if( lhs.msecs > rhs.msecs )
			return false;
		else if( lhs.msgNum < rhs.msgNum )
			return true;
		else if( lhs.msgNum > rhs.msgNum )
			return false;

		return false;
	}

	ostream& operator <<(ostream& os, const OrderBookEntry& obj)
	{
		os << obj.idate << " " << obj.msecs << " " << obj.msgNum << " " << obj.code
			<< " " << obj.bs << " " << obj.action << " " << obj.price << " "
			<< obj.volume_executed << " " << obj.volume_left;
		return os;
	}

	ostream& operator <<(ostream& os, const TradeReportEntry& obj)
	{
		os << obj.idate << " " << obj.msecs << " " << obj.msgNum << " "
			<< obj.price << " " << obj.volume;
		return os;
	}

}
