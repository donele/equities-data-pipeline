#ifndef __BinRead__
#define __BinRead__
#include <string>
class OneDayStat;

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BinRead {
public:
	BinRead();
	BinRead(std::string bin_dir, int idate);
	virtual ~BinRead();

	virtual void read_bin( OneDayStat& ods );
	void set_long_ticker( bool );

protected:
	int idate_;
	bool long_ticker_;
	std::string bin_dir_;
};

#endif