#include <jl_bin/BinEUbase.h>
#include <set>
#include <string>
#include <iostream>
#include <iterator>
#include <stdio.h>
using namespace std;

BinEUbase::BinEUbase()
:exCode_(0),
market_("")
{
	msecOpen_ = 8*60*60*1000 + 2*60*1000; // GMT
	msecClose_ = 16*60*60*1000 + 25*60*1000;	// GMT
}

BinEUbase::~BinEUbase()
{}

bool BinEUbase::set_market( string& filename )
{
	string city;
	int pos = filename.find("-");
	if( pos != string::npos )
	{
		if( pos > 8 )
			city = filename.substr(8, pos-8);
	}

	if( !city.empty() )
	{
		if( "Amsterdam" == city )
			exCode_ = 'A';
		else if( "Brussels" == city )
			exCode_ = 'B';
		else if( "Lisbon" == city )
			exCode_ = 'I';
		else if( "Paris" == city )
			exCode_ = 'P';
		else
		{
			cerr << " ERROR: unknown city " << city << endl;
			return false;
		}
	}
	else
		return false;

	char buf[10];
	sprintf( buf, "E%c", exCode_ );
	market_ = buf;

	return true;
}
