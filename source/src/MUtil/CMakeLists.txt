set(LIBNAME MUtil)
set(SOURCES AnaObject.cpp ARMulti.cpp BiLinearModel.cpp BiLinearModelE.cpp BiLinearModelN.cpp BiLinearModelV.cpp BiLinearModelWeights.cpp DStats.cpp FutSigPar.cpp hff.cpp mFtns.cpp modelDef.cpp NFHedge.cpp TickSources.cpp)

add_library(${LIBNAME} ${SOURCES})
install(TARGETS ${LIBNAME} DESTINATION lib64)
