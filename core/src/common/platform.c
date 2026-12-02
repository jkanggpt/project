/*
 * platform.c — 파일 처리 감싸개 (설명은 platform.h)
 *
 * Windows 와 그 밖의 운영체제(Linux, macOS) 구현이 #ifdef 로 나뉩니다.
 * Linux 에서는 Windows 쪽을 실행할 수 없으므로, MinGW 교차 컴파일과 GitHub Actions 의 Windows 작업이
 * 한글 경로 테스트로 이 부분을 확인합니다.
 */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
/* -std=c11 (확장 끔) 에서도 mkdir, stat 같은 POSIX 함수를 쓰기 위해 */
#define _POSIX_C_SOURCE 200809L
#endif

#include "platform.h" /* platform.h의 선언을 이용함 */

#include <string.h>

#include "mem.h"

#ifdef _WIN32 /* _WIN32 정의 여부로 중복 포함·환경 분기를 제어함 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
#ifdef _MSC_VER
/* 구형 Windows SDK 10.0.19041 헤더의 매크로 경고만 한정해 제외합니다. */
#pragma warning(push)
#pragma warning(disable : 5105)
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
#include <windows.h>
#ifdef _MSC_VER
#pragma warning(pop) /* #pragma warning(pop) 컴파일 지시를 적용함 */
#endif

/* UTF-8 경로를 UTF-16 으로 바꾼 결과.
 * 보통 길이의 경로는 구조체 안의 배열(스택)에 담고, 아주 긴 경로만 힙에 할당합니다.
 * 그래서 메모리가 부족해도 흔한 경로는 열 수 있고, 오류도 "파일을 못 엶"으로 잘못 보고되지 않습니다. */
typedef struct WideText {
    wchar_t local[MAX_PATH + 1];
    wchar_t *heap; /* 힙(heap) 저장 공간을 선언함 */
    wchar_t *text; /* local 또는 heap 을 가리킴. 실패하면 NULL */
} WideText;

/* 성공하면 1. 실패(잘못된 UTF-8, 메모리 부족)하면 0 이고 wide->text 는 NULL */
static int wide_begin(WideText *wide, const char *utf8) { /* wide 처리를 시작함 */
    int length;

    wide->heap = NULL; /* wide의 힙(heap): 널 포인터 저장 */
    wide->text = NULL;
    length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, NULL, 0);
    if (length <= 0) { /* length <= 0 조건에 따라 분기함 */
        return 0;
    }
    if (length <= (int)(sizeof(wide->local) / sizeof(wide->local[0]))) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        wide->text = wide->local;
    } else {
        wide->heap = (wchar_t *)mem_malloc((size_t)length * sizeof(wchar_t)); /* wide의 힙(heap): mem_malloc 반환값 저장 */
        if (wide->heap == NULL) {
            return 0; /* 0 반환 */
        }
        wide->text = wide->heap; /* wide의 문자열(text): wide의 힙(heap) 저장 */
    }
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, wide->text, length) != length) {
        mem_free(wide->heap); /* 추적 할당한 메모리를 해제함 */
        wide->heap = NULL;
        wide->text = NULL;
        return 0; /* 0 반환 */
    }
    return 1; /* 1 반환 */
}

static void wide_end(WideText *wide) { /* wide 처리를 종료함 */
    mem_free(wide->heap); /* 추적 할당한 메모리를 해제함 */
    wide->heap = NULL;
    wide->text = NULL; /* wide의 문자열(text): 널 포인터 저장 */
}

FILE *platform_fopen_utf8(const char *path, const char *mode) { /* platform_fopen_utf8: 한글 경로를 지원하는 파일 스트림을 엶 */
    WideText wide_path; /* wide 이동경로(wide_path) 저장 공간을 선언함 */
    WideText wide_mode;
    FILE *file = NULL;

    if (wide_begin(&wide_path, path) && wide_begin(&wide_mode, mode)) { /* wide_begin(&wide_path, path) && wide_begin(&wide_mode, mode) 조건에 따라 분기함 */
        file = _wfopen(wide_path.text, wide_mode.text);
        wide_end(&wide_mode); /* wide 처리를 종료함 (wide_end) */
    }
    wide_end(&wide_path);
    return file; /* 파일 스트림(file) 반환 */
}

