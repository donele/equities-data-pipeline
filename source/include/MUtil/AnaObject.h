#ifndef __AnaObject__
#define __AnaObject__
#include <vector>
#include <map>
#include <boost/thread.hpp>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

struct CLASS_DECLSPEC EvObject {
	EvObject():npts(0), cbm(0.), ebm(0.), ofbm(0.), malpredbm(0.), ctb(0.), etb(0.), oftb(0.), malpredtb(0.){}
	int npts;
	double cbm;
	double ebm;
	double ofbm;
	double malpredbm;
	double ctb;
	double etb;
	double oftb;
	double malpredtb;
	void merge(const EvObject& rhs);
};

struct CLASS_DECLSPEC MevObject {
	MevObject():thres(0.), mevbm(0.), mbiasbm(0.), ntrdsbm(0), mev(0.), mbias(0.), ntrds(0){}
	double thres;
	double mevbm;
	double mbiasbm;
	int ntrdsbm;
	double mev;
	double mbias;
	int ntrds;
	void merge(const MevObject& rhs);
};

struct CLASS_DECLSPEC MevObjectAcc {
	MevObjectAcc():thres(0.), mevbm(0.), mbiasbm(0.), ntrdsbm(0), mev(0.), mbias(0.), ntrds(0), ndays(0), 
		sumTotMEVbm(0.), sumTotMEV2bm(0.), sumTotMEV(0.), sumTotMEV2(0.){}
	double thres;
	double mevbm;
	double mbiasbm;
	int ntrdsbm;
	double mev;
	double mbias;
	int ntrds;
	void add(const MevObject& rhs);
	int ndays;
	double sumTotMEVbm;
	double sumTotMEV2bm;
	double sumTotMEV;
	double sumTotMEV2;
	double totMEVbm();
	double totMEV();
	double sharpeRatiobm();
	double sharpeRatio();
};

struct CLASS_DECLSPEC AnaStatDay {
	EvObject ev;
	std::vector<MevObject> vmev;
};

class CLASS_DECLSPEC AnaObject {
public:
	AnaObject(){};
	AnaObject(std::string sprd, double cutmin, double cutmax, double evQuantile = 0.01, int cutrow = 3);
	AnaObject(const AnaObject& rhs);
	AnaObject& operator=(const AnaObject& rhs);

	std::string sprd();
	void setThres(std::vector<double> vthres);
	void addThres(double thres);
	void setMarket(std::string market);
	void beginDay(int idate, std::vector<std::vector<float> >& vv, int offset1 = 0, int offset2 = 0);
	void write_header(std::ofstream& ofs);
	void write_by_date(std::ofstream& ofs, int idate, double thres, int iTree);
	void write_summary_test(std::ofstream& ofs);
	void write_by_tree_header(std::ofstream& ofs);
	void write_by_tree(std::ofstream& ofs, int iTree);
	void write_by_thres_header(std::ofstream& ofs);
	void write_by_thres(std::ofstream& ofs, int iTree);

private:
	int cutrow_;
	std::string sprd_;
	double cost_;
	double cutmin_;
	double cutmax_;
	double evQuantile_;
	std::vector<double> vthres_;
	boost::mutex private_mutex_;
	std::map<int, AnaStatDay> mIdateStat_;

	void stat_large_pred(std::vector<float>& target, std::vector<float>& pred, std::vector<float>& cost, double& ev, double& of, double& malpred);
	void stat_sumMev(std::vector<float>& target, std::vector<float>& pred, std::vector<float>& cost, double& mev, double& mbias, int& ntrds, double thres = 0.);
	const MevObject& get_mevObject(int idate, double thres);
	void print_sumMEV(std::ofstream& ofs, int iThres);
};

#endif
