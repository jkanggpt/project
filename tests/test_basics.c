/*
 * test_basics.c — 난수, 시계, 이벤트 큐, 자원 은행, 플랫폼 파일 함수
 */
#include <stdlib.h>
#include <string.h>

#include "clock.h" /* clock.h의 선언을 이용함 */
#include "economy.h"
#include "events.h"
#include "mem.h" /* mem.h의 선언을 이용함 */
#include "platform.h"
#include "rng.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */

void test_rng_is_deterministic(void) { /* test_rng_is_deterministic의 회귀 검증 절차를 정의함 */
    Rng a;
    Rng b; /* 난수 상태(b) 저장 공간을 선언함 */
    Rng c;
    int i;
    int differs = 0; /* differs: 초기값으로 0 이용 */
    rng_seed(&a, 42u, 7u);
    rng_seed(&b, 42u, 7u);
    rng_seed(&c, 43u, 7u); /* PCG 상태와 홀수 스트림을 초기화하고 시작 시드를 섞음 */
    for (i = 0; i < 1000; i++) {
        uint32_t va = rng_next(&a);
        CHECK(va == rng_next(&b)); /* va == rng_next(&b) 조건이 참인지 검사함 */
        if (va != rng_next(&c)) {
            differs++; /* differs를 1 증가시킴 */
        }
    }
    CHECK(differs > 990); /* differs > 990 조건이 참인지 검사함 */
    CHECK((a.inc & 1u) == 1u);
}

void test_rng_range_stays_in_bounds(void) { /* test_rng_range_stays_in_bounds의 회귀 검증 절차를 정의함 */
    Rng rng;
    int seen[7];
    int i; /* i 저장 공간을 선언함 */
    memset(seen, 0, sizeof(seen));
    rng_seed(&rng, 1u, 1u);
    for (i = 0; i < 7000; i++) { /* i = 0부터 i < 7000 동안 반복함 */
        int32_t v = rng_range(&rng, -3, 3);
        CHECK(v >= -3 && v <= 3);
        seen[v + 3]++; /* CHECK 호출의 후속 인자를 지정함: seen[v + 3]++ */
    }
    for (i = 0; i < 7; i++) {
        CHECK(seen[i] > 800); /* 고르게 나오는지 대충 확인 (기댓값 1000) */
    }
    CHECK_EQ(rng_range(&rng, 5, 5), 5);
    CHECK_EQ(rng_range(&rng, 9, 2), 9); /* rng_range(&rng, 9, 2)의 기대값 9 일치 여부를 검사함 */
    CHECK(rng_chance_permille(&rng, 0) == 0);
    CHECK(rng_chance_permille(&rng, 1000) == 1); /* rng_chance_permille(&rng, 1000) == 1 조건이 참인지 검사함 */
}

void test_clock_math(void) { /* test_clock_math의 회귀 검증 절차를 정의함 */
    Clock clock; /* 시계(clock) 저장 공간을 선언함 */
    clock.tick = CLOCK_START_TICK;
    CHECK_EQ(clock_day(&clock), 1);
    CHECK_EQ(clock_minute_of_day(&clock), 6 * 60); /* clock_minute_of_day(&clock)의 기대값 6 * 60 일치 여부를 검사함 */
    CHECK_EQ(clock_season(&clock), CORE_SEASON_SPRING);
    CHECK_EQ(clock_day_of_season(&clock), 1);
    CHECK_EQ(clock_year(&clock), 1); /* clock_year(&clock)의 기대값 1 일치 여부를 검사함 */
    CHECK(!clock_is_night(&clock));

    clock.tick = CLOCK_TICKS_PER_DAY * 12; /* 13일 0시: 여름 1일 */
    CHECK_EQ(clock_day(&clock), 13);
    CHECK_EQ(clock_season(&clock), CORE_SEASON_SUMMER);
    CHECK_EQ(clock_day_of_season(&clock), 1); /* clock_day_of_season(&clock)의 기대값 1 일치 여부를 검사함 */
    CHECK(clock_is_night(&clock));

    clock.tick = CLOCK_TICKS_PER_DAY * 48 - 1; /* 48일 23:50: 겨울 마지막 날 */
    CHECK_EQ(clock_day(&clock), 48);
    CHECK_EQ(clock_season(&clock), CORE_SEASON_WINTER);
    CHECK_EQ(clock_day_of_season(&clock), 12); /* clock_day_of_season(&clock)의 기대값 12 일치 여부를 검사함 */
    CHECK_EQ(clock_year(&clock), 1);
    CHECK_EQ(clock_minute_of_day(&clock), 23 * 60 + 50);

    clock.tick++; /* 2년 봄 */
    CHECK_EQ(clock_year(&clock), 2);
    CHECK_EQ(clock_season(&clock), CORE_SEASON_SPRING);

    CHECK(clock_is_night_minute(CLOCK_NIGHT_START_MIN)); /* clock_is_night_minute(CLOCK_NIGHT_START_MIN) 조건이 참인지 검사함 */
    CHECK(!clock_is_night_minute(CLOCK_NIGHT_START_MIN - 10));
    CHECK(clock_is_night_minute(CLOCK_NIGHT_END_MIN - 10));
    CHECK(!clock_is_night_minute(CLOCK_NIGHT_END_MIN)); /* !clock_is_night_minute(CLOCK_NIGHT_END_MIN) 조건이 참인지 검사함 */
}

