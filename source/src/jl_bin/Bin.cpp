#include <jl_bin/Bin.h>
#include "optionlibs/TickData.h"
#include <string>
#include <map>
using namespace std;

Bin::Bin()
:input_dir_(""),
output_dir_("")
{}

Bin::~Bin()
{}

void Bin::set_input_dir( string idir )
{
	input_dir_ = idir;
	return;
}

void Bin::set_output_dir( string odir )
{
	output_dir_ = odir;
	return;
}

void Bin::add_file( string file )
{
	files_.push_back( file );
	return;
}

string Bin::get_type()
{
	return "";
}

string Bin::get_ticker()
{
	return "";
}

int Bin::get_idate()
{
	return -1;
}

int Bin::get_msecs()
{
	return -1;
}

int Bin::get_qty()
{
	return -1;
}

double Bin::get_prc()
{
	return -1;
}

int Bin::get_qtyBid()
{
	return -1;
}

double Bin::get_prcBid()
{
	return -1;
}

int Bin::get_qtyAsk()
{
	return -1;
}

double Bin::get_prcAsk()
{
	return -1;
}

int Bin::get_exCode()
{
	return -1;
}

int Bin::get_exCodeBid()
{
	return -1;
}

int Bin::get_exCodeAsk()
{
	return -1;
}