#ifndef __DStats__
#define __DStats__
#include <string>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC DStats {
public:
	DStats(){}
	DStats(std::string model, int idate);

	bool isValid(std::string market, std::string uid);

private:
	std::set<std::string> uids_;
};

#endif