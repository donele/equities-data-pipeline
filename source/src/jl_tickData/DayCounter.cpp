#include <jl_tickData/DayCounter.h>

DayCounter::DayCounter()
{}

DayCounter::DayCounter( int startDay, int lastDay )
:ok_days_(0),
ndd_(0),
lastDay_(lastDay)
{
	yy0_ = startDay / 10000;
	mm0_ = (startDay / 100) % 100;
	dd0_ = startDay % 100;
	update();
}

DayCounter::~DayCounter()
{}

bool DayCounter::is_valid()
{
	bool ret = yyyymmdd_ <= lastDay_;
	return ret;
}

void DayCounter::next()
{
	++ndd_;
	update();
	return;
}

void DayCounter::update()
{
	int nmm = ( dd0_ + ndd_ - 1 )/31;
	int nyy = ( mm0_ + nmm -1 )/12;

	int idd = ( dd0_ + ndd_ - 1 )%31+1;
	int imm = ( mm0_ + nmm - 1 )%12+1;
	int iyyyy = yy0_ + nyy;

	int iyyyymm = iyyyy*100 + imm;
	yyyymmdd_ = iyyyymm*100 + idd;

	if( 2 == imm )
	{
		int ndays = 28;
		if( iyyyy % 4 == 0 && !( iyyyy % 100 == 0 && iyyyy % 400 != 0 ) )
			ndays = 29;
		if( idd > ndays )
			next();
	}
	else if( 4 == imm || 6 == imm || 9 == imm || 11 == imm )
		if( idd > 30 )
			next();

	return;
}

int DayCounter::yyyymmdd()
{
	return yyyymmdd_;
}

void DayCounter::day_ok()
{
	++ok_days_;
	return;
}

int DayCounter::ok_days()
{
	return ok_days_;
}