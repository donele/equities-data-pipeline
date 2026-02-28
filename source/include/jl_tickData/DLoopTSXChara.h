#ifndef __DLoopTSXChara__
#define __DLoopTSXChara__
#include <jl_lib/DayLoop.h>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DLoopTSXChara : public DayLoop {
public:
	DLoopTSXChara(bool do_chara = true, bool do_med = true, bool do_qai = true, bool do_univ = true);
	virtual ~DLoopTSXChara();

	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();

private:
	std::string market_;
	bool do_chara_;
	bool do_med_;
	bool do_qai_;
	bool do_univ_;
};

#endif