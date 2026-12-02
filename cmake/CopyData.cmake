include("${CMAKE_CURRENT_LIST_DIR}/Data.cmake")
file(MAKE_DIRECTORY "${DESTINATION}")
foreach(file IN LISTS CASTLE_DATA_FILES) # 목록 항목별로 빌드 처리를 반복함 (file)
  if(NOT EXISTS "${SOURCE}/${file}")
    message(FATAL_ERROR "필수 정의 파일 누락: ${file}")
  endif() # 빌드 조건 분기를 마침
  file(COPY_FILE "${SOURCE}/${file}" "${DESTINATION}/${file}" ONLY_IF_DIFFERENT)
endforeach()
