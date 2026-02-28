set(SOURCES DiffQuote.cpp OdiffQuote.cpp)

add_library(jl_mon ${SOURCES})
install(TARGETS jl_mon DESTINATION lib64)
