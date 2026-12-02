/*
 * test_main.c — 테스트 실행기
 * 사용법: castle_tests            (모두 실행)
 *         castle_tests <이름>     (하나만 실행, CTest 가 이렇게 부름)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

#include "test_util.h"
#include "validate.h"

typedef void (*TestFn)(void); /* 콜백 함수 포인터의 인자·반환형을 정의함 */

typedef struct TestCase {
    const char *name;
    TestFn run; /* run 저장 공간을 선언함 */
} TestCase;

static const TestCase TESTS[] = {
#define TEST_ENTRY(name) {#name, test_##name}, /* TEST_ENTRY 매크로의 인자와 치환식을 정의함 */
#include "test_list.h"
#undef TEST_ENTRY /* TEST_ENTRY 매크로의 정의를 해제함 */
};
#define TEST_COUNT ((int)(sizeof(TESTS) / sizeof(TESTS[0])))

static int g_failures = 0; /* g_failures: 초기값으로 0 이용 */
static const char *g_current_name = "test";

const char *test_current_name(void) { return g_current_name; } /* test_current_name: g 현재 이름(g_current_name) 반환 */

void test_fail(const char *file, int line, const char *expression) { /* test_fail의 회귀 검증 절차를 정의함 */
    g_failures++;
    fprintf(stderr, "  FAIL %s:%d: %s\n", file, line, expression); /* 지정 스트림에 서식 문자열을 기록함 */
}

void test_fail_values(const char *file, int line, const char *expression, long long left, long long right) { /* test_fail_values의 회귀 검증 절차를 정의함 */
    g_failures++; /* g_failures를 1 증가시킴 */
    fprintf(stderr, "  FAIL %s:%d: %s (%lld != %lld)\n", file, line, expression, left, right);
}

int test_failed(void) { return g_failures > 0; } /* test_failed: g_failures > 0 반환 */

CoreWorld *test_make_world(int32_t seed, int32_t difficulty) { /* test_make_world의 회귀 검증 절차를 정의함 */
    CoreNewGameParams params;
    CoreWorld *world = NULL; /* 월드(world): 초기값으로 널 포인터 이용 */
    memset(&params, 0, sizeof(params));
    strcpy(params.castle_name, u8"시험성");
    params.seed = seed; /* params의 시드(seed): 시드(seed) 저장 */
    params.difficulty = difficulty;
    if (core_create(&params, NULL, &world) != CORE_OK) {
        return NULL; /* 널 포인터 반환 */
    }
    return world; /* 월드(world) 반환 */
}

static void print_violation(void *context, const char *what) { /* print_violation 함수의 처리 범위를 정의함 */
    (void)context; /* 사용하지 않는 context 인자를 명시함 */
    fprintf(stderr, "    violation: %s\n", what);
}

int32_t test_validate_verbose(const CoreWorld *world) { return validate_world(world, print_violation, NULL); } /* test_validate_verbose: validate_world 반환값 반환 */

char *test_read_file(const char *path, size_t *out_size) { /* test_read_file의 회귀 검증 절차를 정의함 */
    FILE *file = fopen(path, "rb");
    char *data; /* 데이터(data) 저장 공간을 선언함 */
    long size;
    if (file == NULL) {
        return NULL; /* 널 포인터 반환 */
    }
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file); /* 파일 스트림을 닫음 */
        return NULL;
    }
    data = (char *)malloc((size_t)size + 1); /* 데이터(data): 할당한 메모리 포인터 저장 */
    if (data == NULL || fread(data, 1, (size_t)size, file) != (size_t)size) {
        free(data);
        fclose(file); /* 파일 스트림을 닫음 */
        return NULL;
    }
    data[size] = '\0'; /* data[size]: '\0' 저장 */
    fclose(file);
    *out_size = (size_t)size;
    return data; /* 데이터(data) 반환 */
}

int test_write_file(const char *path, const char *data, size_t size) { /* test_write_file의 회귀 검증 절차를 정의함 */
    FILE *file = fopen(path, "wb"); /* 파일 스트림(file): 초기값으로 연 파일 스트림 이용 */
    int ok;
    if (file == NULL) {
        return 0; /* 0 반환 */
    }
    ok = fwrite(data, 1, size, file) == size;
    return fclose(file) == 0 && ok; /* fclose(file) == 0 && ok 반환 */
}

static int run_one(const TestCase *test) { /* run_one 함수의 처리 범위를 정의함 */
    int before = g_failures; /* 이전(before): 초기값으로 g_failures 이용 */
    g_current_name = test->name;
    printf("[ RUN  ] %s\n", test->name);
    fflush(stdout); /* 대기 중인 출력을 스트림에 반영함 */
    test->run();
    printf("[ %s ] %s\n", g_failures == before ? " OK " : "FAIL", test->name);
    return g_failures == before; /* g_failures == before 반환 */
}

int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    int i; /* i 저장 공간을 선언함 */
    int passed = 0;

    if (argc > 1) {
        g_current_name = argv[1]; /* g 현재 이름(g_current_name): argv[1] 저장 */
        if (test_content_parameter(argv[1]))
            return test_failed() ? 1 : 0;
        for (i = 0; i < TEST_COUNT; i++) { /* i = 0부터 i < TEST_COUNT 동안 반복함 */
            if (strcmp(TESTS[i].name, argv[1]) == 0) {
                return run_one(&TESTS[i]) ? 0 : 1; /* run_one(&TESTS[i]) ? 0 : 1 반환 */
            }
        }
        fprintf(stderr, "unknown test: %s\n", argv[1]); /* 지정 스트림에 서식 문자열을 기록함 */
        return 2;
    }
    for (i = 0; i < TEST_COUNT; i++) { /* i = 0부터 i < TEST_COUNT 동안 반복함 */
        passed += run_one(&TESTS[i]);
    }
    printf("%d/%d tests passed\n", passed, TEST_COUNT); /* 콘솔에 서식 문자열을 출력함 */
    return passed == TEST_COUNT ? 0 : 1;
}
