#ifndef __MFitIndexAR__
#define __MFitIndexAR__
#include <MFramework/MModuleBase.h>
#include <MFramework.h>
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

class CLASS_DECLSPEC MFitIndexAR: public MModuleBase {
public:
	MFitIndexAR(std::string moduleName, std::multimap<std::string, std::string>& conf);
	virtual ~MFitIndexAR();

	virtual void beginJob();
	virtual void beginDay();
	virtual void beginTicker(std::string ticker);
	virtual void endTicker(std::string ticker);
	virtual void endDay();
	virtual void endJob();

private:
	bool debug_;
	bool single_thread_;
	int nDays_;
	std::map<std::string, ARMulti> mar_;

	void add_data(int iFilter);
};

#endif
