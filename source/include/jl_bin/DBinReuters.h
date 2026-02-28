#ifndef __DBinReuters__
#define __DBinReuters__
#include  <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DBinReuters : public DayLoop {
public:
	DBinReuters(std::string market);
	virtual ~DBinReuters();

	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();
	void set_verbose( bool v );
	void set_write_order_book( bool tf );
	void set_write_trade_quote( bool tf );
	void set_future( bool tf );

private:
	bool verbose_;
	bool write_order_book_;
	bool write_trade_quote_;
	bool future_;
	std::string market_;
};

#endif