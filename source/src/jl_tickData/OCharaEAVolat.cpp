#include <jl_tickData/OCharaEAVolat.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/GTH.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
#define WRITE_DB
using namespace std;

OCharaEAVolat::OCharaEAVolat(string market, int idate, int idate1, int idate40)
:OCharaEAbase(market, idate, idate1, idate40)
{}

OCharaEAVolat::~OCharaEAVolat()
{}

void OCharaEAVolat::finish_name( string& symbol )
{
	if( volume_ > 0 && nTrades_ > 0 )
	{
		double volat = volatility_n( vMsec_, vBid_, vAsk_, market_ );

		vTicker_.push_back(symbol);
		vVolatility_.push_back( volat );
		vNQuotes_.push_back( nQuotes_ );
	}
	clear();

	return;
}

void OCharaEAVolat::write_chara()
{
	// Check tickDataOK
	bool dataOK = wc_get_dataOK();
	if( dataOK )
		wc_write_from_bin();

	return;
}

void OCharaEAVolat::wc_write_from_bin()
{
	vector<vector<string> > vvToday;
	string cmdT = (string)" select symbol "
		+ " from stockCharacteristics "
		+ " where idate = " + itos(idate_)
		+ " and market = " + quoteN(mto::code(market_));
	GODBC::Instance()->get(mto::hf(market_))->ReadTable(cmdT, &vvToday);

	set<string> tickers;
	for( vector<vector<string> >::iterator it = vvToday.begin(); it != vvToday.end(); ++it )
	{
		string ticker = trim( (*it)[0] );
		if( !ticker.empty() )
			tickers.insert( ticker );
	}

	// Write the binary file information.
	int size = vTicker_.size();
	for( int i=0; i<size; ++i )
	{
		// Write
		string ticker = vTicker_[i];
		if( tickers.count(ticker) )
		{
			int nquotes = vNQuotes_[i];
			if( nquotes > 10 )
			{
				string uid = GTH::Instance()->get(market_)->TickerToUnique(ticker, idate_);

				string cmd = (string)"update stockCharacteristics "
					+ " set "
					+ " volatility = " + dtosN0n( vVolatility_[i], 6 )
					+ " where idate = " + itos(idate_)
					+ " and symbol = " + quoteN(ticker)
					+ " and market = " + quoteN(mto::code(market_));
				GODBC::Instance()->get(mto::hf(market_))->ExecDirect(cmd.c_str());
			}
		}
	}

	return;
}