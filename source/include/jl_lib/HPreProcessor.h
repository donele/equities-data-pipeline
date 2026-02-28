#ifndef __HPreprocessor__
#define __HPreprocessor__
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <set>

#ifdef _WIN32
#define CLASS_DECLSPEC __declspec(dllexport)
#define FUNC_DECLSPEC __declspec(dllexport)
#else
#define CLASS_DECLSPEC
#define FUNC_DECLSPEC
#endif

class CLASS_DECLSPEC HPreprocessor {
public:
	HPreprocessor(std::istream& is, std::vector<std::string> lines);
	std::istringstream& get_is();

private:
	std::vector<std::string> lines_;
	std::string lines_flattened_;
	std::istringstream iss_;

	std::set<std::string> keywords_;
	std::map<std::string, std::vector<std::string> > mv_;

	bool needs_processing();
	void preprocess();
	std::string substitute(std::string input, std::string token, std::string replacement);
	std::string substitute(std::string input);
	std::string substitute(std::string input, std::map<std::string, std::vector<std::string> >& m);
	bool end_of_block(std::vector<std::string>& lines);
	void append(std::string& output, std::string word);

	void process_set(std::string line);
	void process_for(std::vector<std::string>& lines);
	void process_foreach(std::vector<std::string>& lines);
	void process_call(std::string line);
};

#endif
