/* storage.c — 한글 사용자·프로젝트 경로를 운영체제 API에서 잃지 않게 변환합니다. */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
#include "storage.h"
#include "platform.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifdef _MSC_VER /* _MSC_VER 정의 여부로 중복 포함·환경 분기를 제어함 */
#pragma warning(push)
#pragma warning(disable : 5105) /* 구형 Windows SDK 헤더에만 적용 */
#endif
/* Windows 기본 형식을 먼저 정의한 뒤 Shell API를 포함합니다. */
#include <windows.h>
#include <shellapi.h>
#ifdef _MSC_VER /* _MSC_VER 정의 여부로 중복 포함·환경 분기를 제어함 */
#pragma warning(pop)
#endif
#else /* 전처리 조건이 거짓인 환경의 구현을 선택함 */
#include <sys/stat.h>
#include <unistd.h>
#ifdef __APPLE__ /* __APPLE__ 정의 여부로 중복 포함·환경 분기를 제어함 */
#include <mach-o/dyld.h>
#endif
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

int game_join_path(char *out, size_t size, const char *dir, const char *name) { /* game_join_path: 버퍼 크기를 확인하며 경로를 결합함 */
    int n = snprintf(out, size, "%s%s%s", dir,
                     dir[0] && dir[strlen(dir) - 1] != '/' && dir[strlen(dir) - 1] != '\\' ? "/" : "", name); /* int n의 초기값·계산식을 이어 구성함 */
    return n >= 0 && (size_t)n < size;
}
int game_make_dirs(const char *path) { /* game_make_dirs: 저장·출력 경로에 필요한 폴더를 생성함 */
    char copy[GAME_PATH_BYTES];
    size_t i, length = strlen(path);
    if (!length || length >= sizeof(copy)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return 0;
    memcpy(copy, path, length + 1);
    for (i = 1; i < length; i++) { /* i = 1부터 i < length 동안 반복함 */
        if (copy[i] == '/' || copy[i] == '\\') {
            char c = copy[i];
            copy[i] = '\0'; /* copy[i]: '\0' 저장 */
            if (!(i == 2 && copy[1] == ':') && platform_make_dir(copy) != 0)
                return 0;
            copy[i] = c; /* copy[i]: c 저장 */
        }
    }
    return platform_make_dir(copy) == 0; /* platform_make_dir(copy) == 0 반환 */
}
int game_user_directory(char *out, size_t size) { /* user 폴더 관련 처리를 수행함 */
#ifdef _WIN32 /* _WIN32 정의 여부로 중복 포함·환경 분기를 제어함 */
    wchar_t wide[GAME_PATH_BYTES];
    char base[GAME_PATH_BYTES];
    DWORD n = GetEnvironmentVariableW(L"APPDATA", wide, GAME_PATH_BYTES); /* n: 초기값으로 GetEnvironmentVariableW 반환값 이용 */
    if (!n || n >= GAME_PATH_BYTES ||
        !WideCharToMultiByte(CP_UTF8, 0, wide, -1, base, sizeof(base), NULL, NULL))
        return 0; /* 0 반환 */
    return game_join_path(out, size, base, "MagicCastle");
#else
    const char *base = getenv("XDG_DATA_HOME"); /* 기준값(base): 초기값으로 getenv 반환값 이용 */
    char fallback[GAME_PATH_BYTES];
    if (!base || !*base) {
        const char *user_home = getenv("HOME"); /* user 집(user_home): 초기값으로 getenv 반환값 이용 */
        if (!user_home || !game_join_path(fallback, sizeof(fallback), user_home, ".local/share"))
            return 0;
        base = fallback; /* 기준값(base): fallback 저장 */
    }
    return game_join_path(out, size, base, "magic-castle");
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
}
int game_executable_directory(char *out, size_t size, const char *argv0) { /* executable 폴더 관련 처리를 수행함 */
    char path[GAME_PATH_BYTES], *slash, *back; /* path[GAME_PATH_BYTES]·slash·back 저장 공간을 선언함 */
#ifdef _WIN32
    wchar_t wide[GAME_PATH_BYTES];
    DWORD n = GetModuleFileNameW(NULL, wide, GAME_PATH_BYTES); /* n: 초기값으로 GetModuleFileNameW 반환값 이용 */
    (void)argv0;
    if (!n || n >= GAME_PATH_BYTES ||
        !WideCharToMultiByte(CP_UTF8, 0, wide, -1, path, sizeof(path), NULL, NULL)) /* if의 조건식에 !WideCharToMultiByte(CP_UTF8, 0, wide, -1, path, sizeof(path), NULL, NULL)) 항목을 결합함 */
        return 0;
#elif defined(__APPLE__)
    uint32_t capacity = (uint32_t)sizeof(path); /* 용량(capacity): 초기값으로 (uint32_t)sizeof(path) 이용 */
    (void)argv0;
    if (_NSGetExecutablePath(path, &capacity) != 0)
        return 0; /* 0 반환 */
#else
    ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (n < 0) { /* n < 0 조건에 따라 분기함 */
        if (strlen(argv0) >= sizeof(path))
            return 0;
        strcpy(path, argv0); /* 널 문자를 포함해 문자열을 복사함 */
    } else
        path[n] = '\0';
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    slash = strrchr(path, '/');
    back = strrchr(path, '\\');
    if (back && (!slash || back > slash)) /* back && (!slash || back > slash) 조건에 따라 분기함 */
        slash = back;
    if (!slash)
        return game_join_path(out, size, ".", ""); /* game_join_path 반환값 반환 */
    *slash = '\0';
    if (strlen(path) >= size)
        return 0; /* 0 반환 */
    strcpy(out, path);
    return 1; /* 1 반환 */
}
void game_settings_graphics_preset(GameSettings *s, int preset) { /* game_settings_graphics_preset 함수의 처리 범위를 정의함 */
    int high = preset >= 3, medium = preset >= 2, enhanced = preset >= 1; /* 상한(high): 초기값으로 preset >= 3, medium = preset >= 2, enhanced = preset >= 1 이용 */
    s->gfx_enhanced = enhanced;
    s->gfx_lights = enhanced;
    s->gfx_cursor_light = enhanced; /* s의 gfx 커서 광원(gfx_cursor_light): enhanced 저장 */
    s->gfx_weather = 1;
    s->gfx_shadows = high ? 2 : medium;
    s->gfx_water = medium; /* s의 gfx 물(gfx_water): medium 저장 */
    s->gfx_smoke = medium;
    s->gfx_foliage = medium;
    s->gfx_grass = high; /* s의 gfx_grass: 상한(high) 저장 */
    s->gfx_clouds = high;
    s->low_effects = !medium; /* s의 하한 효과목록(low_effects): !medium 저장 */
}
int game_settings_graphics_level(const GameSettings *s) { /* game_settings_graphics_level 함수의 처리 범위를 정의함 */
    for (int preset = 0; preset < 4; preset++) { /* int preset = 0부터 preset < 4 동안 반복함 */
        GameSettings probe = *s;
        game_settings_graphics_preset(&probe, preset);
        if (probe.gfx_enhanced == s->gfx_enhanced && probe.gfx_lights == s->gfx_lights && /* probe.gfx_enhanced == s->gfx_enhanced && probe.gfx_lights == s->gfx_lights && 조건에 따라 분기함 */
            probe.gfx_shadows == s->gfx_shadows && probe.gfx_water == s->gfx_water &&
            probe.gfx_clouds == s->gfx_clouds && probe.gfx_weather == s->gfx_weather &&
            probe.gfx_smoke == s->gfx_smoke && probe.gfx_grass == s->gfx_grass && /* if의 조건식에 probe.gfx_smoke == s->gfx_smoke && probe.gfx_grass == s->gfx_grass && 항목을 결합함 */
            probe.gfx_foliage == s->gfx_foliage && probe.gfx_cursor_light == s->gfx_cursor_light)
            return preset; /* preset 반환 */
    }
    return -1; /* -1 반환 */
}
void game_settings_default(GameSettings *s) { /* game_settings_default 함수의 처리 범위를 정의함 */
    s->master_volume = 0.8f; /* s의 master_volume: 0.8f 저장 */
    s->sfx_volume = 0.8f;
    s->fullscreen = 0;
    s->edge_scroll = 1; /* s의 edge 스크롤(edge_scroll): 1 저장 */
    s->ui_scale = 1;
    game_settings_graphics_preset(s, 0);
    s->show_fps = 0; /* s의 표시 fps(show_fps): 0 저장 */
}
/* 그래픽 설정 키와 저장 순서입니다. */
static const char *const graphics_keys[] = {"gfx_lights",       "gfx_shadows", "gfx_water",   "gfx_clouds",
                                            "gfx_weather",      "gfx_smoke",   "gfx_grass",   "gfx_foliage",
                                            "gfx_cursor_light", "show_fps",    "gfx_enhanced"}; /* graphics_keys의 순서에 맞춰 "gfx_cursor_light", "show_fps", "gfx_enhanced"} 초기 데이터를 배치함 */
static int *graphics_field(GameSettings *s, int index) { /* graphics 직종 관련 처리를 수행함 */
    int *fields[] = {&s->gfx_lights,       &s->gfx_shadows, &s->gfx_water,   &s->gfx_clouds,
                     &s->gfx_weather,      &s->gfx_smoke,   &s->gfx_grass,   &s->gfx_foliage, /* int *fields[]의 초기값·계산식을 이어 구성함 */
                     &s->gfx_cursor_light, &s->show_fps,    &s->gfx_enhanced};
    return fields[index]; /* fields[index] 반환 */
}
#define GRAPHICS_KEYS (int)(sizeof(graphics_keys) / sizeof(graphics_keys[0]))
int game_settings_load(GameSettings *s, const char *path) { /* settings 처리를 불러옴 */
    char line[128], key[64], extra;
    float value;
    FILE *file = platform_fopen_utf8(path, "rb"); /* 파일 스트림(file): 초기값으로 한글 경로로 연 파일 스트림 이용 */
    game_settings_default(s);
    if (!file)
        return 0; /* 0 반환 */
    int graphics_seen = 0,weather_policy=0;
    while (fgets(line, sizeof(line), file)) {
        if (sscanf(line, "%63[^=]=%f %c", key, &value, &extra) != 2 || !isfinite(value)) /* sscanf(line, "%63[^=]=%f %c", key, &value, &extra) != 2 || !isfinite(value) 조건에 따라 분기함 */
            continue;
        for (int i = 0; i < GRAPHICS_KEYS; i++)
            if (strcmp(key, graphics_keys[i]) == 0 && (value == 0 || value == 1 || (i == 1 && value == 2))) { /* strcmp(key, graphics_keys[i]) == 0 && (value == 0 || value == 1 || (i == 1 && value == 2)) 조건에 따라 분기함 */
                *graphics_field(s, i) = (int)value;
                graphics_seen |= i != 9; /* graphics_seen: i != 9 비트 표식을 합침 */
            }
        if(strcmp(key,"basic_weather_policy")==0 && value==1)weather_policy=1;
        if (strcmp(key, "master") == 0 && value >= 0 && value <= 1) /* strcmp(key, "master") == 0 && value >= 0 && value <= 1 조건에 따라 분기함 */
            s->master_volume = value;
        else if (strcmp(key, "sfx") == 0 && value >= 0 && value <= 1)
            s->sfx_volume = value; /* s의 sfx_volume: 값(value) 저장 */
        else if (strcmp(key, "fullscreen") == 0 && (value == 0 || value == 1))
            s->fullscreen = (int)value;
        else if (strcmp(key, "edge_scroll") == 0 && (value == 0 || value == 1)) /* 앞 조건이 아니면 strcmp(key, "edge_scroll") == 0 && (value == 0 || value == 1) 조건에 따라 분기함 */
            s->edge_scroll = (int)value;
        else if (strcmp(key, "ui_scale") == 0 && (value == 1 || value == 2))
            s->ui_scale = (int)value; /* s의 화면UI 배율(ui_scale): (int)value 저장 */
        else if (strcmp(key, "low_effects") == 0 && (value == 0 || value == 1))
            s->low_effects = (int)value; /* s의 하한 효과목록(low_effects): (int)value 저장 */
    }
    fclose(file);
    /* 클래식의 기본 밤·날씨는 허용하고 고급 효과만 제한합니다. */
    if (!graphics_seen) game_settings_graphics_preset(s, 0);
    else if (!s->gfx_enhanced) {int weather=weather_policy?s->gfx_weather:1;game_settings_graphics_preset(s,0);s->gfx_weather=weather;}
    return 1; /* 1 반환 */
}
int game_settings_save(const GameSettings *s, const char *path) { /* settings 처리를 저장함 */
    char tmp[GAME_PATH_BYTES]; /* tmp[GAME_PATH_BYTES] 저장 공간을 선언함 */
    FILE *file;
    int ok;
    if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return 0;
    file = platform_fopen_utf8(tmp, "wb");
    if (!file) /* 파일 스트림(file) 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    ok = fprintf(file, "master=%.3f\nsfx=%.3f\nfullscreen=%d\nedge_scroll=%d\nui_scale=%d\nlow_effects=%d\n",
                 (double)s->master_volume, (double)s->sfx_volume, s->fullscreen, s->edge_scroll, s->ui_scale, /* ok의 초기값·계산식을 이어 구성함 */
                 s->low_effects) > 0;
    if(ok)ok=fprintf(file,"basic_weather_policy=1\n")>0;
    GameSettings copy = *s; /* 복사(copy): 초기값으로 s 이용 */
    for (int i = 0; ok && i < GRAPHICS_KEYS; i++)
        ok = fprintf(file, "%s=%d\n", graphics_keys[i], *graphics_field(&copy, i)) > 0;
    if (fclose(file) != 0) /* fclose(file) != 0 조건에 따라 분기함 */
        ok = 0;
    if (ok && platform_replace_file(tmp, path) == 0)
        return 1; /* 1 반환 */
    (void)platform_remove_file(tmp);
    return 0; /* 0 반환 */
}
unsigned char *game_read_bytes(const char *path, int *length) {
    FILE *file = platform_fopen_utf8(path, "rb"); /* 파일 스트림(file): 초기값으로 한글 경로로 연 파일 스트림 이용 */
    long n;
    unsigned char *bytes;
    *length = 0; /* 길이(length): 0 저장 */
    if (!file)
        return NULL;
    if (fseek(file, 0, SEEK_END) != 0 || (n = ftell(file)) < 1 || n > 64 * 1024 * 1024 || /* fseek(file, 0, SEEK_END) != 0 || (n = ftell(file)) < 1 || n > 64 * 1024 * 1024 || 조건에 따라 분기함 */
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL; /* 널 포인터 반환 */
    }
    bytes = (unsigned char *)malloc((size_t)n);
    if (!bytes) { /* 바이트수(bytes) 중 0 또는 널인 값이 있는지 확인함 */
        fclose(file);
        return NULL; /* 널 포인터 반환 */
    }
    if (fread(bytes, 1, (size_t)n, file) != (size_t)n) {
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
        fclose(file);
        return NULL; /* 널 포인터 반환 */
    }
    fclose(file);
    *length = (int)n; /* 길이(length): (int)n 저장 */
    return bytes;
}
int game_write_bytes(const char *path, const void *data, size_t length) { /* game_write_bytes: 바이트 데이터를 파일에 기록함 */
    FILE *file = platform_fopen_utf8(path, "wb");
    int ok;
    if (!file) /* 파일 스트림(file) 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    ok = fwrite(data, 1, length, file) == length;
    if (fclose(file) != 0) /* fclose(file) != 0 조건에 따라 분기함 */
        ok = 0;
    return ok; /* 성공여부(ok) 반환 */
}
unsigned long long game_file_modified(const char *path) {
#ifdef _WIN32 /* _WIN32 정의 여부로 중복 포함·환경 분기를 제어함 */
    wchar_t wide[GAME_PATH_BYTES];
    WIN32_FILE_ATTRIBUTE_DATA data;
    ULARGE_INTEGER t; /* t 저장 공간을 선언함 */
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, GAME_PATH_BYTES) ||
        !GetFileAttributesExW(wide, GetFileExInfoStandard, &data))
        return 0; /* 0 반환 */
    t.LowPart = data.ftLastWriteTime.dwLowDateTime;
    t.HighPart = data.ftLastWriteTime.dwHighDateTime;
    return t.QuadPart; /* t의 QuadPart 반환 */
