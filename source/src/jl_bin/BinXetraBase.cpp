#include <jl_bin/BinXetraBase.h>

BinXetraBase::BinXetraBase()
:exCode_(70)
{
	msecOpen_ = 8*60*60*1000 + 2*60*1000; // GMT
	msecClose_ = 16*60*60*1000 + 30*60*1000;	// GMT
}

BinXetraBase::~BinXetraBase()
{}
