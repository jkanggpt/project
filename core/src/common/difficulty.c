/*
 * difficulty.c — 난이도 프리셋 표 (설명은 difficulty.h)
 */
#include "difficulty.h"

static const DifficultyPreset PRESETS[CORE_DIFF_COUNT] = {
    {55, 60, 150, 60, 70}, /* PRESETS의 순서에 맞춰 {55, 60, 150, 60, 70} 초기 데이터를 배치함 */
    /* 보통 */
    {50, 100, 100, 100, 100},
    {45, 140, 75, 140, 130}, /* PRESETS의 순서에 맞춰 {45, 140, 75, 140, 130} 초기 데이터를 배치함 */
};

const DifficultyPreset *difficulty_preset(int32_t difficulty) { /* 난이도 preset 관련 처리를 수행함 */
    if (difficulty < 0 || difficulty >= CORE_DIFF_COUNT) { /* difficulty < 0 || difficulty >= CORE_DIFF_COUNT 조건에 따라 분기함 */
        difficulty = CORE_DIFF_NORMAL;
    }
    return &PRESETS[difficulty]; /* &PRESETS[difficulty] 반환 */
}
