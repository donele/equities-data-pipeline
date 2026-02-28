#ifndef __OCharaEAticker__
#define __OCharaEAticker__
#include "OCharaEAbase.h"
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OCharaEAticker : public OCharaEAbase {
public:
	OCharaEAticker(std::string market, int idate, int idate1, int idate40);
	virtual ~OCharaEAticker();

	virtual void write_chara();

private:
	virtual void wc_clear_day();
	virtual void wc_create_rows();
	virtual void wc_write_from_bin();
	void wc_fill_sedol();
};

#endif