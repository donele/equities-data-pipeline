#include <gtlib_fitting/DecisionTreeRegression.h>
#include <list>
#include <thread>
using namespace std;

namespace gtlib {

	DecisionTreeRegression::DecisionTreeRegression(DecisionTreeParam decisionTreeParam, FitData* pFitData)
		:DecisionTree(decisionTreeParam, pFitData)
	{
	}

	DecisionTreeRegression::DecisionTreeRegression(vector<string>::iterator& itFrom, vector<string>::iterator itTo)
	{
		vector<vector<string>> lines;
		for( auto it = itFrom; it != itTo; ++it )
		{
			vector<string> sl = split(*it);
			if( sl.size() < 2 )
				sl = split(*it, '\t');
			if( !sl.empty() )
				lines.push_back(sl);
		}
		int cnt = 0;
		pRoot_ = make_node(lines, cnt);
	}

	shared_ptr<DTNode> DecisionTreeRegression::make_node(const vector<vector<string>>& lines, int& cnt)
	{
		const vector<string>& thisLine = lines[cnt++];
		double mu = atof(thisLine[5].c_str());
		double deviance = atof(thisLine[6].c_str());
		int indnum = atoi(thisLine[4].c_str());
		int var = atof(thisLine[2].c_str());
		double cut = atof(thisLine[3].c_str());

		shared_ptr<DTNode> pnode = make_shared<DTNode>(mu, deviance, indnum, var, cut);
		if( pnode->var > -1 ) // not terminal.
		{
			pnode->left = make_node(lines, cnt);
			pnode->right = make_node(lines, cnt);
		}

		return pnode;
	}

	void DecisionTreeRegression::fit()
	{
		viNode_.resize(nSamplePoints_, 0);
		vAcc_.resize(maxNodes_);
		vvStat_.resize(nInputFields_);

		for( int i = 0; i < nInputFields_; ++i )
			vvStat_[i].resize(maxNodes_);

		//pRoot_ = new DTNode();
		pRoot_ = make_shared<DTNode>();
		nodes_[0] = pRoot_;
		int start = 0;
		int end = 1;
		for( int il = 0; il < maxTreeLevels_; ++il )
		{
			fit_node_stat(start, end);
			fit_node_cut(start, end);
			if( !fit_node_create(start, end) )
				break;
		}

		// if end > start, compute stats on any nodes which would have been non-terminal
		fit_node_stat(start, end);
	}

	void DecisionTreeRegression::fit_node_stat(const int start, const int end)
	{
		// Initialize vAcc.
		for( int in = start; in < end; ++in )
			vAcc_[in].clear();

		// Update vAcc.
		for( int ic = 0; ic < nSamplePoints_; ++ic )
		{
			int iNode = viNode_[ic]; // The data belong to which node.
			if( start <= iNode && iNode < end )
			{
				double target = pFitData_->target(ic);
				Acc& acc = vAcc_[iNode];
				acc.add(target);
			}
		}

		// Update mu, deviance, and tstat of the nodes.
		for( int in = start; in < end; ++in )
		{
			shared_ptr<DTNode> node = nodes_[in];
			const Acc& acc = vAcc_[in];

			node->indnum = acc.n;
			if( acc.n >= 2 )
			{
				node->mu = acc.mean();
				double var = acc.var();
				node->deviance = var * acc.n; // deviance = nPts * variance is minimized.
				node->tstat = (var > 0.) ? acc.sum / sqrt(var) : 0.;
			}
			else
			{
				node->mu = 0.;
				node->deviance = 0.;
				node->tstat = 0.;
			}
		}
	}

