# castle_cli — 공개 API 만 써서 진짜 게임을 돌리는 콘솔 프런트엔드 (선생님 시연, 테스트, 밸런스 시뮬레이터)
add_library(castle_cli_support STATIC format.c sim.c expansion_bot.c fortification_plan.c)
target_include_directories(castle_cli_support PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(castle_cli_support PRIVATE ${PROJECT_SOURCE_DIR}/core/src) # 타깃의 헤더 검색 경로를 지정함 (castle_cli_support)
target_include_directories(castle_cli_support PRIVATE ${PROJECT_SOURCE_DIR}/game/src)
target_link_libraries(castle_cli_support PUBLIC castle_core_static castle_frontend PRIVATE castle_warnings)
if(CASTLE_BUILD_CLI) # 빌드 조건에 따라 분기함 (CASTLE_BUILD_CLI)
add_executable(castle_cli main.c commands.c console.c)
target_link_libraries(castle_cli PRIVATE castle_cli_support castle_warnings)
if(MINGW) # 빌드 조건에 따라 분기함 (MINGW)
  # 선생님 컴퓨터에서 MinGW DLL 없이 실행되도록
  target_link_options(castle_cli PRIVATE -static)
endif()
endif() # 빌드 조건 분기를 마침
