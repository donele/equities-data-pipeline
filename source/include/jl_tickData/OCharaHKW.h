#ifndef __OCharaHKW__
#define __OCharaHKW__
#include "OCharaEAbase.h"
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OCharaHKW : public OCharaEAbase {
public:
	OCharaHKW(std::string market, int idate, int idate1, int idate40);
	virtual ~OCharaHKW();

	virtual void write_chara();
	virtual void write_med();
	virtual void write_qai();
	virtual void write_inUniv();

private:
};

#endif