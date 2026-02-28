#include <jl_mon/DiffQuote.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
#include <map>
using namespace std;

void exit_usage();
void set_dirs_nbbo( string m, int idate, vector<string>& dir1, vector<string>& dir2, string& outdir );
void set_dirs( string m, int idate, vector<string>& dir1, vector<string>& dir2, string& outdir );

void exit_usage()
{
	printf( "Usage: bboComp.exe\n" );
	printf( "\t-m market\n" );
	printf( "\t-d idate [-d1 date1 -d2 date2]\n" );
	printf( "\t-dir1 dir1 -dir2 dir2 -od outputdir\n" );
	printf( "\t(-nbbo)\n" );
	printf( "\t(-sm1 sm1 -sm2 sm2)\n" );
	printf( "\t(-igOd)\n" );
	printf( "\t(-v level)\n" );
	printf( "\t(-u)\n" );
	printf( "Example: bboComp.exe -d 20070101 -m EA -r -g 100 -v 1\n" );
	cout << "\tverbose level 1: print any disagreement." << endl;
	cout << "\tverbose level 2: print price disagreement." << endl;
	cout << "\tverbose level 3: print size disagreement." << endl;
	cout << "\tverbose level 4: print price disagreement only." << endl;
	cout << "\tverbose level 5: print size disagreement only." << endl;
	exit(1);
}

int main(int argc, char* argv[])
{
	// Process today if there is no argument.
	multimap<string, string> amm = get_amm(argc, argv);
	typedef multimap<string, string>::iterator mmit;

	// Dates.
	int d1 = 0;
	int d2 = 0;
	if( amm.count("d") )
	{
		d1 = atoi( amm.find("d")->second.c_str() );
		d2 = d1;
	}
	else if( amm.count("d1") && amm.count("d2") )
	{
		d1 = atoi( amm.find("d1")->second.c_str() );
		d2 = atoi( amm.find("d2")->second.c_str() );
	}
	else
		exit_usage();

	//
	int sm1 = 1;
	int sm2 = 1;
	if( amm.count("sm1") )
		sm1 = atoi( amm.find("sm1")->second.c_str() );
	if( amm.count("sm2") )
		sm2 = atoi( amm.find("sm2")->second.c_str() );

	//
	bool igOd = false;
	if( amm.count("igOd") )
		igOd = true;

	bool useMarketOpenClose = true;
	if( amm.count("noOpenClose") )
		useMarketOpenClose = false;
	// inuniv
	bool inuniv = false;
	if( amm.count("u") )
		inuniv = true;

	// process only one market if a directory is given.
	bool do_one_market = false;
	if( amm.count("dir1") || amm.count("dir2") || amm.count("od") )
		do_one_market = true;

	// nbbo
	bool nbbo = false;
	if( amm.count("nbbo") )
		nbbo = true;

	// multiple markets.
	if( amm.count("m") )
	{
		pair<mmit, mmit> markets = amm.equal_range("m");
		for( mmit mi = markets.first; mi != markets.second; ++mi )
		{
			string m = mi->second;
			Exchange ex(mto::ex(m));
			QuoteTime today(d1, 040000, mto::tz(m));
			int idate = (int)ex.NextOpen(today).Date();
			for( ; idate <= d2; idate = (int)ex.NextOpen( QuoteTime(idate, 200000, mto::tz(m)) ).Date() )
			{
				vector<string> dir1;
				vector<string> dir2;
				string outdir = "";
				if( nbbo )
					set_dirs_nbbo(m, idate, dir1, dir2, outdir );
				else
					set_dirs( m, idate, dir1, dir2, outdir );

				if( amm.count("dir1") )
				{
					dir1.clear();
					pair<mmit, mmit> dirs = amm.equal_range("dir1");
					for( mmit mid = dirs.first; mid != dirs.second; ++mid )
						dir1.push_back(mid->second);
				}
				if( amm.count("dir2") )
				{
					dir2.clear();
					pair<mmit, mmit> dirs = amm.equal_range("dir2");
					for( mmit mid = dirs.first; mid != dirs.second; ++mid )
						dir2.push_back(mid->second);
				}
				if( amm.count("od") )
					outdir = amm.find("od")->second;

				if( !dir1.empty() || !dir2.empty() || !outdir.empty() )
				{
					cout << m << " " << idate << endl;

					DiffQuote cq(m, dir1, dir2, outdir, inuniv, sm1, sm2, igOd, useMarketOpenClose);
					cq.set_verbose(false);
					if( amm.count("a") )
						cq.set_useAllTickers(true);
					if( amm.count("r") )
						cq.set_write_root(true);
					if( amm.count("p") )
						cq.set_price_only(true);
					if( amm.count("g") )
						cq.set_n_graph( atoi(amm.find("g")->second.c_str()) );
					if( amm.count("v") )
						cq.set_verbose( atoi(amm.find("v")->second.c_str()) );
					cq.compare(idate, idate);
				}
			}

			if(do_one_market)
				break;
		}
	}

	return 0;
}

