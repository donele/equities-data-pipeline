#ifndef __TickSources__
#define __TickSources__
#include <string>
#include <vector>
#include <map>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC TickSources {
public:
	TickSources();

	void read(std::string region, std::string flag = "");
	std::vector<std::string> stocksdirectory(std::string market, int idate);
	std::vector<std::string> bookdirectory(std::string market, int idate);
	std::vector<std::string> nbbodirectory(std::string market, int idate);
	std::vector<std::string> sipdirectory(std::string market, int idate);

	struct Directories {
		Directories(){}
		void addstocksdir(std::string dir);
		void addbookdir(std::string dir);
		void addnbbodir(std::string dir);
		void addsipdir(std::string dir);
		std::vector<std::string> stocksdirectory;
		std::vector<std::string> bookdirectory;
		std::vector<std::string> nbbodirectory;
		std::vector<std::string> sipdirectory;
	};

private:
	std::map<std::string, std::map<std::string, std::map<int, Directories> > > mDir_;
};

#endif
