#include <HModDataOK/OKEnoughStock.h>
#include <jl_lib.h>
using namespace std;

OKEnoughStock::OKEnoughStock()
{}

OKEnoughStock::OKEnoughStock(string market, int idate)
{
	int delayOpen = 0;
	int delayClose = 0;
	if( "CL" == market )
		delayClose = 15 * 60;
	sessions_ = Sessions(market, idate, delayOpen, delayClose);
}

void OKEnoughStock::add(int msecs, string symbol)
{
	bool in_session = sessions_.inSession(msecs);
	if( in_session )
		++(*pCnt_);
	return;
}

void OKEnoughStock::beginTicker(string ticker)
{
	if( !m_symbol_cnt_.count(ticker) )
	{
		m_symbol_cnt_[ticker] = 0;
		pCnt_ = &m_symbol_cnt_[ticker];
	}
	return;
}

bool OKEnoughStock::isGood(string& message, int minNsymbol, int minSymbol_minCnt, int minCnt, string source)
{
	vector<int> vMinCntTest;
	if( source == "Q" )
	{
		vMinCntTest.push_back(100);
		vMinCntTest.push_back(200);
		vMinCntTest.push_back(400);
		vMinCntTest.push_back(800);
		vMinCntTest.push_back(1600);
		vMinCntTest.push_back(3200);
		vMinCntTest.push_back(6400);
		vMinCntTest.push_back(12800);
	}
	else if( source == "T" )
	{
		vMinCntTest.push_back(5);
		vMinCntTest.push_back(10);
		vMinCntTest.push_back(15);
		vMinCntTest.push_back(20);
		vMinCntTest.push_back(25);
		vMinCntTest.push_back(30);
		vMinCntTest.push_back(35);
		vMinCntTest.push_back(40);
	}

	int nsymbol_minCnt = 0;
	int nTest = vMinCntTest.size();
	vector<int> vNsymbol(nTest, 0);
	for( map<string, int>::iterator it = m_symbol_cnt_.begin(); it != m_symbol_cnt_.end(); ++it )
	{
		int cnt = it->second;
		for( int i=0; i<nTest; ++i )
		{
			if( cnt >= vMinCntTest[i] )
				++vNsymbol[i];
		}
		if( cnt >= minCnt )
			++nsymbol_minCnt;
	}

	bool ret = false;
	int nsymbol = m_symbol_cnt_.size();
	if( nsymbol >= minNsymbol && nsymbol_minCnt >= minSymbol_minCnt )
		ret = true;
	else
	{
		if( nsymbol == 0 )
			message = source + " data not found";
		else
			message = source + " not enough stock";
	}

	// Print.
	printf("> %s %5d; ", source.c_str(), nsymbol);

	for( int i=0; i<nTest; ++i )
		printf("%5d", vNsymbol[i]);
	printf("\n");

	return ret;
}