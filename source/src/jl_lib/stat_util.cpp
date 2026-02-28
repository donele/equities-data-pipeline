#include <jl_lib/stat_util.h>
#include <math.h>
#include <algorithm>
#include <numeric>
using namespace std;

float mean(vector<float>& v)
{
	float ret = 0.;
	if( !v.empty() )
	{
		vector<double> w(v.begin(), v.end());
		ret = mean(w);
	}
	return ret;
}

double mean(vector<double>& v)
{
	float ret = 0.;
	if( !v.empty() )
		ret = accumulate(v.begin(), v.end(), 0.) / v.size();
	return ret;
}

float variance(vector<float>& v)
{
	float ret = 0.;
	if( !v.empty() )
	{
		vector<double> v2(v.begin(), v.end());

		vector<double> w(v.size());
		transform(v2.begin(), v2.end(), w.begin(), sqr);
		double mean2 = mean(w);
		double mean0 = mean(v2);
		ret = mean2 - mean0 * mean0;
	}
	return ret;
}

double variance(vector<double>& v)
{
	double ret = 0.;
	if( !v.empty() )
	{
		vector<double> w(v.size());
		transform(v.begin(), v.end(), w.begin(), sqr);
		double mean2 = mean(w);
		double mean0 = mean(v);
		ret = mean2 - mean0 * mean0;
	}
	return ret;
}

float stdev(vector<float>& v)
{
	double var = variance(v);
	return sqrt(var);
}

double stdev(vector<double>& v)
{
	double var = variance(v);
	return sqrt(var);
}

float corr(vector<float>& v1, vector<float>& v2)
{
	float ret = 0.;
	int size1 = v1.size();
	int size2 = v2.size();
	if( size1 > 0 && size1 == size2 )
	{
		// Mean of the product.
		double sumProd = 0.;
		vector<float>::iterator itv1 = v1.begin();
		vector<float>::iterator itv2 = v2.begin();
		vector<float>::iterator itv1End = v1.end();
		for( ; itv1 != itv1End; ++itv1, ++itv2 )
			sumProd += *itv1 * *itv2;
		double meanProd = sumProd / size1;

		// stdev of v1 and v2.
		double stdev1 = stdev(v1);
		double stdev2 = stdev(v2);

		if( stdev1 > 0 && stdev2 > 0 )
		{
			double mean1 = mean(v1);
			double mean2 = mean(v2);
			ret = (meanProd - mean1 * mean2) / (stdev1 * stdev2);
		}
	}
	return ret;
}

double corr(vector<double>& v1, vector<double>& v2)
{
	float ret = 0.;
	int size1 = v1.size();
	int size2 = v2.size();
	if( size1 > 0 && size1 == size2 )
	{
		// Mean of the product.
		double sumProd = 0.;
		vector<double>::iterator itv1 = v1.begin();
		vector<double>::iterator itv2 = v2.begin();
		vector<double>::iterator itv1End = v1.end();
		for( ; itv1 != itv1End; ++itv1, ++itv2 )
			sumProd += *itv1 * *itv2;
		double meanProd = sumProd / size1;

		// stdev of v1 and v2.
		double stdev1 = stdev(v1);
		double stdev2 = stdev(v2);

		if( stdev1 > 0 && stdev2 > 0 )
		{
			double mean1 = mean(v1);
			double mean2 = mean(v2);
			ret = (meanProd - mean1 * mean2) / (stdev1 * stdev2);
		}
	}
	return ret;
}

double sqr(double x)
{
	return x * x;
}
