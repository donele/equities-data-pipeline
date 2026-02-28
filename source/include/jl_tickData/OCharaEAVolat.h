#ifndef __OCharaEAVolat__
#define __OCharaEAVolat__
#include "OCharaEAbase.h"
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OCharaEAVolat : public OCharaEAbase {
public:
	OCharaEAVolat(std::string market, int idate, int idate1, int idate40);
	virtual ~OCharaEAVolat();

	virtual void write_chara();
	virtual void finish_name( std::string& symbol );

private:
	virtual void wc_write_from_bin();
};

#endif