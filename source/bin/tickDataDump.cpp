#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/CrossStat.h>
#include "optionlibs/TickData.h"
#include <map>
#include <string>
#include <iostream>
#include <fstream>
#include <iterator>
#include <functional>
#include <numeric>
#include <algorithm>
#include <limits.h>
using namespace std;

struct sArgs
{
	//string indir;
	vector<string> vect_indir;
	bool hasSubdir;
	string ticker;
	string datatype;
	string market;
	string ext;
	int longTicker;
	int idate;
	string output;
	int msecOpen;
	int msecClose;
	int N;
};

void exit_usage();
void dump_order_ticker( struct sArgs& sa );
void dump_quote_ticker( struct sArgs& sa );
void summ_quote( struct sArgs& sa );
void summ_order( struct sArgs& sa );
void summ_trade( struct sArgs& sa );
void dump_trade_ticker( struct sArgs& sa );
void dump_return( struct sArgs& sa );
void umkt_quote( struct sArgs& sa );
template<typename T>
void init_tickaccess( TickAccessMulti<T>& tam, struct sArgs& sa );

void summ_quote_do_ticker( string ticker, struct sArgs& sa, TickAccessMulti<QuoteInfo>& tam,
	vector<pair<int, int> >& vBreaks, ofstream& ofs, vector<int>& vMaxCross, vector<int>& vSumCross );

bool print_dir = false;


void exit_usage()
{
	cout << "\nusage:\n\n";
	cout << "tickDataDump.exe\n\n";
	cout << "\t-n NUMBER OF LINES\n";
	cout << "\t-id INPUT DIRECTORY\n";
	cout << "\t-t TICKER\n";
	cout << "\t-dt DATATYPE (quote/trade/order/return)\n";
	cout << "\t-o OUTPUT ([screen]/file)\n";
	cout << "\t-l LONG TICKER (1/[0])\n";
	cout << "\t-d DATE\n";
	cout << "\t-m MARKET\n";
	cout << "\t-a ACTION ([dump]/summ/umkt)\n";
	cout << "\t-e EXTENTION (optional)\n";
	cout << "\t-subdir (optional for id that contains subdir)\n";
	cout << endl;
	return;
}

int main(int argc, char* argv[])
{
	if( argc < 2 )
	{
		exit_usage();
		return 0;
	}

	map<string, string> argMap = get_am(argc, argv);
	multimap<string, string> amm = get_amm(argc, argv);
	typedef multimap<string, string>::iterator mmit;
	struct sArgs sa;

	string action = "dump";
	if( amm.count("a") )
		action = amm.find("a") -> second;
	if( amm.count("t") )
		sa.ticker = amm.find("t") -> second;
	if( amm.count("dt") )
		sa.datatype = amm.find("dt") -> second;
	else
		cerr << "missing -dt [quote|trade|order|return]" << endl;
	if( amm.count("m") )
		sa.market = amm.find("m") -> second;
	else 
		cerr << "missing -m [Market Code]" << endl;
	sa.longTicker = mto::longTicker(sa.market);
	if( amm.count("l") )
		sa.longTicker = atoi( amm.find("l")->second.c_str() );
	if ( amm.count("d") )
		sa.idate = atoi( amm.find("d")->second.c_str() );
	else
		cerr << "missing -d option" << endl;
	if( amm.count("id") )
	{
		//sa.indir = amm.find("id") -> second;
		pair<mmit, mmit> pmmit = amm.equal_range("id");
		for( mmit mi = pmmit.first; mi != pmmit.second; ++mi )
			sa.vect_indir.push_back( mi->second );
	}
	else 
	{
		if( sa.datatype == "nbbo" || sa.datatype == "trade" )
			sa.vect_indir = mto::nbbodirs( sa.market, sa.idate );
		else if( sa.datatype == "order" || sa.datatype == "booktrade" )
			sa.vect_indir = mto::bindirsBook( sa.market, sa.idate );
		else
			sa.vect_indir = mto::bindirs( sa.market, sa.idate );
	}
	sa.output = "screen";
	if( amm.count("o") )
		sa.output = amm.find("o") -> second;
	sa.msecOpen = mto::msecOpen( sa.market, sa.idate );
	sa.msecClose = mto::msecClose( sa.market );
	sa.N = (int)INT_MAX;
	if( amm.count("n") )
		sa.N = atoi( amm.find("n")->second.c_str() );
	sa.ext = "";
	if( amm.count("e") )
		sa.ext = amm.find("e") -> second.c_str();		
	sa.hasSubdir = false;
	if( amm.count("subdir") )
		sa.hasSubdir = true;
	if( amm.count("p") )
		print_dir = true;

	if( sa.datatype == "order" && sa.ticker != "" && action == "dump" )
		dump_order_ticker( sa );
	else if( sa.datatype == "order" && sa.ticker.empty() && action == "summ" )
		summ_order( sa );
	else if( (sa.datatype == "quote" || sa.datatype == "nbbo") && !sa.ticker.empty() && action == "dump" )
		dump_quote_ticker( sa );
	else if( (sa.datatype == "quote" || sa.datatype == "nbbo") && sa.ticker.empty() && action == "summ" )
		summ_quote( sa );
	else if( sa.datatype.find("trade") != string::npos && sa.ticker.empty() && action == "summ" )
		summ_trade( sa );
	else if( sa.datatype.find("trade") != string::npos && action == "dump" )
		dump_trade_ticker( sa );
	else if( sa.datatype == "return" && sa.ticker.empty() && action == "dump" )
		dump_return( sa );
	else if( sa.datatype == "quote" && sa.ticker.empty() && action == "umkt" )
		umkt_quote( sa );
}

