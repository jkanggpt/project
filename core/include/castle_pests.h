/* 야생동물·수렵과 분리한 위생 개체 및 실제 주민 순찰 조회입니다. */
#ifndef CASTLE_PESTS_H
#define CASTLE_PESTS_H
#include "castle_core.h" /* castle_core.h의 선언을 이용함 */
#ifdef __cplusplus
extern "C" {
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
#define CORE_MAX_PESTS 192
#define CORE_PEST_RAT 39
#define CORE_PEST_PATROL_RADIUS 14 /* 코어 pest patrol 반경(CORE_PEST_PATROL_RADIUS) 상수를 14로 정의함 */
#define CORE_PEST_DAILY_LIMIT 12
#define CORE_PEST_CAPTURE_RANGE_MILLI 1500
#define CORE_PEST_COOLDOWN_MINUTES 30 /* 코어 pest 재사용대기 게임분(CORE_PEST_COOLDOWN_MINUTES) 상수를 30로 정의함 */
#define CORE_PEST_NO_HERB_COOLDOWN_MINUTES 60
#define CORE_PEST_HERB_STEP 6
typedef struct CorePestView { /* CorePestView 구조체의 멤버 구성을 정의함 */
    int32_t struct_size, id, kind, alive, x_milli, y_milli;
    int32_t birth_day, death_day, move_remaining_milli, animation_event;
    int32_t color_variant, facing, moving; /* 색상 variant(color_variant)·facing·moving 저장 공간을 선언함 */
} CorePestView;
typedef struct CorePestSummaryView {
    int32_t struct_size, total_rats, affected_rats, density_percent; /* struct 크기(struct_size)·전체 rats(total_rats)·affected_rats·밀도 백분율(density_percent) 저장 공간을 선언함 */
    int32_t plague_spread_permille, active_pest_centers, patrol_workers_today;
    int32_t storage_rats, installed_pest_centers, removed_today; /* 저장고 rats(storage_rats)·installed_pest_centers·removed_today 저장 공간을 선언함 */
} CorePestSummaryView;
typedef struct CorePestWorkerView {
    int32_t struct_size, resident_id, center_id, target_rat_id, working; /* struct 크기(struct_size)·거주민 식별자(resident_id)·중심 식별자(center_id)·목표 rat 식별자(target_rat_id)·working 저장 공간을 선언함 */
    int32_t cooldown_minutes, kills_today, action_tick, capture_tick;
} CorePestWorkerView;
CORE_API int32_t core_copy_pests(const CoreWorld *, CorePestView *, int32_t, int32_t *); /* core_copy_pests 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_pest_summary(const CoreWorld *, CorePestSummaryView *, int32_t); /* core_get_pest_summary 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_pest_worker(const CoreWorld *, int32_t, CorePestWorkerView *, int32_t); /* core_get_pest_worker 함수의 인자·반환형을 선언함 */
#ifdef __cplusplus /* __cplusplus 정의 여부로 중복 포함·환경 분기를 제어함 */
}
#endif
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