#else
    struct stat data;
    return stat(path, &data) == 0 ? (unsigned long long)data.st_mtime : 0; /* stat(path, &data) == 0 ? (unsigned long long)data.st_mtime : 0 반환 */
#endif
}

void game_arguments_free(GameArguments *args) { /* game_arguments_free: 해석한 실행 인자용 메모리를 해제함 */
    int i;
    for (i = 0; i < args->count; i++)
        free(args->values[i]); /* args->values[i]의 동적 메모리를 해제함 */
    free(args->values);
    memset(args, 0, sizeof(*args)); /* 실행인자(args) 메모리를 0으로 채움 */
}
int game_arguments(GameArguments *out, int argc, char **argv) { /* game_arguments 함수의 처리 범위를 정의함 */
    int i; /* i 저장 공간을 선언함 */
    memset(out, 0, sizeof(*out));
#ifdef _WIN32
    { /* fields의 순서에 맞춰 { 초기 데이터를 배치함 */
        wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &argc);
        (void)argv;
        if (!wide) /* wide 중 0 또는 널인 값이 있는지 확인함 */
            return 0;
        out->values = (char **)calloc((size_t)argc + 1, sizeof(char *));
        out->count = argc; /* out의 개수(count): 실행인자수(argc) 저장 */
        if (!out->values) {
            LocalFree(wide);
            out->count = 0; /* out의 개수(count): 0 저장 */
            return 0;
        }
        for (i = 0; i < argc; i++) { /* i = 0부터 i < argc 동안 반복함 */
            int n = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
            if (n < 1) {
                LocalFree(wide); /* LocalFree 함수를 호출함 */
                game_arguments_free(out);
                return 0; /* 0 반환 */
            }
            out->values[i] = (char *)malloc((size_t)n);
            if (!out->values[i]) { /* !out->values[i] 조건에 따라 분기함 */
                LocalFree(wide);
                game_arguments_free(out);
                return 0; /* 0 반환 */
            }
            (void)WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, out->values[i], n, NULL, NULL); /* WideCharToMultiByte 함수를 호출함 */
        }
        LocalFree(wide); /* LocalFree 함수를 호출함 */
    }
#else
    out->values = (char **)calloc((size_t)argc + 1, sizeof(char *)); /* out의 값목록(values): 0으로 채워 할당한 메모리 포인터 저장 */
    out->count = argc;
    if (!out->values) {
        out->count = 0; /* out의 개수(count): 0 저장 */
        return 0;
    }
    for (i = 0; i < argc; i++) { /* i = 0부터 i < argc 동안 반복함 */
        out->values[i] = (char *)malloc(strlen(argv[i]) + 1);
        if (!out->values[i]) {
            game_arguments_free(out); /* 해석한 실행 인자용 메모리를 해제함 */
            return 0;
        }
        strcpy(out->values[i], argv[i]); /* 널 문자를 포함해 문자열을 복사함 */
    }
#endif
    return 1; /* 1 반환 */
}
