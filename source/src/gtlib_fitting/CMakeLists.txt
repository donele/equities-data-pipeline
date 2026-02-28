set(SOURCES BoostedDecisionTree.cpp DecisionTree.cpp DecisionTreeRegression.cpp FitData.cpp Fitter.cpp fittingObjs.cpp PerfBoost.cpp TargetInfo.cpp)

add_library(gtlib_fitting ${SOURCES})
install(TARGETS gtlib_fitting DESTINATION lib64)
