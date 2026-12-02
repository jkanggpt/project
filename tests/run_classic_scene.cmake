execute_process(COMMAND "${GAME}" --assets "${ASSETS}" --data "${DATA}" --save-dir "${OUTPUT}/classic-scene-saves"
  --no-audio --graphics classic --width 800 --height 600 --screen game --screenshot "${OUTPUT}/classic-scene.png"
  RESULT_VARIABLE result) # RESULT_VARIABLE result) 빌드 인자 구성을 이어감
if(NOT result EQUAL 0)
  message(FATAL_ERROR "클래식 장면 실행 실패: ${result}")
endif() # 빌드 조건 분기를 마침
execute_process(COMMAND "${CHECK}" "${ASSETS}" --classic-scene "${OUTPUT}/classic-scene.png" RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "클래식 지형·물체 표시 검사 실패: ${result}") # 빌드 상태·오류 문구를 출력함 (FATAL_ERROR)
endif()
