set(SOURCES Bin.cpp BinEUbase.cpp BinEUBook.cpp BinEUBookTrade.cpp BinEUChara.cpp BinEUquote.cpp BinEUtrade.cpp
    BinLiffe.cpp BinLiffeBase.cpp BinLiffeBulk.cpp BinLiffeWeb.cpp BinLseBookOnly.cpp BinLseChara.cpp BinLseTrade.cpp
    BinReuterBase.cpp BinReuterBook.cpp BinReuterTradeQuote.cpp BinTSEBase.cpp BinTSEBook.cpp BinTSETradeQuote.cpp
    BinXetraBase.cpp BinXetraQuote.cpp BinXetraTrade.cpp DBinReuters.cpp DBookBBOTSE.cpp euBook.cpp lseBook.cpp
    RIChistory.cpp tickDataUtil.cpp) 

add_library(jl_bin ${SOURCES})
link_directories(${PROJECT_SOURCE_DIR})
