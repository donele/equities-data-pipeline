#ifndef __stat_util__
#define __stat_util__
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

FUNC_DECLSPEC float mean(std::vector<float>& v);
FUNC_DECLSPEC double mean(std::vector<double>& v);
FUNC_DECLSPEC float variance(std::vector<float>& v);
FUNC_DECLSPEC double variance(std::vector<double>& v);
FUNC_DECLSPEC float stdev(std::vector<float>& v);
FUNC_DECLSPEC double stdev(std::vector<double>& v);
FUNC_DECLSPEC float corr(std::vector<float>& v1, std::vector<float>& v2);
FUNC_DECLSPEC double corr(std::vector<double>& v1, std::vector<double>& v2);

FUNC_DECLSPEC double sqr(double x);

#endif
