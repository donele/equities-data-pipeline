#ifndef __DBookToBBOspread__
#define __DBookToBBOspread__
#include <jl_lib/DayLoop.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DBookToBBOspread : public DayLoop {
public:
	DBookToBBOspread(std::string market, int nDivIn, int nDivOut, int iDivOut, bool uncross = false);
	virtual ~DBookToBBOspread();

	virtual void day_loop(int startDay, int lastDay);
	virtual void finish();
	void set_verbose( bool v );
	void set_input_dir( std::string s );
	void set_output_dir( std::string s );
	void set_ticker( std::string ticker );

private:
	int nDivIn_;
	int nDivOut_;
	int iDivOut_;
	int msecOpen_;
	int msecClose_;
	bool verbose_;
	bool uncross_;
	bool longTicker_;
	int lot_;
	std::string market_;
	std::string input_dir_;
	std::string output_dir_;
	std::string ticker_;

	std::string get_outdir();
	int get_iDiv(std::string& symbol);
};

#endif