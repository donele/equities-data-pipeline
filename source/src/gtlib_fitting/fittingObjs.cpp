#include <gtlib_fitting/fittingObjs.h>
#include <gtlib_fitting/DecisionTree.h>
#include <string>
#include <boost/format.hpp>
using namespace std;

namespace gtlib {

	void DTStat::clear()
	{
		acc.clear();
		var = -1;
		cut = -max_double_;
		leftMax = 0;
		diffmax = -max_double_;
	}

	DTNode::DTNode()
		:indnum(-1),
		var(-1),
		cut(0.),
		mu(0.),
		deviance(0.),
		tstat(0.),
		level(0),
		left(nullptr),
		right(nullptr),
		parent(nullptr),
		y0(0.),
		y1(0.),
		y2(0.),
		tmpXold(0.),
		leftMax(0),
		rpartNodeNum(0)
	{}
	DTNode::DTNode(double mu_, double deviance_, int indnum_, int var_, double cut_)
		:indnum(indnum_),
		var(var_),
		cut(cut_),
		mu(mu_),
		deviance(deviance_),
		tstat(0.),
		level(0),
		left(nullptr),
		right(nullptr),
		parent(nullptr),
		y0(0.),
		y1(0.),
		y2(0.),
		tmpXold(0.),
		leftMax(0),
		rpartNodeNum(0)
	{}
	DTNode::DTNode(int rpartNodeNum_, int level_, std::shared_ptr<DTNode> parent_)
		:indnum(-1),
		var(-1),
		cut(0.),
		mu(0.),
		deviance(0.),
		tstat(0.),
		level(level_),
		left(nullptr),
		right(nullptr),
		parent(parent_),
		y0(0.),
		y1(0.),
		y2(0.),
		tmpXold(0.),
		leftMax(0),
		rpartNodeNum(rpartNodeNum_)
	{}

} // N.S. gtlib
