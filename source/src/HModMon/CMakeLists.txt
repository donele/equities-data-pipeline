set(SOURCES HMon.cpp)

add_library(HModMon ${SOURCES})
install(TARGETS HModMon DESTINATION lib64)
