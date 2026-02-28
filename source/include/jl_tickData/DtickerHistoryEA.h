#ifndef __DtickerHistoryEA__
#define __DtickerHistoryEA__
#include "optionlibs/TickData.h"
#include <jl_lib/DayLoop.h>
#include <jl_lib/mto.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DtickerHistoryEA : public DayLoop {
public:
	DtickerHistoryEA(std::string market);
	virtual ~DtickerHistoryEA();

	virtual void day_loop(int startDay, int lastDay);
	void set_source(std::string);
	void update_db();
	void process_new_ticker();
	void process_dead_uid();
	void tickerIsSedol();

private:
	bool update_db_;
	bool process_new_ticker_;
	bool process_dead_uid_;
	bool tickerIsSedol_;
	std::string source_;
	std::string market_;
	std::string uidHead_;
	bool longTicker_;

	//void process_new_ticker_chara( int idate );
	void process_new_ticker_chara( int idate, TickAccess<TradeInfo>& taT );
	void process_new_ticker_bin( int idate );
	void process_new_ticker_HKW( int idate );
	void add_new_ticker(std::string ticker, std::string uid, std::string issueCntry, int idate);

	void process_dead_uid( int idate );
	void get_uid_from_QAI( std::string id, std::string id_type, int idate, std::string ticker, 
											std::string& uidQAI, std::string& issueCntry, TickAccess<TradeInfo>& taT );

	bool match_price_volume( int idate, std::string ticker, std::string market, double open, double close, int volume );

};

#endif