void dump_order_ticker( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		string ext = "";
		if( sa.ext != "" )
			ext = sa.ext + "_";
		char buf[100];
		sprintf( buf, "dump_%s_%s_%s%d_%s.txt", sa.market.c_str(), sa.ticker.c_str(), ext.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<OrderData> tam;
	init_tickaccess( tam, sa );

	TickSeries<OrderData> ts;
	OrderData order;
	tam.GetTickSeries( sa.ticker.c_str(), sa.idate, &ts );
	int nt = ts.NTicks();
	if( nt > 0 )
	{
		cerr << " ticker " << sa.ticker << " has " << nt << " ticks." << endl;
		ts.StartRead();

		for( int i=0; i<nt && i < sa.N; ++i )
		{
			ts.Read(&order);
			if( sa.output == "file" )
				ofs << order.msecs << "\t" << order.price << "\t" << order.size << "\t" << order.type << endl;
			else
				cout << order.msecs << "\t" << order.price << "\t" << order.size << "\t" << order.type << endl;
		}
	}
	else
		cerr << " ticker " << sa.ticker << " is not found." << endl;

	return;
}

void dump_quote_ticker( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		string ext = "";
		if( sa.ext != "" )
			ext = sa.ext + "_";
		char buf[100];
		sprintf( buf, "dump_%s_%s_%s%d_%s.txt", sa.market.c_str(), sa.ticker.c_str(), ext.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<QuoteInfo> tam;
	init_tickaccess( tam, sa );

	TickSeries<QuoteInfo> ts;
	QuoteInfo quote;
	tam.GetTickSeries( sa.ticker.c_str(), sa.idate, &ts );
	int nt = ts.NTicks();
	if( nt > 0 )
	{
		cerr << " ticker " << sa.ticker << " has " << nt << " ticks." << endl;
		ts.StartRead();

		CrossStat cs(sa.market, sa.idate);
		for( int i=0; i<nt && i<sa.N; ++i )
		{
			ts.Read(&quote);
			if( quote.msecs > sa.msecOpen + 8*60*1000 && quote.msecs < sa.msecClose )
				cs.add_quote(quote);

			if( sa.output == "file" )
			{
				ofs << quote.msecs << "\t" << (int)(quote.bidEx) << "\t" << quote.bidSize << "\t" << quote.bid << "\t"
					<< quote.ask << "\t" << quote.askSize << "\t" << (int)(quote.askEx) << endl;
			}
			else
			{
				cout << quote.msecs << "\t" << (int)(quote.bidEx) << "\t" << quote.bidSize << "\t" << quote.bid << "\t"
					<< quote.ask << "\t" << quote.askSize << "\t" << (int)(quote.askEx) << endl;
			}
		}
		cs.endTicker();

		if( sa.output == "file" )
			cs.print_cross(ofs);
		else
			cs.print_cross(cout);

	}
	else
		cerr << " ticker " << sa.ticker << " is not found." << endl;

	return;
}

void summ_order( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		string ext = "";
		if( sa.ext != "" )
			ext = sa.ext + "_";
		char buf[100];
		sprintf( buf, "dump_%s_%s%d_%s.txt", sa.market.c_str(), ext.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<OrderData> tam;
	init_tickaccess( tam, sa );

	vector<string> names;
	tam.GetNames(sa.idate, &names);

	if( !names.empty() )
	{
		char buf[100];
		sprintf( buf, "%12s%7s\n", "ticker", "ntick" );
		if( sa.output == "file" )
			ofs << buf;
		else
			cout << buf;

		int n = 0;
		TickSeries<OrderData> ts;
		for(vector<string>::iterator it = names.begin(); it != names.end() && n < sa.N; ++it, ++n )
		{
			string ticker = *it;
			tam.GetTickSeries( ticker.c_str(), sa.idate, &ts );
			int nt = ts.NTicks();

			sprintf( buf, "%12s%7d\n", ticker.c_str(), nt );
			if( sa.output == "file" )
				ofs << buf;
			else
				cout << buf;
		}
	}
	return;
}

void summ_trade( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		char buf[100];
		sprintf( buf, "dump_%s_%s_%d_%s.txt", sa.market.c_str(), sa.ticker.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<TradeInfo> tam;
	init_tickaccess( tam, sa );

	vector<string> names;
	tam.GetNames(sa.idate, &names);

  if ( !names.empty() )
  {
    char buf[1000];
    sprintf(buf, "%12s%7s\n", "ticker", "nticks");
    if ( sa.output == "file" )
      ofs << buf;
    else 
      cout << buf;
    int n = 0;
    TickSeries<TradeInfo> ts;
    for (vector<string>::iterator it = names.begin(); it != names.end() && n < sa.N; ++it, ++n )
    {
      string ticker = *it;
      tam.GetTickSeries(ticker.c_str(), sa.idate, &ts);
      int nt = ts.NTicks();
      sprintf( buf, "%12s%7d\n", ticker.c_str(), nt );
			if( sa.output == "file" )
				ofs << buf;
			else
				cout << buf;
    }
    char buf1[100];
    sprintf ( buf1, "total: %8d tickers\n", names.size() );
    if ( sa.output == "file" )
      ofs<<buf1;
    else 
      cout<<buf1;
  }

	return;
}


void summ_quote( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		string ext = "";
		if( sa.ext != "" )
			ext = sa.ext + "_";
		char buf[100];
		sprintf( buf, "dump_%s_%s%d_%s.txt", sa.market.c_str(), ext.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}
	
	TickAccessMulti<QuoteInfo> tam;
	init_tickaccess( tam, sa );
	
	vector<string> names;
	tam.GetNames(sa.idate, &names);

	if( !names.empty() )
	{
		char buf[100];
		sprintf( buf, "%12s%7s%5s%15s%15s\n", "ticker", "ntick", "ncross", "maxCross", "sumCross" );
		if( sa.output == "file" )
			ofs << buf;
		else
			cout << buf;

		vector<pair<int, int> > vBreaks = mto::breaks(sa.market);

		int n = 0;
		vector<int> vMaxCross;
		vector<int> vSumCross;
		for( vector<string>::iterator it = names.begin(); it != names.end() && n<sa.N; ++it, ++n )
		{
			string ticker = *it;
			summ_quote_do_ticker( ticker, sa, tam, vBreaks, ofs, vMaxCross, vSumCross );
		}

		sort(vMaxCross.begin(), vMaxCross.end());
		vector<int>::iterator itCrossed = upper_bound(vMaxCross.begin(), vMaxCross.end(), 0);
		int nTickers = vMaxCross.size();
		int nCrossed = distance(itCrossed, vMaxCross.end());
		int medCross = 0;
		int lose5 = 0;
		int lose10 = 0;
		int lose20 = 0;
		if( nCrossed > 0 )
		{
			medCross = *(itCrossed + nCrossed/2);
			lose5 = *(vMaxCross.begin() + (int)(nTickers * 0.95));
			lose10 = *(vMaxCross.begin() + (int)(nTickers * 0.9));
			lose20 = *(vMaxCross.begin() + (int)(nTickers * 0.8));
		}

		double crossRat = 0;
		{
			double nTickers = vSumCross.size();
			double totCrossSec = accumulate(vSumCross.begin(), vSumCross.end(), 0.0) / 1000.0;
			double totTimeSec = (sa.msecClose - sa.msecOpen) / 1000.0 * nTickers;
			if( nTickers != 0 )
				crossRat = totCrossSec/totTimeSec;
		}

		char buf1[200];
		char buf2[200];
		char buf3[200];
		char buf4[200];
		char buf5[200];
		char buf6[200];
		sprintf(buf1, "crossed: %6d tickers\ntotal: %8d tickers\n", nCrossed, nTickers);
		sprintf(buf2, "crossed time: %.2e\n", crossRat);
		sprintf(buf3, "median maximum cross: %18.3f sec\n", medCross/1000.0);
		sprintf(buf4, "lose 5%% of tickers cutting on %10.3f sec\n", lose5/1000.0);
		sprintf(buf5, "lose 10%% of tickers cutting on %9.3f sec\n", lose10/1000.0);
		sprintf(buf6, "lose 20%% of tickers cutting on %9.3f sec\n", lose20/1000.0);

		if( sa.output == "file" )
		{
			ofs << buf1 << buf2 << buf3 << buf4 << buf5;
			ofs.flush();
		}
		else
		{
			cout << buf1 << buf2 << buf3 << buf4 << buf5;
			cout.flush();
		}
	}

	return;
}

void summ_quote_do_ticker( string ticker, struct sArgs& sa, TickAccessMulti<QuoteInfo>& tam,
	vector<pair<int, int> >& vBreaks, ofstream& ofs, vector<int>& vMaxCross, vector<int>& vSumCross )
{
	TickSeries<QuoteInfo> ts;
	QuoteInfo quote;
	CrossStat cs(sa.market, sa.idate);

	tam.GetTickSeries( ticker.c_str(), sa.idate, &ts );
	int nt = ts.NTicks();
	ts.StartRead();

	bool crossed = false;
	int last_msecs = 0;
	int lenCross = 0;
	vector<int> vLenCross;
	for( int i=0; i<nt; ++i )
	{
		ts.Read(&quote);
		int  msecs = quote.msecs;

		// cross
		if( msecs > sa.msecOpen + 8*60*1000 && quote.msecs < sa.msecClose )
		{
			cs.add_quote(quote);
		}
		last_msecs = msecs;
	}
	cs.endTicker();

	char buf[300];
	int nCross = cs.get_n_cross();
	if( nCross > 0 )
	{
		int maxCross = cs.get_max_cross();
		int totCross = cs.get_sum_cross();

		sprintf(buf, "%12s%7d%5d%15.3f%15.3f", ticker.c_str(), nt, nCross, maxCross/1000.0, totCross/1000.0);
		vMaxCross.push_back(maxCross);
		vSumCross.push_back(totCross);
	}
	else
	{
		sprintf(buf, "%12s%7d%5d", ticker.c_str(), nt, 0);
		vMaxCross.push_back(0);
		vSumCross.push_back(0);
	}

	if( sa.output == "file" )
		ofs << buf << endl;
	else
		cout << buf << endl;

	return;
}

void dump_trade_ticker( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		char buf[100];
		sprintf( buf, "dump_%s_%s_%d_%s.txt", sa.market.c_str(), sa.ticker.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<TradeInfo> tam;
	init_tickaccess( tam, sa );

	TickSeries<TradeInfo> ts;
	TradeInfo trade;
	tam.GetTickSeries( sa.ticker.c_str(), sa.idate, &ts );
	int nt = ts.NTicks();
	if( nt > 0 )
	{
		cerr << " ticker " << sa.ticker << " has " << nt << " ticks." << endl;
		ts.StartRead();

		for( int i=0; i<nt && i < sa.N; ++i )
		{
			ts.Read(&trade);
			if( sa.output == "file" )
				ofs << trade.msecs << "\t" << trade.price << "\t" << trade.qty << "\t" << trade.flags << endl;
			else
				cout << trade.msecs << "\t" << trade.price << "\t" << trade.qty << "\t" << trade.flags << endl;
		}
	}
	else
		cerr << " ticker " << sa.ticker << " is not found." << endl;

	return;
}

void dump_return( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		char buf[100];
		sprintf( buf, "dump_%s_%d_%s.txt", sa.market.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<ReturnData> tam;
	init_tickaccess( tam, sa );

	TickSeries<ReturnData> ts;
	ReturnData rtn;

	vector<string> names;
	tam.GetNames(sa.idate, &names);
	cout << " tickers: \n";
	copy(names.begin(), names.end(), ostream_iterator<string>(cout, "\n"));

	vector<map<int, double> > m_msecs_rtn(names.size());

	for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
	{
		int indx = distance(names.begin(), it);
		map<int, double>& m = m_msecs_rtn[indx];

		string symbol = *it;
		tam.GetTickSeries( symbol.c_str(), sa.idate, &ts );
		int nTicks = ts.NTicks();
		ts.StartRead();
		for( int u=0; u<nTicks; ++u )
		{
			ts.Read(&rtn);
			m[rtn.msecs] = rtn.ret;
		}
	}

	// names
	ostream* os = &cout;
	if( sa.output == "file" )
		os = &ofs;

	(*os) << "msecs\t";
	copy(names.begin(), names.end(), ostream_iterator<string>((*os), "\t"));
	(*os) << endl;

	int n = 0;
	for( map<int, double>::iterator it = (*(m_msecs_rtn.begin())).begin();
		it != (*(m_msecs_rtn.begin())).end(); ++it )
	{
		int msecs = it->first;
		if( ++n > sa.N )
			break;

		// a row of values
		(*os) << msecs;
		for( int i=0; i<names.size(); ++i )
			(*os) << "\t" << m_msecs_rtn[i][msecs];
		(*os) << endl;
	}

	return;
}

void umkt_quote( struct sArgs& sa )
{
	ofstream ofs;
	if( sa.output == "file" )
	{
		char buf[100];
		sprintf( buf, "umkt_%s_%d_%s.txt", sa.market.c_str(), sa.idate, sa.datatype.c_str() );
		ofs.open(buf);
	}

	TickAccessMulti<QuoteInfo> tam;
	init_tickaccess( tam, sa );
	TickSeries<QuoteInfo> ts;
	QuoteInfo quote;

	vector<string> names;
	tam.GetNames(sa.idate, &names);

	if( !names.empty() )
	{
		map<int, double> mktsCnt;
		for( vector<string>::iterator it = names.begin(); it != names.end(); ++it )
		{
			string ticker = *it;
			tam.GetTickSeries( ticker.c_str(), sa.idate, &ts );
			int nt = ts.NTicks();
			ts.StartRead();

			for( int i=0; i<nt; ++i )
			{
				ts.Read(&quote);
				++mktsCnt[quote.bidEx];
				++mktsCnt[quote.askEx];
			}

		}
		if( sa.output == "file" )
		{
		}
		else
		{
			for(map<int, double>::iterator it = mktsCnt.begin(); it != mktsCnt.end(); ++it )
			{
				cout << " market " << it->first << " " << int(it->second) << endl;
			}
		}
	}
	return;
}

template<typename T>
void init_tickaccess( TickAccessMulti<T>& tam, struct sArgs& sa )
{
	for( vector<string>::const_iterator cit = sa.vect_indir.begin(); cit != sa.vect_indir.end(); ++cit )
	{
		const string kDir = *cit;
		if( print_dir )
			cout << kDir << endl;
		if ( sa.hasSubdir )
		{
			vector<string> subdirs = FindAllSubdirs( kDir );
			for( int i = 0; i != subdirs.size(); ++i )
				tam.AddRoot( subdirs[i], sa.longTicker );
		}
		else
		{
			tam.AddRoot( kDir, sa.longTicker );
		}
	}
	return;
}