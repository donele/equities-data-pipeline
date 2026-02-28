#ifndef __BinLiffeBulk__
#define __BinLiffeBulk__
#include <jl_bin/Bin.h>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinLiffeBulk : public Bin
{
public:
	BinLiffeBulk();
	~BinLiffeBulk();

	void set_ticker_base( std::string ticker );
	virtual void make_bin();

private:
	int exCode_;
	std::string ticker_base_;
	std::map<std::string, std::string> m_Mmm_MM_;

	virtual std::string get_type();
	virtual std::string get_ticker();
	virtual int get_idate();
	virtual int get_msecs();
	virtual int get_qty();
	virtual double get_prc();
};

#endif