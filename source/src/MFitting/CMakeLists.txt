set(LIBNAME MFitting)
set(SOURCES MFitISLE.cpp MFitNonLinMod.cpp MFitter.cpp MModuleExample.cpp MPsedoTradeAdapt.cpp MPseudoTradeAdaptVol.cpp MPseudoTradeAuction.cpp MPseudoTrade.cpp MPseudoTradeMM.cpp MPseudoTradePred.cpp MPseudoTradePrep.cpp MPseudoTradeProfile.cpp MPseudoTradeRestore.cpp MReadSample.cpp MReadSignal.cpp MReadSignalON.cpp MReadTickerState.cpp MWriteTree.cpp TickerPosition.cpp MAnalyze.cpp)

add_library(${LIBNAME} ${SOURCES})
install(TARGETS ${LIBNAME} DESTINATION lib64)
