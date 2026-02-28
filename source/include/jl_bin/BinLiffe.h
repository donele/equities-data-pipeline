#ifndef __BinLiffe__
#define __BinLiffe__

#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinLiffe {
public:
	BinLiffe();
	~BinLiffe();

	void set_exCode( int exCode );
	void set_ticker_base( std::string ticker );
	void set_input_dir(std::string idir);
	void set_output_dir(std::string odir);
	void add_file(std::string file);
	void make_bin();

private:
	int msecOpen_;
	int msecClose_;
	int exCode_;
	std::string ticker_base_;
	std::string input_dir_;
	std::string output_dir_;
	std::vector<std::string> files_;
};

#endif