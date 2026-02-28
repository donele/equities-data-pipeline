#ifndef __euBook__
#define __euBook__
#include "optionlibs/TickData.h"
#include <map>
#include <iostream>

namespace euBook
{
	struct OrderID {
		unsigned insertDate;
		unsigned orderNum;
		unsigned char bs;
	};

	struct OrderBookEntry {
	public:
		OrderBookEntry(){}
		OrderBookEntry(unsigned idate_, unsigned msecs_, unsigned insertDate_,
			unsigned orderNum_, unsigned char bs_, unsigned char action_,
			unsigned price_, unsigned volume_executed_, unsigned volume_left_);
		friend std::ostream& operator <<(std::ostream& os, const OrderBookEntry& lhs);
		unsigned idate;
		unsigned msecs;
		unsigned insertDate;
		unsigned orderNum;
		unsigned tradeNum;
		unsigned char bs;
		unsigned char action;
		unsigned price;
		unsigned volume_executed; // added, deleted, or trade-executed.
		unsigned volume_left; // volume left on the order after the entry is processed.
	};

	// typedef's
	typedef std::vector<OrderBookEntry> VOrderBookEntry;
	typedef std::vector<OrderBookEntry>::iterator VOrderBookEntryIter;
	typedef std::vector<OrderBookEntry>::reverse_iterator VOrderBookEntryRIter;
	typedef std::pair<VOrderBookEntryIter, VOrderBookEntryIter> VOrderBookEntryIterPair;

	// more typedef's
	typedef VOrderBookEntry Vobe;
	typedef VOrderBookEntryIter VobeIter;
	typedef VOrderBookEntryRIter VobeRIter;
	typedef VOrderBookEntryIterPair VobeIterPair;

	struct OrderBookEntryIDEqual:
			public std::binary_function<OrderID, OrderBookEntry, bool> {
			bool operator()(const OrderID& lhs, const OrderBookEntry& rhs) const;
		};

	struct OrderBookEntryLess:
		public std::binary_function<OrderBookEntry, OrderBookEntry, bool> {
			bool operator()(const OrderBookEntry& lhs, const OrderBookEntry& rhs) const;
			bool is_history( const unsigned char type ) const;
		};

	struct OrderBookEntryPriceLess:
		public std::binary_function<OrderBookEntry, unsigned, bool> {
			bool operator()(const OrderBookEntry& lhs, const unsigned& rhs) const;
		};

	struct TradeReportEntry {
	public:
		TradeReportEntry(){}
		TradeReportEntry(int idate_, int msecs_, int tradeNum_, double price_, int volume_);
		friend std::ostream& operator <<(std::ostream& os, const TradeReportEntry& lhs);
		int idate;
		int msecs;
		int tradeNum;
		double price;
		int volume;
	};

	// typedef's
	typedef std::vector<TradeReportEntry> Vtre;
	typedef std::vector<TradeReportEntry>::iterator VtreIter;
	typedef std::vector<TradeReportEntry>::reverse_iterator VtreRIter;
	typedef std::pair<VtreIter, VtreIter> VtreIterPair;

	struct TradeReportEntryLess:
		public std::binary_function<TradeReportEntry, TradeReportEntry, bool> {
			bool operator()(const TradeReportEntry& lhs, const TradeReportEntry& rhs) const;
		};

	std::ostream& operator <<(std::ostream& os, const OrderBookEntry& obj);
	std::ostream& operator <<(std::ostream& os, const TradeReportEntry& obj);
}

//std::ostream& operator <<(std::ostream& os, const OrderData& obj);

#endif __euBook__