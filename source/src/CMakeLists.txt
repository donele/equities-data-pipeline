set(SUBDIRS HCore HLib HOrders HTickSeries HSecRet jl_lib jl_mon MCore MFitObj MFitting MFramework MSignal MUtil jl_tickData HModDataOK HModMon gtlib_gui gtlib_fitting)

foreach(lib ${SUBDIRS})
    add_subdirectory(${lib})
endforeach(lib)
