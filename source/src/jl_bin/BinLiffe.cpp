#include <jl_bin/BinLiffe.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
using namespace std;

BinLiffe::BinLiffe()
:exCode_(-1),
ticker_base_(""),
input_dir_(""),
output_dir_("")
{
	msecOpen_ = 8*60*60*1000;
	msecClose_ = 17*60*60*1000 + 30*60*1000;
}

BinLiffe::~BinLiffe()
{}

void BinLiffe::set_exCode( int exCode )
{
	exCode_ = exCode;
	return;
}

void BinLiffe::set_ticker_base( string ticker )
{
	ticker_base_ = ticker;
	return;
}

void BinLiffe::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void BinLiffe::set_output_dir( string odir )
{
	output_dir_ = odir;
	return;
}

void BinLiffe::add_file( string file )
{
	files_.push_back( file );
	return;
}

void BinLiffe::make_bin()
{
	int bidSize = 0;
	int askSize = 0;
	float bid = 0;
	float ask = 0;
	const unsigned char bidEx = exCode_;
	const unsigned char askEx = exCode_;

	map<string, string> m_MMM_MM;
	m_MMM_MM["Jan"] = "01";
	m_MMM_MM["Feb"] = "02";
	m_MMM_MM["Mar"] = "03";
	m_MMM_MM["Apr"] = "04";
	m_MMM_MM["May"] = "05";
	m_MMM_MM["Jun"] = "06";
	m_MMM_MM["Jul"] = "07";
	m_MMM_MM["Aug"] = "08";
	m_MMM_MM["Sep"] = "09";
	m_MMM_MM["Oct"] = "10";
	m_MMM_MM["Nov"] = "11";
	m_MMM_MM["Dec"] = "12";

	for( vector<string>::const_iterator it = files_.begin(); it != files_.end(); ++it )
	{
		// Write quote binary first
		string filename = input_dir_ + (*it);
		ifstream infile( filename.c_str() );
		if( infile.is_open() )
		{
			QuoteInfo quote;
			map<string, TickStorage<QuoteInfo> > m_date_tsQ;
			TradeInfo trade;
			map<string, TickStorage<TradeInfo> > m_date_tsT;

			string line;
			map<string, double> m_ticker_lastBidQty;
			map<string, double> m_ticker_lastBidPrc;
			map<string, double> m_ticker_lastAskQty;
			map<string, double> m_ticker_lastAskPrc;
			string last_date = "";
			string date = "";
			while( !infile.eof() )
			{
				getline(infile, line);
				if( line.size() < 34 )
					continue;

				string BAT = line.substr( line.find(",",21)+1, 1 );
				if( "A" == BAT || "B" == BAT || "T" == BAT )
				{
					string hh = line.substr( line.find(" ",0)+1, 2 );
					string mm = line.substr( line.find(" ",0)+4, 2 );
					string ss = line.substr( line.find(" ",0)+7, 2 );
					int msecs = atoi(hh.c_str())*60*60*1000 + atoi(mm.c_str())*60*1000 + atoi(ss.c_str())*1000;
					if( msecs >= msecOpen_ && msecs <= msecClose_ )
					{
						int pos_1stdash = line.find("-",0);
						string date_yyyy = line.substr( line.find("-",3)+1, 4 );
						string MMM = line.substr( pos_1stdash+1, 3 );
						string date_mm = m_MMM_MM[MMM];
						string date_dd = line.substr(0, pos_1stdash);
						if( 1 == pos_1stdash )
							date_dd = (string)"0" + date_dd;
						date = date_yyyy + date_mm + date_dd;

						if( "" == last_date )
							last_date = date;
						else if( date != last_date )
						{
							m_ticker_lastBidQty.clear();
							m_ticker_lastBidPrc.clear();
							m_ticker_lastAskQty.clear();
							m_ticker_lastAskPrc.clear();
							last_date = date;
						}

						string expir_yy = line.substr( line.find(",",0)+7, 2 );
						string expir_mm = m_MMM_MM[line.substr( line.find(",",0)+1, 3 )];
						string ticker = ticker_base_ + expir_yy + expir_mm;

						int pos_last_comma = line.rfind(",",line.size()-1);
						int pos_2ndlast_comma = line.rfind(",",pos_last_comma-1);
						string sqty = line.substr( pos_last_comma+1, line.size()-1-pos_last_comma );
						string sprc = line.substr( pos_2ndlast_comma+1, pos_2ndlast_comma-pos_last_comma-1 );
						int qty = atoi( sqty.c_str() );
						double prc = atof( sprc.c_str() );

						if( BAT == "B" ) // bid
						{
							m_ticker_lastBidQty[ticker] = qty;
							m_ticker_lastBidPrc[ticker] = prc;
						}
						else if( BAT == "A" ) // ask
						{
							m_ticker_lastAskQty[ticker] = qty;
							m_ticker_lastAskPrc[ticker] = prc;
						}

						if( "A" == BAT || "B" == BAT )
						{
							if( 0 != m_ticker_lastBidPrc[ticker] && 0 != m_ticker_lastAskPrc[ticker] )
							{
								// insert
								if( m_date_tsQ.find(date) == m_date_tsQ.end() )
								{
									TickStorage<QuoteInfo> tsQ;
									m_date_tsQ[date] = tsQ;
								}

								quote.msecs=msecs;
								quote.bidEx=bidEx;
								quote.bidSize=m_ticker_lastBidQty[ticker];
								quote.bid=m_ticker_lastBidPrc[ticker];
								quote.ask=m_ticker_lastAskPrc[ticker];
								quote.askSize=m_ticker_lastAskQty[ticker];
								quote.askEx=askEx;
								m_date_tsQ[date].Insert(ticker.c_str(),quote);
							}
						}
						else if( "T" == BAT )
						{
							if( m_date_tsT.find(date) == m_date_tsT.end() )
							{
								TickStorage<TradeInfo> tsT;
								m_date_tsT[date] = tsT;
							}
							trade.msecs=msecs;
							trade.qty=qty;
							trade.price=prc;
							trade.flags=0;
							m_date_tsT[date].Insert(ticker.c_str(),trade);
						}
					}
				}
			} // while !eof
			infile.close();
			for( map<string, TickStorage<QuoteInfo> >::const_iterator it = m_date_tsQ.begin(); it != m_date_tsQ.end(); ++it )
			{
				string date = (*it).first;
				m_date_tsQ[date].WriteBIN(atoi(date.c_str()),output_dir_.c_str());
			}
			for( map<string, TickStorage<TradeInfo> >::const_iterator it = m_date_tsT.begin(); it != m_date_tsT.end(); ++it )
			{
				string date = (*it).first;
				m_date_tsT[date].WriteBIN(atoi(date.c_str()),output_dir_.c_str());
			}
		} // if file is open
	} // for each file (or month)

	return;
}