int platform_replace_file(const char *src, const char *dst) { /* platform replace 파일 관련 처리를 수행함 */
    WideText wide_src; /* wide 원본(wide_src) 저장 공간을 선언함 */
    WideText wide_dst;
    int result = -1;

    /* rename() 은 Windows 에서 대상 파일이 있으면 실패하므로 MoveFileExW 를 씁니다 */
    if (wide_begin(&wide_src, src) && wide_begin(&wide_dst, dst)) {
        if (MoveFileExW(wide_src.text, wide_dst.text, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
            result = 0; /* 결과(result): 0 저장 */
        }
        wide_end(&wide_dst); /* wide 처리를 종료함 (wide_end) */
    }
    wide_end(&wide_src);
    return result; /* 결과(result) 반환 */
}

int platform_copy_file(const char *src, const char *dst) { /* platform 복사 파일 관련 처리를 수행함 */
    WideText wide_src; /* wide 원본(wide_src) 저장 공간을 선언함 */
    WideText wide_dst;
    int result = -1;

    if (wide_begin(&wide_src, src) && wide_begin(&wide_dst, dst)) { /* wide_begin(&wide_src, src) && wide_begin(&wide_dst, dst) 조건에 따라 분기함 */
        if (CopyFileW(wide_src.text, wide_dst.text, FALSE)) {
            result = 0; /* 결과(result): 0 저장 */
        }
        wide_end(&wide_dst); /* wide 처리를 종료함 (wide_end) */
    }
    wide_end(&wide_src);
    return result; /* 결과(result) 반환 */
}

int platform_remove_file(const char *path) { /* platform_remove_file: 한글 경로의 파일을 제거함 */
    WideText wide; /* wide 저장 공간을 선언함 */
    int result = -1;
    if (wide_begin(&wide, path) && DeleteFileW(wide.text)) {
        result = 0; /* 결과(result): 0 저장 */
    }
    wide_end(&wide);
    return result; /* 결과(result) 반환 */
}

int platform_file_exists(const char *path) { /* platform_file_exists: 지정 경로의 파일 존재 여부를 확인함 */
    WideText wide; /* wide 저장 공간을 선언함 */
    int exists = 0;
    if (wide_begin(&wide, path)) {
        DWORD attributes = GetFileAttributesW(wide.text); /* attributes: 초기값으로 GetFileAttributesW 반환값 이용 */
        exists = attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
    }
    wide_end(&wide); /* wide 처리를 종료함 (wide_end) */
    return exists;
}

int platform_make_dir(const char *path) { /* platform 생성 폴더 관련 처리를 수행함 */
    WideText wide;
    int result = -1;
    if (wide_begin(&wide, path)) { /* wide_begin(&wide, path) 조건에 따라 분기함 */
        if (CreateDirectoryW(wide.text, NULL) || GetLastError() == ERROR_ALREADY_EXISTS) {
            result = 0; /* 결과(result): 0 저장 */
        }
    }
    wide_end(&wide); /* wide 처리를 종료함 (wide_end) */
    return result;
}

#else /* Linux, macOS: 경로가 이미 UTF-8 바이트열이라 표준 함수를 그대로 씁니다 */

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h> /* sys/types.h의 선언을 이용함 */

FILE *platform_fopen_utf8(const char *path, const char *mode) { return fopen(path, mode); } /* platform_fopen_utf8: 연 파일 스트림 반환 */

int platform_replace_file(const char *src, const char *dst) { /* platform replace 파일 관련 처리를 수행함 */
    /* POSIX rename() 은 대상이 있으면 원자적으로 바꿔치기합니다 */
    return rename(src, dst) == 0 ? 0 : -1;
}

int platform_copy_file(const char *src, const char *dst) { /* platform 복사 파일 관련 처리를 수행함 */
    FILE *in = fopen(src, "rb");
    FILE *out;
    char buffer[4096]; /* buffer[4096] 저장 공간을 선언함 */
    size_t got;
    int result = 0;

    if (in == NULL) { /* in == NULL 조건에 따라 분기함 */
        return -1;
    }
    out = fopen(dst, "wb"); /* out = fopen(dst, "wb") 셰이더 입력·출력 인터페이스를 선언함 */
    if (out == NULL) {
        fclose(in);
        return -1; /* -1 반환 */
    }
    while ((got = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        if (fwrite(buffer, 1, got, out) != got) { /* fwrite(buffer, 1, got, out) != got 조건에 따라 분기함 */
            result = -1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    if (ferror(in)) { /* ferror(in) 조건에 따라 분기함 */
        result = -1;
    }
    fclose(in); /* 파일 스트림을 닫음 */
    if (fclose(out) != 0) {
        result = -1; /* 결과(result): -1 저장 */
    }
    return result; /* 결과(result) 반환 */
}

int platform_remove_file(const char *path) { return remove(path) == 0 ? 0 : -1; } /* platform_remove_file: remove(path) == 0 ? 0 : -1 반환 */

int platform_file_exists(const char *path) { /* platform_file_exists: 지정 경로의 파일 존재 여부를 확인함 */
    struct stat info;
    return stat(path, &info) == 0 && S_ISREG(info.st_mode); /* stat 반환값 반환 */
}

int platform_make_dir(const char *path) { /* platform 생성 폴더 관련 처리를 수행함 */
    if (mkdir(path, 0755) == 0 || errno == EEXIST) { /* mkdir(path, 0755) == 0 || errno == EEXIST 조건에 따라 분기함 */
        return 0;
    }
    return -1; /* -1 반환 */
}

#endif
