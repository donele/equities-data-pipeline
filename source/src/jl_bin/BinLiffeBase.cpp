#include <jl_bin/BinLiffeBase.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
using namespace std;

BinLiffeBase::BinLiffeBase()
:exCode_(184),
ticker_base_("")
{
	msecOpen_ = 8*60*60*1000;
	msecClose_ = 17*60*60*1000 + 30*60*1000;

	m_Mmm_MM_["Jan"] = "01";
	m_Mmm_MM_["Feb"] = "02";
	m_Mmm_MM_["Mar"] = "03";
	m_Mmm_MM_["Apr"] = "04";
	m_Mmm_MM_["May"] = "05";
	m_Mmm_MM_["Jun"] = "06";
	m_Mmm_MM_["Jul"] = "07";
	m_Mmm_MM_["Aug"] = "08";
	m_Mmm_MM_["Sep"] = "09";
	m_Mmm_MM_["Oct"] = "10";
	m_Mmm_MM_["Nov"] = "11";
	m_Mmm_MM_["Dec"] = "12";
}

BinLiffeBase::~BinLiffeBase()
{}

void BinLiffeBase::set_ticker_base( string ticker )
{
	ticker_base_ = ticker;
	return;
}

void BinLiffeBase::make_bin()
{
	int bidSize = 0;
	int askSize = 0;
	float bid = 0;
	float ask = 0;
	const unsigned char bidEx = exCode_;
	const unsigned char askEx = exCode_;

	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		// Write quote binary first
		string filename = input_dir_ + (*it);
		ifstream infile( filename.c_str() );
		if( infile.is_open() )
		{
			QuoteInfo quote;
			map<int, TickStorage<QuoteInfo> > m_date_tsQ;
			TradeInfo trade;
			map<int, TickStorage<TradeInfo> > m_date_tsT;

			map<string, double> m_ticker_lastBidQty;
			map<string, double> m_ticker_lastBidPrc;
			map<string, double> m_ticker_lastAskQty;
			map<string, double> m_ticker_lastAskPrc;
			int last_idate = 0;
			int idate = 0;
			while( !infile.eof() )
			{
				getline(infile, the_line_);
				if( the_line_.size() < 34 )
					continue;
				else if( (*(the_line_.substr(0,1).c_str())) >= 65 )
					continue;

				string type = get_type();
				if( "A" == type || "B" == type || "T" == type )
				{
					int msecs = get_msecs();
					if( msecs >= msecOpen_ && msecs <= msecClose_ )
					{
						int idate = get_idate();

						if( 0 == last_idate )
							last_idate = idate;
						else if( idate != last_idate )
						{
							m_ticker_lastBidQty.clear();
							m_ticker_lastBidPrc.clear();
							m_ticker_lastAskQty.clear();
							m_ticker_lastAskPrc.clear();
							last_idate = idate;
						}

						string ticker = get_ticker();
						int qty = get_qty();
						double prc = get_prc();

						if( type == "B" ) // bid
						{
							m_ticker_lastBidQty[ticker] = qty;
							m_ticker_lastBidPrc[ticker] = prc;
						}
						else if( type == "A" ) // ask
						{
							m_ticker_lastAskQty[ticker] = qty;
							m_ticker_lastAskPrc[ticker] = prc;
						}

						if( "A" == type || "B" == type )
						{
							if( 0 != m_ticker_lastBidPrc[ticker] && 0 != m_ticker_lastAskPrc[ticker] )
							{
								// insert
								if( m_date_tsQ.find(idate) == m_date_tsQ.end() )
								{
									TickStorage<QuoteInfo> tsQ;
									m_date_tsQ[idate] = tsQ;
								}

								quote.msecs=msecs;
								quote.bidEx=bidEx;
								quote.bidSize=m_ticker_lastBidQty[ticker];
								quote.bid=m_ticker_lastBidPrc[ticker];
								quote.ask=m_ticker_lastAskPrc[ticker];
								quote.askSize=m_ticker_lastAskQty[ticker];
								quote.askEx=askEx;
								m_date_tsQ[idate].Insert(ticker.c_str(),quote);
							}
						}
						else if( "T" == type )
						{
							if( m_date_tsT.find(idate) == m_date_tsT.end() )
							{
								TickStorage<TradeInfo> tsT;
								m_date_tsT[idate] = tsT;
							}
							trade.msecs=msecs;
							trade.qty=qty;
							trade.price=prc;
							trade.flags=0;
							m_date_tsT[idate].Insert(ticker.c_str(),trade);
						}
					}
				}
			} // while !eof
			infile.close();

			for( map<int, TickStorage<QuoteInfo> >::const_iterator it = m_date_tsQ.begin(); it != m_date_tsQ.end(); ++it )
			{
				int idate = (*it).first;
				m_date_tsQ[idate].WriteBIN(idate,output_dir_.c_str());
			}

			for( map<int, TickStorage<TradeInfo> >::const_iterator it = m_date_tsT.begin(); it != m_date_tsT.end(); ++it )
			{
				int idate = (*it).first;
				m_date_tsT[idate].WriteBIN(idate,output_dir_.c_str());
			}
		} // if file is open
	} // for each file (or month)

	return;
}