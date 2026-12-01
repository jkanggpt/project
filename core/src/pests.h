#ifndef CASTLE_PESTS_INTERNAL_H
#define CASTLE_PESTS_INTERNAL_H
#include "castle_pests.h"
#include <stdio.h>
enum { PEST_WORKERS = 5000, PEST_CENTERS = 5000, PEST_BUCKETS = 256 };
typedef struct PestRat {
    CorePestView view;
    int32_t source_id, target_x, target_y, born_tick, breed_day, movement_credit;
} PestRat;
typedef struct PestWorker {
    int32_t id, center_id, target_id, cooldown, kills_today, day, action_tick, patrol_day;
    int32_t last_x_milli, last_y_milli, position_seen, last_capture_tick;
} PestWorker;
typedef struct PestCenter {
    int32_t id, kills_since_herb, patrol_day, previous_patrol_day;
} PestCenter;
typedef struct PestSaved {
    int32_t version, next_id, density_day, density, affected, removed_today, day, worker_count, center_count;
    PestRat rats[CORE_MAX_PESTS];
    PestWorker workers[PEST_WORKERS];
    PestCenter centers[PEST_CENTERS];
} PestSaved;
typedef struct PestPatrolCache {
    int32_t patrol_center, patrol_revision, patrol_x, patrol_y;
    uint8_t patrol_reachable[41*41];
} PestPatrolCache;
typedef struct PestState {
    PestSaved saved;
    int32_t loaded_words, bucket_head[PEST_BUCKETS], bucket_next[CORE_MAX_PESTS];
    /* 인물 순서와 무관하게 최근 시설의 연결성을 공유합니다. 저장·해시에서는 제외합니다. */
    PestPatrolCache patrol_cache[32];
    int32_t patrol_next;
} PestState;
void pests_init(CoreWorld *w);
void pests_tick(CoreWorld *w);
void pests_daily(CoreWorld *w);
int pests_duty(CoreWorld *w, void *resident, void *building);
int pests_hygiene(const CoreWorld *w, const void *resident);
void pests_save(FILE *f, const CoreWorld *w);
int pests_load(CoreWorld *w, const char *key, const char *value);
int pests_validate(const CoreWorld *w);
uint64_t pests_hash(const CoreWorld *w, uint64_t hash);
#endif
