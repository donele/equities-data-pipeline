#include <jl_bin/euBook.h>
#include "optionlibs/TickData.h"
#include <iostream>
using namespace std;

namespace euBook
{
	OrderBookEntry::OrderBookEntry(unsigned idate_, unsigned msecs_, unsigned insertDate_,
		unsigned orderNum_, unsigned char bs_, unsigned char action_,
		unsigned price_, unsigned volume_executed_, unsigned volume_left_)
	:idate(idate_),
	msecs(msecs_),
	insertDate(insertDate_),
	orderNum(orderNum_),
	tradeNum(0),
	bs(bs_),
	action(action_),
	price(price_),
	volume_executed(volume_executed_),
	volume_left(volume_left_)
	{}

	bool OrderBookEntryLess::operator()(const OrderBookEntry& lhs, const OrderBookEntry& rhs) const
	{
		if( lhs.idate < rhs.idate )
			return true;
		else if( lhs.idate > rhs.idate )
			return false;
		else if( lhs.msecs < rhs.msecs )
			return true;
		else if( lhs.msecs > rhs.msecs )
			return false;
		else if( lhs.tradeNum < rhs.tradeNum )
			return true;
		else if( lhs.tradeNum > rhs.tradeNum )
			return false;
		else if( lhs.insertDate < rhs.insertDate )
			return true;
		else if( lhs.insertDate > rhs.insertDate )
			return false;
		else if( lhs.orderNum < rhs.orderNum )
			return true;
		else if( lhs.orderNum > rhs.orderNum )
			return false;
		else if( lhs.bs < rhs.bs )
			return true;
		else if( lhs.bs > rhs.bs )
			return false;
		else if( lhs.action == 'A' && rhs.action != 'A' )
			return true;
		else if( lhs.action != 'A' && rhs.action == 'A' )
			return false;
		else if( lhs.action == 'T' && rhs.action != 'T' )
			return true;
		else if( lhs.action != 'T' && rhs.action == 'T' )
			return false;

		return false;
	}

	bool OrderBookEntryIDEqual::operator()(const OrderID& lhs, const OrderBookEntry& rhs) const
	{
		//return lhs == rhs.orderID;
		bool ret = lhs.insertDate == rhs.insertDate &&
					lhs.orderNum == rhs.orderNum &&
					lhs.bs == rhs.bs;
		return ret;
	}

	bool OrderBookEntryPriceLess::operator()(const OrderBookEntry& lhs, const unsigned& rhs) const
	{
		return lhs.price < rhs;
	}

	TradeReportEntry::TradeReportEntry(int idate_, int msecs_,
					int tradeNum_, double price_, int volume_)
	:idate(idate_),
	msecs(msecs_),
	tradeNum(tradeNum_),
	price(price_),
	volume(volume_)
	{}

	bool TradeReportEntryLess::operator()(const TradeReportEntry& lhs, const TradeReportEntry& rhs) const
	{
		if( lhs.idate < rhs.idate )
			return true;
		else if( lhs.idate > rhs.idate )
			return false;
		else if( lhs.msecs < rhs.msecs )
			return true;
		else if( lhs.msecs > rhs.msecs )
			return false;
		else if( lhs.tradeNum < rhs.tradeNum )
			return true;
		else if( lhs.tradeNum > rhs.tradeNum )
			return false;

		return false;
	}

	ostream& operator <<(ostream& os, const OrderBookEntry& obj)
	{
		//int oNum = (obj.orderID >> 1) & 0x3FFFF;
		//int oDate = (obj.orderID >> 19) & 0x7FF;
		char line[200];
		sprintf(line, "%8d %8d %8d %4d %c %c %8d %6d %6d",
			obj.idate, obj.msecs, obj.insertDate, obj.orderNum, obj.bs, obj.action, obj.price,
			obj.volume_executed, obj.volume_left );
		os << line;
		return os;
	}

	ostream& operator <<(ostream& os, const TradeReportEntry& obj)
	{
		os << obj.idate << " " << obj.msecs << " " << obj.tradeNum << " "
			<< obj.price << " " << obj.volume;
		return os;
	}

}