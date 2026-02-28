set(LIBNAME gtlib_gui)
set(SOURCES MyMainFrame.cpp BidAskFrame.cpp)
ROOT_GENERATE_DICTIONARY(${LIBNAME}_dict MyMainFrame.h BidAskFrame.h LINKDEF ${LIBNAME}_linkdef.h)
set(DICTS ${LIBNAME}_dict.cxx)

add_library(${LIBNAME} ${SOURCES} ${DICTS})
install(TARGETS ${LIBNAME} DESTINATION lib64)
