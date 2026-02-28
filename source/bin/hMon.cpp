#include <HCore/HCore.h>
#include <jl_lib/Arg.h>
#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <string>
using namespace std;

void exit_usage();
void get_dirs(string market, int level, int idate, vector<string>& vquote_dir, vector<string>& vtrade_dir, vector<string>& vorder_dir, string& mon_dir);
void get_dirs_nbbo(string market, int level, int idate, vector<string>& vquote_dir, vector<string>& vtrade_dir, vector<string>& vorder_dir, string& mon_dir);

void exit_usage()
{
	cout << "hMon.exe -d yyyymmdd -m MARKET -l LEVEL\n";
	cout << "hMon.exe -d1 yyyymmdd -d2 yyyymmdd -m MARKET -l LEVEL -qd QUOTEDIR -td TRADEDIR -od ORDERDIR -md MONDIR -nbbo\n";
	exit(0);
	return;
}

int main(int argc, char* argv[])
{
	if( argc < 2 )
		exit_usage();

	Arg arg(argc, argv);
	HConfig conf;

	// HInit.
	string market = "";
	int idate1 = 0;
	{
		ModuleInfo mInfo("HInit", "HInit", 0);

		multimap<string, string> options;

		if( arg.isGiven("m") )
		{
			market = arg.getVal("m");
			options.insert( make_pair("market", market) );
		}

		if( arg.isGiven("d") )
		{
			string d = arg.getVal("d");
			options.insert( make_pair("dateFrom", d) );
			options.insert( make_pair("dateTo", d) );
			idate1 = atoi(d.c_str());
		}
		else
		{
			if( arg.isGiven("d1") )
			{
				string d1 = arg.getVal("d1");
				options.insert( make_pair("dateFrom", d1) );
				idate1 = atoi(d1.c_str());
			}

			if( arg.isGiven("d2") )
			{
				string d2 = arg.getVal("d2");
				options.insert( make_pair("dateTo", d2) );
			}
		}

		options.insert( make_pair( "requireDataOK", "false" ) );

		conf.add_module( make_pair( mInfo, options ) );
	}

	int level = 0;
	if( arg.isGiven("l") )
		level = atoi( arg.getVal("l").c_str() );

	bool isNbbo = false;
	if( arg.isGiven("nbbo") )
		isNbbo = true;

	// Defulat directories.
	string quote_dir = "";
	string trade_dir = "";
	string order_dir = "";
	string mon_dir = "";
	vector<string> vquote_dir(0);
	vector<string> vtrade_dir(0);
	vector<string> vorder_dir(0);
	if( isNbbo )
		get_dirs_nbbo(market, level, idate1, vquote_dir, vtrade_dir, vorder_dir, mon_dir);
	else
		get_dirs(market, level, idate1, vquote_dir, vtrade_dir, vorder_dir, mon_dir);

	// Override the directories.
	if( arg.isGiven("qd") )
	{	
		vquote_dir.clear();
		quote_dir = xpf(arg.getVal("qd"));
		vquote_dir.push_back(quote_dir);
	}
	if( arg.isGiven("td") )
	{
		vtrade_dir.clear();
		trade_dir = xpf(arg.getVal("td"));
		vtrade_dir.push_back(trade_dir);
	}
	if( arg.isGiven("od") )
	{
		vorder_dir.clear();
		order_dir = xpf(arg.getVal("od"));
		vorder_dir.push_back(order_dir);
	}
	if( arg.isGiven("md") )
		mon_dir = xpf(arg.getVal("md"));

	// HTickRead.
	{
		ModuleInfo mInfo("HTickRead", "HTickRead", 1);

		multimap<string, string> options;

		options.insert( make_pair( "ticker", "tickData" ) );
		options.insert( make_pair( "read", "quote" ) );
		options.insert( make_pair( "read", "trade" ) );
		options.insert( make_pair( "read", "order" ) );

		for( vector<string>::iterator it = vquote_dir.begin(); it != vquote_dir.end(); ++it )
			options.insert( make_pair( "quote_dir", market + " " + (*it) ) );
		for( vector<string>::iterator it = vtrade_dir.begin(); it != vtrade_dir.end(); ++it )
			options.insert( make_pair( "trade_dir", market + " " + (*it) ) );
		for( vector<string>::iterator it = vorder_dir.begin(); it != vorder_dir.end(); ++it )
			options.insert( make_pair( "order_dir", market + " " + (*it) ) );

		conf.add_module( make_pair( mInfo, options) );
	}

	// HMon.
	{
		ModuleInfo mInfo("HMon", "HMon", 2);

		multimap<string, string> options;

		options.insert( make_pair("mon_dir", mon_dir) );

		if( arg.isGiven("n") )
		{
			string n = arg.getVal("n").c_str();
			options.insert( make_pair("n_ticker_draw", n) );
		}
		if( arg.isGiven("a") )
			options.insert( make_pair("univ_tickers", "false") );

		conf.add_module( make_pair( mInfo, options) );
	}


	HCore hf(conf);
	hf.run();
}

