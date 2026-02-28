#include <jl_lib/HPreProcessor.h>
#include <string>
//#include <jl_lib.h>
#include <jl_lib/jlutil.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <boost/algorithm/string.hpp>
using namespace std;

HPreprocessor::HPreprocessor(istream& is, vector<string> lines)
{
	keywords_.insert("set");
	keywords_.insert("for");
	keywords_.insert("foreach");
	keywords_.insert("call");

	if( 1 )
	{
		if( !lines.empty() )
		{
			for(vector<string>::iterator it = lines.begin(); it != lines.end(); ++it )
			{
				string line = *it;
				if( !line.empty() )
					lines_.push_back(line);
			}
		}

		string line;
		while( !is.eof() )
		{
			getline(is, line);
			boost::trim(line);
			lines_.push_back(line);
		}

		while( needs_processing() )
			preprocess();
	}
}

bool HPreprocessor::needs_processing()
{
	for( vector<string>::iterator it = lines_.begin(); it != lines_.end(); ++it )
	{
		string line = *it;
		vector<string> sl = split(line);
		if( !sl.empty() && keywords_.count(sl[0]) )
			return true;
	}
	return false;
}

void HPreprocessor::preprocess()
{
	vector<string> lines_copied = lines_;
	lines_.clear();

	for( vector<string>::iterator it = lines_copied.begin(); it != lines_copied.end(); ++it )
	{
		string line = *it;
		vector<string> sl = split(line);
		int sl_size = sl.size();
		if( sl_size > 0 )
		{
			if( sl[0] == "set" )
				process_set(line);
			else if( sl[0] == "for" )
			{
				vector<string> block;
				for( ; it != lines_copied.end(); ++it )
				{
					block.push_back(*it);
					if( end_of_block(block) )
						break;
				}

				process_for(block);
			}
			else if( sl[0] == "foreach" )
			{
				vector<string> block;
				for( ; it != lines_copied.end(); ++it )
				{
					block.push_back(*it);
					if( end_of_block(block) )
						break;
				}

				process_foreach(block);
			}
			else if( sl[0] == "call" )
			{
				process_call(line);
			}
			else if( line.find("$") != string::npos )
				lines_.push_back(substitute(line));
			else
				lines_.push_back(line);
		}
	}
	return;
}

bool HPreprocessor::end_of_block(vector<string>& lines)
{
	int cntAll = 0;
	int cntLeft = 0;
	int cntRight = 0;
	int trailing = 0;
	for( vector<string>::iterator it = lines.begin(); it != lines.end(); ++it )
	{
		int N = (*it).size();
		for( int i=0; i<N; ++i )
		{
			char c = (*it)[i];
			if( c == '{' )
			{
				++cntAll;
				++cntLeft;
			}
			else if( c == '}' )
			{
				++cntAll;
				++cntRight;
				trailing = 0;
			}
			else if( c == ' ' || c == '\t' )
				++trailing;
		}
	}

	if( cntAll > 1 && cntLeft > 0 && cntRight > 0 )
	{
		if( cntLeft == cntRight && trailing == 0 )
			return true;
		else if( cntLeft < cntRight )
		{
			cerr << "HPreprocessor: Brackets do not match.\n";
			exit(3);
		}
		else if( cntLeft == cntRight && trailing > 0 )
		{
			cerr << "HPreprocessor: Trailing characters.\n";
			exit(3);
		}
	}
	return false;
}

istringstream& HPreprocessor::get_is()
{
	lines_flattened_.clear();
	for( vector<string>::iterator it = lines_.begin(); it != lines_.end(); ++it )
	{
		string line = *it;
		lines_flattened_ += line + "\n";
	}
	iss_.str(lines_flattened_);
	return iss_;
}

void HPreprocessor::process_set(string line)
{
	vector<string> sl = split(line);
	int sl_size = sl.size();
	if( sl_size >= 2 )
	{
		string name = sl[1];
		if( sl_size == 2 )
			mv_[name] = vector<string>(0);
		else if( sl_size > 2 )
		{
			vector<string> val;
			for( int i = 2; i < sl_size; ++i )
			{
				string substituted = substitute(sl[i]);
				vector<string> temp_val = split(substituted);
				for( vector<string>::iterator it = temp_val.begin(); it != temp_val.end(); ++it )
					val.push_back(*it);
			}
			mv_[name] = val;
		}
	}
	return;
}