void test_events_grow_and_drop_oldest(void) { /* test_events_grow_and_drop_oldest의 회귀 검증 절차를 정의함 */
    EventQueue queue; /* 대기열(queue) 저장 공간을 선언함 */
    Event event;
    int32_t i;
    CoreEventView view; /* 조회정보(view) 저장 공간을 선언함 */

    CHECK_EQ(events_init(&queue, 4), CORE_OK);
    /* 감긴 상태에서 커지는 경우: 3개 넣고 2개 빼고 5개 더 넣기 */
    for (i = 1; i <= 3; i++) {
        events_push_day(&queue, CORE_EVT_DAY_STARTED, i); /* 사건목록 push 일 처리에 events_push_day 함수를 이용함 */
    }
    CHECK(events_pop(&queue, &event) && event.as.day.day == 1);
    CHECK(events_pop(&queue, &event) && event.as.day.day == 2); /* events_pop(&queue, &event) && event.as.day.day == 2 조건이 참인지 검사함 */
    for (i = 4; i <= 8; i++) {
        events_push_day(&queue, CORE_EVT_DAY_STARTED, i); /* 사건목록 push 일 처리에 events_push_day 함수를 이용함 */
    }
    CHECK(queue.capacity >= 6);
    for (i = 3; i <= 8; i++) { /* i = 3부터 i <= 8 동안 반복함 */
        CHECK(events_pop(&queue, &event));
        CHECK_EQ(event.as.day.day, i); /* event.as.day.day의 기대값 i 일치 여부를 검사함 */
    }
    CHECK(!events_pop(&queue, &event));

    /* 최대 크기를 넘기면 가장 오래된 것을 버리고, 꺼낼 때 경고를 먼저 줍니다 */
    for (i = 0; i < EVENTS_MAX_CAPACITY + 10; i++) {
        events_push_day(&queue, CORE_EVT_DAY_STARTED, i); /* 사건목록 push 일 처리에 events_push_day 함수를 이용함 */
    }
    CHECK_EQ(queue.capacity, EVENTS_MAX_CAPACITY);
    CHECK(events_pop(&queue, &event)); /* events_pop(&queue, &event) 조건이 참인지 검사함 */
    CHECK_EQ(event.type, CORE_EVT_WARNING);
    CHECK_EQ(event.as.warning.code, CORE_WARN_EVENTS_DROPPED);
    CHECK_EQ(event.as.warning.detail, 10); /* event.as.warning.detail의 기대값 10 일치 여부를 검사함 */
    CHECK(events_pop(&queue, &event));
    CHECK_EQ(event.as.day.day, 10); /* 0..9 는 버려짐 */

    events_push_season(&queue, CORE_SEASON_AUTUMN, 3);
    while (events_pop(&queue, &event) && event.type != CORE_EVT_SEASON_CHANGED) { /* events_pop(&queue, &event) && event.type != CORE_EVT_SEASON_CHANGED인 동안 반복함 */
    }
    events_to_view(&event, &view);
    CHECK_EQ(view.type, CORE_EVT_SEASON_CHANGED); /* view의 종류(type)의 기대값 코어 evt 계절 변경여부(CORE_EVT_SEASON_CHANGED) 일치 여부를 검사함 */
    CHECK_EQ(view.a, CORE_SEASON_AUTUMN);
    CHECK_EQ(view.b, 3);
    events_free(&queue); /* 사건목록 처리를 해제함 (events_free) */
}

