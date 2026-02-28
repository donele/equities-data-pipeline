#ifndef __modelDef__
#define __modelDef__
#include <MUtil.h>
#include <string>
#include <vector>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

namespace hff {
	struct CLASS_DECLSPEC IndexFilters {
		IndexFilters(){}
		IndexFilters(std::string model_, bool use_etf_filter = false);
		void addHorizon(int horiz, int lag = 0);

		std::string model;
		bool use_etf_filter;
		std::vector<IndexFilter> filters;
	};

	FUNC_DECLSPEC std::vector<std::string> markets(std::string model);
	FUNC_DECLSPEC int minDataOK(std::string model);
};

#endif
