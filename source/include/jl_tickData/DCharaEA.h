#ifndef __DCharaEA__
#define __DCharaEA__
#include <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DCharaEA : public DayLoop {
public:
	DCharaEA(std::string market);
	virtual ~DCharaEA();

	void set_qualifier( std::string q );
	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();
	void write_chara( bool tf );
	void write_med( bool tf );
	void write_inUniv( bool tf );
	void write_qai( bool tf );

private:
	bool write_chara_;
	bool write_med_;
	bool write_inUniv_;
	bool write_qai_;
	std::string qualifier_;
	std::string market_;
	int find_40OKdays(int idate);
};

#endif