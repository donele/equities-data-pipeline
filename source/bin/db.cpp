#include <jl_lib/mto.h>
#include <jl_lib/jlutil.h>
#include <jl_lib/GODBC.h>
#include <string>
using namespace std;

void exit_usage()
{
	cout << "Usage: db -d <dbname> -q \"<query>\" -f <field-separator>\n";
	cout << "Usage: db -d <dbname> -t <tablename>\n";
	exit(1);
}

void print(vector<vector<string> >& vv, string sep)
{
	for( vector<vector<string> >::iterator it = vv.begin(); it != vv.end(); ++it )
	{
		for(vector<string>::iterator it2 = it->begin(); it2 != it->end(); ++it2 )
		{
			if( it2 == it->begin() )
				cout << trim(*it2);
			else
				cout << sep << trim(*it2);
		}
		cout << "\n";
	}
}

int main(int argc, char* argv[])
{
	if( argc < 2 )
		exit_usage();

	// Process today if there is no argument.
	multimap<string, string> amm = get_amm(argc, argv);
	typedef multimap<string, string>::iterator mmit;

	string db = "";
	if( amm.count("d") )
		db = amm.find("d")->second;

	string table = "";
	if( amm.count("t") )
		table = amm.find("t")->second;

	string sep = ",";
	if( amm.count("f") )
		sep = amm.find("f")->second;

	string query = "";
	if( amm.count("q") )
	{
		pair<mmit, mmit> q = amm.equal_range("q");
		if( q.first != amm.end() )
		{
			for( mmit mi = q.first; mi != q.second; ++mi )
			{
				string part = mi->second;
				if( !part.empty() )
				{
					query += " " + part;
				}
			}
		}
	}
	else if( amm.count("f") )
	{
		string filename = amm.find("f")->second;
		ifstream ifs(filename.c_str());
		if( ifs.is_open() )
		{
			string piece = "";
			while( ifs >> piece )
			{
				query += " " + piece;
			}
		}
	}

	if( !db.empty() && !query.empty() )
	{
		vector<vector<string> > vv;
		GODBC::Instance()->read(db, query, vv);
		print(vv, sep);
	}
	else if( !db.empty() && !table.empty() )
	{
		vector<vector<string> > vv;
		string query = "select column_name from information_schema.columns where table_name = '" + table + "'";
		GODBC::Instance()->read(db, query, vv);
		print(vv, sep);
	}
	return 0;
}
