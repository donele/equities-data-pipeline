set(SOURCES HSecRet.cpp HSecRetIndexFutures.cpp HSecRetMultCap.cpp HSecRetMult.cpp HSecRetMultWrite.cpp)

add_library(HSecRet ${SOURCES})
install(TARGETS HSecRet DESTINATION lib64)