void set_dirs_nbbo( string m, int idate, vector<string>& dir1, vector<string>& dir2, string& outdir )
{
	string reg = mto::region(m);

	if( "E" == reg )
	{
		dir1.push_back( mto::bindir(m, idate) );
		dir2.push_back( mto::nbbodir(m, idate) );
		if ( idate >= 20110221 )
			outdir = xpf(tickMon_dir_ + "\\bboComp\\euNbbo\\" + mto::code(m));
		else 
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\bboComp\\euNbbo\\" + mto::code(m));
	}

	return;
}


void set_dirs( string m, int idate, vector<string>& dir1, vector<string>& dir2, string& outdir )
{
	if( (( m == "EA" || m == "EB" || m == "EI" || m == "EL" || m == "EP" || m == "EF" ) && idate > 20070531)
		|| (( m == "EZ" || m == "EX" || m == "EC" || "EW" == m || "EY" == m ) && idate > 20080514) // smaller exchanges.
		|| (( m == "ED" || m == "EM" || m == "EO" ) && idate > 20081120) // smaller exchanges (2).
		|| (( m == "EH" || m == "ET" || m == "EG" ) && idate > 20090705 ) // ecns.
		)
	{		
		if ( idate >= 20110221 )
		{
			dir1.push_back(xpf(tickC_dir_ + "\\eu\\binLogL1\\" + mto::code(m)));
			dir2.push_back(xpf(tickC_dir_ + "\\eu\\binLogL2\\" + mto::code(m)));
			outdir = xpf(tickMon_dir_ + "\\bboComp\\eu\\" + mto::code(m));
		}
		else
		{
			dir1.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\eu\\binLogL1\\" + mto::code(m)));
			dir2.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\eu\\binLogL2\\" + mto::code(m)));
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\bboComp\\eu\\" + mto::code(m));
		}
	}

	else if( m == "MJ" )
	{
		if ( idate >= 20110221 )
		{
			dir1.push_back(xpf(tickC_dir_ + "\\ma\\binLogL1\\" + mto::code(m)));
			dir2.push_back(xpf(tickC_dir_ + "\\ma\\binLogL2\\" + mto::code(m)));
			outdir = xpf(tickMon_dir_ + "\\bboComp\\ma\\" + mto::code(m));
		}
		else 
		{
			dir1.push_back(xpf(tickC_dir_ + "\\ma\\binLogL1\\" + mto::code(m)));
			dir2.push_back(xpf(tickC_dir_ + "\\ma\\binLogL2\\" + mto::code(m)));
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\bboComp\\ma\\" + mto::code(m));
		}
	}

	else if( m == "CJ" )
	{
		if( idate >= 20070706 && idate <= 20081212 )
		{
			dir1.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\ca\\binLog\\" + mto::code(m)));
			dir2.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\ca\\binLogL2\\" + mto::code(m)));
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\bboComp\\ca\\");
		}
	}

	else if( "C" == mto::region(m) && isECN(m) )
	{
		if ( idate >= 20110221 )
		{
			dir1.push_back(xpf(tickC_dir_ + "\\ca\\binLogL2\\J"));
			dir2.push_back(xpf(tickC_dir_ + "\\ca\\binLogL2\\" + mto::code(m)));
			outdir = xpf(tickMon_dir_ + "\\bboComp\\ca\\" + mto::code(m));
		}
		else
		{
			dir1.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\ca\\binLogL2\\J"));
			dir2.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\ca\\binLogL2\\" + mto::code(m)));
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\bboComp\\ca\\" + mto::code(m));
		}
	}

	else if( m == "AT" || m == "AH" || m == "AS" )
	{
		if( idate >= 20110221 ) // point to live data
		{
			dir1.push_back(xpf(tickC_dir_ + "\\asia\\binLogL1\\" + mto::code(m)));
			dir2.push_back(xpf(tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m)));
			outdir = xpf(tickMon_dir_ + "\\bboComp\\asia\\" + mto::code(m));
		}
		else if ( idate > 20071200 && idate < 20110221) // old live data at mrct16
		{
			dir1.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\asia\\binLogL1\\" + mto::code(m)));
			dir2.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\asia\\binLogL2\\" + mto::code(m)));
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\tickMon\\bboComp\\asia\\" + mto::code(m));
		}
		else // historical data
		{
			dir1.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\asia\\binHist\\" + mto::code(m) + "\\quote_test"));
			dir2.push_back(xpf("\\\\smrc-ltc-mrct16\\data00\\tickC\\asia\\binHist\\" + mto::code(m)));
			outdir = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\bboComp\\asia\\" + mto::code(m));
		}
	}

	return;
}

