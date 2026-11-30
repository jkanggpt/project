/* 단일 업적의 정의·달성 기록·한 번만 받는 보상 */
#ifndef CASTLE_ACHIEVEMENTS_H
#define CASTLE_ACHIEVEMENTS_H
#include "castle_core.h"
#include <stddef.h>

enum AchievementMetric {
    ACH_BUILDING,
    ACH_RESIDENCE,
    ACH_MANUAL_WORKER,
    ACH_ROADS,
    ACH_RESOURCE,
    ACH_POPULATION,
    ACH_RANK,
    ACH_RESEARCH,
    ACH_TOTAL,
    ACH_PAVED_ROADS,
    ACH_DAYS,
    ACH_BATTLE
};
enum AchievementBattleMetric {
    ACH_BATTLE_RAIDS_SURVIVED, ACH_BATTLE_RAIDS_FULL_CLEAR, ACH_BATTLE_WARNING, ACH_BATTLE_STARTED,
    ACH_BATTLE_DEFEATED, ACH_BATTLE_WYVERNS, ACH_BATTLE_PHASE2, ACH_BATTLE_PHASE3, ACH_BATTLE_KEEP_PCT
};
enum AchievementTotal {
    ACH_TOTAL_HUNTS,
    ACH_TOTAL_REPAIRS,
    ACH_TOTAL_CURES,
    ACH_TOTAL_TRADES,
    ACH_TOTAL_BUILDINGS,
    ACH_TOTAL_COUNT
};
typedef struct AchievementDefinition {
    int32_t rank, metric, parameter, target, gold, mana;
    const char *name, *guide;
    int32_t story_gate;
} AchievementDefinition;
typedef struct AchievementState {
    int32_t completed[CORE_ACHIEVEMENT_COUNT], claimed[CORE_ACHIEVEMENT_COUNT];
    int32_t unlocked_rank, totals[ACH_TOTAL_COUNT];
} AchievementState;

const AchievementDefinition *achievement_definition(int index);
int achievement_current(const CoreWorld *world, const AchievementDefinition *definition);
int achievement_visible(const CoreWorld *world, const AchievementDefinition *definition);
void achievement_refresh(CoreWorld *world);
void achievement_mark_completed(CoreWorld *world, int index);
void achievement_note(CoreWorld *world, int total);
void achievement_note_building(CoreWorld *world, int type);
void achievement_resource_changed(CoreWorld *world, int resource);
int achievement_validate(const CoreWorld *world);
#endif
