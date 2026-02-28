#include "optionlibs/TickData.h"
#include <jl_bin/tickDataUtil.h>

bool QuoteMsecLess::operator()(const QuoteInfo& lhs, const QuoteInfo& rhs) const
{
	if( lhs.msecs < rhs.msecs )
		return true;

	return false;
}

bool TradeMsecLess::operator()(const TradeInfo& lhs, const TradeInfo& rhs) const
{
	if( lhs.msecs < rhs.msecs )
		return true;

	return false;
}
