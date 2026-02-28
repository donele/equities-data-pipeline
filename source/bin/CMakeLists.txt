set(t_bins testCpp11 testHeap mytest testString)
set(simple_bins tickDataDump compPred compSig db get_idate merge_us_book dataOK tsx_mnx_1sec market_stat)
set(model_bins mx checkParams)
set(h_bins hf nbbo usTob2Nbbo hDataOK hMon retKR retEU retAsia)
set(root_bins guiTest guiBidAsk bboComp)
set(all_bins ${t_bins} ${simple_bins} ${model_bins} ${h_bins} ${root_bins})

set(JL_LIBRARIES jl_lib jl_tickData gtlib_fitting)
set(JLROOT_LIBRARIES gtlib_gui jl_mon)
set(MODEL_LIBRARIES MCore MFitObj MFitting MFramework MSignal MUtil)
set(H_LIBRARIES HCore HLib HOrders HTickSeries HModDataOK HModMon HSecRet)
set(MM_LIBRARIES tickdata optionclasses)
set(COMMON_LIBRARIES ${JL_LIBRARIES} ${MM_LIBRARIES} ${Boost_LIBRARIES})


foreach(bin ${all_bins})
  add_executable(${bin} ${bin}.cpp)
  install(TARGETS ${bin} DESTINATION bin)
endforeach(bin)


foreach(bin ${t_bins} ${simple_bins})
	target_link_libraries(${bin} ${COMMON_LIBRARIES})
endforeach(bin)

foreach(bin ${model_bins})
	target_link_libraries(${bin} ${COMMON_LIBRARIES} ${MODEL_LIBRARIES})
endforeach(bin)

foreach(bin ${h_bins})
	target_link_libraries(${bin} ${COMMON_LIBRARIES} ${MODEL_LIBRARIES} ${H_LIBRARIES} ${JLROOT_LIBRARIES} ${ROOT_LIBRARIES})
endforeach(bin)

foreach(bin ${root_bins})
	target_link_libraries(${bin} ${COMMON_LIBRARIES} ${JLROOT_LIBRARIES} ${ROOT_LIBRARIES})
endforeach(bin)
