#ifndef __DLoopLseBBO_n__
#define __DLoopLseBBO_n__

#include <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DLoopLseBBO_n : public DayLoop {
public:
	DLoopLseBBO_n();
	virtual ~DLoopLseBBO_n();

	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();
	void set_n(int n);
	void set_verbose( bool v );
	void set_input_dir( std::string s );
	void set_output_dir( std::string s );
	void set_exCode( int code );

private:
	int n_;
	int exCode_;
	bool verbose_;
	std::string input_dir_;
	std::string output_dir_;
};

#endif