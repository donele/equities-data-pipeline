#include <jl_lib/jlutil.h>
#include <map>
#include <string>
#include <fstream>
#include <vector>
#include <MCore/MCore.h>
#include <MFramework.h>
#include <MSignal.h>
#include <MFitting.h>
#include <boost/thread.hpp>
using namespace std;

MCore::MCore(string filename, bool print, const vector<string>& lines)
:print_(print)
{
	ifstream is(filename.c_str());
	if( is.is_open() )
	{
		conf_ = HConfig(is, lines);
	}

#ifdef _WIN32
	_setmaxstdio(2048);
#endif
}

MCore::MCore(istream& is, bool print, const vector<string>& lines)
:print_(print)
{
	conf_ = HConfig(is, lines);
}

MCore::MCore(HConfig& conf)
{
	conf_ = conf;
}

void MCore::run()
{
	printf("Process ID: %u.\n", get_pid());
	vector<pair<ModuleInfo, multimap<string, string> > > block = conf_.get_block();
	init(block);
	if( !print_ )
		runImpl();
	PrintMemoryInfoSimple();
}

void MCore::init(vector<pair<ModuleInfo, multimap<string, string> > >& block)
{
	// 'block' is a vector of pairs of module name and option map.
	// An option map is a multimap of pairs of option and value.
	// block[n].first is the name of module.
	// block[n].second is the multimap for the module.

	cout << block;

	modules_.clear();

	// Other modules.
	int execOrder = -1;
	int nMods = block.size();
	for( int i=0; i<nMods; ++i )
	{
		MModuleBase* mod = 0;
		string className = block[i].first.className;
		string moduleName = block[i].first.moduleName;
		int temp_execOrder = block[i].first.execOrder;
		if( temp_execOrder >= 0 )
		{
			if( execOrder <= temp_execOrder )
				execOrder = temp_execOrder;
			else
			{
				cerr << "MCore:Error execOrder of module " << moduleName << endl;
				exit(5);
			}
		}
		else
			++execOrder;

		if( 0 )
			;
		else if( "MInitModel" == className )
			mod = new MInitModel(moduleName, block[0].second);
		else if( "MTickRead" == className )
			mod = new MTickRead(moduleName, block[i].second);
		else if( "MTickReadSimple" == className )
			mod = new MTickReadSimple(moduleName, block[i].second);
		else if( "MTickReadIndex" == className )
			mod = new MTickReadIndex(moduleName, block[i].second);
		else if( "MMakeBeta" == className )
			mod = new MMakeBeta(moduleName, block[i].second);
		else if( "MMakeHedge" == className )
			mod = new MMakeHedge(moduleName, block[i].second);
		else if( "MMakeHedgeAt" == className )
			mod = new MMakeHedgeAt(moduleName, block[i].second);
		else if( "MMakeSample" == className )
			mod = new MMakeSample(moduleName, block[i].second);
		else if( "MMakeSample_at" == className )
			mod = new MMakeSample_at(moduleName, block[i].second);
		else if( "MMakeSampleEvt" == className )
			mod = new MMakeSampleEvt(moduleName, block[i].second);
		else if( "MMergePred" == className )
			mod = new MMergePred(moduleName, block[i].second);
		else if( "MPasteSample" == className )
			mod = new MPasteSample(moduleName, block[i].second);
		else if( "MSampleFilterNews" == className )
			mod = new MSampleFilterNews(moduleName, block[i].second);
		else if( "MSimComp" == className )
			mod = new MSimComp(moduleName, block[i].second);
		else if( "MFitIndexAR" == className )
			mod = new MFitIndexAR(moduleName, block[i].second);
		else if( "MFitIndexOLS" == className )
			mod = new MFitIndexOLS(moduleName, block[i].second);
		else if( "MFitIndexOLSTest" == className )
			mod = new MFitIndexOLSTest(moduleName, block[i].second);
		else if( "MMakePredIndex" == className )
			mod = new MMakePredIndex(moduleName, block[i].second);
		else if( "MMakePredIndexOLS" == className )
			mod = new MMakePredIndexOLS(moduleName, block[i].second);
		else if( "MMakePredIndexOLSTest" == className )
			mod = new MMakePredIndexOLSTest(moduleName, block[i].second);
		else if( "MReadBeta" == className )
			mod = new MReadBeta(moduleName, block[i].second);
		else if( "MReadChara" == className )
			mod = new MReadChara(moduleName, block[i].second);
		else if( "MReadOrder" == className )
			mod = new MReadOrder(moduleName, block[i].second);
		else if( "MReadNews" == className )
			mod = new MReadNews(moduleName, block[i].second);
		else if( "MReadSignal" == className )
			mod = new MReadSignal(moduleName, block[i].second);
		else if( "MReadSignalON" == className )
			mod = new MReadSignalON(moduleName, block[i].second);
		else if( "MReadSample" == className )
			mod = new MReadSample(moduleName, block[i].second);
		else if( "MReadTickerState" == className )
			mod = new MReadTickerState(moduleName, block[i].second);
		else if( "MFitter" == className )
			mod = new MFitter(moduleName, block[i].second);
		else if( "MFitNonLinMod" == className )
			mod = new MFitNonLinMod(moduleName, block[i].second);
		else if( "MFitISLE" == className )
			mod = new MFitISLE(moduleName, block[i].second);
		else if( "MAnalyze" == className )
			mod = new MAnalyze(moduleName, block[i].second);
		else if( "MPseudoTradePrep" == className )
			mod = new MPseudoTradePrep(moduleName, block[i].second);
		else if( "MPseudoTrade" == className )
			mod = new MPseudoTrade(moduleName, block[i].second);
		else if( "MPseudoTradeRestore" == className )
			mod = new MPseudoTradeRestore(moduleName, block[i].second);
		else if( "MPseudoTradePred" == className )
			mod = new MPseudoTradePred(moduleName, block[i].second);
		else if( "MPseudoTradeProfile" == className )
			mod = new MPseudoTradeProfile(moduleName, block[i].second);
		else if( "MPseudoTradeAdapt" == className )
			mod = new MPseudoTradeAdapt(moduleName, block[i].second);
		else if( "MPseudoTradeAdaptVol" == className )
			mod = new MPseudoTradeAdaptVol(moduleName, block[i].second);
		else if( "MPseudoTradeAuction" == className )
			mod = new MPseudoTradeAuction(moduleName, block[i].second);
		else if( "MPseudoTradeMM" == className )
			mod = new MPseudoTradeMM(moduleName, block[i].second);
		else if( "MWriteWeightsTest" == className )
			mod = new MWriteWeightsTest(moduleName, block[i].second);
		else if( "MWriteFilters" == className )
			mod = new MWriteFilters(moduleName, block[i].second);
		else if( "MWriteTree" == className )
			mod = new MWriteTree(moduleName, block[i].second);
		else
		{
			cerr << " module " << className << " is unknown to MCore." << endl;
			exit(3);
		}

		if( mod != 0 )
			modules_.insert( make_pair(execOrder, mod) );
	}
}

