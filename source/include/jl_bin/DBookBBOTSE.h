#ifndef __DBookBBOTSE__
#define __DBookBBOTSE__

#include <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DBookBBOTSE : public DayLoop {
public:
	DBookBBOTSE(std::string market);
	virtual ~DBookBBOTSE();

	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();
	void set_verbose( bool v );
	void set_write_order_book( bool tf );
	void set_write_trade_quote( bool tf );
	void set_input_dir( std::string s );
	void set_output_dir( std::string s );

private:
	bool verbose_;
	bool write_order_book_;
	bool write_trade_quote_;
	std::string market_;
	std::string input_dir_;
	std::string output_dir_;
};

#endif