#include <jl_bin/BinLiffeBulk.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
using namespace std;

BinLiffeBulk::BinLiffeBulk()
:exCode_(184),
ticker_base_("")
{
	msecOpen_ = 8*60*60*10000;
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

BinLiffeBulk::~BinLiffeBulk()
{}

void BinLiffeBulk::set_ticker_base( string ticker )
{
	ticker_base_ = ticker;
	return;
}

void BinLiffeBulk::make_bin()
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
							//if( 0 != m_ticker_lastBidPrc[ticker] && 0 != m_ticker_lastAskPrc[ticker] )
							//{
							quote.msecs = msecs;
							quote.bidEx = bidEx;
							quote.bidSize = m_ticker_lastBidQty[ticker];
							quote.bid = m_ticker_lastBidPrc[ticker];
							quote.ask = m_ticker_lastAskPrc[ticker];
							quote.askSize = m_ticker_lastAskQty[ticker];
							quote.askEx = askEx;

							if( 0 == quote.askSize )
								quote.ask = 10000000;
							if( 0 == quote.bidSize )
								quote.bid = 0;
							if( 0 == quote.ask )
								quote.ask = 10000000;

							// insert
							if( m_date_tsQ.find(idate) == m_date_tsQ.end() )
							{
								TickStorage<QuoteInfo> tsQ;
								m_date_tsQ[idate] = tsQ;
							}
							m_date_tsQ[idate].Insert(ticker.c_str(),quote);
							//}
						}
						else if( "T" == type )
						{
							trade.msecs=msecs;
							trade.qty=qty;
							trade.price=prc;
							trade.flags=0;

							if( m_date_tsT.find(idate) == m_date_tsT.end() )
							{
								TickStorage<TradeInfo> tsT;
								m_date_tsT[idate] = tsT;
							}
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

string BinLiffeBulk::get_type()
{
	string ret = the_line_.substr( the_line_.find(",",21)+1, 1 );
	return ret;
}

int BinLiffeBulk::get_msecs()
{
	string hh = the_line_.substr( the_line_.find(" ",0)+1, 2 );
	string mm = the_line_.substr( the_line_.find(" ",0)+4, 2 );
	string ss = the_line_.substr( the_line_.find(" ",0)+7, 2 );
	int msecs = atoi(hh.c_str())*60*60*1000 + atoi(mm.c_str())*60*1000 + atoi(ss.c_str())*1000;
	return msecs;
}

int BinLiffeBulk::get_idate()
{
	int pos_1stdash = the_line_.find("-",0);
	string date_yyyy = the_line_.substr( the_line_.find("-",3)+1, 4 );
	string MMM = the_line_.substr( pos_1stdash+1, 3 );
	string date_mm = m_Mmm_MM_[MMM];
	string date_dd = the_line_.substr(0, pos_1stdash);
	if( 1 == pos_1stdash )
		date_dd = (string)"0" + date_dd;
	string date = date_yyyy + date_mm + date_dd;
	int idate = atoi(date.c_str());
	return idate;
}

string BinLiffeBulk::get_ticker()
{
	string expir_yy = the_line_.substr( the_line_.find(",",0)+7, 2 );
	string expir_mm = m_Mmm_MM_[the_line_.substr( the_line_.find(",",0)+1, 3 )];
	string ticker = ticker_base_ + expir_yy + expir_mm;
	return ticker;
}

int BinLiffeBulk::get_qty()
{
	int pos_last_comma = the_line_.rfind(",",the_line_.size()-1);
	string sqty = the_line_.substr( pos_last_comma+1, the_line_.size()-1-pos_last_comma );
	int qty = atoi( sqty.c_str() );
	return qty;
}

double BinLiffeBulk::get_prc()
{
	int pos_last_comma = the_line_.rfind(",",the_line_.size()-1);
	int pos_2ndlast_comma = the_line_.rfind(",",pos_last_comma-1);
	string sprc = the_line_.substr( pos_2ndlast_comma+1, pos_2ndlast_comma-pos_last_comma-1 );
	double prc = atof( sprc.c_str() )/10.0;
	return prc;
}