//
//	Run the Modules.
//

void MCore::runImpl()
{
	// Create singletons in a single thread mode.
	MEnv::Instance();
	MEvent::Instance();

	for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
		it->second->beginJob();

	// Repeat the markets MR times. Usually MR is one.
	//int MR = MEnv::Instance()->marketRep;
	//for( int mr = 0; mr < MR; ++mr )
	//{
		//MEnv::Instance()->iMarketRep = mr;

		if( MEnv::Instance()->loopingOrder == "mdt" )
			loop_markets_dates();
		else if( MEnv::Instance()->loopingOrder == "dmt" )
			loop_dates_markets();
	//}

	for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
		it->second->endJob();
	for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
	{
		delete it->second;
	}

	//MEnv::Instance()->clear();
	//MEvent::Instance()->clear();

	return;
}

void MCore::loop_markets_dates()
{
	// Loop markets.
	vector<string> markets = MEnv::Instance()->markets;
	for( vector<string>::iterator itm = markets.begin(); itm != markets.end(); ++itm )
	{
		string market = *itm;
		MEnv::Instance()->market = market;

		for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			it->second->beginMarket();

		// Loop dates.
		vector<int> idates = MEnv::Instance()->idates;
		for( vector<int>::iterator itd = idates.begin(); itd != idates.end(); ++itd )
		{
			int idate = *itd;
			MEnv::Instance()->idate = idate;

			for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			{
				it->second->beginDay();
				it->second->beginMarketDay();
			}

			// Loop tickers.
			loop_tickers();

			for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			{
				it->second->endMarketDay();
			}

			loop_endDay(idate);
		}

		for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			it->second->endMarket();
	}
	return;
}

