/*
 * console.c — 콘솔 입출력 도우미 (설명은 console.h)
 */
#include "console.h"

#include <errno.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32 /* _WIN32 정의 여부로 중복 포함·환경 분기를 제어함 */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 5105) /* 구형 Windows SDK 헤더 내부의 매크로 */
#endif
#include <windows.h>
#ifdef _MSC_VER /* _MSC_VER 정의 여부로 중복 포함·환경 분기를 제어함 */
#pragma warning(pop)
#endif
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

void console_init(void) { /* 콘솔 처리를 초기화함 */
#ifdef _WIN32
    /* 한국어 Windows 의 기본 콘솔 코드 페이지는 949 라서 UTF-8 한글이 깨집니다 */
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
}

#ifdef _WIN32
/* 콘솔에서 직접 입력받을 때는 UTF-16 으로 읽어 UTF-8 로 바꿉니다.
 * (일부 Windows 버전은 CP_UTF8 상태에서 fgets 로 한글을 읽으면 글자가 사라집니다) */
static int read_console_utf8(HANDLE input, char *buffer, size_t size) { /* 콘솔 UTF8 처리를 읽음 */
    wchar_t wide[512];
    DWORD read_count = 0; /* 읽기 개수(read_count): 초기값으로 0 이용 */
    int bytes;

    if (!ReadConsoleW(input, wide, (DWORD)(sizeof(wide) / sizeof(wide[0]) - 1), &read_count, NULL)) {
        return 0; /* 0 반환 */
    }
    if (read_count == 0) {
        return 0; /* 0 반환 */
    }
    while (read_count > 0 && (wide[read_count - 1] == L'\n' || wide[read_count - 1] == L'\r')) {
        read_count--; /* read_count--를 1 감소시킴 */
    }
    wide[read_count] = L'\0';
    bytes = WideCharToMultiByte(CP_UTF8, 0, wide, -1, buffer, (int)size, NULL, NULL); /* 바이트수(bytes): WideCharToMultiByte 반환값 저장 */
    if (bytes <= 0) {
        buffer[0] = '\0';
        return -1; /* 버퍼보다 김 */
    }
    return 1; /* 1 반환 */
}
#endif

int console_read_line(char *buffer, size_t size) { /* 콘솔 읽기 줄 관련 처리를 수행함 */
    size_t length;

#ifdef _WIN32
    { /* 순서에 맞춰 { 초기 데이터를 배치함 */
        HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
        DWORD mode;
        if (input != INVALID_HANDLE_VALUE && GetConsoleMode(input, &mode)) { /* input != INVALID_HANDLE_VALUE && GetConsoleMode(input, &mode) 조건에 따라 분기함 */
            return read_console_utf8(input, buffer, size); /* read_console_utf8 반환값 반환 */
        }
    }
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0; /* 0 반환 */
    }
    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') { /* length > 0 && buffer[length - 1] == '\n' 조건에 따라 분기함 */
        buffer[--length] = '\0';
        if (length > 0 && buffer[length - 1] == '\r') {
            buffer[--length] = '\0'; /* buffer[--length]: '\0' 저장 */
        }
        return 1; /* 1 반환 */
    }
    if (feof(stdin)) {
        return 1; /* 마지막 줄에 줄바꿈이 없음 */
    }
    /* 버퍼보다 긴 줄: 나머지를 읽어 버립니다 */
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { /* (c = getchar()) != '\n' && c != EOF인 동안 반복함 */
        }
    }
    return -1; /* -1 반환 */
}

int read_int(const char *prompt, int min, int max, int *out) { /* read_int: 현재 입력 필드를 정수로 읽음 */
    char line[64]; /* line[64] 저장 공간을 선언함 */
    for (;;) {
        char *end = NULL;
        long value; /* 값(value) 저장 공간을 선언함 */
        int got;

        printf("%s (%d~%d): ", prompt, min, max);
        fflush(stdout); /* 대기 중인 출력을 스트림에 반영함 */
        got = console_read_line(line, sizeof(line));
        if (got == 0) {
            printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
            return 0;
        }
        if (got < 0) { /* got < 0 조건에 따라 분기함 */
            printf(u8"  입력이 너무 깁니다. 다시 입력하세요.\n");
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        errno = 0;
        value = strtol(line, &end, 10); /* 값(value): strtol 반환값 저장 */
        while (end != NULL && (*end == ' ' || *end == '\t')) {
            end++; /* 끝점(end)를 1 증가시킴 */
        }
        if (line[0] == '\0' || end == line || *end != '\0' || errno != 0) {
            printf(u8"  숫자를 입력하세요.\n"); /* 콘솔에 서식 문자열을 출력함 */
            continue;
        }
        if (value < min || value > max) { /* value < min || value > max 조건에 따라 분기함 */
            printf(u8"  %d부터 %d 사이의 숫자를 입력하세요.\n", min, max);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        *out = (int)value;
        return 1; /* 1 반환 */
    }
}

int read_text(const char *prompt, const char *default_text, char *buffer, size_t size) { /* 문자열 처리를 읽음 */
    for (;;) {
        int got;
        if (default_text != NULL) { /* default_text != NULL 조건에 따라 분기함 */
            printf(u8"%s [엔터 = %s]: ", prompt, default_text);
        } else {
            printf("%s: ", prompt); /* 콘솔에 서식 문자열을 출력함 */
        }
        fflush(stdout);
        got = console_read_line(buffer, size); /* got: console_read_line 반환값 저장 */
        if (got == 0) {
            printf("\n");
            return 0; /* 0 반환 */
        }
        if (got < 0) {
            printf(u8"  너무 깁니다. %u바이트보다 짧게 입력하세요.\n", (unsigned)(size - 1)); /* 콘솔에 서식 문자열을 출력함 */
            continue;
        }
        if (buffer[0] == '\0') { /* buffer[0] == '\0' 조건에 따라 분기함 */
            if (default_text == NULL) {
                printf(u8"  비워 둘 수 없습니다.\n");
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            if (strlen(default_text) >= size) {
                return 0; /* 0 반환 */
            }
            strcpy(buffer, default_text); /* 널 문자를 포함해 문자열을 복사함 */
        }
        return 1; /* 1 반환 */
    }
}
