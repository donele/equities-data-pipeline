#ifndef __tickDataUtil__
#define __tickDataUtil__

struct QuoteMsecLess:
	public std::binary_function<QuoteInfo, QuoteInfo, bool> {
		bool operator()(const QuoteInfo& lhs, const QuoteInfo& rhs) const;
	};

struct TradeMsecLess:
	public std::binary_function<TradeInfo, TradeInfo, bool> {
		bool operator()(const TradeInfo& lhs, const TradeInfo& rhs) const;
	};

#endif