void test_economy_bank_rules(void) { /* test_economy_bank_rules의 회귀 검증 절차를 정의함 */
    ResourceBank bank; /* 자원창고(bank) 저장 공간을 선언함 */
    int32_t cost[CORE_RES_COUNT];

    eco_bank_init(&bank, CORE_DIFF_NORMAL);
    CHECK(bank.capacity > 0); /* bank.capacity > 0 조건이 참인지 검사함 */
    CHECK(bank.amount[CORE_RES_GOLD] > 0);

    /* 물건은 저장 한도에서 잘림 */
    bank.amount[CORE_RES_WOOD] = bank.capacity - 5;
    CHECK_EQ(eco_bank_add(&bank, CORE_RES_WOOD, 20), 5);
    CHECK_EQ(bank.amount[CORE_RES_WOOD], bank.capacity); /* bank.amount[CORE_RES_WOOD]의 기대값 bank의 용량(capacity) 일치 여부를 검사함 */
    /* 금화는 한도가 없음 */
    CHECK_EQ(eco_bank_add(&bank, CORE_RES_GOLD, 5000), 5000);
    /* 0 아래로 내려가지 않음 */
    CHECK_EQ(eco_bank_add(&bank, CORE_RES_FOOD, -100000), -125);
    CHECK_EQ(bank.amount[CORE_RES_FOOD], 0);
    /* 잘못된 자원 번호는 무시 */
    CHECK_EQ(eco_bank_add(&bank, 99, 10), 0);

    memset(cost, 0, sizeof(cost));
    cost[CORE_RES_GOLD] = 100; /* cost[CORE_RES_GOLD]: 100 저장 */
    cost[CORE_RES_FOOD] = 1;
    CHECK(!eco_bank_can_afford(&bank, cost));
    CHECK(!eco_bank_spend(&bank, cost)); /* 식량이 0이라 아무것도 빠지지 않음 */
    CHECK_EQ(bank.amount[CORE_RES_GOLD], 5160);
    cost[CORE_RES_FOOD] = 0;
    CHECK(eco_bank_spend(&bank, cost)); /* eco_bank_spend(&bank, cost) 조건이 참인지 검사함 */
    CHECK_EQ(bank.amount[CORE_RES_GOLD], 5060);

    eco_bank_init(&bank, 99); /* 잘못된 난이도 → 보통 */
    CHECK_EQ(bank.amount[CORE_RES_GOLD], 160);
}

void test_platform_replace_and_copy(void) { /* test_platform_replace_and_copy의 회귀 검증 절차를 정의함 */
    const char *a = "platform_a.txt";
    const char *b = "platform_b.txt";
    const char *c = u8"플랫폼_복사본.txt"; /* 난수 상태(c): 초기값으로 u8"플랫폼_복사본.txt" 이용 */
    FILE *file;
    size_t size = 0;
    char *data; /* 데이터(data) 저장 공간을 선언함 */

    (void)platform_remove_file(b);
    file = platform_fopen_utf8(a, "wb");
    CHECK(file != NULL); /* file != NULL 조건이 참인지 검사함 */
    fputs("first", file);
    fclose(file);
    file = platform_fopen_utf8(b, "wb"); /* 파일 스트림(file): 한글 경로로 연 파일 스트림 저장 */
    CHECK(file != NULL);
    fputs("second", file);
    fclose(file); /* 파일 스트림을 닫음 */

    /* 대상이 있어도 바꿔치기가 되어야 합니다 (Windows rename 의 함정) */
    CHECK_EQ(platform_replace_file(a, b), 0);
    CHECK(!platform_file_exists(a));
    data = test_read_file(b, &size); /* 데이터(data): test_read_file 반환값 저장 */
    CHECK(data != NULL);
    CHECK(size == 5 && memcmp(data, "first", 5) == 0);
    free(data); /* 데이터(data)의 동적 메모리를 해제함 */

    CHECK_EQ(platform_copy_file(b, c), 0);
    CHECK(platform_file_exists(c));
    CHECK(platform_file_exists(b)); /* platform_file_exists(b) 조건이 참인지 검사함 */
    CHECK_EQ(platform_copy_file("does_not_exist.txt", c), -1);
    CHECK(platform_fopen_utf8("no_such_dir/file.txt", "rb") == NULL);
    CHECK_EQ(platform_make_dir(u8"플랫폼_폴더"), 0); /* platform_make_dir(u8"플랫폼_폴더")의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(platform_make_dir(u8"플랫폼_폴더"), 0); /* 이미 있어도 성공 */
    CHECK(!platform_file_exists(u8"플랫폼_폴더"));   /* 폴더는 "파일"이 아님 */
    CHECK_EQ(platform_remove_file(b), 0);
    CHECK_EQ(platform_remove_file(c), 0);
    CHECK_EQ(platform_remove_file(c), -1); /* platform_remove_file(c)의 기대값 -1 일치 여부를 검사함 */
}
