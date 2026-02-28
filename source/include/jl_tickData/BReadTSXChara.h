#ifndef __BReadTSXChara__
#define __BReadTSXChara__
#include <jl_tickData/BinRead.h>
#include <jl_lib/OneDayStat.h>
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC BReadTSXChara : public BinRead {
public:
	BReadTSXChara();
	BReadTSXChara(std::string bin_dir, int idate);
	virtual ~BReadTSXChara();

	virtual void read_bin(OneDayStat& ods);

private:
};

#endif