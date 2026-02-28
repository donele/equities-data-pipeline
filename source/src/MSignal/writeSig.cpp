#include <MSignal/writeSig.h>
using namespace std;
using namespace hff;

namespace writeSig {

	// ---------------------------------------------------------------
	// Headers.
	// ---------------------------------------------------------------

	void write_bmTxt_header(ofstream& bmTxt)
	{
		if( bmTxt.is_open() )
		{
			bmTxt.precision(6);
			bmTxt << "uid" << "\t" << "ticker" << "\t" << "time";

			const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
			int NH = linMod.nHorizon;

			for( int i = 0; i < NH; ++i )
				bmTxt << "\t" << "pred" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);
			for( int i = 0; i < NH; ++i )
				bmTxt << "\t" << "predErr" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);
			for( int i = 0; i < NH; ++i )
				bmTxt << "\t" << "target" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);

			bmTxt << endl;
		}
	}

	void write_omTxt_header(ofstream& omTxt)
	{
		if( omTxt.is_open() )
		{
			omTxt.precision(6);
			omTxt << "uid" << "\t" << "ticker" << "\t" << "time"<<"\t"<<"sprd"<<"\t"<<"logVolu"<<  //4
				"\t" << "logPrice" << "\t"<<"qI"<<"\t"<<"mret60"<<     //7
				"\t" << "TOBoff1" << "\t"<<"mret300"<<"\t"<<"mret300L"<<"\t"<<"TOBqI2" <<  //11
				"\t" << "TOBqI3" << "\t"<<"TOBoff2"<<"\t"<<"BqRat1"<<"\t"<<"BqRat2"<<  //15
				"\t" << "BsRat1" << "\t"<<"BsRat2" <<"\t" <<  "target1" << "\t" << "bmpred" << //19
				"\t" << "exchange" << "\t" << "medVolat" << "\t" << "hilo" <<  //22
				"\t" << "BqI2" << "\t" << "Boff1" << "\t" << "Boff2" <<			//25
				"\t" << "BOffmedVol.01" << "\t" << "BmedSprdqI.5" << "\t" << "BmedSprdqI1" <<		//28	
				"\t" << "BmedSprdqI2" << "\t" << "BmedSprdqI4" <<   //30
				"\t" << "fillImb" << "\t" << "spxPspx" << "\t"  << "spfPspx" << "\t" << "lcPlc" << //34
				"\t" << "spfPlc"  << "\t" << "rusfPspx" << "\t" << "rusfPlc" << //37
				"\t" << "logDolVolu" << "\t" <<"logDolPrice" << 	//39
				"\t" << "mret5" << "\t" << "mret15" << "\t" << "mret30" << //42
				"\t" << "mret120" << "\t"  << "mret600" <<  //44
				"\t" << "hiloQAI" << "\t" << "hiloLag1Open" << "\t" <<"hiloLag1Rat" << //47
				"\t" << "hiloLag1" << "\t" << "hilo900" << "\t" <<"bollinger300" <<  "\t" <<"bollinger900" << //51
				"\t" << "fItm10" << "\t" << "fItm5" << "\t" << "fIt" << "\t" << "fItp1" <<  //55
				"\t" << "fIm1" << "\t" << "fIm2" << "\t" << "dmret600" << "\t" << "ssECpred";

			const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
			int NH = linMod.nHorizon;
			for( int i = 0; i < NH; ++i ) // target - (predUniv + predErr).
				omTxt << "\t" << "restar" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);
			for( int i = 0; i < NH; ++i ) // predUniv + predErr.
				omTxt << "\t" << "bmpred" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);
			for( int i = 0; i < NH; ++i ) // index part of predUniv.
				omTxt << "\t" << "indxPred" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);

			omTxt << endl;
		}
	}

	void write_omBin_header(ofstream& omBin, ofstream& omBinTxt)
	{
		if( omBin.is_open() )
		{
			const hff::LinearModel& linMod = MEnv::Instance()->linearModel;

			// labels.
			string labels = "time,sprd,logVolu,logPrice," // 3
				"qI,mret60,TOBoff1,mret300,mret300L," //8
				"restar,bmpred," //10
				"predUniv,predErr,BsRat1,BsRat2,BqI2,isExp,Boff1," //17
				"exchange,medVolat,hilo," //20
				"Boff2,BOffmedVol.01,BOffmedVol.02,BOffmedVol.04,BOffmedVol.08," // 25
				"BOffmedVol.16,BOffmedVol.32,BmedSprdqI.25,fillImb,BmedSprdqI1," // 30
				"BmedSprdqI2,BmedSprdqI4,spxPspx,spfPspx,dswmds,dswmdp," // 36
				"mret5,mret15,mret30,mret120,mret600," // 41
				"hiloQAI,hiloLag1Open,hiloLag1Rat," //44
				"hiloLag1,hilo900,bollinger300,bollinger900," // 48
				"dswmdsTop,fIm1,lcPlc,spfPlc,rusfPspx,rusfPlc,fIm2," // 55
				"psspred,BOffmedVol.005," // 57
				"target1UH,TOBqI2,TOBqI3,TOBoff2," // 61
				"indxPredWS1,indxPredWS2," // 63
				"indxPred1Adj,indxPred2Adj,indxPred1Sprd,indxPred2Sprd," // 67
				"eventARCA,eventNSDQ,eventNYSE,eventBATS,eventEDGX,eventEDGA," // 73
				"eventTakeRatMkt,eventTakeRatTot,bidDepth900,askDepth900,bestPostTrade,sipDiffMid,sipDiffSide"; // 80

			if( linMod.om_use_tm_input )
			{
				labels += ",logMedSprd,mret300L,mret600L,mret1200L,m2400L,m4800L,mretONLag0,mretIntraLag1,vm600,vm3600,"
					"qIWt,qIMax,TOBqI2,TOBqI3,TOBoff2,northRST,northTRD,northBP,hiloQAI,prevDayVolu,mretOpen,qIMax2,"
					"mretONLag1,mretIntraLag2,vmIntra,sprdOpen,BOffmedVol.02,BOffmedVol.04,BOffmedVol.08,BOffmedVol.16,BOffmedVol.32,"
					"BqRat1,BqRat2,BqI3,BmedSprdqI.25,BmedSprdqI.5,BmedSprdqI8,BmedSprdqI16,mI600,mI3600,mIIntra,hiloLag1Open,"
					"hiloLag2Open,hiloLag2Rat,hiloQAI2,hiloLag2,hilo900";
			}

			// Targets.
			int NH = linMod.nHorizon;
			for( int i = 0; i < NH; ++i ) // target - (predUniv + predErr).
				labels += ",tar" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);
			for( int i = 0; i < NH; ++i ) // target - (predUniv + predErr).
				labels += ",restar" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);
			for( int i = 0; i < NH; ++i ) // predUniv + predErr.
				labels += ",bmpred" + itos(linMod.vHorizonLag[i].first) + ";" + itos(linMod.vHorizonLag[i].second);

			// nrows.
			int nrows = 0;
			omBin.write((char*)&(nrows), sizeof(int));

			// ncols.
			int ncols = 0; 
			for( int pos = 0; pos != string::npos; pos = labels.find(",", pos + 1) )
				++ncols;
			omBin.write((char*)&(ncols), sizeof(int));

			// labels len.
			long long int labels_len = labels.size() + 1; // 8 bytes on 32 and 64 bit OS for MSDN only; does not include terminating zero so add 1 
			omBin.write((char*)&labels_len, sizeof(labels_len));
			omBin.write(labels.c_str(), labels_len);
		}

		if( omBinTxt.is_open() )
		{
			omBinTxt.precision(6);
			omBinTxt << "uid\tticker\ttime" << endl;
		}
	}

	void write_tmTxt_header(ofstream& tmTxt)
	{
		if( tmTxt.is_open() )
		{
			tmTxt.precision(6);
			tmTxt <<"uid"<<"\t"   //  0    
				<<"ticker"<<"\t"
				<<"time"<<"\t"   //2
				<<"logVolu"<<"\t"
				<<"logPrice"<<"\t"
				<<"logMedSprd"<<"\t"
				<<"mret300"<<"\t"
				<<"mret300L"<<"\t"
				<<"mret600L"<<"\t"
				<<"mret1200L"<<"\t"  
				<<"mret2400L"<<"\t"  //10
				<<"mret4800L"<<"\t"
				<<"mretONLag0"<<"\t"
				<<"mretIntraLag1"<<"\t"
				<<"vm600"<<"\t"
				<<"vm3600"<<"\t"
				<<"qIWt"<<"\t"
				<<"qIMax"<<"\t"
				<<"hilo"<<"\t"
				<<"TOBqI2"<<"\t"   
				<<"TOBqI3"<<"\t"   //20 
				<<"TOBoff1"<<"\t"
				<<"TOBoff2"<<"\t" 
				<<"sprd"<<"\t"   //23 
				<<"target"<<"\t"    // 24 
				<<"uhtarget"<<"\t"
				<<"exchange"<<"\t"    
				<<"northRST"<<"\t"
				<<"northTRD"<<"\t"
				<<"northBP"<<"\t"
				<<"hiloQAI"<<"\t"  //30
				<<"medVolat"<<"\t"
				<<"prevDayVolu"<<"\t"	
				<<"mretOpen"<<"\t"	
				<<"qIMax2"<<"\t"
				<<"mretONLag1" <<"\t"
				<<"mretIntraLag2" <<"\t" 
     			<<"vmIntra" << "\t"
				<<"isSecTypeF" << "\t" 
				<<"sprdOpen" << "\t" 

				<<"BOffmedVol.01"<<"\t"   //40
				<<"BOffmedVol.02"<<"\t"  
				<<"BOffmedVol.04"<<"\t"  
				<<"BOffmedVol.08"<<"\t"  
				<<"BOffmedVol.16"<<"\t"  
				<<"BOffmedVol.32"<<"\t"  
				<<"BqRat1"<<"\t" 
				<<"BqRat2"<<"\t" 
				<<"BsRat1"<<"\t" 
				<<"BsRat2"<<"\t" 

				<<"BqI2"<<"\t"    // 50 
				<<"BqI3"<<"\t"
				<<"Boff1"<<"\t"
				<<"Boff2"<<"\t"
				
				<<"BmedSprdqI.25"<<"\t"   
				<<"BmedSprdqI.5"<<"\t"   // 55
				<<"BmedSprdqI1"<<"\t"   
				<<"BmedSprdqI2"<<"\t"   
				<<"BmedSprdqI4"<<"\t"   
				<<"BmedSprdqI8"<<"\t"   
				<<"BmedSprdqI16"<<"\t"   // 60

				<<"mI600" <<"\t"
				<<"mI3600" <<"\t"						
				<<"mIIntra" << "\t"

				<<"qI" << "\t"
				<<"fillImb" <<"\t"						
				<<"mret60" << "\t"

				<<"target41" << "\t"			
				<<"linpred1" << "\t"
				<<"logDolVolu" << "\t"	
				<<"logDolPrice" << "\t" // 70

				<<"hiloLag1Open" << "\t" // 71 
				<<"hiloLag2Open" << "\t"
				<<"hiloLag1Rat" << "\t"
				<<"hiloLag2Rat" << "\t"
				<<"hiloQAI2" << "\t"
				<<"hiloLag1" << "\t"
				<<"hiloLag2" << "\t"
				<<"hilo900" << "\t"
				<<"bollinger300" <<  "\t"
				<<"bollinger900" <<  "\t" //  endl;  // 80
				<<"notused" << "\t" 
				<<"dmret600" << "\t"
				<<"BOffmedVol.0025"<<"\t" 
				<<"BOffmedVol.005" << "\t"
				<<"minTick" << "\t"
				<<"target1";
			tmTxt << "\t" << "mocSig";
			tmTxt << "\t" << "BmedSprdqIWt1";
			tmTxt << "\t" << "BmedSprdqIWt2";
			tmTxt << "\t" << "BmedSprdqIWt4";
			tmTxt << "\t" << "BmedSprdqIWt8";
			tmTxt << "\t" << "BmedSprdqIWt16";
			tmTxt << "\t" << "bollinger1800";
			tmTxt << "\t" << "bollinger3600";
			tmTxt << "\t" << "tar5";
			tmTxt << "\t" << "tar10";
			tmTxt << "\t" << "tar10UH";

			//int N0 = linMod.nHorizon;
			//int NH = nonLinMod.nHorizon;
			//for( int i = N0; i < NH; ++i )
			//	tmTxt << "\t" << "tar" + itos(nonLinMod.vHorizonLag[i].first) + ";" + itos(nonLinMod.vHorizonLag[i].second);
			//for( int i = N0; i < NH; ++i )
			//	tmTxt << "\t" << "tar" + itos(nonLinMod.vHorizonLag[i].first) + ";" + itos(nonLinMod.vHorizonLag[i].second) + "uh";

			tmTxt << endl; 
		}
	}

	void write_tmBin_header(ofstream& tmBin, ofstream& tmBinTxt)
	{
		if( tmBin.is_open() )
		{
			// labels.
			string labels = "time,logVolu,logPrice,logMedSprd," // 3 
					"mret300,mret300L,mret600L,mret1200L,"  // 7
					"m2400L,m4800L,mretONLag0,mretIntraLag1,"  // 11 
					"vm600,vm3600,"  //13 
					"qIWt,qIMax,hilo,TOBqI2,TOBqI3,TOBoff1,TOBoff2,sprd," // 21
					"tar,bmpred,"   // 23 
					"mI600,mI3600,"   // 25 
					"mIIntra,tar5,"   // 27 
					"tar10,tar60,"   // 29 
					"BqRat1,BqRat2,BsRat1,BsRat2," // 33 
	 				"exchange,northRST,northTRD,northBP,"  // 37
					"hiloQAI,medVolat,prevDayVolu,mretOpen,"  //41
					"qIMax2,mretONLag1,mretIntraLag2,vmIntra," //45 
					"ompred,isSecTypeF," // 47
					"intraTar,tar1060Intra,sprdOpen," // 50
					"BqI2,BqI3,Boff1,Boff2,BOffmedVol.01," // 55 
					"fillImb,mret60,BOffmedVol.0025,BOffmedVol.005,tar1060Intra2,"  //60
					"BOffmedVol.02,BOffmedVol.04,BOffmedVol.08,BOffmedVol.16,BOffmedVol.32," // 65
					"BmedSprdqI.25,BmedSprdqI.5,BmedSprdqI1,BmedSprdqI2,BmedSprdqI4,"  //70
					"BmedSprdqI8,BmedSprdqI16," //72
					"omlinpred,totaltar,minTick,logDolVolu,logDolPrice,"// //77
					"hiloLag1Open,hiloLag2Open,hiloLag1Rat,hiloLag2Rat,hiloQAI2,"// //82
					"hiloLag1,hiloLag2,hilo900,bollinger300,bollinger900,"// 87
					"dswmds,dswmdp,"// 89
					"tarClose,tarON,isExp,notused,notused," //94
					"BmedSprdqIWt1,BmedSprdqIWt2,BmedSprdqIWt4,BmedSprdqIWt8,BmedSprdqIWt16," //99
					"midCwap,midVwap,midCwap600,midVwap600,notused,timeFrac,notused"; // 106 // nffactors

			// labels, targets.
			const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
			const hff::NonLinearModel& nonLinMod = MEnv::Instance()->nonLinearModel;
			int N0 = linMod.nHorizon;
			int NH = nonLinMod.nHorizon;
			for( int i = N0; i < NH; ++i )
				labels += ",tar" + itos(nonLinMod.vHorizonLag[i].first) + ";" + itos(nonLinMod.vHorizonLag[i].second);
			for( int i = N0; i < NH; ++i )
				labels += ",tar" + itos(nonLinMod.vHorizonLag[i].first) + ";" + itos(nonLinMod.vHorizonLag[i].second) + "uh";
			for( int i = N0; i < NH; ++i ) // target - (predUniv + predErr).
				labels += ",restar" + itos(nonLinMod.vHorizonLag[i].first) + ";" + itos(nonLinMod.vHorizonLag[i].second);
			for( int i = N0; i < NH; ++i ) // predUniv + predErr.
				labels += ",bmpred" + itos(nonLinMod.vHorizonLag[i].first) + ";" + itos(nonLinMod.vHorizonLag[i].second);

			// nrows.
			int nrows = 0;
			tmBin.write((char*)&(nrows), sizeof(int));

			// ncols.
			int ncols = 0; 
			for( int pos = 0; pos != string::npos; pos = labels.find(",", pos + 1) )
				++ncols;
			tmBin.write((char*)&(ncols), sizeof(int));

			// labels len.
			long long int labels_len = labels.size() + 1; // 8 bytes on 32 and 64 bit OS for MSDN only; does not include terminating zero so add 1 
			tmBin.write((char*)&labels_len, sizeof(labels_len));
			tmBin.write(labels.c_str(), labels_len);
		}

		if( tmBinTxt.is_open() )
		{
			tmBinTxt.precision(6);
			tmBinTxt << "uid\tticker\ttime\tbsize\tbid\task\tasize" << endl;
		}
	}

	// ---------------------------------------------------------------
	// Content for each ticker.
	// ---------------------------------------------------------------

	void write_bmTxt(ofstream& bmTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs)
	{
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		for(int j = 0; j < linMod.gpts; j++)
		{
			int msecs = j * linMod.gridInterval * 1000 + linMod.openMsecs;
			if( (msecs >= minMsecs && msecs <= maxMsecs) && sig.sI[j].valid  && ((j * linMod.gridInterval) % linMod.om_txt_sample_freq) == 0) 
			{
				int time = j * linMod.gridInterval;
				int NH = linMod.nHorizon;

				bmTxt << uid << "\t"
						<< base_name(ticker) << "\t" 
						<< time;

				for( int i = 0; i < NH; ++i )
					bmTxt << "\t" << sig.sI[j].pred[i];
				for( int i = 0; i < NH; ++i )
					bmTxt << "\t" << sig.sI[j].predErr[i];
				for( int i = 0; i < NH; ++i )
					bmTxt << "\t" << sig.sI[j].target[i];
				bmTxt << endl;
			}
		}
	}

	void write_omTxt(ofstream& omTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs)
	{
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		int NH = linMod.nHorizon;
		for(int j = 0; j < linMod.gpts; j++)
		{
			const StateInfo& sI = sig.sI[j];
			int msecs = j * linMod.gridInterval * 1000 + linMod.openMsecs;
			bool sprdOK = fabs(sI.sprd) >= om_tree_min_fit_sprd_ /*&& fabs(sI.sprd) < om_tree_max_fit_sprd_*/;
			if( (msecs >= minMsecs && msecs <= maxMsecs) && sI.valid  && ((j * linMod.gridInterval) % linMod.om_txt_sample_freq) == 0 && sprdOK) 
			{
				int time = j * linMod.gridInterval;

				double target1 = sI.target[0];
				double bmpred = sI.pred[0] + sI.predErr[0];
				double ssECpred = sI.predErr[0];

				omTxt << uid;
				omTxt << "\t" << base_name(ticker);
				omTxt << "\t" << time;
				omTxt << "\t" << sI.sprd;
				omTxt << "\t" << sig.logVolu;
				omTxt << "\t" << sig.logPrice;
				omTxt << "\t" << sI.sig1[0];
				omTxt << "\t" << sI.sig1[2];
				omTxt << "\t" << sI.sig1[10];
				omTxt << "\t" << sI.sig1[14];
				omTxt << "\t" << sI.sig1[15]; // 10
				omTxt << "\t" << sI.sig1[8];
				omTxt << "\t" << sI.sig1[9];
				omTxt << "\t" << sI.sig1[11];
				omTxt << "\t" << sI.sigBook[0];  // 14
				omTxt << "\t" << sI.sigBook[1];
				omTxt << "\t" << sI.sigBook[2];
				omTxt << "\t" << sI.sigBook[3];  //17
				omTxt << "\t" << target1;
				omTxt << "\t" << bmpred;
				omTxt << "\t" << sig.exchange;   // 20
				omTxt << "\t" << sig.avgDlyVolat;
				omTxt << "\t" << sI.relativeHiLo; //22
				omTxt << "\t" << sI.sigBook[4];  // 23
				omTxt << "\t" << sI.sigBook[6];
				omTxt << "\t" << sI.sigBook[7];
				omTxt << "\t" << sI.sigBook[8];
				omTxt << "\t" << sI.sigBook[20];
				omTxt << "\t" << sI.sigBook[21];
				omTxt << "\t" << sI.sigBook[22];
				omTxt << "\t" << sI.sigBook[23];  //30

				omTxt << "\t" << sI.sig1[1]; // fillImb
				omTxt << "\t" << sI.sigIndex1[0]; // spxPspx
				omTxt << "\t" << sI.sigIndex2[0]; // spfPspx
				omTxt << "\t" << sI.sigIndex3[0]; // 34 lcPlc
				omTxt << "\t" << sI.sigIndex4[0]; // spfPlc
				omTxt << "\t" << sI.sigIndex5[0]; // rusfPspx
				omTxt << "\t" << sI.sigIndex6[0]; // rusfPlc
				omTxt << "\t" << 0.;
				omTxt << "\t" << 0.;

				omTxt << "\t" << sI.mret5;  //40
				omTxt << "\t" << sI.mret15;
				omTxt << "\t" << sI.mret30;
				omTxt << "\t" << sI.mret120;
				omTxt << "\t" << sI.mret600;
				omTxt << "\t" << sig.hiloQAI;
				omTxt << "\t" << sig.hiloLag1Open;
				omTxt << "\t" << sig.hiloLag1Rat;
				omTxt << "\t" << sI.hiloLag1;
				omTxt << "\t" << sI.hilo900;
				omTxt << "\t" << sI.bollinger300; // 50
				omTxt << "\t" << sI.bollinger900;
				omTxt << "\t" << 0.;
				omTxt << "\t" << 0.;
				omTxt << "\t" << 0.; //54
				omTxt << "\t" << 0.;
				omTxt << "\t" << 0.;
				omTxt << "\t" << 0.;
				omTxt << "\t" << 0.;
				omTxt << "\t" << ssECpred;

				// Targets and Preds.
				for( int i = 0; i < NH; ++i )
				{
					float restar2 = sI.target[i] - (sI.pred[i] + sI.predErr[i]);
					omTxt << "\t" << restar2;
				}
				for( int i = 0; i < NH; ++i )
				{
					float bmpred2 = sI.pred[i] + sI.predErr[i];
					omTxt << "\t" << bmpred2;
				}
				for( int i = 0; i < NH; ++i )
				{
					float bmindex = sI.predIndex[i];
					omTxt << "\t" << bmindex;
				}

				omTxt << "\n";
			}
		}
	}

	int write_omBin(ofstream& omBin, ofstream& omBinTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs, bool debug_sprd)
	{
		int cnt = 0;
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		for(int j = 0; j < linMod.gpts; j++)
		{
			const StateInfo& sI = sig.sI[j];
			int msecs = j * linMod.gridInterval * 1000 + linMod.openMsecs;
			//bool sprdOK = debug_sprd ? 1 : fabs(sI.sprd) >= om_tree_min_fit_sprd_ && fabs(sI.sprd) < om_tree_max_fit_sprd_;
			bool sprdOK = fabs(sI.sprd) >= om_tree_min_fit_sprd_ && fabs(sI.sprd) < om_tree_max_fit_sprd_;
			if( (msecs >= minMsecs && msecs <= maxMsecs) && sI.valid && ((j * linMod.gridInterval) % linMod.om_bin_sample_freq) == 0 && sprdOK)
			{
				++cnt;
				int NH = linMod.nHorizon;

				float time = j * linMod.gridInterval;

				float bmpred = sI.pred[0] + sI.predErr[0];
				float target1 = sI.target[0];
				float target1UH = 0.;

				omBinTxt << uid << "\t" << ticker << "\t" << time;
				omBinTxt << endl;

				omBin.write((char*)(&time), sizeof(float));
				omBin.write((char*)(&(sI.sprd)), sizeof(float));
				omBin.write((char*)(&(sig.logVolu)), sizeof(float));
				omBin.write((char*)(&(sig.logPrice)), sizeof(float)); //3

				omBin.write((char*)(&(sI.sig1[0])), sizeof(float));
				omBin.write((char*)(&(sI.sig1[2])), sizeof(float));
				omBin.write((char*)(&(sI.sig1[10])), sizeof(float));
				omBin.write((char*)(&(sI.sig1[14])), sizeof(float));
				omBin.write((char*)(&(sI.sig1[15])), sizeof(float)); //8

				//float bmpred = sI.pr1 + sI.pr1err;
				float restar = target1 - bmpred;
				omBin.write((char*)(&restar), sizeof(float)); // restar
				omBin.write((char*)(&bmpred), sizeof(float)); // bmpred //10

				omBin.write((char*)(&(sI.pred[0])), sizeof(float));
				float tmp = 0;
				omBin.write((char*)(&(sI.predErr[0])), sizeof(float)); 	//12
				omBin.write((char*)(&(sI.sigBook[2])), sizeof(float));
				omBin.write((char*)(&(sI.sigBook[3])), sizeof(float));
				omBin.write((char*)(&(sI.sigBook[4])), sizeof(float));
				omBin.write((char*)(&(sI.isExp)), sizeof(float)); // 16

				omBin.write((char*)(&(sI.sigBook[6])), sizeof(float)); 						

				omBin.write((char*)(&(sig.exchange)), sizeof(float)); // exchange
				omBin.write((char*)(&(sig.avgDlyVolat)), sizeof(float)); // volat
				omBin.write((char*)(&(sI.relativeHiLo)), sizeof(float)); // hilo

				omBin.write((char*)(&(sI.sigBook[7])), sizeof(float)); //21 Boff2
				omBin.write((char*)(&(sI.sigBook[8])), sizeof(float)); // BOffmedVol.01
				omBin.write((char*)(&(sI.sigBook[14])), sizeof(float)); // BOffmedVol.02
				omBin.write((char*)(&(sI.sigBook[15])), sizeof(float)); // BOffmedVol.04
				omBin.write((char*)(&(sI.sigBook[16])), sizeof(float)); // BOffmedVol.08

				omBin.write((char*)(&(sI.sigBook[17])), sizeof(float)); // BOffmedVol.16
				omBin.write((char*)(&(sI.sigBook[18])), sizeof(float)); // BOffmedVol.32
				omBin.write((char*)(&(sI.sigBook[19])), sizeof(float)); // BmedSprdqI.25
				omBin.write((char*)(&(sI.sig1[1])), sizeof(float)); // fillImb
				omBin.write((char*)(&(sI.sigBook[21])), sizeof(float)); // 30 BmedSprdqI1
				omBin.write((char*)(&(sI.sigBook[22])), sizeof(float)); // BmedSprdqI2
				omBin.write((char*)(&(sI.sigBook[23])), sizeof(float)); // BmedSprdqI4
				omBin.write((char*)(&(sI.sigIndex1[0])), sizeof(float)); // spxPspx
				omBin.write((char*)(&(sI.sigIndex2[0])), sizeof(float)); // spfPlc
				omBin.write((char*)(&(sI.dswmds)), sizeof(float));
				omBin.write((char*)(&(sI.dswmdp)), sizeof(float));

				omBin.write((char*)(&(sI.mret5)), sizeof(float));
				omBin.write((char*)(&(sI.mret15)), sizeof(float));
				omBin.write((char*)(&(sI.mret30)), sizeof(float));
				omBin.write((char*)(&(sI.mret120)), sizeof(float)); // 40
				omBin.write((char*)(&(sI.mret600)), sizeof(float));

				omBin.write((char*)(&(sig.hiloQAI)), sizeof(float));
				omBin.write((char*)(&(sig.hiloLag1Open)), sizeof(float));
				omBin.write((char*)(&(sig.hiloLag1Rat)), sizeof(float));
				omBin.write((char*)(&(sI.hiloLag1)), sizeof(float));
				omBin.write((char*)(&(sI.hilo900)), sizeof(float));
				omBin.write((char*)(&(sI.bollinger300)), sizeof(float));
				omBin.write((char*)(&(sI.bollinger900)), sizeof(float));

				float bmpredpss = sI.predErr[0];
				float restarpss = target1 - bmpredpss;
				omBin.write((char*)(&(sI.dswmdsTop)), sizeof(float));
				omBin.write((char*)(&tmp), sizeof(float)); // 50
				omBin.write((char*)(&(sI.sigIndex3[0])), sizeof(float)); // lcPlc
				omBin.write((char*)(&(sI.sigIndex4[0])), sizeof(float)); // spfPlc
				omBin.write((char*)(&(sI.sigIndex5[0])), sizeof(float)); // rusfPspx
				omBin.write((char*)(&(sI.sigIndex6[0])), sizeof(float)); // rusfPlc
				omBin.write((char*)(&tmp), sizeof(float));
				omBin.write((char*)(&tmp), sizeof(float)); // 56
				omBin.write((char*)(&(sI.sigBook[27])), sizeof(float)); // BOffmedVol.005
				omBin.write((char*)(&target1UH), sizeof(float));

				omBin.write((char*)(&(sI.sig10[9])), sizeof(float)); //qI3
				omBin.write((char*)(&(sI.sig10[10])), sizeof(float)); //60
				omBin.write((char*)(&(sI.sig10[11])), sizeof(float));

				omBin.write((char*)(&(sI.indxPredWS1)), sizeof(float));
				omBin.write((char*)(&(sI.indxPredWS2)), sizeof(float));

				omBin.write((char*)(&(sI.indxPred1Adj)), sizeof(float));
				omBin.write((char*)(&(sI.indxPred2Adj)), sizeof(float)); // 65
				omBin.write((char*)(&(sI.indxPred1Sprd)), sizeof(float));
				omBin.write((char*)(&(sI.indxPred2Sprd)), sizeof(float));
				omBin.write((char*)(&(sI.eventARCA)), sizeof(float));
				omBin.write((char*)(&(sI.eventNSDQ)), sizeof(float));
				omBin.write((char*)(&(sI.eventNYSE)), sizeof(float)); // 70
				omBin.write((char*)(&(sI.eventBATS)), sizeof(float));
				omBin.write((char*)(&(sI.eventEDGX)), sizeof(float));
				omBin.write((char*)(&(sI.eventEDGA)), sizeof(float));
				omBin.write((char*)(&(sI.eventTakeRatMkt)), sizeof(float));
				omBin.write((char*)(&(sI.eventTakeRatTot)), sizeof(float));
				omBin.write((char*)(&(sI.bidDepth900)), sizeof(float)); // 76
				omBin.write((char*)(&(sI.askDepth900)), sizeof(float));
				omBin.write((char*)(&(sI.bestPostTrade)), sizeof(float));
				omBin.write((char*)(&(sI.sipDiffMid)), sizeof(float));
				omBin.write((char*)(&(sI.sipDiffSide)), sizeof(float));

				// Targets and preds.
				for( int i = 0; i < NH; ++i )
				{
					float tar2 = sI.target[i];
					omBin.write((char*)(&tar2), sizeof(float));
				}
				for( int i = 0; i < NH; ++i )
				{
					float restar2 = sI.target[i] - (sI.pred[i] + sI.predErr[i]);
					omBin.write((char*)(&restar2), sizeof(float));
				}
				for( int i = 0; i < NH; ++i )
				{
					float bmpred2 = sI.pred[i] + sI.predErr[i];
					omBin.write((char*)(&bmpred2), sizeof(float));
				}
			}
		}
		return cnt;
	}

	void write_tmTxt(ofstream& tmTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs)
	{
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		const hff::NonLinearModel& nonLinMod = MEnv::Instance()->nonLinearModel;
		const int M = linMod.nHorizon;
		for(int j = 0; j < linMod.gpts; j++)
		{
			const StateInfo& sI = sig.sI[j];

			int msecs = j * linMod.gridInterval * 1000 + linMod.openMsecs;
			bool sprdOK = fabs(sI.sprd) >= om_tree_min_fit_sprd_ /*&& fabs(sI.sprd) < om_tree_max_fit_sprd_*/;
			if( (msecs >= minMsecs && msecs <= maxMsecs) && sI.valid  && ((j * linMod.gridInterval) % linMod.tm_txt_sample_freq) == 0 && sprdOK ) 
			{
				int time = j * linMod.gridInterval;

				double target1 = sI.target[0];
				double bmpred = 0.;//sI.pred[0] + sI.predErr[0];

				float psdtarget = sI.target[M] + .5 * sI.target[M + 1];
				float psdtargetuh = sI.targetUH[M] + .5 * sI.targetUH[M + 1];

				tmTxt << uid;
				tmTxt << "\t" << ticker;
				tmTxt << "\t" << time;
				tmTxt << "\t" << sig.logVolu;
				tmTxt << "\t" << sig.logPrice;
				tmTxt << "\t" << sig.logMedSprd;   // 5
				tmTxt << "\t" << sI.sig1[14];
				tmTxt << "\t" << sI.sig10[3];
				tmTxt << "\t" << sI.sig10[5];
				tmTxt << "\t" << sI.sig10[6];
				tmTxt << "\t" << sI.mret2400L; // 10
				tmTxt << "\t" << sI.mret4800L;
				tmTxt << "\t" << sI.sig10[7];
				tmTxt << "\t" << sig.mretIntraLag1;
				tmTxt << "\t" << sI.voluMom600;
				tmTxt << "\t" << sI.voluMom3600; // 15
				tmTxt << "\t" << sI.sig10[0];
				tmTxt << "\t" << sI.sig10[1];
				//tmTxt << "\t" << sI.relativeHiLo << "\t" // hilo
				tmTxt << "\t" << sI.sig10[4]; // hilo
				tmTxt << "\t" << sI.sig10[8];
				tmTxt << "\t" << sI.sig10[9]; // 20
				tmTxt << "\t" << sI.sig10[10];
				tmTxt << "\t" << sI.sig10[11];
				tmTxt << "\t" << sI.sprd;

				//float psdtarget = sI.target10 + .5 * sI.target60;
				tmTxt << "\t" << psdtarget;
				//float psdtargetuh = sI.target10UH + .5 * sI.target60UH;
				tmTxt << "\t" << psdtargetuh; // 25
				tmTxt << "\t" << sig.exchange;
				tmTxt << "\t" << sig.northRST;
				tmTxt << "\t" << sig.northTRD;
				tmTxt << "\t" << sig.northBP;
				tmTxt << "\t" << sig.hiloQAI; // 30
				tmTxt << "\t" << sig.avgDlyVolat;
				tmTxt << "\t" << sig.prevDayVolume;

				tmTxt << "\t" << sI.mretOpen;
				tmTxt << "\t" << sI.quimMax2;

				tmTxt << "\t" << sig.mretONLag1; // 35
				tmTxt << "\t" << sig.mretIntraLag2; 
				tmTxt << "\t" << sI.intraVoluMom;
				//<<sI.pr1 + sI.pr1err + sI.pr1tree << "\t"

				tmTxt << "\t" << sig.isSecTypeF; 
				tmTxt << "\t" << sig.sprdOpen; //endl;


				tmTxt << "\t" << sI.sigBook[8]; // 40
				tmTxt << "\t" << sI.sigBook[14];
				tmTxt << "\t" << sI.sigBook[15];
				tmTxt << "\t" << sI.sigBook[16];
				tmTxt << "\t" << sI.sigBook[17];
				tmTxt << "\t" << sI.sigBook[18]; // 45

				tmTxt << "\t" << sI.sigBook[0];
				tmTxt << "\t" << sI.sigBook[1];
				tmTxt << "\t" << sI.sigBook[2];
				tmTxt << "\t" << sI.sigBook[3];
				tmTxt << "\t" << sI.sigBook[4]; // 50
				tmTxt << "\t" << sI.sigBook[5];
				tmTxt << "\t" << sI.sigBook[6];
				tmTxt << "\t" << sI.sigBook[7];

				tmTxt << "\t" << sI.sigBook[19];
				tmTxt << "\t" << sI.sigBook[20]; // 55
				tmTxt << "\t" << sI.sigBook[21];
				tmTxt << "\t" << sI.sigBook[22];
				tmTxt << "\t" << sI.sigBook[23];
				tmTxt << "\t" << sI.sigBook[24];
				tmTxt << "\t" << sI.sigBook[25]; // 60
				tmTxt << "\t" << sI.mI600;						
				tmTxt << "\t" << sI.mI3600;					
				tmTxt << "\t" << sI.mIIntra;

				tmTxt << "\t" << sI.sig1[0];	
				tmTxt << "\t" << sI.sig1[1];		// 65				
				tmTxt << "\t" << sI.sig1[2];

				float fulltar = target1 + psdtarget; 
				//float bmpred = sI.pr1 + sI.pr1err;
			
				tmTxt << "\t" << fulltar;					
				tmTxt << "\t" << bmpred;

				tmTxt << "\t" << 0.; 
				tmTxt << "\t" << 0.; // 70

				tmTxt << "\t" << sig.hiloLag1Open; 
				tmTxt << "\t" << sig.hiloLag2Open;
				tmTxt << "\t" << sig.hiloLag1Rat;
				tmTxt << "\t" << sig.hiloLag2Rat;
				tmTxt << "\t" << sig.hiloQAI2; // 75

				tmTxt << "\t" << sI.hiloLag1;
				tmTxt << "\t" << sI.hiloLag2;
				tmTxt << "\t" << sI.hilo900;
				tmTxt << "\t" << sI.bollinger300;
				tmTxt << "\t" << sI.bollinger900; //80

				tmTxt << "\t" << 0.;
				//<< -sI.mret600 + sI.etfret600	 <<	 endl;
				tmTxt << "\t" << 0.;
				tmTxt << "\t" << sI.sigBook[26]; // 83
				tmTxt << "\t" << sI.sigBook[27];
				tmTxt << "\t" << 0.;

				tmTxt << "\t" << target1;

				tmTxt << "\t" << 0; //sI.mocSig;
				tmTxt << "\t" << sI.sigBook[9];
				tmTxt << "\t" << sI.sigBook[10];
				tmTxt << "\t" << sI.sigBook[11]; // 90
				tmTxt << "\t" << sI.sigBook[12];
				tmTxt << "\t" << sI.sigBook[13];
				tmTxt << "\t" << sI.bollinger1800;
				tmTxt << "\t" << sI.bollinger3600;
				tmTxt << "\t" <<  0.;
				tmTxt << "\t" <<  0.;
				tmTxt << "\t" <<  0.;

				//int N0 = linMod.nHorizon;
				//int NH = nonLinMod.nHorizon;
				//for( int i = N0; i < NH; ++i )
				//{
				//	float tar = sI.target[i];
				//	tmTxt << "\t" << tar;
				//}
				//for( int i = N0; i < NH; ++i )
				//{
				//	float tar = sI.targetUH[i];
				//	tmTxt << "\t" << tar;
				//}

				tmTxt << endl; 
			}
		}
	}

	int write_tmBin(ofstream& tmBin, ofstream& tmBinTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs, bool debug_sprd)
	{
		int cnt = 0;
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		const hff::NonLinearModel& nonLinMod = MEnv::Instance()->nonLinearModel;
		const int M = linMod.nHorizon;
		for(int j = 0; j < linMod.gpts; ++j)
		{
			const StateInfo& sI = sig.sI[j];

			int msecs = j * linMod.gridInterval * 1000 + linMod.openMsecs;
			//bool sprdOK = debug_sprd ? 1 : fabs(sI.sprd) >= om_tree_min_fit_sprd_ && fabs(sI.sprd) < om_tree_max_fit_sprd_;
			bool sprdOK = fabs(sI.sprd) >= om_tree_min_fit_sprd_ && fabs(sI.sprd) < om_tree_max_fit_sprd_;
			if( (msecs >= minMsecs && msecs <= maxMsecs) && sI.valid && ((j * linMod.gridInterval) % linMod.tm_bin_sample_freq) == 0 && sprdOK)
			{
				++cnt;

				float time = j * linMod.gridInterval;

				float target1 = 0.;
				float bmpred = 0.;
				float ompred = bmpred;

				float target10 = sI.target[M];
				float psdtar = sI.target[M] + 0.5 * sI.target[M + 1];
				float psdbmpred40 = 0.;
				//float ompred = sI.pr1 + sI.pr1err;
				float tar60Intra = sI.target[M] + 0.5 * sI.target[M + 1] + 0.125 * sI.target60Intra;
				float tar60Intra2 = sI.target[M] + 0.5 * sI.target[M + 1] + 0.0625 * sI.target60Intra;
				//float bmpred = sI.pr1 + sI.pr1err;
				float restar = target1 - bmpred + psdtar;
				float newsI = 0.;

				tmBinTxt << uid << "\t" << ticker << "\t" << time
					<< "\t" << sI.bsize << "\t" << sI.bid << "\t" << sI.ask << "\t" << sI.asize
					<< endl;
									
				tmBin.write((char*)(&time), sizeof(float)); 
				tmBin.write((char*)(&(sig.logVolu)), sizeof(float)); 
				tmBin.write((char*)(&(sig.logPrice)), sizeof(float)); 
				tmBin.write((char*)(&(sig.logMedSprd)), sizeof(float));

				tmBin.write((char*)(&(sI.sig1[14])), sizeof(float)); //mret300
				tmBin.write((char*)(&(sI.sig10[3])), sizeof(float)); //mret300L // 5
				tmBin.write((char*)(&(sI.sig10[5])), sizeof(float)); //mret600L
				tmBin.write((char*)(&(sI.sig10[6])), sizeof(float)); //mret1200L
				tmBin.write((char*)(&(sI.mret2400L)), sizeof(float)); //mret2400L
				tmBin.write((char*)(&(sI.mret4800L)), sizeof(float)); //mret4800L
				tmBin.write((char*)(&(sI.sig10[7])), sizeof(float)); //mretON // 10
				tmBin.write((char*)(&(sig.mretIntraLag1)), sizeof(float)); //prev day intra day

				tmBin.write((char*)(&(sI.voluMom600)), sizeof(float)); //volumom600
				tmBin.write((char*)(&(sI.voluMom3600)), sizeof(float)); //volumom3600

				tmBin.write((char*)(&(sI.sig10[0])), sizeof(float)); //wtQI
				tmBin.write((char*)(&(sI.sig10[1])), sizeof(float)); //maxQI // 15
				tmBin.write((char*)(&(sI.sig10[4])), sizeof(float)); //hilo
				tmBin.write((char*)(&(sI.sig10[8])), sizeof(float)); //qI2
				tmBin.write((char*)(&(sI.sig10[9])), sizeof(float)); //qI3
				tmBin.write((char*)(&(sI.sig10[10])), sizeof(float)); //of1
				tmBin.write((char*)(&(sI.sig10[11])), sizeof(float)); //of2 // 20
				tmBin.write((char*)(&(sI.sprd)), sizeof(float)); //sprd moved 

				// 40 min
				tmBin.write((char*)(&psdtar), sizeof(float)); // tar
				tmBin.write((char*)(&psdbmpred40), sizeof(float)); // zero.

				// 10 min
				float tmp = 0.;
				tmBin.write((char*)(&(sI.mI600)), sizeof(float)); // tar
				tmBin.write((char*)(&(sI.mI3600)), sizeof(float)); // bmpred // 25
				tmBin.write((char*)(&(sI.mIIntra)), sizeof(float)); // tar
				tmBin.write((char*)(&(sI.targetClose)), sizeof(float)); // tar
				tmBin.write((char*)(&tmp), sizeof(float)); // bmpred
				tmBin.write((char*)(&tmp), sizeof(float)); // tar

				tmBin.write((char*)(&(sI.sigBook[0])), sizeof(float)); //qutRat
				tmBin.write((char*)(&(sI.sigBook[1])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.sigBook[2])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[3])), sizeof(float)); //sprdRat

				// new inputs 
				tmBin.write((char*)(&(sig.exchange)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.northRST)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.northTRD)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.northBP)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.hiloQAI)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.avgDlyVolat)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.prevDayVolume)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.mretOpen)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.quimMax2)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.mretONLag1)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.mretIntraLag2)), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.intraVoluMom)), sizeof(float)); //sprdRat

				tmBin.write((char*)(&ompred), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sig.isSecTypeF)), sizeof(float)); //47
				tmBin.write((char*)(&(sI.targetClose)), sizeof(float)); //sprdRat

				tmBin.write((char*)(&tar60Intra), sizeof(float)); // tarIntra60

				tmBin.write((char*)(&(sig.sprdOpen)), sizeof(float)); 

				tmBin.write((char*)(&(sI.sigBook[4])), sizeof(float)); //qutRat
				tmBin.write((char*)(&(sI.sigBook[5])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.sigBook[6])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[7])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[8])), sizeof(float)); //sprdRat

				tmBin.write((char*)(&(sI.sig1[1])), sizeof(float)); // fillImb
				tmBin.write((char*)(&(sI.sig1[2])), sizeof(float)); // mret60
				
				tmBin.write((char*)(&(sI.sigBook[26])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[27])), sizeof(float)); //sprdRat
			
				tmBin.write((char*)(&tar60Intra2), sizeof(float)); // tarIntra60 // 60
				
				tmBin.write((char*)(&(sI.sigBook[14])), sizeof(float)); //qutRat
				tmBin.write((char*)(&(sI.sigBook[15])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.sigBook[16])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[17])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[18])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[19])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[20])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[21])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[22])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[23])), sizeof(float)); //sprdRat
				tmBin.write((char*)(&(sI.sigBook[24])), sizeof(float)); //qutRat
				tmBin.write((char*)(&(sI.sigBook[25])), sizeof(float)); // qutRat					

				tmBin.write((char*)(&bmpred), sizeof(float)); // bmpred
				tmBin.write((char*)(&restar), sizeof(float)); // restar

				tmBin.write((char*)(&tmp), sizeof(float)); //75
				tmBin.write((char*)(&tmp), sizeof(float)); 
				tmBin.write((char*)(&tmp), sizeof(float)); 

				tmBin.write((char*)(&(sig.hiloLag1Open)), sizeof(float)); 
				tmBin.write((char*)(&(sig.hiloLag2Open)), sizeof(float)); 
				tmBin.write((char*)(&(sig.hiloLag1Rat)), sizeof(float)); //80
				tmBin.write((char*)(&(sig.hiloLag2Rat)), sizeof(float)); 
				tmBin.write((char*)(&(sig.hiloQAI2)), sizeof(float)); 

				tmBin.write((char*)(&(sI.hiloLag1)), sizeof(float)); 
				tmBin.write((char*)(&(sI.hiloLag2)), sizeof(float)); 
				tmBin.write((char*)(&(sI.hilo900)), sizeof(float)); 
				tmBin.write((char*)(&(sI.bollinger300)), sizeof(float)); 
				tmBin.write((char*)(&(sI.bollinger900)), sizeof(float)); 
				float dret = 0.;
				tmBin.write((char*)(&sI.dswmds), sizeof(float));					
				tmBin.write((char*)(&sI.dswmdp), sizeof(float));		
				tmBin.write((char*)(&(sI.targetClose)), sizeof(float)); // 90
				tmBin.write((char*)(&sig.tarON), sizeof(float)); 
				tmBin.write((char*)(&(sI.isExp)), sizeof(float)); 

				for(int w = 6 ; w < 8; ++w)
					tmBin.write((char*)(&tmp), sizeof(float)); //sprdRat

				tmBin.write((char*)(&(sI.sigBook[9])), sizeof(float)); // qutRat		//95			
				tmBin.write((char*)(&(sI.sigBook[10])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.sigBook[11])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.sigBook[12])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.sigBook[13])), sizeof(float)); // qutRat					
				tmBin.write((char*)(&(sI.midCwap)), sizeof(float)); //100
				tmBin.write((char*)(&(sI.midVwap)), sizeof(float)); 
				tmBin.write((char*)(&(sI.midCwap600)), sizeof(float)); 
				tmBin.write((char*)(&(sI.midVwap600)), sizeof(float)); 
				tmBin.write((char*)(&tmp), sizeof(float)); 
				tmBin.write((char*)(&(sI.timeFrac)), sizeof(float)); 

				tmBin.write((char*)(&tmp), sizeof(float)); 

				// Targets.
				int N0 = linMod.nHorizon;
				int NH = nonLinMod.nHorizon;
				for( int i = N0; i < NH; ++i )
				{
					float tar = sI.target[i];
					tmBin.write((char*)(&tar), sizeof(float));
				}
				for( int i = N0; i < NH; ++i )
				{
					float tar = sI.targetUH[i];
					tmBin.write((char*)(&tar), sizeof(float));
				}
				for( int i = N0; i < NH; ++i )
				{
					float restar2 = sI.target[i] - (sI.pred[i] + sI.predErr[i]);
					tmBin.write((char*)(&restar2), sizeof(float));
				}
				for( int i = N0; i < NH; ++i )
				{
					float bmpred2 = sI.pred[i] + sI.predErr[i];
					tmBin.write((char*)(&bmpred2), sizeof(float));
				}
			}
		}
		return cnt;
	}

	void update_ncols(ofstream& ofs, int cnt)
	{
		ofs.seekp(0);
		ofs.write((char*)&(cnt), sizeof(int));
	}
}