	void DecisionTreeRegression::fit_node_cut(const int start, const int end)
	{
		// Loop inputs. (to be multithreaded.)
		if( 0 )
		{
			for( int ir = 0; ir < nInputFields_; ++ir )
				fit_node_cut_input(ir, start, end);
		}
		else // multi thread. (test result 35 -> 10)
		{
			vector<thread> vt;
			for( int ir = 0; ir < nInputFields_; ++ir )
				vt.push_back(thread(&DecisionTreeRegression::fit_node_cut_input, this, ir, start, end));
			for( auto& t : vt )
				t.join();
		}

		// Loop nodes and find the input with max(diffmax).
		if( 0 )
		{
			for( int in = start; in < end; ++in )
				fit_node_cut_recombine(in, start, end);
		}
		else // multi thread. (test result 10 -> 10)
		{
			vector<thread> vt;
			for( int in = start; in < end; ++in )
				vt.push_back(thread(&DecisionTreeRegression::fit_node_cut_recombine, this, in, start, end));
			for( auto& t : vt )
				t.join();
		}
	}

	void DecisionTreeRegression::fit_node_cut_input(int ir, const int start, const int end)
	{
		// Initialize vvStat.
		for( int in = start; in < end; ++in )
			vvStat_[ir][in].clear();

		// Loop sample points.
		vector<int>& vIndx = sortedIndex_[ir];
		for( int ic = 0; ic < nSamplePoints_; ++ic )
		{
			int cIndx = vIndx[ic];
			int iNode = viNode_[cIndx];
			if( iNode < start )
				continue;

			DTStat& stat = vvStat_[ir][iNode];
			const Acc& tot = vAcc_[iNode];

			//tmpY is the target corresponding to the input tmpX below
			double tmpX = pFitData_->input(ir, cIndx);
			double tmpY = pFitData_->target(cIndx);

			//If there is a genuine change in the ordered input data, compute TnodeCutFn used to make cutting decision
			double diff = -max_double_;
			if( ic == 0 || tmpX > stat.tmpXold )
				diff = TnodeCutFn(stat.acc, tot, minPtsNode_, 1);
			stat.tmpXold = tmpX;

			//update count y0, sum y1 and sumsqures y2 AFTER computing diff (the sum of the deviances of the 2 nodes if variable "j" is cut at < tmpX 
			stat.acc.add(tmpY);

			//TnodeCutFn has returned a new optimal value, so store tnode->cut and tnode->var
			if( diff > stat.diffmax )
			{
				//z->leftMax=(long) z->y0 -1 ;	//doesn't work because of ties
				stat.leftMax = stat.acc.n - 1;
				stat.diffmax = diff;
				stat.cut = stat.tmpXold;
				stat.var = ir;
			}
		}
	}

	void DecisionTreeRegression::fit_node_cut_recombine(int in, const int start, const int end)
	{
		int indx = -1;
		double diffmax = -max_double_;
		for( int ir = 0; ir < nInputFields_; ++ir )
		{
			const DTStat& stat = vvStat_[ir][in];
			if( stat.diffmax > diffmax )
			{
				indx = ir;
				diffmax = stat.diffmax;
			}
		}

		if( indx >= 0 )
		{
			const DTStat& stat = vvStat_[indx][in];
			shared_ptr<DTNode> z = nodes_[in];
			z->leftMax = stat.leftMax;
			z->diffmax = stat.diffmax;
			z->cut = stat.cut;
			z->var = stat.var;
		}
	}

