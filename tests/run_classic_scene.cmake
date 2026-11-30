execute_process(COMMAND "${GAME}" --assets "${ASSETS}" --data "${DATA}" --save-dir "${OUTPUT}/classic-scene-saves"
  --no-audio --graphics classic --width 800 --height 600 --screen game --screenshot "${OUTPUT}/classic-scene.png"
  RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "클래식 장면 실행 실패: ${result}")
endif()
execute_process(COMMAND "${CHECK}" "${ASSETS}" --classic-scene "${OUTPUT}/classic-scene.png" RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "클래식 지형·물체 표시 검사 실패: ${result}")
endif()
