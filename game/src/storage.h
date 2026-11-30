/* storage.h — UTF-8 경로, 사용자 저장 폴더, 설정. 그래픽 라이브러리와 독립적입니다. */
#ifndef CASTLE_GAME_STORAGE_H
#define CASTLE_GAME_STORAGE_H
#include <stddef.h>
#define GAME_PATH_BYTES 2048
typedef struct GameSettings {
    float master_volume, sfx_volume;
    int fullscreen, edge_scroll, ui_scale, low_effects;
    /* 그래픽 설정(1 켜짐). 지역 불빛·그림자(0 끔, 1 간단, 2 자세히)·물 효과·구름 세부·비와 눈·굴뚝 연기·
       움직이는 풀·나무 흔들림·커서 불빛과 초당 프레임 표시입니다. gfx_enhanced가0인 클래식에서는 환경
       효과를 사용할 수 없으며 low_effects는 추가 그래픽 모드의 효과 양을 줄입니다. */
    int gfx_lights, gfx_shadows, gfx_water, gfx_clouds, gfx_weather, gfx_smoke, gfx_grass, gfx_foliage;
    int gfx_cursor_light, gfx_enhanced, show_fps;
} GameSettings;
/* 그래픽 사전 설정: 0 클래식 원화, 1 낮음, 2 보통, 3 높음. 일치하지 않으면 -1입니다. */
void game_settings_graphics_preset(GameSettings *settings, int preset);
int game_settings_graphics_level(const GameSettings *settings);
int game_join_path(char *out, size_t size, const char *dir, const char *name);
int game_make_dirs(const char *path);
int game_user_directory(char *out, size_t size);
int game_executable_directory(char *out, size_t size, const char *argv0);
void game_settings_default(GameSettings *settings);
int game_settings_load(GameSettings *settings, const char *path);
int game_settings_save(const GameSettings *settings, const char *path);
unsigned char *game_read_bytes(const char *path, int *length);
int game_write_bytes(const char *path, const void *data, size_t length);
unsigned long long game_file_modified(const char *path);
typedef struct GameArguments {
    int count;
    char **values;
} GameArguments;
int game_arguments(GameArguments *out, int argc, char **argv);
void game_arguments_free(GameArguments *args);
#endif
