# castle_cli 에 입력 파일을 넣어 대화형 메뉴를 끝까지 돌리고, 출력에 기대한 문장이 있는지 확인합니다.
# 사용: cmake -DCLI=<castle_cli> -DINPUT=<입력 파일> -P run_cli_script.cmake
file(REMOVE cli_test.sav cli_test.sav.bak)
execute_process(
  COMMAND ${CLI} --data ${DATA} # COMMAND ${CLI} --data ${DATA} 빌드 인자 구성을 이어감
  INPUT_FILE ${INPUT}
  ENCODING UTF-8
  OUTPUT_VARIABLE output # OUTPUT_VARIABLE output 빌드 인자 구성을 이어감
  ERROR_VARIABLE errors
  RESULT_VARIABLE result)
if(NOT result EQUAL 0) # 빌드 조건에 따라 분기함 (NOT)
  message(FATAL_ERROR "castle_cli exited with ${result}\n${output}\n${errors}")
endif()
foreach(expected IN ITEMS # 목록 항목별로 빌드 처리를 반복함 (expected)
    "숫자를 입력하세요"
    "0부터 21 사이의 숫자를 입력하세요"
    "먼저 새 게임을 시작하거나 불러오세요" # "먼저 새 게임을 시작하거나 불러오세요" 빌드 인자 구성을 이어감
    "0부터 2147483647 사이의 숫자를 입력하세요"
    "0부터 2 사이의 숫자를 입력하세요"
    "새 게임을 시작했습니다" # "새 게임을 시작했습니다" 빌드 인자 구성을 이어감
    "=== 바람언덕 ==="
    "개척지"
    "주민   : 4명" # "주민 : 4명" 빌드 인자 구성을 이어감
    "막사#3 착공 (84,77)"
    "건물: K 영주관"
    "번호  이름" # "번호 이름" 빌드 인자 구성을 이어감
    "번호  종류"
    "어제 하루 장부"
    "지금은 거래할 수 없음" # "지금은 거래할 수 없음" 빌드 인자 구성을 이어감
    "다 지은 시장이 없습니다"
    "지금은 떠돌이 상인이 없습니다"
    "고칠 수 없습니다: 고칠 곳이 없습니다" # "고칠 수 없습니다: 고칠 곳이 없습니다" 빌드 인자 구성을 이어감
    "연구는 도서관·마법 공방·마탑의 실제 근무로"
    "윤작"
    "다음 등급: 촌락" # "다음 등급: 촌락" 빌드 인자 구성을 이어감
    "아직 승급할 수 없습니다"
    "저장: 성공했습니다"
    "'cli_test.sav' 에서 불러왔습니다" # "'cli_test.sav' 에서 불러왔습니다" 빌드 인자 구성을 이어감
    "불러오기 실패: 파일을 열 수 없습니다"
    "안녕히 가세요")
  string(FIND "${output}" "${expected}" position) # 문자열·JSON 필드를 처리함 (FIND)
  if(position EQUAL -1)
    message(FATAL_ERROR "expected text not found: ${expected}\n--- output ---\n${output}\n${errors}")
  endif() # 빌드 조건 분기를 마침
endforeach()

# 두 번째 실행: 저장 도중 꺼진 것처럼 본 파일의 뒤쪽 절반을 잘라 내면, 불러오기가 예비 파일(.bak)을 제안해야 합니다
file(READ cli_test.sav whole)
string(LENGTH "${whole}" whole_length)
math(EXPR half "${whole_length} / 2") # 정수 설정식을 계산함 (EXPR)
string(SUBSTRING "${whole}" 0 ${half} broken)
file(WRITE cli_test.sav "${broken}")
file(WRITE cli_backup_input.txt "13\ncli_test.sav\n1\n0\n") # 파일·경로 생성과 읽기·쓰기를 처리함 (WRITE)
execute_process(
  COMMAND ${CLI} --data ${DATA}
  INPUT_FILE cli_backup_input.txt # INPUT_FILE cli_backup_input.txt 빌드 인자 구성을 이어감
  ENCODING UTF-8
  OUTPUT_VARIABLE output
  ERROR_VARIABLE errors # ERROR_VARIABLE errors 빌드 인자 구성을 이어감
  RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR "castle_cli (backup run) exited with ${result}\n${output}\n${errors}") # 빌드 상태·오류 문구를 출력함 (FATAL_ERROR)
endif()
foreach(expected IN ITEMS
    "불러오기 실패: 세이브 파일이 손상되었습니다" # "불러오기 실패: 세이브 파일이 손상되었습니다" 빌드 인자 구성을 이어감
    "문제가 있는 줄"
    "예비 파일(.bak, 그 전에 저장한 것)은 불러올 수 있습니다"
    "바람언덕 — 1년" # "바람언덕 — 1년" 빌드 인자 구성을 이어감
    "'cli_test.sav.bak' 에서 불러왔습니다"
    "=== 바람언덕 ===")
  string(FIND "${output}" "${expected}" position) # 문자열·JSON 필드를 처리함 (FIND)
  if(position EQUAL -1)
    message(FATAL_ERROR "expected text not found (backup run): ${expected}\n--- output ---\n${output}\n${errors}")
  endif() # 빌드 조건 분기를 마침
endforeach()
file(REMOVE cli_test.sav cli_test.sav.bak cli_backup_input.txt)
message(STATUS "CLI menu script OK") # 빌드 상태·오류 문구를 출력함 (STATUS)
