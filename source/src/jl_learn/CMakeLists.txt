set(SOURCES Bpnn0.cpp BPTT.cpp Butil.cpp GenBPNN.cpp NN.cpp NN_bpnn.cpp NN_bptt.cpp NN_bptt_tanh.cpp NNobj.cpp
    Random.cpp RLfeeder.cpp RLmodel.cpp RLobj.cpp RmLin.cpp) 

add_library(jl_learn ${SOURCES})
link_directories(${PROJECT_SOURCE_DIR})
