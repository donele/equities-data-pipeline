#ifndef __MSessions__
#define __MSessions__
#include <string>
#include <vector>
#include <jl_lib/Sessions.h>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC MSessions : public Sessions {
public:
	MSessions();
	MSessions(std::string market, int idate);
	virtual ~MSessions(){}

	bool inSessionStrict(int msecs);
};

#endif
