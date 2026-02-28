#include <gtlib_fitting/DecisionTree.h>
#include <jl_lib/sort_util.h>
#include <thread>
using namespace std;

namespace gtlib {

	DecisionTree::DecisionTree()
	{
	}

	DecisionTree::DecisionTree(DecisionTreeParam decisionTreeParam, FitData* pFitData)
		:Fitter(pFitData),
		pRoot_(nullptr),
		maxNodes_(decisionTreeParam.maxLeafNodes * 2 - 1),
		minPtsNode_(decisionTreeParam.minPtsNode),
		maxTreeLevels_(decisionTreeParam.maxTreeLevels)
	{
		sortedIndex_ = vector<vector<int>>(nInputFields_, vector<int>(nSamplePoints_, 0));
		vector<thread> vThread;
		int nThreadMax = nInputFields_;
		for( int iThread = 0; iThread < nThreadMax; ++iThread )
			vThread.push_back(thread(&DecisionTree::sortInput, this, iThread, nThreadMax));
		for( auto& t : vThread )
			t.join();
	}

	DecisionTree::~DecisionTree()
	{
	}

	void DecisionTree::dump(ofstream& ofs, int iTree, double weight)
	{
		dump_node(ofs, pRoot_, iTree, weight);
	}

	void DecisionTree::dump_node(ofstream& ofs, shared_ptr<DTNode> z, int iTree, double weight)
	{
		int var = -1;
		double cut = 0.;
		if( z != 0 )
		{
			if( z->left != 0 ) // not a terminal node.
			{
				var = z->var;
				cut = z->cut;
			}
			char buf[1000];
			sprintf(buf, "%4d %7.4f %3d %12.6f %10d %10.5f %15.4f\n", iTree, weight, var, cut, z->indnum, z->mu, z->deviance);
			ofs << buf;
			dump_node(ofs, z->left, iTree, weight);
			dump_node(ofs, z->right, iTree, weight);
		}
	}

	void DecisionTree::sortInput(int iThread, int nThreadMax)
	{
		int nJobEachThread = ceil((double)nInputFields_ / nThreadMax);
		int offset1 = iThread * nJobEachThread;
		if( offset1 < nInputFields_ )
		{
			int offset2 = (iThread + 1) * nJobEachThread;
			if( offset2 > nInputFields_ || iThread == nThreadMax - 1 )
				offset2 = nInputFields_;

			if( offset2 > offset1 )
			{
				for( int i = offset1; i < offset2; ++i )
					gsl_heapsort_index<int, float>(sortedIndex_[i], pFitData_->input(i));
			}
		}
	}

} // N.S. gtlib
