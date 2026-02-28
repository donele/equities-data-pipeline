#include <MSignal/MSampleFilterNews.h>
#include <MFitting.h>
#include <MFramework.h>
#include <map>
#include <string>
#include <boost/filesystem.hpp>
using namespace hff;
using namespace std;
using namespace fitPath;

MSampleFilterNews::MSampleFilterNews(string moduleName, multimap<string, string>& conf)
:MModuleBase(moduleName),
debug_(false),
fitDesc_("reg")
{
	if( conf.count("debug") )
		debug_ = conf.find("debug")->second == "true";
	if( conf.count("modelBase") )
		modelBase_ = trim(conf.find("modelBase")->second);
	if( conf.count("modelOut") )
		modelOut_ = trim(conf.find("modelOut")->second);
	if( conf.count("fitDesc") )
		fitDesc_ = conf.find("fitDesc")->second;
	if( conf.count("sigType") )
		sigType_ = conf.find("sigType")->second;
}

MSampleFilterNews::~MSampleFilterNews()
{}

void MSampleFilterNews::beginJob()
{
}

void MSampleFilterNews::beginDay()
{
	int idate = MEnv::Instance()->idate;
	string model = MEnv::Instance()->model;

	map<string, map<int, vector<float> > > mBase;
	hff::SignalHeader shBase;
	map<string, map<int, string> > mTxtBase;

	read_data(idate, modelBase_, shBase, mBase, mTxtBase);
	write_data(idate, model, shBase/*, shAdd*/, mBase/*, mAdd*/, mTxtBase);
}

void MSampleFilterNews::endDay()
{
}

void MSampleFilterNews::endJob()
{
}

void MSampleFilterNews::read_data(int idate, string model, hff::SignalHeader& sh,
							 map<string, map<int, vector<float> > >& m, map<string, map<int, string> >& mTxt)
{
	string path = get_sig_path(model, idate, sigType_, fitDesc_);
	ifstream ifs(path.c_str(), ios::binary);

	string pathTxt = get_sigTxt_path(model, idate, sigType_, fitDesc_);
	ifstream ifsTxt(pathTxt.c_str());

	if( ifs.is_open() && ifsTxt.is_open() )
	{
		cout << "Reading " << path << endl;

		// Read the headers.
		ifs >> sh;
		string line;
		getline(ifsTxt, line);

		hff::Signal aSignal(sh.ncols);
		int nrow_day = 0;

		for( int r = 0; r < sh.nrows && ifs.rdstate() == 0; ++r )
		{
			ifs >> aSignal; // Read bin.
			getline(ifsTxt, line); // Read txt.

			vector<string> sl = split(line, '\t');
			string uid = trim(sl[0]);
			string ticker = trim(sl[1]);
			int timeIdx = (sl.size() > 2) ? 2 : 1;
			int time = ceil(atof(sl[timeIdx].c_str()) * 1000. - 0.5);

			if( uid != "uid" && time > 0 )
			{
				m[ticker][time] = aSignal.v;
				mTxt[ticker][time] = line;
			}
		}
		cout << idate << " " << nrow_day << endl;
	}
	else
		cout << path << " is not open." << endl;
}

void MSampleFilterNews::write_data(int idate, string model, hff::SignalHeader& shBase/*, hff::SignalHeader& shAdd*/,
							  map<string, map<int, vector<float> > >& mBase/*, map<string, map<int, vector<float> > >& mAdd*/,
							  map<string, map<int, string> >& mTxt)
{
	const LinearModel& linMod = MEnv::Instance()->linearModel;
	string path = get_sig_path(model, idate, sigType_, fitDesc_);
	string pathTxt = get_sigTxt_path(model, idate, sigType_, fitDesc_);

	ofstream ofs( path.c_str(), ios::out | ios::binary );
	ofstream ofsTxt( pathTxt.c_str(), ios::out );

	if( ofs.is_open() && ofsTxt.is_open() )
	{
		// Prepare to read the news.
		TickAccess<QuoteInfo> ta(xpf("\\\\smrc-nas09\\gf1\\tickC\\us\\news"));

		// Header for txt file.
		ofsTxt.precision(6);
		if( sigType_ == "om" )
			ofsTxt << "uid\tticker\ttime\n";
		else if( sigType_ == "tm" )
			ofsTxt << "uid\tticker\ttime\tbsize\tbid\task\tasize\n";

		// Header for bin file.
		// nrows.
		int nrows = shBase.nrows;
		ofs.write((char*)&(nrows), sizeof(int));

		// ncols.
		int ncols = shBase.labels.size()/* + shAdd.labels.size()*/;
		ofs.write((char*)&(ncols), sizeof(int));

		// labels.
		string labels;
		for( vector<string>::iterator it = shBase.labels.begin(); it != shBase.labels.end(); ++it )
		{
			if( it == shBase.labels.begin() )
				labels += *it;
			else
				labels += (string)"," + *it;
		}
		long long int labels_len = labels.size() + 1; // 8 bytes on 32 and 64 bit OS for MSDN only; does not include terminating zero so add 1 
		ofs.write((char*)&labels_len, sizeof(labels_len));
		ofs.write(labels.c_str(), labels_len);

		// Contents.
		const vector<QuoteInfo>* news = 0;
		string last_ticker;
		bool earnings_news_overnight = false;
		for( map<string, map<int, vector<float> > >::iterator itu = mBase.begin(); itu != mBase.end(); ++itu )
		{
			string ticker = itu->first;
			if( last_ticker != ticker )
			{
				// Read news.
				TickSeries<QuoteInfo> ts(200000, 1.2);
				ta.GetTickSeries(ticker, idate, &ts);
				int n = ts.NTicks();
				vector<QuoteInfo> vnews;
				vnews.reserve(n);
				ts.StartRead();
				QuoteInfo object;
				for( int i = 0; i < n; ++i )
				{
					ts.Read(&object);
					vnews.push_back(object);
				}

				earnings_news_overnight = false;
				if( !vnews.empty() )
				{
					for( vector<QuoteInfo>::iterator itw = vnews.begin(); itw != vnews.end(); ++itw )
					{
						int rel = itw->bidEx;
						int ens = itw->askEx;
						int css = itw->bidSize;
						int cat = itw->bidSize;
						int grp = newsCatRP_.i2iGroup(cat);
						int news_msecs = itw->msecs;
						if( news_msecs <= linMod.openMsecs && rel == 100 && ens == 100 && (grp == 8 || grp == 22) )
						{
							earnings_news_overnight = true;
							break;
						}
						else if( news_msecs > linMod.openMsecs )
							break;
					}
				}
			}

			if( earnings_news_overnight )
			{
				map<string, map<int, string> >::iterator itTxt = mTxt.find(ticker);
				for( map<int, vector<float> >::iterator itt = itu->second.begin(); itt != itu->second.end(); ++itt )
				{
					int time = itt->first;

					bool pass = earnings_news_overnight && time <= 600000; // 10 minutes.
					if( pass )
					{
						// Base.
						vector<float>& v = itt->second;
						ofs.write((char*)(&(v[0])), shBase.ncols * sizeof(float));

						string txtLine = itTxt->second[time];
						ofsTxt << txtLine << "\n";
					}
				}
			}
		}
	}
}
