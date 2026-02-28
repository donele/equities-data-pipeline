set(LIBNAME MSignal)
set(SOURCES flt.cpp IndexInputMaker.cpp MFitIndexAR.cpp MFitIndexOLS.cpp MFitIndexOLSTest.cpp MMakeBeta.cpp MMakeBetaTest.cpp MMakeHedgeAt.cpp MMakeHedge.cpp MMakePredIndex.cpp MMakePredIndexOLS.cpp MMakePredIndexOLSTest.cpp MMakeSample_at.cpp MMakeSample.cpp MMakeSampleEvt.cpp MMergePred.cpp MPasteSample.cpp MReadBeta.cpp MReadChara.cpp MReadNews.cpp MReadOrder.cpp MSampleFilterNews.cpp MSimComp.cpp MTickRead.cpp MTickReadIndex.cpp MTickReadSimple.cpp MWriteFilters.cpp MWriteWeightsTest.cpp sig_at.cpp sig.cpp SignalCalculator.cpp SigSet.cpp writeSig_at.cpp writeSig.cpp)

add_library(${LIBNAME} ${SOURCES})
install(TARGETS ${LIBNAME} DESTINATION lib64)
