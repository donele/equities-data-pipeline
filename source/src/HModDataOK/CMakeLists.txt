set(SOURCES HDataOK.cpp OKBadSymbols.cpp OKDiscontinuousSymbols.cpp OKTimeStamp.cpp OKBadQuotes.cpp OKContinuous.cpp
    OKEnoughStock.cpp)

add_library(HModDataOK ${SOURCES})
install(TARGETS HModDataOK DESTINATION lib64)
