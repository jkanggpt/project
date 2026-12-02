/*
 * test_util.h — 아주 작은 테스트 도구
 * CHECK 가 실패하면 파일과 줄을 출력하고 그 테스트 함수에서 바로 돌아갑니다.
 */
#ifndef CASTLE_TEST_UTIL_H
#define CASTLE_TEST_UTIL_H

#include <stddef.h> /* stddef.h의 선언을 이용함 */
#include <stdint.h>

#include "castle_core.h"

int test_create_settlement(const CoreNewGameParams *params, CoreWorld **out); /* test_create_settlement의 회귀 검증 절차를 정의함 */
void test_fail(const char *file, int line, const char *expression); /* test_fail의 회귀 검증 절차를 정의함 */
void test_fail_values(const char *file, int line, const char *expression, long long left, long long right); /* test_fail_values의 회귀 검증 절차를 정의함 */
int test_failed(void); /* test_failed의 회귀 검증 절차를 정의함 */
int test_content_parameter(const char *name); /* test_content_parameter의 회귀 검증 절차를 정의함 */
/* 지금 실행 중인 테스트 이름 (임시 파일 이름을 겹치지 않게 만드는 데 씀) */
const char *test_current_name(void); /* test_current_name의 회귀 검증 절차를 정의함 */

#define CHECK(condition)                                                                                     \
    do { /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */ \
        if (!(condition)) {                                                                                  \
            test_fail(__FILE__, __LINE__, #condition);                                                       \
            return; /* 현재 함수 처리를 끝냄 */ \
        }                                                                                                    \
    } while (0)

#define CHECK_EQ(left, right) /* CHECK_EQ 매크로의 인자와 치환식을 정의함 */ \
    do {                                                                                                     \
        long long left_value_ = (long long)(left);                                                           \
        long long right_value_ = (long long)(right); /* long long right_value_: (long long)(right) 저장 */ \
        if (left_value_ != right_value_) {                                                                   \
            test_fail_values(__FILE__, __LINE__, #left " == " #right, left_value_, right_value_);            \
            return; /* 현재 함수 처리를 끝냄 */ \
        }                                                                                                    \
    } while (0)

/* 공통 도우미 */
CoreWorld *test_make_world(int32_t seed, int32_t difficulty); /* test_make_world의 회귀 검증 절차를 정의함 */
/* 불변 조건 위반을 출력하며 개수를 돌려줍니다 */
int32_t test_validate_verbose(const CoreWorld *world); /* test_validate_verbose의 회귀 검증 절차를 정의함 */
/* 파일 전체를 읽어 새로 할당한 버퍼로 (free 필요). 실패하면 NULL */
char *test_read_file(const char *path, size_t *out_size); /* test_read_file의 회귀 검증 절차를 정의함 */
int test_write_file(const char *path, const char *data, size_t size); /* test_write_file의 회귀 검증 절차를 정의함 */

/* 테스트 함수 선언 */
#define TEST_ENTRY(name) void test_##name(void);
#include "test_list.h"
#undef TEST_ENTRY /* TEST_ENTRY 매크로의 정의를 해제함 */

#endif
