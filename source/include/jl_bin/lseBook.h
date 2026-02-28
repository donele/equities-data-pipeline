#ifndef __lseBook__
#define __lseBook__

#include "optionlibs/TickData.h"
#include <map>
#include <iostream>

namespace lseBook
{/*
	struct Book {
		unsigned msecs;
		std::map<unsigned, unsigned> bidvol;
		std::map<unsigned, unsigned> askvol;
		bool update( OrderData& order );
		bool get_quote( QuoteInfo& quote );
	};*/

	struct OrderBookEntry {
	public:
		OrderBookEntry(){}
		OrderBookEntry(unsigned idate_, unsigned msecs_,
			unsigned msgNum_, std::string code_, unsigned char bs_, unsigned char action_,
				unsigned price_, unsigned volume_executed_, unsigned volume_left_);
		friend std::ostream& operator <<(std::ostream& os, const OrderBookEntry& lhs);
		unsigned idate;
		unsigned msecs;
		unsigned msgNum;
		std::string code;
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

	struct OrderBookEntryLess:
		public std::binary_function<OrderBookEntry, OrderBookEntry, bool> {
			bool operator()(const OrderBookEntry& lhs, const OrderBookEntry& rhs) const;
			bool is_history( const unsigned char type ) const;
		};

	struct OrderBookEntryCodeEqual:
			public std::binary_function<std::string, OrderBookEntry, bool> {
			bool operator()(const std::string& lhs, const OrderBookEntry& rhs) const;
		};

	//struct OrderBookEntryDateLess:
	//	public std::binary_function<int, OrderBookEntry, bool> {
	//		bool operator()(const int& lhs, const OrderBookEntry& rhs) const;
	//		bool operator()(const OrderBookEntry& lhs, const int& rhs) const;
	//	};

	struct OrderBookEntryPriceLess:
		public std::binary_function<OrderBookEntry, unsigned, bool> {
			bool operator()(const OrderBookEntry& lhs, const unsigned& rhs) const;
		};

	struct OrderBookEntryIsTrade:
		public std::unary_function<OrderBookEntry, bool> {
			bool operator()(const OrderBookEntry& obj) const;
		};

	struct TradeReportEntry {
	public:
		TradeReportEntry(){}
		TradeReportEntry(int idate_, int msecs_, int msgNum_, double price_, int volume_);
		friend std::ostream& operator <<(std::ostream& os, const TradeReportEntry& lhs);
		int idate;
		int msecs;
		int msgNum;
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

	//struct TradeReportEntryDateLess:
	//	public std::binary_function<int, TradeReportEntry, bool> {
	//		bool operator()(const int& lhs, const TradeReportEntry& rhs) const;
	//		bool operator()(const TradeReportEntry& lhs, const int& rhs) const;
	//	};

	//std::ostream& operator <<(std::ostream& os, const Book& obj);
	std::ostream& operator <<(std::ostream& os, const OrderBookEntry& obj);
	std::ostream& operator <<(std::ostream& os, const TradeReportEntry& obj);
}

//std::ostream& operator <<(std::ostream& os, const OrderData& obj);

#endif __lseBook__