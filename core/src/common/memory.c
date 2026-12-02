/*
 * mem.c — 메모리 할당 감싸개 (설명은 mem.h)
 */
#include "mem.h"

#include <stdlib.h>

#ifdef CASTLE_TESTING /* CASTLE_TESTING 정의 여부로 중복 포함·환경 분기를 제어함 */
/* 테스트 빌드에서만 존재하는 전역 상태입니다. 게임 DLL에는 컴파일되지 않습니다. */
static long g_fail_after = -1; /* 남은 성공 횟수, -1 이면 끔 */
static long g_live_blocks = 0;

void mem_test_fail_after(long n) { g_fail_after = n; } /* 메모리 검사 fail 이후 관련 처리를 수행함 */
long mem_test_live_blocks(void) { return g_live_blocks; } /* mem_test_fail_after 함수의 후속 인자·출력 버퍼 형식을 지정함 */

/* 이번 할당을 실패시켜야 하면 1 */
static int should_fail(void) { /* should_fail 함수의 처리 범위를 정의함 */
    if (g_fail_after < 0) {
        return 0; /* 0 반환 */
    }
    if (g_fail_after == 0) {
        return 1; /* 1 반환 */
    }
    g_fail_after--;
    return 0; /* 0 반환 */
}
#endif

void *mem_malloc(size_t size) { /* 메모리 malloc 관련 처리를 수행함 */
    void *p;
#ifdef CASTLE_TESTING
    if (should_fail()) { /* should_fail() 조건에 따라 분기함 */
        return NULL;
    }
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    p = malloc(size == 0 ? 1 : size);
#ifdef CASTLE_TESTING
    if (p != NULL) { /* p != NULL 조건에 따라 분기함 */
        g_live_blocks++;
    }
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    return p;
}

void *mem_calloc(size_t count, size_t size) { /* mem_calloc: 할당 추적에 등록하고 0 초기화 메모리를 확보함 */
    void *p;
#ifdef CASTLE_TESTING
    if (should_fail()) { /* should_fail() 조건에 따라 분기함 */
        return NULL;
    }
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    p = calloc(count == 0 ? 1 : count, size == 0 ? 1 : size);
#ifdef CASTLE_TESTING
    if (p != NULL) { /* p != NULL 조건에 따라 분기함 */
        g_live_blocks++;
    }
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    return p;
}

void *mem_realloc(void *ptr, size_t size) { /* 메모리 재할당 관련 처리를 수행함 */
    void *p;
    if (ptr == NULL) {
        return mem_malloc(size); /* mem_malloc 반환값 반환 */
    }
#ifdef CASTLE_TESTING
    if (should_fail()) { /* should_fail() 조건에 따라 분기함 */
        return NULL;
    }
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
    /* realloc(p, 0) 의 동작은 구현마다 달라서 피합니다. */
    p = realloc(ptr, size == 0 ? 1 : size);
    return p; /* p 반환 */
}

void mem_free(void *ptr) { /* mem_free: 추적 할당한 메모리를 해제함 */
    if (ptr == NULL) { /* ptr == NULL 조건에 따라 분기함 */
        return;
    }
#ifdef CASTLE_TESTING /* CASTLE_TESTING 정의 여부로 중복 포함·환경 분기를 제어함 */
    g_live_blocks--;
#endif
    free(ptr); /* 포인터(ptr)의 동적 메모리를 해제함 */
}
