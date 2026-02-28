#ifndef __OCharaEAsedol__
#define __OCharaEAsedol__
#include "OCharaEAbase.h"
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC OCharaEAsedol : public OCharaEAbase {
public:
	OCharaEAsedol(std::string market, int idate, int idate1, int idate40);
	virtual ~OCharaEAsedol();

	virtual void write_chara();

private:
	virtual void wc_clear_day( );
	void wc_fill_uid();
	virtual void wc_create_rows();
	virtual void wc_write_from_bin();
};

#endif