	double DecisionTreeRegression::TnodeCutFn(const Acc& acc, const Acc& tot, int cutpts, int weirdFactor)
	{
		/*
		   See Hastie et. al. "Elements of Statitical Learning p 270 and
		   Chambers & Hastie. "Statistical models in S" p 414
		   */

		if(acc.n < cutpts / weirdFactor || acc.n > tot.n - cutpts / weirdFactor )
			return(-max_double_);

		double left_var = acc.sum2 - (acc.sum * acc.sum / acc.n);
		double right_var = (tot.sum2 - acc.sum2) - ((tot.sum - acc.sum) * (tot.sum - acc.sum) / (tot.n - acc.n));

		return(-left_var - right_var);
	}
	bool DecisionTreeRegression::fit_node_create(int& start, int& end)
	{
		int newNodes = 0;
		for( int in = start; in < end; ++in )
		{
			shared_ptr<DTNode> z = nodes_[in];
			if( z->leftMax >= minPtsNode_ && z->leftMax <= z->indnum - minPtsNode_ && end + newNodes < maxNodes_ )
			{
				int newLevel = z->level + 1;

				int left_rpartNodeNum = end + newNodes++;
				z->left = make_shared<DTNode>(left_rpartNodeNum, newLevel, z);
				nodes_[left_rpartNodeNum] = z->left;

				int right_rpartNodeNum = end + newNodes++;
				z->right = make_shared<DTNode>(right_rpartNodeNum, newLevel, z);
				nodes_[right_rpartNodeNum] = z->right;
			}
		}

		//Update data->rPartWhich used to identify which node a data point belongs to.
		for( int ic = 0; ic < nSamplePoints_; ++ic )
		{
			int which = viNode_[ic];
			shared_ptr<DTNode> z = nodes_[which];
			if( z->left == NULL ) // terminal node.
				continue;

			double tmpX = pFitData_->input(z->var, ic);
			if( tmpX < z->cut )
				viNode_[ic] = z->left->rpartNodeNum;
			else
				viNode_[ic] = z->right->rpartNodeNum;
		}

		start = end;
		end += newNodes;
		if( newNodes == 0 || end >= maxNodes_ )
			return false;
		return true;
	}

	// pred

	double DecisionTreeRegression::pred(int iSample)
	{
		//vector<float> input(iSample, 0.);
		//for( int ir = 0; ir < nInputFields_; ++ir )
			//input[ir] = pFitData_->input(ir, iSample);
		vector<float> input = pFitData_->input(iSample);
		return pred(input);
	}

	double DecisionTreeRegression::pred(const vector<float>& input)
	{
		return traverse_mu(pRoot_, input);
	}

	double DecisionTreeRegression::traverse_mu(shared_ptr<DTNode> pnode, const vector<float>& input)
	{
		if( pnode->left != nullptr )
		{
			if( input[pnode->var] < pnode->cut )
				return traverse_mu(pnode->left, input);
			else
				return traverse_mu(pnode->right, input);
		}
		return pnode->mu;
	}

	// get_deviance()

	double DecisionTreeRegression::get_deviance()
	{
		double sumDeviance = 0.;
		int npts = 0;
		traverse_deviance(pRoot_, sumDeviance, npts);

		double avgDeviance = 0.;
		if( npts > 0 )
			avgDeviance = sqrt(sumDeviance / npts);
		return avgDeviance;
	}

	void DecisionTreeRegression::traverse_deviance(shared_ptr<DTNode> pnode, double& sumDeviance, int& npts)
	{
		if( pnode->left == nullptr || pnode->right == nullptr ) // terminal.
		{
			sumDeviance += pnode->deviance;
			npts += pnode->indnum;
		}
		else
		{
			traverse_deviance(pnode->left, sumDeviance, npts);
			traverse_deviance(pnode->right, sumDeviance, npts);
		}
	}

	// deviance_improvement()

	void DecisionTreeRegression::deviance_improvement(vector<double>& stats)
	{
		traverse_improvement(pRoot_, stats);
	}

	void DecisionTreeRegression::traverse_improvement(shared_ptr<DTNode> pnode, vector<double>& stats)
	{
		if( pnode != nullptr && pnode->left != nullptr && pnode->right != nullptr )
		{
			double z = pnode->deviance - pnode->left->deviance - pnode->right->deviance;
			stats[pnode->var] += z;
			traverse_improvement(pnode->left, stats);
			traverse_improvement(pnode->right, stats);
		}
	}

	void DecisionTreeRegression::writeModel(string path, int udate)
	{
	}

} // N.S. gtlib
