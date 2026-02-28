#ifndef __DLoopTSXtickerHistory__
#define __DLoopTSXtickerHistory__

#include "optionlibs/TickData.h"
#include <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DLoopTSXtickerHistory : public DayLoop {
public:
	DLoopTSXtickerHistory();
	virtual ~DLoopTSXtickerHistory();

	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();
	void update_db();
	std::string guess_uid( std::string& tsxTicker );

private:
	int update_db_;
	std::string market_;
};

#endif