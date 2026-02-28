set(SOURCES HFillTime.cpp HMercatorTrades.cpp HOrderSumm.cpp HOrderSummRead_test.cpp HFillTimeHist.cpp
HOrdersCouldHaveUsedNews.cpp HOrderSummRead.cpp HTradeAna.cpp
HCloseToCloseAna.cpp
HEurexRead.cpp
HMarketMakingSpeed.cpp
HOrderAna.cpp
HOrderSumm.cpp
HReturnAna.cpp
HTradeAnaProfile.cpp
HTradeAnaVolume.cpp)

add_library(HOrders ${SOURCES})
install(TARGETS HOrders DESTINATION lib64)
