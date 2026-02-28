#include <jl_tickData/TwentyDays.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <jl_lib/mto.h>
#include <vector>
#include <list>
#include <algorithm>

using namespace std;

TwentyDays::TwentyDays()
:medVolume_(-1),
medVolatility_(-1),
medNTrades_(-1),
medNQuotes_(-1),
medMedSprd_(-1),
idate_(-1)
{}

TwentyDays::~TwentyDays()
{}

void TwentyDays::add( OneDayChara& chara )
{
	idate_ = chara.idate;
	if( chara.volume > 0 )
		lVolume.push_back(chara.volume);
	if( chara.volatility > 0 )
		lVolatility.push_back(chara.volatility);
	if( chara.nQuotes > 0 )
		lNQuotes.push_back(chara.nQuotes);
	if( chara.nTrades > 0 )
		lNTrades.push_back(chara.nTrades);
	if( chara.medSprd > 0 )
		lMedSprd.push_back(chara.medSprd);

	int svm = lVolume.size();
	int svl = lVolatility.size();
	int snt = lNTrades.size();
	int snq = lNQuotes.size();
	int sm = lMedSprd.size();

	if( svm > 20 )
		lVolume.pop_front();
	if( svl > 20 )
		lVolatility.pop_front();
	if( snq > 20 )
		lNQuotes.pop_front();
	if( snt > 20 )
		lNTrades.pop_front();
	if( sm > 20 )
		lMedSprd.pop_front();

	svm = lVolume.size();
	svl = lVolatility.size();
	snt = lNTrades.size();
	snq = lNQuotes.size();
	sm = lMedSprd.size();
	assert( svm <= 20 && svl <= 20 && snt <= 20 && snq <= 20 && sm <= 20 );

	return;
}

void TwentyDays::get_median()
{
	medVolume_ = -1;
	medVolatility_ = -1;
	medNTrades_ = -1;
	medNQuotes_ = -1;
	medMedSprd_ = -1;

	int svm = lVolume.size();
	int svl = lVolatility.size();
	int snt = lNTrades.size();
	int snq = lNQuotes.size();
	int sm = lMedSprd.size();

	if( svm == 20 )
		medVolume_ = get_median( lVolume );
	if( svl == 20 )
		medVolatility_ = get_median( lVolatility );
	if( snt == 20 )
		medNTrades_ = get_median( lNTrades );
	if( snq == 20 )
		medNQuotes_ = get_median( lNQuotes );
	if( sm == 20 )
		medMedSprd_ = get_median( lMedSprd );

	return;
}

double TwentyDays::get_median( list<double>& l )
{
	int lsize = l.size();
	if( lsize != lsize/2*2 )
	{
		cerr << " error: expecting a even number sized list." << endl;
		exit(1);
	}
	vector<double> v;
	for( list<double>::const_iterator it = l.begin(); it != l.end(); ++it )
	{
		double x = *it;
		v.push_back(x);
	}
	sort( v.begin(), v.end() );

	double median = (v[lsize/2-1] + v[lsize/2])/2.0;
	return median;
}

void TwentyDays::get_median(double& medVolume, double& medVolatility, double& medNTrades,
								double& medNQuotes, double& medMedSprd)
{
	get_median();
	medVolume = medVolume_;
	medVolatility = medVolatility_;
	medNTrades = medNTrades_;
	medNQuotes = medNQuotes_;
	medMedSprd = medMedSprd_;
}

void TwentyDays::write_med(string symbol, int idate, string market)
{
	get_median();
	string cmd = "";

	if( idate < 20071101 &&
		("A" == market || "B" == market || "P" == market || "I" == market || "L" == market || "F" == market) )
	{
		cmd = (string)"update stockCharacteristics"
			+ " set medVolume = " + dtosN0n(medVolume_, 6) + ","
			+ " medVolatility = " + dtosN0n(medVolatility_, 6) + ","
			+ " medNTrades = " + dtosN0n(medNTrades_, 6) + ","
			+ " medNQuotes = " + dtosN0n(medNQuotes_, 6) + ","
			+ " medMedSprd = " + dtosN0n(medMedSprd_, 6)
			+ " where isin = " + quoteN(symbol)
			+ " and idate = " + itos( idate_ )
			+ " and market = " + quoteN(mto::code(market));
	}
	else
	{
		cmd = (string)"update stockCharacteristics"
			+ " set medVolume = " + dtosN0n(medVolume_, 6) + ","
			+ " medVolatility = " + dtosN0n(medVolatility_, 6) + ","
			+ " medNTrades = " + dtosN0n(medNTrades_, 6) + ","
			+ " medNQuotes = " + dtosN0n(medNQuotes_, 6) + ","
			+ " medMedSprd = " + dtosN0n(medMedSprd_, 6)
			+ " where uniqueID = " + quoteN(symbol)
			+ " and idate = " + itos( idate_ )
			+ " and market = " + quoteN(mto::code(market));
	}
	if( !cmd.empty() )
		GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd.c_str());

	return;
}

void TwentyDays::write_med(string identifier, string symbol, int idate, string market)
{
	get_median();

	string selMarket = "";
	//if( "E" == mto::region(market) || "A" == mto::region(market) || "M" == mto::region(market) )
	if( mto::isInternational(market) )
		selMarket = (string)" and market = " + quoteN(mto::code(market));

	string cmd = (string)"update stockCharacteristics"
		+ " set medVolume = " + dtosN0n(medVolume_, 6) + ","
		+ " medVolatility = " + dtosN0n(medVolatility_, 6) + ","
		+ " medNTrades = " + dtosN0n(medNTrades_, 6) + ","
		+ " medNQuotes = " + dtosN0n(medNQuotes_, 6) + ","
		+ " medMedSprd = " + dtosN0n(medMedSprd_, 6)
		+ " where " + identifier + " = " + quoteN(symbol)
		+ " and idate = " + itos( idate_ )
		+ selMarket;
	GODBC::Instance()->get(mto::hf(market))->ExecDirect(cmd.c_str());

	return;
}