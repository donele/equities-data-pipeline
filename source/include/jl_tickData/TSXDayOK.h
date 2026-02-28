#ifndef __TSXDayOK__
#define __TSXDayOK__
#include <string>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class OneDayStat;
class CLASS_DECLSPEC TSXDayOK {
public:
	TSXDayOK();
	~TSXDayOK();

	void process_days( int startDay, int lastDay );
	bool loop( std::string exchange, OneDayStat* ods, std::string bin_dir, int idate );

private:
	std::string market_;

	std::string BloombergToTSX( std::string old_symbol );
};

#endif