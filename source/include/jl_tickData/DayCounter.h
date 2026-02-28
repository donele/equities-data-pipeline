#ifndef __DayCounter__
#define __DayCounter__

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DayCounter {
public:
	DayCounter();
	DayCounter( int startDay, int lastDay );
	~DayCounter();

	bool is_valid();
	void next();
	int yyyymmdd();
	void day_ok();
	int ok_days();

private:
	int ok_days_;
	int ndd_;
	int lastDay_;
	int yy0_;
	int mm0_;
	int dd0_;
	int yyyymmdd_;

	void update();
};

#endif