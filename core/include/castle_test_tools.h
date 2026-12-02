/* castle_test_tools.h — 일반 규칙과 저장 형식에 속하지 않는 실행 중 검사 도구 */
#ifndef CASTLE_TEST_TOOLS_H
#define CASTLE_TEST_TOOLS_H
#include "castle_core.h" /* castle_core.h의 선언을 이용함 */

#ifdef __cplusplus
extern "C" {
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

enum CoreTestFlag {
    CORE_TEST_ENABLED = 1 << 0,
    CORE_TEST_FREE_BUILD = 1 << 1, /* 코어 검사 해제 build(CORE_TEST_FREE_BUILD): 1 << 1 저장 */
    CORE_TEST_INSTANT_BUILD = 1 << 2,
    CORE_TEST_UNLOCK_BUILD = 1 << 3,
    CORE_TEST_REVEAL = 1 << 4, /* 코어 검사 reveal(CORE_TEST_REVEAL): 1 << 4 저장 */
    CORE_TEST_NO_RAIDS = 1 << 5,
    CORE_TEST_SUSTAIN = 1 << 6,
    CORE_TEST_RESOURCES = 1 << 7, /* 코어 검사 자원목록(CORE_TEST_RESOURCES): 1 << 7 저장 */
    CORE_TEST_ALL_FLAGS = (1 << 8) - 1
};

/* 자연 습격의 세력 번호(1~6)를 그대로 쓰고 고룡은 별도 선택합니다. */
enum CoreTestRaidType {
    CORE_TEST_RAID_BANDITS = 1,
    CORE_TEST_RAID_MONSTERS, /* CORE_TEST_RAID_MONSTERS 열거 항목을 정의함 */
    CORE_TEST_RAID_UNDEAD,
    CORE_TEST_RAID_FOREST,
    CORE_TEST_RAID_NORTH, /* CORE_TEST_RAID_NORTH 열거 항목을 정의함 */
    CORE_TEST_RAID_CULT,
    CORE_TEST_RAID_DRAGON,
    CORE_TEST_RAID_COUNT /* CORE_TEST_RAID_COUNT 열거 항목을 정의함 */
};

/* 설정은 저장하거나 상태 해시에 넣지 않습니다. weather=-1이면 자연 날씨를 씁니다.
 * ENABLED가 없으면 다른 비트도 없어야 합니다. 일반 세계에서는 변경 명령을 거절합니다. */
CORE_API int32_t core_test_configure(CoreWorld *world, int32_t flags, int32_t weather); /* core_test_configure 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_test_read(const CoreWorld *world, int32_t *flags, int32_t *weather); /* core_test_read 함수의 인자·반환형을 선언함 */
/* 자원은 해당 저장 한도까지 지정하며, 범위를 넘으면 아무것도 바꾸지 않습니다. */
CORE_API int32_t core_test_resource(CoreWorld *world, int32_t resource, int32_t amount); /* core_test_resource 함수의 인자·반환형을 선언함 */
/* 시각은 10분 단위로 앞으로 옮깁니다. 건너뛴 동안 생산·소비·결산을 실행하지 않습니다. */
CORE_API int32_t core_test_clock(CoreWorld *world, int32_t day, int32_t minute); /* core_test_clock 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_test_rank(CoreWorld *world, int32_t rank); /* core_test_rank 함수의 인자·반환형을 선언함 */
/* index=-1이면 모든 연구를 완료합니다. 이미 완료한 연구도 안전하게 다시 계산합니다. */
CORE_API int32_t core_test_research(CoreWorld *world, int32_t index); /* core_test_research 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_test_finish_buildings(CoreWorld *world); /* core_test_finish_buildings 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_test_restore(CoreWorld *world); /* core_test_restore 함수의 인자·반환형을 선언함 */
/* 주민 수 1~300명. 주거·일터는 자동으로 만들지 않습니다. */
CORE_API int32_t core_test_population(CoreWorld *world, int32_t count); /* core_test_population 함수의 인자·반환형을 선언함 */
/* count=0이면 일반 습격과 고룡을 종료합니다. 세력 1~6은 1~64명, 고룡은 1마리입니다. */
CORE_API int32_t core_test_raid(CoreWorld *world, int32_t type, int32_t direction, int32_t count); /* core_test_raid 함수의 인자·반환형을 선언함 */

#ifdef __cplusplus /* __cplusplus 정의 여부로 중복 포함·환경 분기를 제어함 */
}
#endif
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
