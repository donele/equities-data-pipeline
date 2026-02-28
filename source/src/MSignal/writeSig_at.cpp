#include <MSignal/writeSig_at.h>
#include <boost/filesystem.hpp>
using namespace std;
using namespace hff;

const bool debug_sprd_write = true;

namespace writeSig {

	// ---------------------------------------------------------------
	// Content for each ticker.
	// ---------------------------------------------------------------

	void write_omTxt_evt(ofstream& omTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs, int sampleType)
	{
		char chtime[40];
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		int NH = linMod.nHorizon;
		int Npts = sig.sI.size();
		for(int j = 0; j < Npts; ++j)
		{
			const StateInfo& sI = sig.sI[j];
			int msecs = sig.sI[j].msso + linMod.openMsecs;
			if(msecs >= minMsecs && msecs <= maxMsecs && sI.sampleType & sampleType && sI.valid)
			{
				float time = sig.sI[j].msso / 1000.;
				sprintf(chtime, "%.3f", time);

				double target1 = 0.;
				double bmpred = sI.pred[0] + sI.predErr[0];
				double ssECpred = sI.predErr[0];

				omTxt << uid;
				omTxt << "\t" << base_name(ticker);
				omTxt << "\t" << chtime; 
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
				omTxt << "\t" << sI.sigBook[0]; // 14
				omTxt << "\t" << sI.sigBook[1];
				omTxt << "\t" << sI.sigBook[2];
				omTxt << "\t" << sI.sigBook[3]; //17
				omTxt << "\t" << target1;
				omTxt << "\t" << bmpred;
				omTxt << "\t" << sig.exchange;   // 20
				omTxt << "\t" << sig.avgDlyVolat;
				omTxt << "\t" << sI.relativeHiLo;  //22
						
				omTxt << "\t" << sI.sigBook[4];  // 23
				omTxt << "\t" << sI.sigBook[6];
				omTxt << "\t" << sI.sigBook[7];
				omTxt << "\t" << sI.sigBook[8];
				omTxt << "\t" << sI.sigBook[20];
				omTxt << "\t" << sI.sigBook[21];
				omTxt << "\t" << sI.sigBook[22];
				omTxt << "\t" << sI.sigBook[23]; // endl; //30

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
				omTxt << "\t" << sI.fillImbTm10;
				omTxt << "\t" << sI.fillImbTm5;
				omTxt << "\t" << sI.fillImbT; //54
				omTxt << "\t" << sI.fillImbTp1;
				omTxt << "\t" << sI.fIm1;
				omTxt << "\t" << sI.fIm2;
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

	int write_omBin_evt(ofstream& omBin, ofstream& omBinTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs, int sampleType/*, int desiredSamples*/)
	{
		char buf[1000];
		int cntWritten = 0;
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		int Npts = sig.sI.size();
		for(int j = 0; j < Npts; ++j)
		{
			const StateInfo& sI = sig.sI[j];
			if( sI.sampleType & sampleType && sI.valid )
			{
				int msecs = sI.msso + linMod.openMsecs;
				if(msecs >= minMsecs && msecs <= maxMsecs)
				{
					++cntWritten;

					float time = sI.msso / 1000.;

					float bmpred = 0.;
					float target1 = 0.;
					float target1UH = sI.target[0];

					sprintf(buf, "%s\t%s\t%d.%03d\n", uid.c_str(), ticker.c_str(), sI.msso/1000, sI.msso%1000); // float doesn't have enough precision.
					omBinTxt << buf; 

					omBin.write((char*)(&time), sizeof(float)); 
					omBin.write((char*)(&(sI.sprd)), sizeof(float)); 
					omBin.write((char*)(&(sig.logVolu)), sizeof(float)); 
					omBin.write((char*)(&(sig.logPrice)), sizeof(float)); //3

					omBin.write((char*)(&(sI.sig1[0])), sizeof(float));
					omBin.write((char*)(&(sI.sig1[2])), sizeof(float));
					omBin.write((char*)(&(sI.sig1[10])), sizeof(float));
					omBin.write((char*)(&(sI.sig1[14])), sizeof(float));
					omBin.write((char*)(&(sI.sig1[15])), sizeof(float)); //8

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
					omBin.write((char*)(&(sI.relativeHiLo)), sizeof(float)); // 20 hilo

					omBin.write((char*)(&(sI.sigBook[7])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[8])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[14])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[15])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[16])), sizeof(float)); // 25

					omBin.write((char*)(&(sI.sigBook[17])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[18])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[19])), sizeof(float)); //
					omBin.write((char*)(&(sI.sig1[1])), sizeof(float)); // fillImb
					omBin.write((char*)(&(sI.sigBook[21])), sizeof(float)); // 30
					omBin.write((char*)(&(sI.sigBook[22])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[23])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigIndex1[0])), sizeof(float)); // spxPspx
					omBin.write((char*)(&(sI.sigIndex2[0])), sizeof(float)); // spfPlc
					omBin.write((char*)(&(sI.dswmds)), sizeof(float)); // 35
					omBin.write((char*)(&(sI.dswmdp)), sizeof(float));

					omBin.write((char*)(&(sI.mret5)), sizeof(float));
					omBin.write((char*)(&(sI.mret15)), sizeof(float));
					omBin.write((char*)(&(sI.mret30)), sizeof(float));
					omBin.write((char*)(&(sI.mret120)), sizeof(float)); // 40
					omBin.write((char*)(&(sI.mret600)), sizeof(float));

					omBin.write((char*)(&(sig.hiloQAI)), sizeof(float)); //
					omBin.write((char*)(&(sig.hiloLag1Open)), sizeof(float));
					omBin.write((char*)(&(sig.hiloLag1Rat)), sizeof(float));
					omBin.write((char*)(&(sI.hiloLag1)), sizeof(float)); // 45
					omBin.write((char*)(&(sI.hilo900)), sizeof(float));
					omBin.write((char*)(&(sI.bollinger300)), sizeof(float));
					omBin.write((char*)(&(sI.bollinger900)), sizeof(float));

					float dret = 0.;
					omBin.write((char*)(&sI.dswmdsTop), sizeof(float));
					omBin.write((char*)(&(sI.fIm1)), sizeof(float)); // 50
					omBin.write((char*)(&(sI.sigIndex3[0])), sizeof(float)); // lcPlc
					omBin.write((char*)(&(sI.sigIndex4[0])), sizeof(float)); // spfPlc
					omBin.write((char*)(&(sI.sigIndex5[0])), sizeof(float)); // rusfPspx
					omBin.write((char*)(&(sI.sigIndex6[0])), sizeof(float)); // rusfPlc
					omBin.write((char*)(&(sI.fIm2)), sizeof(float)); // 55
					omBin.write((char*)(&(sI.sigBook[26])), sizeof(float)); //
					omBin.write((char*)(&(sI.sigBook[27])), sizeof(float)); //
					omBin.write((char*)(&target1UH), sizeof(float)); //

					omBin.write((char*)(&(sI.sig10[9])), sizeof(float)); // qI3
					omBin.write((char*)(&(sI.sig10[10])), sizeof(float)); //60 of1
					omBin.write((char*)(&(sI.sig10[11])), sizeof(float)); // of2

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

					if( linMod.om_use_tm_input )
					{
						omBin.write((char*)(&(sig.logMedSprd)), sizeof(float));
						omBin.write((char*)(&(sI.sig10[3])), sizeof(float)); // mret300L
						omBin.write((char*)(&(sI.sig10[5])), sizeof(float)); // mret600L
						omBin.write((char*)(&(sI.sig10[6])), sizeof(float)); // mret1200L
						omBin.write((char*)(&(sI.mret2400L)), sizeof(float)); // m2400L
						omBin.write((char*)(&(sI.mret4800L)), sizeof(float)); // m4800L
						omBin.write((char*)(&(sI.sig10[7])), sizeof(float)); // mretONLag0
						omBin.write((char*)(&(sig.mretIntraLag1)), sizeof(float)); // mretIntraLag1
						omBin.write((char*)(&(sI.voluMom600)), sizeof(float)); // vm600
						omBin.write((char*)(&(sI.voluMom3600)), sizeof(float)); // vm3600
						omBin.write((char*)(&(sI.sig10[0])), sizeof(float)); // qIWt
						omBin.write((char*)(&(sI.sig10[1])), sizeof(float)); // qIMax
						omBin.write((char*)(&(sI.sig10[8])), sizeof(float)); // TOBqI2
						omBin.write((char*)(&(sI.sig10[9])), sizeof(float)); // TOBqI3
						omBin.write((char*)(&(sI.sig10[11])), sizeof(float)); // TOBoff2
						omBin.write((char*)(&(sig.northRST)), sizeof(float)); // northRST
						omBin.write((char*)(&(sig.northTRD)), sizeof(float)); // northTRD
						omBin.write((char*)(&(sig.northBP)), sizeof(float)); // northBP
						omBin.write((char*)(&(sig.hiloQAI)), sizeof(float)); // hiloQAI
						omBin.write((char*)(&(sig.prevDayVolume)), sizeof(float)); // prevDayVolu
						omBin.write((char*)(&(sI.mretOpen)), sizeof(float)); // mretOpen
						omBin.write((char*)(&(sI.quimMax2)), sizeof(float)); // qIMax2
						omBin.write((char*)(&(sig.mretONLag1)), sizeof(float)); // mretONLag1
						omBin.write((char*)(&(sig.mretIntraLag2)), sizeof(float)); // mretIntraLag2
						omBin.write((char*)(&(sI.intraVoluMom)), sizeof(float)); // vmIntra
						omBin.write((char*)(&(sig.sprdOpen)), sizeof(float)); // sprdOpen
						omBin.write((char*)(&(sI.sigBook[14])), sizeof(float)); // BOffmedVol.02
						omBin.write((char*)(&(sI.sigBook[15])), sizeof(float)); // BOffmedVol.04
						omBin.write((char*)(&(sI.sigBook[16])), sizeof(float)); // BOffmedVol.08
						omBin.write((char*)(&(sI.sigBook[17])), sizeof(float)); // BOffmedVol.16
						omBin.write((char*)(&(sI.sigBook[18])), sizeof(float)); // BOffmedVol.32
						omBin.write((char*)(&(sI.sigBook[0])), sizeof(float)); // BqRat1
						omBin.write((char*)(&(sI.sigBook[1])), sizeof(float)); // BqRat2
						omBin.write((char*)(&(sI.sigBook[5])), sizeof(float)); // BqI3					
						omBin.write((char*)(&(sI.sigBook[19])), sizeof(float)); // BmedSprdqI.25
						omBin.write((char*)(&(sI.sigBook[20])), sizeof(float)); // BmedSprdqI.5
						omBin.write((char*)(&(sI.sigBook[24])), sizeof(float)); // BmedSprdqI8
						omBin.write((char*)(&(sI.sigBook[25])), sizeof(float)); // BmedSprdqI16
						omBin.write((char*)(&(sI.mI600)), sizeof(float)); // mI600
						omBin.write((char*)(&(sI.mI3600)), sizeof(float)); // mI3600
						omBin.write((char*)(&(sI.mIIntra)), sizeof(float)); // mIIntra
						omBin.write((char*)(&(sig.hiloLag1Open)), sizeof(float)); // hiloLag1Open
						omBin.write((char*)(&(sig.hiloLag2Open)), sizeof(float)); // hiloLag2Open
						omBin.write((char*)(&(sig.hiloLag2Rat)), sizeof(float)); // hiloLag2Rat
						omBin.write((char*)(&(sig.hiloQAI2)), sizeof(float)); // hiloQAI2
						omBin.write((char*)(&(sI.hiloLag2)), sizeof(float)); // hiloLag2
						omBin.write((char*)(&(sI.hilo900)), sizeof(float)); // hilo900
					}

					// Targets.
					int NH = linMod.nHorizon;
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
		}
		return cntWritten;
	}

	void write_tmTxt_evt(ofstream& tmTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs, int sampleType)
	{
		char chtime[40];
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		const hff::NonLinearModel& nonLinMod = MEnv::Instance()->nonLinearModel;
		const int M = linMod.nHorizon;
		int Npts = sig.sI.size();
		for(int j = 0; j < Npts; ++j)
		{
			const StateInfo& sI = sI;

			int msecs = sI.msso + linMod.openMsecs;
			if( (msecs >= minMsecs && msecs <= maxMsecs) && sI.sampleType & sampleType && sI.valid /*&& sprdOK */) 
			{
				float time = sI.msso / 1000.;
				sprintf(chtime, "%.3f", time);

				double target1 = 0.;
				double bmpred = 0.;

				float psdtarget = sI.target[M] + .5 * sI.target[M + 1];
				float psdtargetuh = sI.targetUH[M] + .5 * sI.targetUH[M + 1];
				float fulltar = target1 + psdtarget; 

				tmTxt << uid;
				tmTxt << "\t" << ticker;
				tmTxt << "\t" << chtime;
				tmTxt << "\t" << sig.logVolu;
				tmTxt << "\t" << sig.logPrice;
				tmTxt << "\t" << sig.logMedSprd; // 5
				tmTxt << "\t" << sI.sig1[14];
				tmTxt << "\t" << sI.sig10[3];
				tmTxt << "\t" << sI.sig10[5];
				tmTxt << "\t" << sI.sig10[6];
				tmTxt << "\t" << sI.mret2400L; // 10
				tmTxt << "\t" << sI.mret4800L;
				tmTxt << "\t" << sI.sig10[7];
				tmTxt << "\t" << sig.mretIntraLag1;
				tmTxt << "\t" << sI.voluMom600;
				tmTxt << "\t" << sI.voluMom3600;  // 15
				tmTxt << "\t" << sI.sig10[0];
				tmTxt << "\t" << sI.sig10[1];
				tmTxt << "\t" << sI.sig10[4]; // hilo
				tmTxt << "\t" << sI.sig10[8];
				tmTxt << "\t" << sI.sig10[9]; // 20
				tmTxt << "\t" << sI.sig10[10];
				tmTxt << "\t" << sI.sig10[11];
				tmTxt << "\t" << sI.sprd;

				tmTxt << "\t" << psdtarget;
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

				tmTxt << "\t" << sig.isSecTypeF;
				tmTxt << "\t" << sig.sprdOpen;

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
				tmTxt << "\t" << sI.sig1[1]; // 65
				tmTxt << "\t" << sI.sig1[2];
			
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
				tmTxt << "\t" << 0.;
				tmTxt << "\t" << sI.sigBook[26]; // 83
				tmTxt << "\t" << sI.sigBook[27];
				tmTxt << "\t" << 0.;

				tmTxt << "\t" << target1;

				tmTxt << "\t" << 0;
				tmTxt << "\t" << sI.sigBook[9];
				tmTxt << "\t" << sI.sigBook[10];
				tmTxt << "\t" << sI.sigBook[11]; // 90
				tmTxt << "\t" << sI.sigBook[12];
				tmTxt << "\t" << sI.sigBook[13];
				tmTxt << "\t" << sI.bollinger1800;
				tmTxt << "\t" << sI.bollinger3600;
				tmTxt << "\t" << 0.;
				tmTxt << "\t" << 0.;
				tmTxt << "\t" << 0.;
				tmTxt << "\n"; 
			}
		}
	}

	int write_tmBin_evt(ofstream& tmBin, ofstream& tmBinTxt, SigC& sig, string uid, string ticker, int minMsecs, int maxMsecs, int sampleType)
	{
		char buf[1000];
		int cntWritten = 0;
		const hff::LinearModel& linMod = MEnv::Instance()->linearModel;
		const hff::NonLinearModel& nonLinMod = MEnv::Instance()->nonLinearModel;
		const int M = linMod.nHorizon;
		int Npts = sig.sI.size();
		for(int j = 0; j < Npts; ++j)
		{
			const StateInfo& sI = sig.sI[j];
			if( sI.sampleType & sampleType && sI.validTm )
			{
				int msecs = sI.msso + linMod.openMsecs;
				if(msecs >= minMsecs && msecs <= maxMsecs)
				{
					++cntWritten;

					float time = sI.msso / 1000.;
					float target1 = 0.;
					float bmpred = sI.bmpred;
					for( int iT = 0; iT < linMod.nHorizon; ++iT )
						target1 += sI.target[iT];
					float ompred = bmpred;

					float target10 = sI.target[M];
					float psdtar = sI.target[M] + 0.5 * sI.target[M + 1];
					float psdbmpred40 = 0.;
					float tar60Intra = sI.target[M] + 0.5 * sI.target[M + 1] + 0.125 * sI.target60Intra;
					float tar60Intra2 = sI.target[M] + 0.5 * sI.target[M + 1] + 0.0625 * sI.target60Intra;
					float restar = target1 - bmpred + psdtar;
					float notused = 0.;

					sprintf(buf, "%s\t%s\t%d.%03d\t%.2f\t%f\t%f\t%.2f\n", uid.c_str(), ticker.c_str(), sI.msso/1000, sI.msso%1000, sI.bsize, sI.bid, sI.ask, sI.asize);
					tmBinTxt << buf; 
										
					tmBin.write((char*)(&time), sizeof(float)); 
					tmBin.write((char*)(&(sig.logVolu)), sizeof(float)); 
					tmBin.write((char*)(&(sig.logPrice)), sizeof(float)); 
					tmBin.write((char*)(&(sig.logMedSprd)), sizeof(float));

					tmBin.write((char*)(&(sI.sig1[14])), sizeof(float)); // mret300
					tmBin.write((char*)(&(sI.sig10[3])), sizeof(float)); // mret300L // 5
					tmBin.write((char*)(&(sI.sig10[5])), sizeof(float)); // mret600L
					tmBin.write((char*)(&(sI.sig10[6])), sizeof(float)); // mret1200L
					tmBin.write((char*)(&(sI.mret2400L)), sizeof(float)); // m2400L
					tmBin.write((char*)(&(sI.mret4800L)), sizeof(float)); // m4800L
					tmBin.write((char*)(&(sI.sig10[7])), sizeof(float)); // mretONLag0 // 10
					tmBin.write((char*)(&(sig.mretIntraLag1)), sizeof(float)); // mretIntraLag1

					tmBin.write((char*)(&(sI.voluMom600)), sizeof(float)); // vm600
					tmBin.write((char*)(&(sI.voluMom3600)), sizeof(float)); // vm3600

					tmBin.write((char*)(&(sI.sig10[0])), sizeof(float)); // qIWt
					tmBin.write((char*)(&(sI.sig10[1])), sizeof(float)); // qIMax // 15
					tmBin.write((char*)(&(sI.sig10[4])), sizeof(float)); // hilo
					tmBin.write((char*)(&(sI.sig10[8])), sizeof(float)); // TOBqI2
					tmBin.write((char*)(&(sI.sig10[9])), sizeof(float)); // TOBqI3
					tmBin.write((char*)(&(sI.sig10[10])), sizeof(float)); // TOBoff1
					tmBin.write((char*)(&(sI.sig10[11])), sizeof(float)); // TOBoff2 // 20
					tmBin.write((char*)(&(sI.sprd)), sizeof(float)); // sprd

					// 40 min
					tmBin.write((char*)(&psdtar), sizeof(float)); // tar
					tmBin.write((char*)(&psdbmpred40), sizeof(float)); // zero.

					// 10 min
					float tmp = 0.;
					tmBin.write((char*)(&(sI.mI600)), sizeof(float)); // mI600
					tmBin.write((char*)(&(sI.mI3600)), sizeof(float)); // mI3600 // 25
					tmBin.write((char*)(&(sI.mIIntra)), sizeof(float)); // mIIntra
					tmBin.write((char*)(&tmp), sizeof(float)); // tar5
					tmBin.write((char*)(&tmp), sizeof(float)); // tar10
					tmBin.write((char*)(&tmp), sizeof(float)); // tar60

					tmBin.write((char*)(&(sI.sigBook[0])), sizeof(float)); // BqRat1
					tmBin.write((char*)(&(sI.sigBook[1])), sizeof(float)); // BqRat2
					tmBin.write((char*)(&(sI.sigBook[2])), sizeof(float)); // BsRat1
					tmBin.write((char*)(&(sI.sigBook[3])), sizeof(float)); // BsRat2

					tmBin.write((char*)(&(sig.exchange)), sizeof(float)); // exchange
					tmBin.write((char*)(&(sig.northRST)), sizeof(float)); // northRST
					tmBin.write((char*)(&(sig.northTRD)), sizeof(float)); // northTRD
					tmBin.write((char*)(&(sig.northBP)), sizeof(float)); // northBP
					tmBin.write((char*)(&(sig.hiloQAI)), sizeof(float)); // hiloQAI
					tmBin.write((char*)(&(sig.avgDlyVolat)), sizeof(float)); // medVolat
					tmBin.write((char*)(&(sig.prevDayVolume)), sizeof(float)); // prevDayVolu
					tmBin.write((char*)(&(sI.mretOpen)), sizeof(float)); // mretOpen
					tmBin.write((char*)(&(sI.quimMax2)), sizeof(float)); // qIMax2
					tmBin.write((char*)(&(sig.mretONLag1)), sizeof(float)); // mretONLag1
					tmBin.write((char*)(&(sig.mretIntraLag2)), sizeof(float)); // mretIntraLag2
					tmBin.write((char*)(&(sI.intraVoluMom)), sizeof(float)); // vmIntra

					tmBin.write((char*)(&ompred), sizeof(float)); // ompred
					tmBin.write((char*)(&(sig.isSecTypeF)), sizeof(float)); // isSecTypeF 47
					tmBin.write((char*)(&(sI.targetClose)), sizeof(float)); // intraTar

					tmBin.write((char*)(&tar60Intra), sizeof(float)); // tar1060Intra

					tmBin.write((char*)(&(sig.sprdOpen)), sizeof(float)); // sprdOpen

					tmBin.write((char*)(&(sI.sigBook[4])), sizeof(float)); // BqI2
					tmBin.write((char*)(&(sI.sigBook[5])), sizeof(float)); // BqI3					
					tmBin.write((char*)(&(sI.sigBook[6])), sizeof(float)); // Boff1
					tmBin.write((char*)(&(sI.sigBook[7])), sizeof(float)); // Boff2
					tmBin.write((char*)(&(sI.sigBook[8])), sizeof(float)); // BOffmedVol.01

					tmBin.write((char*)(&(sI.sig1[1])), sizeof(float)); // fillImb
					tmBin.write((char*)(&(sI.sig1[2])), sizeof(float)); // mret60
					
					tmBin.write((char*)(&(sI.sigBook[26])), sizeof(float)); // BOffmedVol.0025
					tmBin.write((char*)(&(sI.sigBook[27])), sizeof(float)); // BOffmedVol.005
				
					tmBin.write((char*)(&tar60Intra2), sizeof(float)); // tar1060Intra2 // 60
					
					tmBin.write((char*)(&(sI.sigBook[14])), sizeof(float)); // BOffmedVol.02
					tmBin.write((char*)(&(sI.sigBook[15])), sizeof(float)); // BOffmedVol.04
					tmBin.write((char*)(&(sI.sigBook[16])), sizeof(float)); // BOffmedVol.08
					tmBin.write((char*)(&(sI.sigBook[17])), sizeof(float)); // BOffmedVol.16
					tmBin.write((char*)(&(sI.sigBook[18])), sizeof(float)); // BOffmedVol.32
					tmBin.write((char*)(&(sI.sigBook[19])), sizeof(float)); // BmedSprdqI.25
					tmBin.write((char*)(&(sI.sigBook[20])), sizeof(float)); // BmedSprdqI.5
					tmBin.write((char*)(&(sI.sigBook[21])), sizeof(float)); // BmedSprdqI1
					tmBin.write((char*)(&(sI.sigBook[22])), sizeof(float)); // BmedSprdqI2
					tmBin.write((char*)(&(sI.sigBook[23])), sizeof(float)); // BmedSprdqI4
					tmBin.write((char*)(&(sI.sigBook[24])), sizeof(float)); // BmedSprdqI8
					tmBin.write((char*)(&(sI.sigBook[25])), sizeof(float)); // BmedSprdqI16

					tmBin.write((char*)(&bmpred), sizeof(float)); // omlinpred
					tmBin.write((char*)(&restar), sizeof(float)); // totaltar

					tmBin.write((char*)(&notused), sizeof(float)); // minTick 75
					tmBin.write((char*)(&notused), sizeof(float)); // logDolVolu
					tmBin.write((char*)(&notused), sizeof(float)); // logDolPrice

					tmBin.write((char*)(&(sig.hiloLag1Open)), sizeof(float)); // hiloLag1Open
					tmBin.write((char*)(&(sig.hiloLag2Open)), sizeof(float)); // hiloLag2Open
					tmBin.write((char*)(&(sig.hiloLag1Rat)), sizeof(float)); // hiloLag1Rat 80
					tmBin.write((char*)(&(sig.hiloLag2Rat)), sizeof(float)); // hiloLag2Rat
					tmBin.write((char*)(&(sig.hiloQAI2)), sizeof(float)); // hiloQAI2

					tmBin.write((char*)(&(sI.hiloLag1)), sizeof(float)); // hiloLag1
					tmBin.write((char*)(&(sI.hiloLag2)), sizeof(float)); // hiloLag2
					tmBin.write((char*)(&(sI.hilo900)), sizeof(float)); // hilo900
					tmBin.write((char*)(&(sI.bollinger300)), sizeof(float)); // bollinger300
					tmBin.write((char*)(&(sI.bollinger900)), sizeof(float)); // bollinger900
					tmBin.write((char*)(&sI.dswmds), sizeof(float));
					tmBin.write((char*)(&sI.dswmdp), sizeof(float));	// notused
					tmBin.write((char*)(&(sI.targetClose)), sizeof(float)); // tarClose 90
					tmBin.write((char*)(&sig.tarON), sizeof(float)); // tarON
					tmBin.write((char*)(&(sI.isExp)), sizeof(float)); // notused
					tmBin.write((char*)(&notused), sizeof(float)); //notused
					tmBin.write((char*)(&notused), sizeof(float)); //notused

					tmBin.write((char*)(&(sI.sigBook[9])), sizeof(float)); // BmedSprdqIWt1	95			
					tmBin.write((char*)(&(sI.sigBook[10])), sizeof(float)); // BmedSprdqIWt2					
					tmBin.write((char*)(&(sI.sigBook[11])), sizeof(float)); // BmedSprdqIWt4					
					tmBin.write((char*)(&(sI.sigBook[12])), sizeof(float)); // BmedSprdqIWt8					
					tmBin.write((char*)(&(sI.sigBook[13])), sizeof(float)); // BmedSprdqIWt16					
					tmBin.write((char*)(&notused), sizeof(float)); //100
					tmBin.write((char*)(&notused), sizeof(float)); 
					tmBin.write((char*)(&notused), sizeof(float)); 
					tmBin.write((char*)(&notused), sizeof(float)); 
					tmBin.write((char*)(&notused), sizeof(float)); 
					tmBin.write((char*)(&(sI.timeFrac)), sizeof(float)); // timeFrac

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
		}
		return cntWritten;
	}
}
