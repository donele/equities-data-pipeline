#ifndef __Bin__
#define __Bin__

#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC Bin {
public:
	Bin();
	~Bin();

	void set_input_dir(std::string idir);
	void set_output_dir(std::string odir);
	void add_file(std::string file);
	virtual void make_bin() = 0;

protected:
	int msecOpen_;
	int msecClose_;
	std::string the_line_;
	std::string input_dir_;
	std::string output_dir_;
	std::vector<std::string> files_;

	virtual std::string get_type();
	virtual std::string get_ticker();
	virtual int get_idate();
	virtual int get_msecs();
	virtual int get_qty();
	virtual int get_qtyBid();
	virtual int get_qtyAsk();
	virtual double get_prc();
	virtual double get_prcBid();
	virtual double get_prcAsk();
	virtual int get_exCode();
	virtual int get_exCodeBid();
	virtual int get_exCodeAsk();
};
#endif