void HPreprocessor::process_for(vector<string>& lines)
{
	return;
}

void HPreprocessor::process_foreach(vector<string>& lines)
{
	vector<string> sl = split(lines[0]);
	int sl_size = sl.size();
	if( sl_size < 3 )
	{
		cerr << "HPreprocessor: Unknown parsing error.\n";
		exit(3);
	}

	string token = sl[1];
	string temp_list = substitute(sl[2]);
	vector<string> list = split(temp_list);

	vector<string> body;
	int nLines = lines.size();
	for( int i=1; i<nLines - 1; ++i )
		body.push_back(lines[i]);

	for( vector<string>::iterator itl = list.begin(); itl != list.end(); ++itl )
	{
		string replacement = *itl;
		for( vector<string>::iterator itb = body.begin(); itb != body.end(); ++itb )
		{
			string line2;
			string line = *itb;
			vector<string> sl = split(line);
			for( vector<string>::iterator itw = sl.begin(); itw != sl.end(); ++itw )
			{
				string word = *itw;
				string substituted = substitute(word, token, replacement);
				append(line2, substituted);
			}
			lines_.push_back(line2);
		}
	}

	return;
}

void HPreprocessor::process_call(string line)
{
	vector<string> sl = split(line);
	int sl_size = sl.size();
	if( sl_size == 2 )
	{
		string temp_filename = xpf(sl[1]);
		string filename = substitute(temp_filename);
		ifstream ifs(filename.c_str());
		if( ifs.is_open() )
		{
			string input;
			while( getline(ifs, input) )
			{
				boost::trim(input);
				if( input.find("$") != string::npos )
					lines_.push_back(substitute(input));
				else
					lines_.push_back(input);
			}
		}
	}
	return;
}

string HPreprocessor::substitute(string input, string token, string replacement)
{
	map<string, vector<string> > m;
	m[token] = vector<string>(1, replacement);
	string ret = substitute(input, m);
	return ret;
}

string HPreprocessor::substitute(string input)
{
	string ret = substitute(input, mv_);
	return ret;
}

string HPreprocessor::substitute(string input, map<string, vector<string> >& m)
{
	if( input.find('$') != string::npos )
	{
		string temp_output;

		// Match the whole.
		bool whole_match = false;
		if( input[0] == '$' )
		{
			int input_size = input.size();
			string key = "";
			if( input[1] == '(' && input[input_size - 1] == ')' )
				key = input.substr(2, input_size - 3);
			else
				key = input.substr(1, input_size - 1);
			if( m.count(key) )
			{
				whole_match = true;

				vector<string> val = m[key];
				for( vector<string>::iterator it = val.begin(); it != val.end(); ++it )
					append(temp_output, *it);
			}
		}

		// Partial match.
		if( !whole_match )
		{
			for( int pos = input.find('$'); pos != string::npos; pos = input.find('$', pos + 1) )
			{
				if( input[pos + 1] == '(' )
				{
					int pos_left = pos + 1;
					int pos_right = input.find(')', pos_left);
					if( pos_right != string::npos )
					{
						string key = input.substr(pos_left + 1, pos_right - pos_left - 1);
						if( m.count(key) )
						{
							vector<string> val = m[key];
							for( vector<string>::iterator it = val.begin(); it != val.end(); ++it )
							{
								string str = *it;
								string substituted = input.replace(pos, pos_right - pos + 1, str);
								append(temp_output, substituted);
							}
						}
					}
				}
				else
				{
					int input_size = input.size();
					for( int posTo = pos + 1; posTo < input_size; ++posTo )
					{
						string key = input.substr(pos + 1, posTo - pos);
						if( m.count(key) )
						{
							vector<string> val = m[key];
							for( vector<string>::iterator it = val.begin(); it != val.end(); ++it )
							{
								string str = *it;
								string substituted = input.replace(pos, posTo - pos + 1, str);
								append(temp_output, substituted);
							}
						}
					}
				}
			}
		}

		if( !temp_output.empty() )
		{
			string output;
			vector<string> temp_split = split(temp_output);
			for( vector<string>::iterator it = temp_split.begin(); it != temp_split.end(); ++it )
			{
				string word = *it;
				append(output, substitute(word, m));
			}
			return output;
		}
	}
	return input;
}

void HPreprocessor::append(string& output, string word)
{
	if( output.empty() )
		output = word;
	else
		output += (string)" " + word;
	return;
}
