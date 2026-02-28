set(SOURCES FindReturns.cpp HTickRead.cpp HTickReadM.cpp HTickSeriesHedge.cpp HTickSeriesQuote.cpp TickSeriesFtns.cpp
    HTickLoad.cpp HTickReadIndex.cpp HTickSeries.cpp HTickSeriesNews.cpp HTickSeriesTrade.cpp) 

add_library(HTickSeries ${SOURCES})
install(TARGETS HTickSeries DESTINATION lib64)
