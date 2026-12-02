#ifndef CASTLE_PESTS_INTERNAL_H
#define CASTLE_PESTS_INTERNAL_H
#include "castle_pests.h" /* castle_pests.h의 선언을 이용함 */
#include <stdio.h>
enum { PEST_WORKERS = 5000, PEST_CENTERS = 5000, PEST_BUCKETS = 256 };
typedef struct PestRat { /* PestRat 구조체의 멤버 구성을 정의함 */
    CorePestView view;
    int32_t source_id, target_x, target_y, born_tick, breed_day, movement_credit;
} PestRat; /* enum { PEST_WORKERS의 초기값·계산식을 이어 구성함 */
typedef struct PestWorker {
    int32_t id, center_id, target_id, cooldown, kills_today, day, action_tick, patrol_day;
    int32_t last_x_milli, last_y_milli, position_seen, last_capture_tick; /* 마지막값 가로좌표 천분단위(last_x_milli)·마지막값 세로좌표 천분단위(last_y_milli)·위치 seen(position_seen)·마지막값 capture 틱(last_capture_… 저장 공간을 선언함 */
} PestWorker;
typedef struct PestCenter {
    int32_t id, kills_since_herb, patrol_day, previous_patrol_day; /* 식별자(id)·kills_since_herb·patrol 일(patrol_day)·이전값 patrol 일(previous_patrol_day) 저장 공간을 선언함 */
} PestCenter;
typedef struct PestSaved {
    int32_t version, next_id, density_day, density, affected, removed_today, day, worker_count, center_count; /* version·다음값 식별자(next_id)·밀도 일(density_day)·밀도(density)·affected·removed_today·일자(day)·배치직원수(worker_count)·중심 … 저장 공간을 선언함 */
    PestRat rats[CORE_MAX_PESTS];
    PestWorker workers[PEST_WORKERS];
    PestCenter centers[PEST_CENTERS]; /* centers[PEST_CENTERS] 저장 공간을 선언함 */
} PestSaved;
typedef struct PestPatrolCache {
    int32_t patrol_center, patrol_revision, patrol_x, patrol_y; /* patrol 중심(patrol_center)·patrol 개정번호(patrol_revision)·patrol 가로좌표(patrol_x)·patrol 세로좌표(patrol_y) 저장 공간을 선언함 */
    uint8_t patrol_reachable[41*41];
} PestPatrolCache;
typedef struct PestState { /* PestState 구조체의 멤버 구성을 정의함 */
    PestSaved saved;
    int32_t loaded_words, bucket_head[PEST_BUCKETS], bucket_next[CORE_MAX_PESTS];
    /* 인물 순서와 무관하게 최근 시설의 연결성을 공유합니다. 저장·해시에서는 제외합니다. */
    PestPatrolCache patrol_cache[32];
    int32_t patrol_next; /* patrol 다음값(patrol_next) 저장 공간을 선언함 */
} PestState;
void pests_init(CoreWorld *w); /* pests_init 함수의 인자·반환형을 선언함 */
void pests_tick(CoreWorld *w); /* pests_tick 함수의 인자·반환형을 선언함 */
void pests_daily(CoreWorld *w); /* pests_daily 함수의 인자·반환형을 선언함 */
int pests_duty(CoreWorld *w, void *resident, void *building); /* pests_duty 함수의 인자·반환형을 선언함 */
int pests_hygiene(const CoreWorld *w, const void *resident); /* pests_hygiene 함수의 인자·반환형을 선언함 */
void pests_save(FILE *f, const CoreWorld *w); /* pests_save 함수의 인자·반환형을 선언함 */
int pests_load(CoreWorld *w, const char *key, const char *value); /* pests_load 함수의 인자·반환형을 선언함 */
int pests_validate(const CoreWorld *w); /* pests_validate 함수의 인자·반환형을 선언함 */
uint64_t pests_hash(const CoreWorld *w, uint64_t hash); /* pests_hash 함수의 인자·반환형을 선언함 */
#endif
