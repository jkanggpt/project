# cmake -DGAME=<castle_game> -DOUT=<폴더> -P tools/screenshots.cmake
if(NOT DEFINED GAME OR NOT DEFINED OUT)
  message(FATAL_ERROR "GAME 실행 파일과 OUT 출력 폴더를 지정하세요")
endif() # 빌드 조건 분기를 마침
file(MAKE_DIRECTORY "${OUT}")
foreach(screen title game villagers rotations research rank market load)
  execute_process(COMMAND "${GAME}" --screenshot "${OUT}/${screen}.png" --screen "${screen}" --no-audio # 검증·자료 준비용 외부 명령을 실행함 (COMMAND)
    RESULT_VARIABLE result TIMEOUT 60 ENCODING UTF-8)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "C 게임 스크린숏 실패: ${screen} (${result})") # 빌드 상태·오류 문구를 출력함 (FATAL_ERROR)
  endif()
endforeach()
