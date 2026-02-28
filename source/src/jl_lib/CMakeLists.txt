set(SOURCES AccMov.cpp Arg.cpp Book.cpp CorrDaily.cpp CorrMov.cpp CrossStat.cpp DayLoop.cpp GapFinder.cpp GCurr.cpp GEX.cpp GODBC.cpp
	GTH.cpp GTS.cpp HConfig.cpp HPreProcessor.cpp IndexBetaInfo.cpp InputCounter.cpp jlutil.cpp jlutil_tickdata.cpp mto.cpp cme.cpp MovWinLinMod.cpp OLS.cpp OLSmov.cpp OLSmovMM.cpp
	OneSecRet.cpp OneDayStat.cpp Random.cpp RICfutures.cpp Sessions.cpp stat_util.cpp TickerSector.cpp MSessions.cpp
	NewsCatRP.cpp NewsCatRPGlobal.cpp QuoteStat.cpp SpreadBook.cpp QueryAggregator.cpp)

add_library(jl_lib ${SOURCES})
install(TARGETS jl_lib DESTINATION lib64)