void get_dirs(string m, int level, int idate, vector<string>& vquote_dir, vector<string>& vtrade_dir, vector<string>& vorder_dir, string& mon_dir)
{
	string mon_dir_base = xpf(tickMon_dir_ + "\\mon");
	if ( idate < 20110221 ) 
		mon_dir_base = xpf("\\\\smrc-ltc-mrct16\\data00\\tickMon\\mon");
	//-------------------------------------------------------------------------------------
	//  EU
	//-------------------------------------------------------------------------------------

	// EU historical
	if( (m == "EA" || m == "EB" || m == "EI" || m == "EP" || m == "EF" || m == "EL" ) && idate <= 20071031 )
	{
		if( m == "EA" || m == "EB" || m == "EI" || m == "EP" )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binHist\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "euHist\\" + m;
		}
		else if( m == "EF" )
		{
			string quote_dir = tickC_dir_ + "\\de\\binHist";
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "euHist\\" + mto::code(m);
		}
		else if( m == "EL" )
		{
			string quote_dir = tickC_dir_ + "\\gb\\binLseBook";
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "euHist\\" + mto::code(m);
		}
	}

	// EU live prior to 20090626
	else if( idate < 20090626 && (
		   ((m == "EA" || m == "EB" || m == "EI" || m == "EP" || m == "EF" || m == "EL" ) && idate > 20071031)
		|| (( "EZ" == m || "EX" == m || "EC" == m || "EW" == m || "EY" == m ) && idate > 20080514 )
		|| (( "ED" == m || "EM" == m || "EO" == m ) && idate > 20081221 )
		) )
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binLogL1\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "eul1\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binLogL2\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\eu\\binLogL1\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "eul2\\" + mto::code(m);
		}
	}

  // European ECNs Reuters data
  else if( "EG" ==  m || "ET" == m )
  {
    if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binReuters\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "euReuters\\" + mto::code(m);
    }
  }

	// EU using L2 data for production.
	else if( idate >= 20060626 && mto::region(m) == "E" )
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binLogL1\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\eu\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "eul1\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binLogL2\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "eul2\\" + mto::code(m);
		}
	}

	// EU Reuters smaller exchanges
	else if( ("ED" == m || "EM" == m || "EO" == m) && idate < 20081222 )
	{
		if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\eu\\binReuters\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "euReuters\\" + mto::code(m);
		}
	}

	//-------------------------------------------------------------------------------------
	//  MA
	//-------------------------------------------------------------------------------------

	// MA
	else if( idate < 20100208 && mto::region(m) == "M" ) // historical Reuters data
	{
		if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\ma\\binReuters\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "maReuters\\" + mto::code(m);
		}
	}
	else if( idate >= 20100208 && mto::region(m) == "M" ) // live data
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\ma\\binLogL1\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\ma\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "mal1\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\ma\\binLogL2\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "mal2\\" + mto::code(m);
		}
	}

	// SA 
	else if( idate > 20080731 && mto::region(m) == "S" ) // historical Reuters data
	{
		if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\sa\\binReuters\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "saReuters\\" + mto::code(m);
		}
	}

	//-------------------------------------------------------------------------------------
	//  Canada
	//-------------------------------------------------------------------------------------

	// Toronto Live
	else if( m == "CJ" && idate >= 20061031 )
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\ca\\binLog\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "tsxl1\\";
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\ca\\binLogL2\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "tsxl2\\";
		}
	}

	// Canadian ECN
	else if( "C" == mto::region(m) )
	{
		string quote_dir = tickC_dir_ + "\\ca\\binLogL2\\" + mto::code(m);
		string trade_dir = quote_dir;
		string order_dir = quote_dir;
		vquote_dir.push_back(quote_dir);
		vtrade_dir.push_back(trade_dir);
		vorder_dir.push_back(order_dir);
		mon_dir = mon_dir_base + "\\ca\\" + mto::code(m);
	}

	//-------------------------------------------------------------------------------------
	//  Asia
	//-------------------------------------------------------------------------------------

	// Tokyo historical
	else if( m == "AT" && idate <= 20071130 )
	{
		if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\jp\\binHist";
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial2Hist\\" + mto::code(m);
		}
		else if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\jp\\binHist\\quote_test";
			string trade_dir = tickC_dir_ + "\\jp\\binHist";
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial1Hist\\" + mto::code(m);
		}
	}

	// Asia live, L1 for production.
	else if( m == "AT" )
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binLogL1\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial1\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial2\\" + mto::code(m);
		}
	}

	// Asia live, L2 for production.
	else if( (m == "AH" && idate >= 20090301) || ( m == "AT" && idate >= 20090710) )
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binLogL1\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial1\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial2\\" + mto::code(m);
		}
	}

  // Asia live, L2 for production.
	else if( m == "AS" && ((idate >= 20090710 && idate < 20100226) || idate >= 20100513 ) )
	{
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binLogL1\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial1\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string trade_dir = tickC_dir_ + "\\asia\\binLogL2\\" + mto::code(m);
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asial2\\" + mto::code(m);
		}
	}
  // Sydney Reuters
  else if( m == "AS" && ( idate >= 20100226 && idate < 20100513) )
  {
		if( level == 1 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binHist\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asiaReuters\\" + mto::code(m);
		}
		else if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binHist\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asiaReuters\\" + mto::code(m);
		}
	}

	// Hong Kong historical
	else if( m == "AH" && idate <= 20090228 )
	{
		if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binHist\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asiaReuters\\" + mto::code(m);
		}
	}

	// Singapore, Korea and Taiwan historical
	else if( m == "AG" || m == "AK" || m == "AQ" || m == "AW" )
	{
		if( level == 2 )
		{
			string quote_dir = tickC_dir_ + "\\asia\\binHist\\" + mto::code(m);
			string trade_dir = quote_dir;
			string order_dir = quote_dir;
			vquote_dir.push_back(quote_dir);
			vtrade_dir.push_back(trade_dir);
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\" + "asiaReuters\\" + mto::code(m);
		}
	}

	//-------------------------------------------------------------------------------------
	//  US
	//-------------------------------------------------------------------------------------

	else if( "UP" == m || "UQ" == m || "UN" == m || "UC" == m || "UD" == m || "UJ" == m || "UB" == m || "UX" == m || "UY" == m )
	{
		if( level == 2 )
		{
			const int numdirs = 20;
			// For the US, trade_dir and order_dir contains 20 subdirectories
			string quote_dir = "\\\\smrc-ltc-nas03\\gf1\\tickC\\us\\book\\tob\\" + mto::code(m);
			vquote_dir.push_back(quote_dir);
			vtrade_dir = mto::bindirsBook(m, idate);
			vorder_dir = vtrade_dir;
			mon_dir = mon_dir_base + "\\us\\tob\\" + mto::code(m);
		}
	}

	// Make the paths compatible with Linux environment.
	for( vector<string>::iterator it = vquote_dir.begin(); it != vquote_dir.end(); ++it )
		(*it) = xpf(*it);
	for( vector<string>::iterator it = vtrade_dir.begin(); it != vtrade_dir.end(); ++it )
		(*it) = xpf(*it);
	for( vector<string>::iterator it = vorder_dir.begin(); it != vorder_dir.end(); ++it )
		(*it) = xpf(*it);
	mon_dir = xpf(mon_dir);
	return;
}

