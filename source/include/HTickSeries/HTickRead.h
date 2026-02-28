#ifndef __HTickRead__
#define __HTickRead__
#include <HLib/HModule.h>
#include <HLib/HEnv.h>
#include <HLib/HEvent.h>
#include "optionlibs/TickData.h"
#include <TStopwatch.h>
#include <boost/thread.hpp>
#include <vector>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC HTickRead: public HModule {
public:
	HTickRead(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~HTickRead();

	virtual void beginJob();
	virtual void beginMarketDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endMarketDay();
	virtual void endJob();

private:
	int verbose_;
	bool threadTickRead_;
	int nnSubsetSize_;
	int dd_;
	int read_date_;
	std::string desc_;

	bool read_quote_;
	bool read_nbbo_;
	bool read_trade_;
	bool read_order_;
	bool read_return_;
	bool nbbo_trade_;

	bool quote_dir_given_;
	bool nbbo_dir_given_;
	bool trade_dir_given_;
	bool order_dir_given_;
	bool return_dir_given_;

	std::string quote_name_;
	std::string nbbo_name_;
	std::string trade_name_;
	std::string order_name_;
	std::vector<std::string> quote_dir_;
	std::vector<std::string> nbbo_dir_;
	std::vector<std::string> trade_dir_;
	std::vector<std::string> order_dir_;
	std::string return_dir_;

	std::map<std::string, std::vector<std::string> > m_quote_dir_;
	std::map<std::string, std::vector<std::string> > m_nbbo_dir_;
	std::map<std::string, std::vector<std::string> > m_trade_dir_;
	std::map<std::string, std::vector<std::string> > m_order_dir_;
	std::map<std::string, std::string> m_return_dir_;

	std::string format_;
	std::string ticker_choice_;
	std::map<std::string, std::vector<std::string> > marketTickers_;

	TStopwatch swThreadRead_;
	std::map<std::string, std::set<std::string> > tickReadLog_;
	std::vector<boost::shared_ptr<boost::thread> > vThread_;
	boost::mutex quote_mutex_;
	boost::mutex nbbo_mutex_;
	boost::mutex trade_mutex_;
	boost::mutex order_mutex_;
	boost::mutex event_mutex_;

	TickAccessMulti<QuoteInfo>* ptaQ_;
	TickAccessMulti<QuoteInfo>* ptaN_;
	TickAccessMulti<TradeInfo>* ptaT_;
	TickAccessMulti<OrderData>* ptaO_;
	TickAccess<ReturnData>* ptaR_;

	template<class T> void startThreadTickRead(TickAccessMulti<T>* pta, std::string desc);
	template<class T> void add_tickdata(std::string ticker, std::string desc, TickSeries<T>& ts);
	std::vector<std::string> get_noss_tickers(std::string market, int idate);
};

template<class T>
void HTickRead::startThreadTickRead(TickAccessMulti<T>* pta, std::string desc)
{
	swThreadRead_.Start(kFALSE);
	int idate = HEnv::Instance()->idate();
	std::vector<std::string> tickers = HEnv::Instance()->tickers();
	for( std::vector<std::string>::iterator it = tickers.begin(); it != tickers.end(); ++it )
	{
		//
		while( 0 )
		{
			int nLoaded = 0;
			{
				boost::mutex::scoped_lock lock(private_mutex_);
				for( std::map<std::string, std::set<std::string> >::iterator it = tickReadLog_.begin(); it != tickReadLog_.end(); ++it )
				{
					if( it->second.count(desc) )
						++nLoaded;
				}
			}
			if( nLoaded < 20 )
				break;
#ifdef _WIN32
			Sleep(1000);
#else
			usleep(1000);
#endif
			//cerr << "sleep1" << endl;
			std::cerr << "sleep1\n";
		}

		// Read
		std::string ticker = *it;
		TickSeries<T> ts;
		pta->GetTickSeries( ticker, idate, &ts );
		{
			boost::mutex::scoped_lock lock(HEnv::Instance()->event_mutex());
			int nTicks = ts.NTicks();
			add_tickdata<T>(ticker, desc, ts);
		}
		{
			boost::mutex::scoped_lock lock(private_mutex_);
			tickReadLog_[ticker].insert(desc);
		}
	}
	swThreadRead_.Stop();
	return;
}

template<class T>
void HTickRead::add_tickdata(std::string ticker, std::string desc, TickSeries<T>& ts)
{
	boost::mutex::scoped_lock lock(event_mutex_);
	if( format_ == "TickSeries" )
		HEvent::Instance()->add<TickSeries<T> >(ticker, desc, ts);
	else if( format_ == "vector" )
	{
		int nTicks =  ts.NTicks();
		std::vector<T> v;
		v.reserve(nTicks);
		ts.StartRead();
		T object;
		for( int i=0; i<nTicks; ++i )
		{
			ts.Read(&object);
			v.push_back(object);
		}
		HEvent::Instance()->add<std::vector<T> >(ticker, desc, v);
	}
}

#endif
