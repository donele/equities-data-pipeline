set(SOURCES BinRead.cpp BReadTSXChara.cpp DayCounter.cpp DBookToBBO.cpp DCharaEA.cpp DLoopLseBBO_n.cpp DLoopTSXChara.cpp
    DLoopTSXtickerHistory.cpp DokLive.cpp DokLive.cpp DokUSbook.cpp DRetMarket.cpp DtickerHistoryEA.cpp LSESecRet.cpp
    Nbbo.cpp OCharaEAbase.cpp OCharaEAsedol.cpp OCharaEAticker.cpp OCharaEAVolat.cpp OCharaHKW.cpp ODayOKMNX.cpp
    ODayOKstock.cpp ODayOKTSX.cpp ODayTSXChara.cpp OOKlive.cpp ORet.cpp ORetLiffe.cpp ORetLSE.cpp ORetMarket.cpp
    ORetMNX.cpp ORetPanEU.cpp ORetTSX.cpp Tob2Nbbo.cpp Trade2Nbbo.cpp TSXDayOK.cpp TSXSecRet.cpp TwentyDays.cpp
    USnbbo.cpp)

add_library(jl_tickData ${SOURCES})
install(TARGETS jl_tickData DESTINATION lib64)
