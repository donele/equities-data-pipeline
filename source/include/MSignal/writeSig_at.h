#ifndef __writeSig_at__
#define __writeSig_at__
#include <vector>
#include <fstream>
#include <MFramework.h>

namespace writeSig {
	//class EventWriteManager {
	//public:
	//	EventWriteManager(int sampleType);
	//	EventWriteManager(int sampleType, std::vector<hff::StateInfo>& vsI, int desiredSamples = -1);
	//	int sampleTypeToWrite;
	//	int evSeen;
	//	int totWritten;
	//	int sample_max;
	//	int sample_count;
	//	int lastTimeWritten;
	//	int sampleDelay;
	//	double btProb;
	//	bool do_write(const hff::StateInfo& sI);
	//};

	//void write_omTxt_at(std::ofstream& omTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);
	//int write_omBin_at(std::ofstream& omBin, std::ofstream& omBintxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);
	//void write_tmTxt_at(std::ofstream& tmTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);
	//int write_tmBin_at(std::ofstream& tmBin, std::ofstream& tmBintxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs);

	void write_omTxt_evt(std::ofstream& omTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs, int sampleType);
	int write_omBin_evt(std::ofstream& omBin, std::ofstream& omBintxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs, int sampleType
		/*int desiredSamples = -1*/);
	void write_tmTxt_evt(std::ofstream& tmTxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs, int sampleType);
	int write_tmBin_evt(std::ofstream& tmBin, std::ofstream& tmBintxt, hff::SigC& sig, std::string uid, std::string ticker, int minMsecs, int maxMsecs, int sampleType
		/*int desiredSamples = -1*/ /*int sampleRate*/);
};

#endif
 