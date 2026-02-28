set(LIBNAME MFramework)
set(SOURCES fitPath.cpp MEnv.cpp MEvent.cpp MInitFut.cpp MInitModel.cpp MModuleBase.cpp MSelectTickers.cpp)

add_library(${LIBNAME} ${SOURCES})
install(TARGETS ${LIBNAME} DESTINATION lib64)
