#include <MFitting/MWriteTree.h>
#include <MFitting.h>
#include <MFitObj.h>
#include <MFramework.h>
#include <map>
#include <string>
#include <boost/filesystem.hpp>
using namespace std;
using namespace fitPath;

MWriteTree::MWriteTree(string moduleName, multimap<string, string>& conf)
:MModuleBase(moduleName),
debug_(false),
write_debug_(true),
one_query_(true),
nTrees_(0),
fitDesc_("reg")
{
	if( conf.count("debug") )
		debug_ = conf.find("debug")->second == "true";
	if( conf.count("writeDebug") )
		write_debug_ = conf.find("writeDebug")->second == "true";
	if( conf.count("oneQuery") )
		one_query_ = conf.find("oneQuery")->second == "true";
	if( conf.count("fitDesc") )
		fitDesc_ = conf.find("fitDesc")->second;
	if( conf.count("nTrees") )
		nTrees_ = atoi(conf.find("nTrees")->second.c_str());

	// Target Names.
	if( conf.count("targetName") )
	{
		pair<mmit, mmit> targetNames = conf.equal_range("targetName");
		for( mmit mi = targetNames.first; mi != targetNames.second; ++mi )
		{
			string targetName = mi->second;
			targetNames_.push_back(targetName);
		}
	}
	nTargets_ = targetNames_.size();

	// Target weights.
	if( conf.count("targetWeight") )
	{
		pair<mmit, mmit> weights = conf.equal_range("targetWeight");
		for( mmit mi = weights.first; mi != weights.second; ++mi )
		{
			double weight = atof(mi->second.c_str());
			targetWeights_.push_back(weight);
		}
	}
	if( nTargets_ == 1 && targetWeights_.empty() )
		targetWeights_.push_back(1.);

	sigType_ = "om";
	if( nTargets_ > 0 && targetNames_[0].size() >= 6 && targetNames_[0].substr(0, 6) == "restar" )
	{
		sigType_ = "om";
		modelNumber_ = marketNumber_ * 10;
		if( fitDesc_ == "reg" )
			tablename_ = "hfTree";
		else if( fitDesc_ == "tevt" )
			tablename_ = "hfTreeTradeEvent";
	}
	else if( nTargets_ > 0 && targetNames_[0].size() >= 3 && targetNames_[0].substr(0, 3) == "tar" )
	{
		sigType_ = "tm";
		modelNumber_ = marketNumber_ * 100;
		tablename_ = "hfPureTreeBoost";
	}

	if( nTargets_ == 1 )
		targetName_ = targetNames_[0];
	else if( nTargets_ > 1 )
	{
		targetName_ = "";
		for( int i = 0; i < nTargets_; ++i )
		{
			char buf[200];
			sprintf(buf, "%s_%.1f", targetNames_[i].c_str(), targetWeights_[i]);
			if( targetName_.empty() )
				targetName_ += buf;
			else
				targetName_ += (string)"_" + buf;
		}
	}
}

MWriteTree::~MWriteTree()
{}

void MWriteTree::beginJob()
{
	cout << moduleName_ << "::beginJob()" << endl;

	string model = MEnv::Instance()->model;
	fitDir_ = get_fit_dir(model, targetName_, fitDesc_);

	const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
	const hff::NonLinearModel& nonLinMod = MEnv::Instance()->nonLinearModel;
	if( nTrees_ <= 0 )
	{
		if( sigType_ == "om" )
			nTrees_ = linMod.nTrees;
		else if( sigType_ == "tm" )
			nTrees_ = nonLinMod.nTrees;
	}
	int udate = MEnv::Instance()->udate;
}

void MWriteTree::beginDay()
{
}

void MWriteTree::endDay()
{
}

void MWriteTree::endJob()
{
	write_trees();
}

void MWriteTree::write_trees()
{
	const hff::LinearModel linMod = MEnv::Instance()->linearModel;
	vector<string> markets = MEnv::Instance()->markets;
	int udate = MEnv::Instance()->udate;

	DTBoost dtBoost(nTrees_);
	dtBoost.setDir(fitDir_, udate);

	string dbname = write_debug_ ? mto::hfdbg(markets[0]) : mto::hf(markets[0]);
	dtBoost.write_trees(dbname, tablename_, linMod.mCode, udate, one_query_);
}
