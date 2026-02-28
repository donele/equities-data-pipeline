#ifndef __BinReuterBase__
#define __BinReuterBase__
#include <jl_bin/RIChistory.h>
#include <vector>
#include <string>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinReuterBase{
public:
	BinReuterBase(std::string market, int idate, int yesterday, std::string sourceType, bool future = false);
	~BinReuterBase();

protected:
	int idate_;
	int yesterday_;
	int msecOpen_;
	int msecClose_;
	int group_;
	int future_base_size_;
	bool longTicker_;
	bool future_;
	std::string future_base_;
	std::string source_;
	std::string market_;
	std::vector<std::string> files_;
	RIChistory* rh_;

	void get_file_list();
	void get_file(int idate);
	void set_group_1();
	void set_future_base();
	unsigned get_idate( std::string& s );
	int get_msecs( int idate, std::string& s );
	std::string input_dir(int idate);
	std::string output_dir();
	std::vector<std::string> splitN_Reuter( const std::string& s, const char d );
};

#endif