void get_dirs_nbbo(string m, int level, int idate, vector<string>& vquote_dir, vector<string>& vtrade_dir, vector<string>& vorder_dir, string& mon_dir)
{
	string mon_dir_base = tickMon_dir_ + "\\mon";
	if ( idate < 20110221 )
		mon_dir_base = "\\\\smrc-ltc-mrct16\\data00\\tickMon\\mon";
	//-------------------------------------------------------------------------------------
	//  EU
	//-------------------------------------------------------------------------------------

	// EU using L2 data for production.
	if( !isECN(m) && idate >= 20060626 && mto::region(m) == "E" )
	{
		string quote_dir = tickC_dir_ + "\\eu\\nbbo\\" + mto::code(m);
		vquote_dir.push_back(quote_dir);
		string trade_dir = quote_dir;
		vtrade_dir.push_back(trade_dir);
		string order_dir = quote_dir;
		vorder_dir.push_back(order_dir);
		mon_dir = mon_dir_base + "\\" + "euNbbo\\" + mto::code(m);
	}

	//-------------------------------------------------------------------------------------
	//  MA
	//-------------------------------------------------------------------------------------


	//-------------------------------------------------------------------------------------
	//  Canada
	//-------------------------------------------------------------------------------------

	// Canada NBBO
	else if( !isECN(m) && "C" == mto::region(m) )
	{
		string quote_dir = tickC_dir_ + "\\ca\\nbbo";
		vquote_dir.push_back(quote_dir);
		string trade_dir = quote_dir;
		vtrade_dir.push_back(trade_dir);
		string order_dir = quote_dir;
		vorder_dir.push_back(order_dir);
		mon_dir = mon_dir_base + "\\" + "ca\\nbbo\\";
	}

	//-------------------------------------------------------------------------------------
	//  Asia
	//-------------------------------------------------------------------------------------
	else if( !isECN(m) && "A" == mto::region(m) )
	{
		string quote_dir = tickC_dir_ + "\\asia\\nbbo\\" + mto::code(m);
		vquote_dir.push_back( quote_dir );
		string trade_dir = quote_dir;
		vtrade_dir.push_back( trade_dir );
		string order_dir = quote_dir;
		vorder_dir.push_back( order_dir );
		mon_dir = mon_dir_base + "\\asiaNbbo\\" + mto::code(m);
	}

	//-------------------------------------------------------------------------------------
	//  US
	//-------------------------------------------------------------------------------------

	else if( !isECN(m) && m == "US" )
	{
		if( level == 1 )
		{
			// This L1 needs to be updated
			string quote_dir = "\\\\smrc-ltc-nas03\\gf1\\tickC\\us\\cqs\\nbbo"; // need to add uqdf dir.
			vquote_dir.push_back(quote_dir);
			string trade_dir = quote_dir;
			vtrade_dir.push_back(trade_dir);
			string order_dir = quote_dir;
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\us\\cqsuqdf";
		}
		else if( level == 2 )
		{
			string quote_dir1 = "\\\\smrc-ltc-nas03\\gf1\\tickC\\us\\book\\nbbo\\1"; 
			string quote_dir2 = "\\\\smrc-ltc-nas03\\gf1\\tickC\\us\\book\\nbbo\\2";
			vquote_dir.push_back(quote_dir1);
			vquote_dir.push_back(quote_dir2);
			string trade_dir = "\\\\smrc-ltc-nas03\\gf1\\tickC\\us\\book\\nbbo\\1";
			vtrade_dir.push_back(trade_dir);
			string order_dir = "";
			vorder_dir.push_back(order_dir);
			mon_dir = mon_dir_base + "\\us\\nbbo";
		}
	}

	// Make the paths compatible with Linux environment.
	for( vector<string>::iterator it = vquote_dir.begin(); it != vquote_dir.end(); ++it )
		(*it) = xpf(*it);
	for( vector<string>::iterator it = vtrade_dir.begin(); it != vtrade_dir.end(); ++it )
		(*it) = xpf(*it);
	for( vector<string>::iterator it = vorder_dir.begin(); it != vorder_dir.end(); ++it )
		(*it) = xpf(*it);
	mon_dir = xpf(mon_dir);
	return;
}
