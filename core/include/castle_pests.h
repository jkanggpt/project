/* 야생동물·수렵과 분리한 위생 개체 및 실제 주민 순찰 조회입니다. */
#ifndef CASTLE_PESTS_H
#define CASTLE_PESTS_H
#include "castle_core.h"
#ifdef __cplusplus
extern "C" {
#endif
#define CORE_MAX_PESTS 192
#define CORE_PEST_RAT 39
#define CORE_PEST_PATROL_RADIUS 14
#define CORE_PEST_DAILY_LIMIT 12
#define CORE_PEST_CAPTURE_RANGE_MILLI 1500
#define CORE_PEST_COOLDOWN_MINUTES 30
#define CORE_PEST_NO_HERB_COOLDOWN_MINUTES 60
#define CORE_PEST_HERB_STEP 6
typedef struct CorePestView {
    int32_t struct_size, id, kind, alive, x_milli, y_milli;
    int32_t birth_day, death_day, move_remaining_milli, animation_event;
    int32_t color_variant, facing, moving;
} CorePestView;
typedef struct CorePestSummaryView {
    int32_t struct_size, total_rats, affected_rats, density_percent;
    int32_t plague_spread_permille, active_pest_centers, patrol_workers_today;
    int32_t storage_rats, installed_pest_centers, removed_today;
} CorePestSummaryView;
typedef struct CorePestWorkerView {
    int32_t struct_size, resident_id, center_id, target_rat_id, working;
    int32_t cooldown_minutes, kills_today, action_tick, capture_tick;
} CorePestWorkerView;
CORE_API int32_t core_copy_pests(const CoreWorld *, CorePestView *, int32_t, int32_t *);
CORE_API int32_t core_get_pest_summary(const CoreWorld *, CorePestSummaryView *, int32_t);
CORE_API int32_t core_get_pest_worker(const CoreWorld *, int32_t, CorePestWorkerView *, int32_t);
#ifdef __cplusplus
}
#endif
#endif