void MCore::loop_dates_markets()
{
	vector<string>& markets = MEnv::Instance()->markets;
	vector<int>& idates = MEnv::Instance()->idates;

	if( !markets.empty() && !idates.empty() )
	{
		// Loop dates.
		for( vector<int>::iterator itd = idates.begin(); itd != idates.end(); ++itd )
		{
			int idate = *itd;
			MEnv::Instance()->idate = idate;

			for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			{
				it->second->beginDay();
			}

			// Loop markets.
			for( vector<string>::iterator itm = markets.begin(); itm != markets.end(); ++itm )
			{
				string market = *itm;

				MEnv::Instance()->market = market;

				for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
				{
					it->second->beginMarket();
					it->second->beginMarketDay();
				}

				// Loop tickers.
				loop_tickers();

				for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
				{
					it->second->endMarketDay();
					it->second->endMarket();
				}
			}

			loop_endDay(idate);
		}
	}
	return;
}

void MCore::loop_tickers()
{
	vector<string>& tickers = MEnv::Instance()->tickersDebug;
	if( tickers.empty() )
		tickers = MEnv::Instance()->tickers;
	//
	// Multi thread tickers.
	//
	if( MEnv::Instance()->multiThreadTicker )
	{
		int nMaxThreadTicker = MEnv::Instance()->nMaxThreadTicker;
		list<boost::shared_ptr<boost::thread> > listThread;
		for( int iThread = 0; iThread < nMaxThreadTicker; ++iThread )
		{
			listThread.push_back(
				boost::shared_ptr<boost::thread>(
					new boost::thread(boost::bind(&MCore::loop_tickers_thread, this, iThread))
				)
			);
		}

		// join ticker threads.
		for( list<boost::shared_ptr<boost::thread> >::iterator it = listThread.begin(); it != listThread.end(); ++it )
			(*it)->join();
	}
	//
	// Single thread tickers.
	//
	else
	{
		for( vector<string>::const_iterator itt = tickers.begin(); itt != tickers.end(); ++itt )
		{
			string ticker = *itt;
			loopModule(ticker);
		}
	}
	return;
}

void MCore::loop_tickers_thread(int iThread)
{
	vector<string>& tickers = MEnv::Instance()->tickersDebug;
	if( tickers.empty() )
		tickers = MEnv::Instance()->tickers;
	int nTickers = tickers.size();
	int nMaxThreadTicker = MEnv::Instance()->nMaxThreadTicker;
	int nTickerEachThread = ceil((float)nTickers / nMaxThreadTicker);
	vector<string>::iterator itBeg = tickers.begin();

	int offset1 = iThread * nTickerEachThread;
	if( offset1 < nTickers )
	{
		int offset2 = (iThread + 1) * nTickerEachThread;
		if( offset2 > nTickers || iThread == nMaxThreadTicker - 1 )
			offset2 = nTickers;

		if( offset2 > offset1 )
		{
			vector<string>::iterator itFrom = itBeg + offset1;
			vector<string>::iterator itTo = itBeg + offset2;

			for( vector<string>::iterator it = itFrom; it != itTo; ++it )
			{
				string ticker = *it;
				loopModule(ticker);
			}
		}
	}
}

void MCore::loopModule(string ticker)
{
	for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
	{
		it->second->beginTicker(ticker);
	}

	for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
	{
		it->second->endTicker(ticker);
	}

	return;
}

void MCore::loop_endDay(int idate)
{
/*
*	Multi thread modules.
*/
	if( MEnv::Instance()->multiThreadModule )
	{
		// Sort out the execution orders of the modules.
		set<int> sExecOrder;
		for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			sExecOrder.insert(it->first);

		// Start multithreading according to the execution orders.
		for( set<int>::iterator it = sExecOrder.begin(); it != sExecOrder.end(); ++it )
		{
			int execOrder = *it;

			// Find the modules to run in parallel.
			int nThreads = 0;
			if( modules_.count(execOrder) )
			{
				pair<itmod, itmod> pitmod = modules_.equal_range(execOrder);
				nThreads = distance(pitmod.first, pitmod.second);

				if( nThreads == 1 ) // Single thread.
					pitmod.first->second->endDay();
				else if( nThreads > 1 ) // Multi thread.
				{
					boost::thread_group threads;
					for( itmod itm = pitmod.first; itm != pitmod.second; ++itm )
						threads.create_thread(boost::bind(&MModuleBase::endDay, itm->second));
					threads.join_all();
				}
			}
		}
	}
/*
*	Single thread modules.
*/
	else
	{
		for( multimap<int, MModuleBase*>::iterator it = modules_.begin(); it != modules_.end(); ++it )
			it->second->endDay();
	}
}
