/* 단일 업적의 정의·달성 기록·한 번만 받는 보상 */
#ifndef CASTLE_ACHIEVEMENTS_H
#define CASTLE_ACHIEVEMENTS_H
#include "castle_core.h" /* castle_core.h의 선언을 이용함 */
#include <stddef.h>

enum AchievementMetric {
    ACH_BUILDING, /* ACH_BUILDING 열거 항목을 정의함 */
    ACH_RESIDENCE,
    ACH_MANUAL_WORKER,
    ACH_ROADS, /* ACH_ROADS 열거 항목을 정의함 */
    ACH_RESOURCE,
    ACH_POPULATION,
    ACH_RANK, /* ACH_RANK 열거 항목을 정의함 */
    ACH_RESEARCH,
    ACH_TOTAL,
    ACH_PAVED_ROADS, /* ACH_PAVED_ROADS 열거 항목을 정의함 */
    ACH_DAYS,
    ACH_BATTLE /* ACH_BATTLE 열거 항목을 정의함 */
};
enum AchievementBattleMetric {
    ACH_BATTLE_RAIDS_SURVIVED, ACH_BATTLE_RAIDS_FULL_CLEAR, ACH_BATTLE_WARNING, ACH_BATTLE_STARTED, /* ACH_BATTLE_RAIDS_SURVIVED, ACH_BATTLE_RAIDS_FULL_CLEAR, ACH_BATTLE_WARNING, ACH_BA… 열거 항목을 정의함 */
    ACH_BATTLE_DEFEATED, ACH_BATTLE_WYVERNS, ACH_BATTLE_PHASE2, ACH_BATTLE_PHASE3, ACH_BATTLE_KEEP_PCT
};
enum AchievementTotal { /* AchievementTotal 열거형의 멤버 구성을 정의함 */
    ACH_TOTAL_HUNTS,
    ACH_TOTAL_REPAIRS,
    ACH_TOTAL_CURES, /* ACH_TOTAL_CURES 열거 항목을 정의함 */
    ACH_TOTAL_TRADES,
    ACH_TOTAL_BUILDINGS,
    ACH_TOTAL_COUNT /* ACH_TOTAL_COUNT 열거 항목을 정의함 */
};
typedef struct AchievementDefinition {
    int32_t rank, metric, parameter, target, gold, mana; /* 등급(rank)·metric·parameter·목표(target)·금화(gold)·마정석(mana) 저장 공간을 선언함 */
    const char *name, *guide;
    int32_t story_gate; /* story 성문(story_gate) 저장 공간을 선언함 */
} AchievementDefinition;
typedef struct AchievementState {
    int32_t completed[CORE_ACHIEVEMENT_COUNT], claimed[CORE_ACHIEVEMENT_COUNT]; /* completed[CORE_ACHIEVEMENT_COUNT]·claimed[CORE_ACHIEVEMENT_COUNT] 저장 공간을 선언함 */
    int32_t unlocked_rank, totals[ACH_TOTAL_COUNT];
} AchievementState;

const AchievementDefinition *achievement_definition(int index); /* achievement_definition 함수의 인자·반환형을 선언함 */
int achievement_current(const CoreWorld *world, const AchievementDefinition *definition); /* achievement_current 함수의 인자·반환형을 선언함 */
int achievement_visible(const CoreWorld *world, const AchievementDefinition *definition); /* achievement_visible 함수의 인자·반환형을 선언함 */
void achievement_refresh(CoreWorld *world); /* achievement_refresh 함수의 인자·반환형을 선언함 */
void achievement_mark_completed(CoreWorld *world, int index); /* achievement_mark_completed 함수의 인자·반환형을 선언함 */
void achievement_note(CoreWorld *world, int total); /* achievement_note 함수의 인자·반환형을 선언함 */
void achievement_note_building(CoreWorld *world, int type); /* achievement_note_building 함수의 인자·반환형을 선언함 */
void achievement_resource_changed(CoreWorld *world, int resource); /* achievement_resource_changed 함수의 인자·반환형을 선언함 */
int achievement_validate(const CoreWorld *world); /* achievement_validate 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
