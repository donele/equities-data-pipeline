set(SOURCES AR.cpp HEnv.cpp HEvent.cpp HInit.cpp HInitModel.cpp HModule.cpp MercatorOrder.cpp pooledar.cpp
    QProfile.cpp QTH1F.cpp TickReader.cpp EurexOrder.cpp)

add_library(HLib ${SOURCES})
install(TARGETS HLib DESTINATION lib64)
