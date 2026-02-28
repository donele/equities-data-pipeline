#ifndef __Arg__
#define __Arg__
#include <map>
#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC Arg {
public:
	Arg(int argc, char* argv[]);
	~Arg();
	typedef std::multimap<std::string, std::string>::iterator mmit;

	bool isGiven(std::string opt);
	std::string getVal(std::string opt);
	std::vector<std::string> getVals(std::string opt);

private:
	std::multimap<std::string, std::string> amm_;
};

#endif
