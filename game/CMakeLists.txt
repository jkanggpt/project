# 화면과 분리된 C 실행 계층은 그래픽 라이브러리 없이도 테스트합니다.
add_library(castle_frontend STATIC src/runtime/path.c src/runtime/session.c src/runtime/combat.c src/runtime/storage.c src/runtime/dragon_profile.c src/render/sprite_layout.c src/render/effects.c src/runtime/loop.c src/render/sky.c)
target_include_directories(castle_frontend PUBLIC src PRIVATE ${PROJECT_SOURCE_DIR}/core/src)
target_link_libraries(castle_frontend PUBLIC castle_core_static PRIVATE castle_warnings) # 타깃이 링크할 라이브러리를 지정함 (castle_frontend)
if(NOT WIN32)
  target_link_libraries(castle_frontend PUBLIC m)
else() # 앞 빌드 조건의 대체 경로를 사용함
  target_link_libraries(castle_frontend PUBLIC shell32)
endif()

if(CASTLE_BUILD_GAME) # 빌드 조건에 따라 분기함 (CASTLE_BUILD_GAME)
  include(${PROJECT_SOURCE_DIR}/cmake/Data.cmake)
  # 컴퓨트 지원 여부가 모호한 설치본 대신 고정한 소스를 같은 설정으로 빌드합니다.
  if(NOT TARGET raylib)
    include(FetchContent)
    if(POLICY CMP0135) # 빌드 조건에 따라 분기함 (POLICY)
      cmake_policy(SET CMP0135 NEW)
    endif()
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE) # 설정값을 변수에 저장함 (BUILD_EXAMPLES)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
    set(SUPPORT_FILEFORMAT_MOD OFF CACHE BOOL "" FORCE) # 설정값을 변수에 저장함 (SUPPORT_FILEFORMAT_MOD)
    set(SUPPORT_FILEFORMAT_XM OFF CACHE BOOL "" FORCE)
    set(SUPPORT_MODULE_RMODELS OFF CACHE BOOL "" FORCE)
    set(SUPPORT_CLIPBOARD_IMAGE OFF CACHE BOOL "" FORCE) # 설정값을 변수에 저장함 (SUPPORT_CLIPBOARD_IMAGE)
    set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
    set(OPENGL_VERSION "4.3" CACHE STRING "" FORCE)
    set(CASTLE_RAYLIB_URL "https://codeload.github.com/raysan5/raylib/tar.gz/refs/tags/5.5") # 설정값을 변수에 저장함 (CASTLE_RAYLIB_URL)
    if(EXISTS "${PROJECT_SOURCE_DIR}/third_party/raylib-5.5.tar.gz")
      set(CASTLE_RAYLIB_URL "${PROJECT_SOURCE_DIR}/third_party/raylib-5.5.tar.gz")
    endif() # 빌드 조건 분기를 마침
    FetchContent_Declare(raylib URL "${CASTLE_RAYLIB_URL}"
      URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e)
    FetchContent_MakeAvailable(raylib) # FetchContent_MakeAvailable 빌드 처리를 수행함 (raylib)
    # 5.5의 설정 파서가 조건부 매크로 양쪽(7/9)을 모두 등록합니다.
    # 켜진 GPU 스키닝 분기의 9를 남겨 외부 코드의 중복 정의를 피합니다.
    get_target_property(CASTLE_RAYLIB_DEFS raylib COMPILE_DEFINITIONS)
    if("MAX_MESH_VERTEX_BUFFERS=9" IN_LIST CASTLE_RAYLIB_DEFS)
      list(FILTER CASTLE_RAYLIB_DEFS EXCLUDE REGEX "^MAX_MESH_VERTEX_BUFFERS=7$") # 빌드용 목록을 추가·검색·정리함 (FILTER)
      set_target_properties(raylib PROPERTIES COMPILE_DEFINITIONS "${CASTLE_RAYLIB_DEFS}")
    endif()
    if(MSVC) # 빌드 조건에 따라 분기함 (MSVC)
      target_compile_options(raylib PRIVATE /utf-8)
      if(TARGET glfw)
        target_compile_options(glfw PRIVATE /utf-8) # 타깃의 컴파일 옵션을 지정함 (glfw)
      endif()
    endif()
  endif() # 빌드 조건 분기를 마침
  add_subdirectory("${PROJECT_SOURCE_DIR}/tools/lighting_lab/gpu" "${PROJECT_BINARY_DIR}/graphics_gpu")
  add_executable(castle_game src/main.c src/ui/widgets.c src/ui/panels.c src/render/world.c src/assets/loader.c src/ui/residents.c src/ui/services.c src/ui/facilities.c
    src/ui/main_menu.c src/ui/tutorial.c) # src/ui/main_menu.c src/ui/tutorial.c) 빌드 인자 구성을 이어감
  target_sources(castle_game PRIVATE src/render/gpu_bridge.c src/render/carried_lights.c src/render/scene_profiles.c
                                     src/review.c)
  target_sources(castle_game PRIVATE src/ui/test_tools.c) # 타깃의 컴파일 소스를 추가함 (castle_game)
  target_sources(castle_game PRIVATE src/ui/achievements.c src/render/work_effects.c)
  target_sources(castle_game PRIVATE src/ui/battle.c src/render/dragon.c src/render/audit.c src/render/loot.c)
  set(CASTLE_GAME_OUTPUT_DIR "" CACHE PATH "실행 중인 게임과 분리할 선택적 검증 출력 폴더") # 설정값을 변수에 저장함 (CASTLE_GAME_OUTPUT_DIR)
  if(CASTLE_GAME_OUTPUT_DIR)
    set_target_properties(castle_game PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CASTLE_GAME_OUTPUT_DIR}")
  endif() # 빌드 조건 분기를 마침
  target_include_directories(castle_game PRIVATE ${PROJECT_SOURCE_DIR}/core/src ${PROJECT_SOURCE_DIR}/cli)
  target_link_libraries(castle_game PRIVATE castle_frontend castle_cli_support castle_gpu raylib castle_warnings)
  if(MINGW) # 빌드 조건에 따라 분기함 (MINGW)
    target_link_options(castle_game PRIVATE -static)
  endif()
  target_link_libraries(castle_game PRIVATE castle_asset_index) # 타깃이 링크할 라이브러리를 지정함 (castle_game)
  add_custom_target(castle_game_assets ALL
    COMMAND ${CMAKE_COMMAND} -DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}/assets -DDESTINATION=$<TARGET_FILE_DIR:castle_game>/assets -DMANIFEST=${CASTLE_ASSET_MANIFEST} -DLIST=${PROJECT_BINARY_DIR}/runtime-assets.txt -P ${PROJECT_SOURCE_DIR}/cmake/CopyAssets.cmake)
  add_dependencies(castle_game castle_game_assets) # 선행 타깃의 완료 순서를 보장함 (castle_game)
  install(TARGETS castle_game RUNTIME DESTINATION . COMPONENT Runtime)
  foreach(asset IN LISTS CASTLE_RUNTIME_ASSET_PATHS)
    get_filename_component(parent "${asset}" DIRECTORY) # 경로의 폴더·이름 구성요소를 읽음 (parent)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/${asset}" DESTINATION "assets/${parent}" COMPONENT Runtime)
  endforeach()
  install(FILES "${CASTLE_ASSET_MANIFEST}" DESTINATION assets COMPONENT Runtime) # 실행 파일·자료의 설치 위치를 지정함 (FILES)
  foreach(data_file IN LISTS CASTLE_DATA_FILES)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/${data_file}" DESTINATION data COMPONENT Runtime)
  endforeach() # 목록 반복 처리를 마침
  install(FILES ${PROJECT_SOURCE_DIR}/CREDITS.md DESTINATION . COMPONENT Runtime)
  install(FILES ${PROJECT_SOURCE_DIR}/docs/PLAYER_GUIDE.md DESTINATION . RENAME README.md COMPONENT Runtime)
  install(FILES ${PROJECT_SOURCE_DIR}/docs/GRAPHICS_INTEGRATION.md DESTINATION . RENAME GRAPHICS.md COMPONENT Runtime) # 실행 파일·자료의 설치 위치를 지정함 (FILES)
  install(FILES ${PROJECT_SOURCE_DIR}/docs/art/game_graphics.png ${PROJECT_SOURCE_DIR}/docs/art/game_graphics_tutorial.png DESTINATION art COMPONENT Runtime)
  if(WIN32)
    install(FILES ${PROJECT_SOURCE_DIR}/tools/graphics/start-game.cmd ${PROJECT_SOURCE_DIR}/tools/graphics/check-graphics.cmd # 실행 파일·자료의 설치 위치를 지정함 (FILES)
                  ${PROJECT_SOURCE_DIR}/tools/graphics/lighting-review.cmd ${PROJECT_SOURCE_DIR}/tools/graphics/benchmark-game.cmd
                  ${PROJECT_SOURCE_DIR}/tools/graphics/benchmark-game.ps1 DESTINATION . COMPONENT Runtime)
  endif() # 빌드 조건 분기를 마침
  if(DEFINED raylib_SOURCE_DIR)
    install(FILES "${raylib_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME raylib.txt COMPONENT Runtime)
    install(FILES "${raylib_SOURCE_DIR}/src/external/glfw/LICENSE.md" DESTINATION licenses RENAME GLFW.txt COMPONENT Runtime) # 실행 파일·자료의 설치 위치를 지정함 (FILES)
  endif()
  if(CASTLE_BUILD_TESTS)
    add_test(NAME native_smoke_20 COMMAND castle_game --smoke-test --days 20 --seed 42 --save-dir "${CMAKE_CURRENT_BINARY_DIR}/smoke_saves") # CTest에 실행할 검사를 등록함 (NAME)
    set_tests_properties(native_smoke_20 PROPERTIES TIMEOUT 600)
    add_test(NAME native_bad_arguments COMMAND castle_game --days abc)
    if(CASTLE_GPU_TESTS) # 빌드 조건에 따라 분기함 (CASTLE_GPU_TESTS)
      add_test(NAME gpu_classic_scene COMMAND ${CMAKE_COMMAND} -DGAME=$<TARGET_FILE:castle_game>
        -DCHECK=$<TARGET_FILE:castle_art_tests> -DASSETS=${CMAKE_CURRENT_SOURCE_DIR}/assets
        -DDATA=${CMAKE_CURRENT_SOURCE_DIR}/data -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR} # -DDATA=${CMAKE_CURRENT_SOURCE_DIR}/data -DOUTPUT=${CMAKE_CURRENT_BINARY_DIR} 빌드 인자 구성을 이어감
        -P ${PROJECT_SOURCE_DIR}/tests/run_classic_scene.cmake)
      set_tests_properties(gpu_classic_scene PROPERTIES TIMEOUT 180 RUN_SERIAL TRUE LABELS gpu)
      add_test(NAME gpu_menu_transitions COMMAND castle_game --gpu-transitions 3 --no-audio --width 800 --height 600) # CTest에 실행할 검사를 등록함 (NAME)
      add_test(NAME gpu_test_tools COMMAND castle_game --test-tools-check 3 --no-audio --width 800 --height 600)
      set_tests_properties(gpu_test_tools PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE LABELS gpu)
      set_tests_properties(gpu_menu_transitions PROPERTIES TIMEOUT 600 RUN_SERIAL TRUE LABELS gpu) # 검사의 제한시간·자원·실패 기대 조건을 지정함 (gpu_menu_transitions)
    endif()
    set_tests_properties(native_bad_arguments PROPERTIES WILL_FAIL TRUE)
  endif() # 빌드 조건 분기를 마침
endif()
