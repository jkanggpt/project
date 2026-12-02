/* 동물 정의·출현 허용·수온별 가중치와 지역 생물량 */
#include "expansion.h"
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

const CoreAnimalInfo EXP_ANIMALS[CORE_EXP_ANIMALS] = {
    {10, 0, 5, 0, 1, 1520, 0, 0, 700, 750, 0, 0, 0, 0, u8"토끼"},
    {42, 0, 16, 3, 3, 1480, 0, 0, 1650, 1650, 0, 0, 0, 0, u8"사슴"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {42, 0, 16, 3, 3, 1480, 0, 0, 1650, 1650, 0, 0, 0, 0, u8"사슴"} 초기 데이터를 배치함 */
    {34, 3, 11, 2, 2, 1260, 0, 1, 1350, 1400, 0, 28, 1, 0, u8"산양"},
    {9, 0, 4, 0, 1, 780, 1100, 0, 750, 800, 0, 0, 0, 0, u8"오리"},
    {21, 3, 9, 1, 2, 1380, 0, 1, 1150, 1050, 0, 24, 1, 0, u8"여우"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {21, 3, 9, 1, 2, 1380, 0, 1, 1150, 1050, 0, 24, 1, 0, u8"여우"} 초기 데이터를 배치함 */
    {128, 0, 38, 7, 5, 1120, 0, 0, 2150, 2150, 0, 0, 0, 0, u8"낙타"},
    {80, 0, 24, 6, 4, 480, 1800, 0, 1650, 1050, 0, 0, 0, 0, u8"물개"},
    {65, 0, 30, 6, 4, 700, 0, 0, 2100, 1650, 1, 0, 0, 0, u8"소"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {65, 0, 30, 6, 4, 700, 0, 0, 2100, 1650, 1, 0, 0, 0, u8"소"} 초기 데이터를 배치함 */
    {28, 0, 12, 3, 2, 900, 0, 0, 1450, 1250, 1, 0, 0, 0, u8"양"},
    {36, 0, 18, 3, 3, 850, 0, 0, 1550, 1100, 1, 0, 0, 0, u8"돼지"},
    {9, 0, 2, 0, 1, 1000, 0, 0, 700, 750, 1, 0, 0, 0, u8"닭"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {9, 0, 2, 0, 1, 1000, 0, 0, 700, 750, 1, 0, 0, 0, u8"닭"} 초기 데이터를 배치함 */
    {50, 7, 14, 4, 3, 1420, 0, 2, 1650, 1300, 0, 22, 1, 0, u8"늑대"},
    {116, 15, 36, 9, 5, 1160, 0, 2, 2200, 2100, 0, 30, 1, 0, u8"곰"},
    {155, 18, 26, 12, 5, 720, 1250, 2, 2550, 1000, 0, 32, 1, 0, u8"악어"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {155, 18, 26, 12, 5, 720, 1250, 2, 2550, 1000, 0, 32, 1, 0, u8"악어"} 초기 데이터를 배치함 */
    {172, 14, 42, 9, 5, 1230, 0, 1, 2450, 1850, 0, 34, 1, 0, u8"버팔로"},
    {14, 4, 3, 1, 1, 880, 0, 2, 1500, 500, 0, 23, 1, 0, u8"뱀"},
    {105, 16, 30, 8, 5, 1480, 0, 2, 2050, 1500, 0, 22, 1, 0, u8"사자"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {105, 16, 30, 8, 5, 1480, 0, 2, 2050, 1500, 0, 22, 1, 0, u8"사자"} 초기 데이터를 배치함 */
    {200, 21, 51, 14, 6, 1250, 0, 1, 2750, 1950, 0, 36, 1, 0, u8"코뿔소"},
    {5, 0, 3, 0, 1, 720, 1000, 0, 550, 500, 0, 0, 0, 0, u8"개구리"},
    {44, 8, 11, 4, 3, 1340, 0, 2, 1500, 1150, 0, 22, 1, 0, u8"하이에나"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {44, 8, 11, 4, 3, 1340, 0, 2, 1500, 1150, 0, 22, 1, 0, u8"하이에나"} 초기 데이터를 배치함 */
    {30, 5, 8, 2, 2, 1440, 0, 1, 1350, 1200, 0, 23, 1, 0, u8"스라소니"},
    {32, 0, 9, 2, 2, 630, 1500, 0, 850, 1100, 0, 0, 0, 0, u8"펭귄"},
    {60, 0, 20, 3, 3, 1850, 0, 0, 1250, 2250, 0, 0, 0, 0, u8"타조"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {60, 0, 20, 3, 3, 1850, 0, 0, 1250, 2250, 0, 0, 0, 0, u8"타조"} 초기 데이터를 배치함 */
    {10, 0, 4, 0, 1, 1220, 0, 0, 800, 850, 0, 0, 0, 0, u8"꿩"},
    {170, 18, 34, 9, 4, 1450, 0, 1, 2200, 2050, 0, 24, 1, 5, u8"유니콘"},
    {150, 16, 24, 7, 3, 1100, 0, 2, 1550, 1750, 0, 25, 2, 3, u8"코카트리스"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {150, 16, 24, 7, 3, 1100, 0, 2, 1550, 1750, 0, 25, 2, 3, u8"코카트리스"} 초기 데이터를 배치함 */
    {260, 28, 48, 14, 5, 1550, 0, 2, 3000, 2500, 0, 30, 1, 6, u8"그리핀"},
    {340, 34, 60, 18, 5, 1400, 0, 2, 2850, 2000, 0, 26, 1, 8, u8"펜리르"},
    {420, 30, 75, 22, 6, 700, 0, 2, 3400, 2800, 0, 32, 2, 10, u8"히드라"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {420, 30, 75, 22, 6, 700, 0, 2, 3400, 2800, 0, 32, 2, 10, u8"히드라"} 초기 데이터를 배치함 */
    {190, 20, 28, 8, 3, 1050, 0, 1, 2350, 1150, 0, 27, 2, 4, u8"샐러맨더"},
    {72, 6, 22, 5, 4, 1600, 0, 1, 2150, 1850, 0, 28, 1, 0, u8"얼룩말"},
    {38, 0, 13, 3, 3, 950, 1250, 0, 1500, 950, 0, 0, 0, 0, u8"카피바라"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {38, 0, 13, 3, 3, 950, 1250, 0, 1500, 950, 0, 0, 0, 0, u8"카피바라"} 초기 데이터를 배치함 */
    {42, 0, 14, 3, 2, 1100, 0, 0, 1450, 1250, 1, 0, 0, 0, u8"염소"},
    {64, 0, 18, 5, 3, 1050, 0, 0, 1650, 1850, 1, 0, 0, 0, u8"알파카"},
    {20, 0, 7, 1, 2, 950, 0, 0, 850, 1150, 1, 0, 0, 0, u8"칠면조"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {20, 0, 7, 1, 2, 950, 0, 0, 850, 1150, 1, 0, 0, 0, u8"칠면조"} 초기 데이터를 배치함 */
    {84, 0, 24, 7, 4, 1380, 0, 0, 1900, 2100, 0, 0, 0, 0, u8"순록"},
    {75, 0, 27, 4, 4, 580, 1050, 0, 1350, 850, 0, 0, 0, 0, u8"거북"},
    {40, 5, 15, 3, 3, 1320, 0, 1, 1600, 1200, 0, 28, 1, 0, u8"멧돼지"}, /* 동물종 정보(EXP_ANIMALS)의 순서에 맞춰 {40, 5, 15, 3, 3, 1320, 0, 1, 1600, 1200, 0, 28, 1, 0, u8"멧돼지"} 초기 데이터를 배치함 */
    {26, 0, 7, 2, 2, 720, 0, 0, 1150, 800, 0, 0, 0, 0, u8"천산갑"},
    {2, 0, 0, 0, 0, 800, 0, 0, 550, 400, 0, 0, 0, 0, u8"쥐"}};
/* 출현 허용과 상대 가중치는 별개입니다. 호수의 두 수온은 같은 종 ID를 공유합니다. */
static const unsigned short GENERAL_BIOME_MASK[CORE_EXP_ANIMALS] = {
    67, 7,   40,  400, 39, 64, 160, 0, 0, 0, 0,   46,  46, 400, 529, 346, 513, 513, 384, 576,
    14, 160, 577, 3,   0,  0,  0,   0, 0, 0, 513, 400, 0,  0,   0,   44,  384, 94,  528}; /* static const unsigned short GENERAL_BIOME_MASK[CORE_EXP_ANIMALS]의 초기값·계산식을 이어 구성함 */
static const int WEIGHT[11][CORE_EXP_ANIMALS] = {
    {16, 20, 0, 0,  8, 0, 0, 0, 0, 0, 0,  0, 0, 0, 10, 0, 6, 7, 0, 0,
     0,  0,  9, 12, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0,  0, 0, 0, 0}, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 0, 0, 9, 12, 0, 0, 0, 0, 0, 0, 12, 0, 0, 0, 0, 0, 0, 0, 0} 초기 데이터를 배치함 */
    {10, 18, 0, 0, 10, 0, 0, 0, 0, 0, 0, 12, 12, 0, 0, 5, 0, 0,  0, 0,
     12, 0,  0, 6, 0,  0, 0, 0, 0, 0, 0, 0,  0,  0, 0, 0, 0, 15, 0},
    {0,  20, 0, 0, 8, 0, 0, 0, 0, 0, 0, 15, 15, 0, 0, 0,  0, 0,  0, 0, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 {0, 20, 0, 0, 8, 0, 0, 0, 0, 0, 0, 15, 15, 0, 0, 0, 0, 0, 0, 0 초기 데이터를 배치함 */
     10, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  0,  0, 0, 20, 0, 12, 0},
    {0,  0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 15, 17, 0, 0, 8,  0, 0,  0, 0,
     16, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0,  0,  0, 0, 14, 0, 10, 0}, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 16, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 14, 0, 10, 0} 초기 데이터를 배치함 */
    {0, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0,  0, 14, 10, 12, 0, 0,  0, 0,
     0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 18, 0, 0,  0,  0,  0, 14, 12},
    {0, 0,  12, 0, 9, 0, 16, 0, 0, 0, 0, 15, 16, 0, 0, 0,  0, 0, 0, 0, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 {0, 0, 12, 0, 9, 0, 16, 0, 0, 0, 0, 15, 16, 0, 0, 0, 0, 0, 0, 0 초기 데이터를 배치함 */
     0, 12, 0,  0, 0, 0, 0,  0, 0, 0, 0, 0,  0,  0, 0, 20, 0, 0, 0},
    {10, 0, 0,  0, 0, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 16, 0, 0,  0, 19,
     0,  0, 20, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0,  0, 13, 0}, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 0, 0, 20, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0} 초기 데이터를 배치함 */
    {0, 0,  0, 40, 0, 0, 35, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
     0, 25, 0, 0,  0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0, 0,  0, 20, 0, 10, 0,  0, 18, 0, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 {0, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 20, 0, 10, 0, 0, 18, 0 초기 데이터를 배치함 */
     0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 20, 0, 0,  0, 0,  17, 0, 0},
    {0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 0,  0, 0, 0, 18, 0, 17, 11, 0, 14,
     0, 0, 13, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0,  0, 0,  0,  10}, /* general 바이옴 마스크(GENERAL_BIOME_MASK)의 순서에 맞춰 0, 0, 13, 0, 0, 0, 0, 0, 0, 0, 17, 0, 0, 0, 0, 0, 0, 0, 10} 초기 데이터를 배치함 */
    {0, 0, 0, 28, 0, 0, 0, 0, 0, 0, 0, 0,  0, 18, 0, 0, 0,  0, 14, 0,
     0, 0, 0, 0,  0, 0, 0, 0, 0, 0, 0, 20, 0, 0,  0, 0, 20, 0, 0}};
CORE_API int32_t core_expansion_animal_info(int32_t kind, CoreAnimalInfo *out) { /* core_expansion_animal_info: 동물종의 이름·생태·전투 기본값을 조회함 */
    if (!out)
        return CORE_ERR_NULL_ARG;
    if (kind < 0 || kind >= CORE_EXP_ANIMALS) /* kind < 0 || kind >= CORE_EXP_ANIMALS 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    *out = EXP_ANIMALS[kind];
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_animal_weight(int32_t kind, int32_t biome, int32_t cold) { /* 동물 가중치 관련 처리를 수행함 */
    if (kind < 0 || kind >= CORE_EXP_ANIMALS || biome < 0 || biome >= CORE_BIOME_COUNT || cold < 0 || /* kind < 0 || kind >= CORE_EXP_ANIMALS || biome < 0 || biome >= CORE_BIOME_COUNT || cold < 0 || 조건에 따라 분기함 */
        cold > 1)
        return CORE_ERR_INVALID_ARG;
    return WEIGHT[biome == CORE_BIOME_LAKE && !cold ? 10 : biome][kind]; /* WEIGHT[biome == CORE_BIOME_LAKE && !cold ? 10 : biome][kind] 반환 */
}
static int animal_weight_row(const World *w, int p) { /* 동물 가중치 행 관련 처리를 수행함 */
    int b = w->expansion->tiles[p].biome, water = w->expansion->tiles[p].water_id; /* b: 초기값으로 w->expansion->tiles[p].biome, water = w->expansion->tiles[p].water_id 이용 */
    return b == CORE_BIOME_LAKE && water && !w->expansion->water_cold[water - 1] ? 10 : b;
}
CORE_API int32_t core_expansion_water(const CoreWorld *w, int32_t id, CoreWaterView *out) { /* 물 관련 처리를 수행함 */
    if (!w || !out)
        return CORE_ERR_NULL_ARG;
    if (!w->expansion || id < 1 || id > w->expansion->water_count) /* !w->expansion || id < 1 || id > w->expansion->water_count 조건에 따라 분기함 */
        return CORE_ERR_NOT_FOUND;
    out->id = id;
    out->area = w->expansion->water_area[id - 1]; /* out의 area: w->expansion->water_area[id - 1] 저장 */
    out->cold = w->expansion->water_cold[id - 1];
    out->capacity_milli = exp_clamp(5000 + out->area * 220, 12000, 130000) *
                          (exp_season(w) == 1   ? 110 /* out->capacity_milli의 초기값·계산식을 이어 구성함 */
                           : exp_season(w) == 3 ? 75
                                                : 100) /
                          100; /* out->capacity_milli의 초기값·계산식을 이어 구성함 */
    out->capacity_milli = out->capacity_milli * (out->cold ? 90 : 110) / 100;
    return CORE_OK; /* 성공 코드를 반환함 */
}
CORE_API int32_t core_expansion_habitats(const CoreWorld *w, CoreHabitatView *out, int32_t capacity) { /* core_expansion_habitats 함수의 처리 범위를 정의함 */
    if (!w || !out) /* 월드(w)·생태 지역(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    if (!w->expansion)
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    if (capacity < w->expansion->region_count)
        return CORE_ERR_BUFFER_TOO_SMALL;
    memcpy(out, w->expansion->regions, (size_t)w->expansion->region_count * sizeof(*out)); /* w->expansion->regions 내용을 생태 지역(out)로 복사함 */
    return w->expansion->region_count;
}
int expansion_animal_habitat(const World *w, int kind, int x, int y) { /* 동물 서식지 관련 처리를 수행함 */
    if (kind < 0 || kind >= CORE_EXP_ANIMALS || !grid_in_bounds(&w->grid, x, y))
        return 0;
    const ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    const CoreAnimalInfo *a = &EXP_ANIMALS[kind];
    int p = grid_index(&w->grid, x, y), water = e->tiles[p].water_id, biome = e->tiles[p].biome;
    if (a->livestock) /* a->livestock 조건에 따라 분기함 */
        return 0;
    if (a->behavior == 2 && exp_day(w) <= 10 && exp_dist(x, y, w->keep_x, w->keep_y) < 12)
        return 0; /* 0 반환 */
    if (water) {
        if (!a->swim_milli)
            return 0; /* 0 반환 */
        return core_expansion_animal_weight(kind, CORE_BIOME_LAKE, e->water_cold[water - 1]) > 0;
    }
    if (expansion_is_phantom(kind)) { /* expansion_is_phantom(kind) 조건에 따라 분기함 */
        return kind == 24   ? biome == 0
               : kind == 25 ? biome == 1
               : kind == 26 ? biome == 3 /* if의 조건식에 : kind == 26 ? biome == 3 항목을 결합함 */
               : kind == 27 ? biome == 2 || biome == 5
               : kind == 28 ? biome == 4 || biome == 8
                            : biome == 6 || biome == 9; /* if의 조건식에 : biome == 6 || biome == 9 항목을 결합함 */
    }
    return (GENERAL_BIOME_MASK[kind] & (1u << biome)) != 0; /* (GENERAL_BIOME_MASK[kind] & (1u << biome)) != 0 반환 */
}
int expansion_wild_kind(World *w, int x, int y) { /* wild 종류 관련 처리를 수행함 */
    int weights[CORE_EXP_ANIMALS] = {0}, sum = 0; /* weights[CORE_EXP_ANIMALS]: 배열·구조체 초기 항목을 지정함 */
    int p = grid_index(&w->grid, x, y), b = animal_weight_row(w, p);
    for (int k = 0; k < CORE_EXP_ANIMALS; k++) {
        weights[k] = WEIGHT[b][k] && expansion_animal_habitat(w, k, x, y) ? WEIGHT[b][k] : 0; /* weights[k]: WEIGHT[b][k] && expansion_animal_habitat(w, k, x, y) ? WEIGHT[b][k] : 0 저장 */
        sum += weights[k];
    }
    if (!sum) /* 합계(sum) 중 0 또는 널인 값이 있는지 확인함 */
        return -1;
    int roll = rng_range(&w->rng, 1, sum);
    for (int k = 0; k < CORE_EXP_ANIMALS; k++) /* int k = 0부터 k < CORE_EXP_ANIMALS 동안 반복함 */
        if ((roll -= weights[k]) <= 0)
            return k;
    return -1; /* -1 반환 */
}
/* refresh 가 1 이면 야생 동물의 지역을 지금 위치로 다시 정합니다 (매일 아침·사냥 등 실제 게임 진행).
 * 불러올 때는 0: 저장된 지역을 그대로 써야 저장 직전과 같은 상태(같은 해시)가 됩니다. 지역은 하루에 한 번만
 * 위치를 따라가므로, 낮 동안 경계를 넘은 동물은 저장 순간에 이전 지역을 가지고 있을 수 있습니다. */
static void ecology_recount(World *w, int refresh) { /* 생태 recount 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < e->region_count; i++)
        e->regions[i].count = e->regions[i].biomass = e->regions[i].aggressive = 0;
    for (i = 0; i < e->animal_count; i++) { /* i = 0부터 i < e->animal_count 동안 반복함 */
        CoreAnimalView *a = &e->animals[i];
        CoreHabitatView *r;
        if (!a->alive || a->owner) /* !a->alive || a->owner 조건에 따라 분기함 */
            continue;
        if (refresh)
            a->region = e->region_map[grid_index(&w->grid, a->x_milli / 1000, a->y_milli / 1000)]; /* a의 생태지역(region): e->region_map[grid_index(&w->grid, a->x_milli / 1000, a->y_milli / 1000)] 저장 */
        r = &e->regions[a->region];
        r->count++;
        r->biomass += EXP_ANIMALS[a->kind].biomass; /* r의 biomass: EXP_ANIMALS[a->kind].biomass 더함 */
        r->aggressive += !expansion_is_phantom(a->kind) && EXP_ANIMALS[a->kind].behavior == 2; /* r의 aggressive: !expansion_is_phantom(a->kind) && EXP_ANIMALS[a->kind].behavior == 2 더함 */
    }
}
void expansion_ecology_recount(World *w) { ecology_recount(w, 1); } /* 생태 recount 관련 처리를 수행함 */
static void ecology_regions(World *w) { /* 생태 생태지역목록 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    int i, j, centers[30][2], counts[30][10] = {{0}}; /* int i, j, centers[30][2], counts[30][10]: 배열·구조체 초기 항목을 지정함 */
    e->region_count = 30;
    memset(e->regions, 0, sizeof(e->regions));
    for (i = 0; i < 30; i++) { /* i = 0부터 i < 30 동안 반복함 */
        uint32_t h = (uint32_t)w->seed * 2654435761u + (uint32_t)i * 2246822519u;
        centers[i][0] = (i % 6) * w->grid.width / 6 + w->grid.width / 12 + (int)(h % 9) - 4;
        centers[i][1] = (i / 6) * w->grid.height / 5 + w->grid.height / 10 + (int)((h >> 10) % 9) - 4; /* centers[i][1]: (i / 6) * w->grid.height / 5 + w->grid.height / 10 + (int)((h >> 10) % 9)… 저장 */
        e->regions[i].id = i;
        e->regions[i].target = 5; /* e->regions[i].target: 5 저장 */
    }
    for (i = 0; i < e->cells; i++) {
        int x = i % w->grid.width, y = i / w->grid.width, best = INT32_MAX, chosen = 0; /* 가로좌표(x): 초기값으로 i % w->grid.width, y = i / w->grid.width, best = INT32_MAX, chosen = 0 이용 */
        for (j = 0; j < 30; j++) {
            int dx = x - centers[j][0], dy = y - centers[j][1], d = dx * dx + dy * dy;
            if (d < best) { /* d < best 조건에 따라 분기함 */
                best = d;
                chosen = j; /* chosen: j 저장 */
            }
        }
        e->region_map[i] = (uint8_t)chosen; /* e->region_map[i]: (uint8_t)chosen 저장 */
        e->regions[chosen].area++;
        counts[chosen][e->tiles[i].biome]++; /* counts[chosen][e->tiles[i].biome]를 1 증가시킴 */
    }
    for (i = 0; i < 30; i++) {
        CoreHabitatView *r = &e->regions[i]; /* 생태 지역(r): 초기값으로 &e->regions[i] 이용 */
        int b = 0, sum = 0, mass = 0, sample = -1;
        for (j = 1; j < 10; j++)
            if (counts[i][j] > counts[i][b]) /* counts[i][j] > counts[i][b] 조건에 따라 분기함 */
                b = j;
        r->biome = b;
        for (j = 0; j < e->cells; j++) /* j = 0부터 j < e->cells 동안 반복함 */
            if (e->region_map[j] == i && e->tiles[j].biome == b) {
                sample = j;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        int weight_row = sample >= 0 ? animal_weight_row(w, sample) : b;
        for (j = 0; j < CORE_EXP_ANIMALS; j++) /* j = 0부터 j < CORE_EXP_ANIMALS 동안 반복함 */
            if (sample >= 0 && core_expansion_animal_class(j) == 0 &&
                expansion_animal_habitat(w, j, sample % w->grid.width, sample / w->grid.width)) {
                sum += WEIGHT[weight_row][j]; /* 합계(sum): WEIGHT[weight_row][j] 더함 */
                mass += WEIGHT[weight_row][j] * EXP_ANIMALS[j].biomass;
            }
        int eligible = 0; /* eligible: 초기값으로 0 이용 */
        for (j = 0; j < e->cells; j++)
            if (e->region_map[j] == i && (!w->grid.block[j]) && (w->grid.cost[j] || e->tiles[j].water_id))
                eligible++; /* eligible를 1 증가시킴 */
        r->target = exp_clamp((eligible + 60) / 120, 2, 28);
        r->count_cap = (r->target * 14 + 9) / 10 + 2;
        if (r->count_cap < 3) /* r->count_cap < 3 조건에 따라 분기함 */
            r->count_cap = 3;
        r->capacity =
            exp_clamp((r->target * mass * 14 + (sum ? sum : 1) * 10 - 1) / ((sum ? sum : 1) * 10), 8, 95); /* 값을 하한과 상한 사이로 제한함 */
        if (e->region_capacity[i])
            r->capacity = e->region_capacity[i];
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            e->region_capacity[i] = r->capacity;
        r->pressure_until = e->region_pressure_until[i]; /* r의 pressure_until: e->region_pressure_until[i] 저장 */
    }
}
void expansion_ecology_init(World *w) { /* 생태 처리를 초기화함 */
    ecology_regions(w);
    ecology_recount(w, 1); /* 생태 recount 처리에 ecology_recount 함수를 이용함 */
}
void expansion_ecology_restore(World *w) { /* 생태 복원 관련 처리를 수행함 */
    ecology_regions(w); /* 생태 생태지역목록 처리에 ecology_regions 함수를 이용함 */
    ecology_recount(w, 0);
}
int expansion_animal_spawn(World *w, int region, int initial) { /* 동물 spawn 관련 처리를 수행함 */
    ExpansionState *e = w->expansion;
    CoreHabitatView *r = &e->regions[region];
    int n, i, total = 0, p = -1, x, y, kind = -1; /* int n, i, total: 0, p = -1, x, y, kind = -1 저장 */
    e->spawn_attempts++;
    for (i = 0; i < e->region_count; i++)
        total += e->regions[i].count; /* 합계(total): e->regions[i].count 더함 */
    if (total >= 360 || r->count >= r->count_cap || r->biomass >= r->capacity) {
        e->spawn_capacity_rejected++;
        return 0; /* 0 반환 */
    }
    for (n = 0; n < 256; n++) {
        i = rng_range(&w->rng, 0, e->cells - 1); /* i: 양끝을 포함한 범위 난수 저장 */
        if (e->region_map[i] != region || w->grid.occupant[i] || e->protected_cells[i] ||
            (!initial && e->visible[i]) || (!w->grid.cost[i] && w->grid.terrain[i] != CORE_TERRAIN_WATER))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        p = i;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    if (p < 0) {
        e->spawn_tile_rejected++; /* e의 spawn 타일 rejected(spawn_tile_rejected)를 1 증가시킴 */
        return 0;
    }
    x = p % w->grid.width; /* 가로좌표(x): p % w->grid.width 저장 */
    y = p / w->grid.width;
    for (n = 0; n < 5; n++) {
        kind = expansion_wild_kind(w, x, y); /* 종류(kind): expansion_wild_kind 반환값 저장 */
        if (kind >= 0 && r->biomass + EXP_ANIMALS[kind].biomass <= r->capacity &&
            (EXP_ANIMALS[kind].behavior != 2 || r->aggressive < exp_clamp((r->count_cap + 3) / 4, 2, 100)))
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        kind = -1;
    }
    if (kind < 0) { /* kind < 0 조건에 따라 분기함 */
        e->spawn_species_rejected++;
        return 0; /* 0 반환 */
    }
    for (i = 0; i < e->animal_count; i++)
        if (!e->animals[i].alive) /* !e->animals[i].alive 조건에 따라 분기함 */
            break;
    if (i == e->animal_count) {
        if (i >= CORE_EXP_MAX_ANIMALS) /* i >= CORE_EXP_MAX_ANIMALS 조건에 따라 분기함 */
            return 0;
        e->animal_count++; /* e의 동물수(animal_count)를 1 증가시킴 */
    }
    e->animals[i] = (CoreAnimalView){0};
    e->animals[i].id = e->next_animal_id++; /* e->animals[i].id: e->next_animal_id++ 저장 */
    e->animals[i].kind = kind;
    e->animals[i].hp = EXP_ANIMALS[kind].hp;
    e->animals[i].alive = 1; /* e->animals[i].alive: 1 저장 */
    e->animals[i].age = 120;
    e->animals[i].region = region;
    e->animals[i].x_milli = x * 1000 + 500; /* e->animals[i].x_milli: x * 1000 + 500 저장 */
    e->animals[i].y_milli = y * 1000 + 500;
    e->animals[i].last_land_biome = e->tiles[y * w->grid.width + x].biome;
    r->count++; /* r의 개수(count)를 1 증가시킴 */
    r->biomass += EXP_ANIMALS[kind].biomass;
    r->aggressive += EXP_ANIMALS[kind].behavior == 2;
    return 1; /* 1 반환 */
}
void expansion_ecology_daily(World *w) { /* 생태 처리를 하루 처리를 수행함 */
    ExpansionState *e = w->expansion; /* 확장 상태(e): 초기값으로 w의 확장규칙(expansion) 이용 */
    int i, day = exp_day(w), start = day % 30;
    e->spawn_attempts = e->spawn_capacity_rejected = e->spawn_tile_rejected = e->spawn_species_rejected = 0;
    expansion_ecology_recount(w); /* 생태 recount 처리에 expansion_ecology_recount 함수를 이용함 */
    memset(e->region_hunt_days, 0, sizeof(e->region_hunt_days));
    memset(e->region_pressure_until, 0, sizeof(e->region_pressure_until));
    for (i = 0; i < 30; i++) /* i = 0부터 i < 30 동안 반복함 */
        e->regions[i].pressure_until = 0;
    for (i = 0; i < 60; i++) {
        int id = (start + i) % 30; /* 식별자(id): 초기값으로 (start + i) % 30 이용 */
        CoreHabitatView *r = &e->regions[id];
        if (r->count >= r->target || r->count >= r->count_cap || r->biomass >= r->capacity)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int chance = r->count * 2 < r->target ? 90 : 75;
        if (rng_range(&w->rng, 0, 99) < chance)
            expansion_animal_spawn(w, id, 0); /* 동물 spawn 처리에 expansion_animal_spawn 함수를 이용함 */
    }
    if (day > 0) {
        static const int first[6] = {7, 20, 30, 42, 50, 12}; /* first[6]: 배열·구조체 초기 항목을 지정함 */
        int alive[6] = {0}, occupied[6][2] = {{0}};
        for (i = 0; i < e->animal_count; i++)
            if (e->animals[i].alive && !e->animals[i].owner && expansion_is_phantom(e->animals[i].kind)) { /* e->animals[i].alive && !e->animals[i].owner && expansion_is_phantom(e->animals[i].kind) 조건에 따라 분기함 */
                alive[e->animals[i].kind - 24]++;
                occupied[e->animals[i].kind - 24][exp_clamp(e->animals[i].phantom_slot, 0, 1)] = 1; /* occupied[e->animals[i].kind - 24][exp_clamp(e->animals[i].p…: 1 저장 */
            }
        for (int k = 0; k < 6; k++) {
            int kind = k + 24, unlock = first[k]; /* 종류(kind): 초기값으로 k + 24, unlock = first[k] 이용 */
            if (EXP_ANIMALS[kind].behavior == 2)
                unlock += w->difficulty == 0 ? 12 : w->difficulty == 2 ? -8 : 0;
            if (unlock < 1) /* unlock < 1 조건에 따라 분기함 */
                unlock = 1;
            int phantom_slot = !occupied[k][0] && day >= e->phantom_next_day[k]     ? 0
                               : !occupied[k][1] && day >= e->phantom_second_day[k] ? 1 /* int phantom_slot의 초기값·계산식을 이어 구성함 */
                                                                                    : -1;
            if (alive[k] >= 2 || day < unlock || (day - unlock) % 4 || phantom_slot < 0 ||
                rng_range(&w->rng, 0, 99) >= 20) /* 나머지 편향을 제거한 양끝 포함 범위 난수를 구함 */
                continue;
            for (int attempt = 0; attempt < 1000; attempt++) {
                int p = rng_range(&w->rng, 0, e->cells - 1), biome = e->tiles[p].biome, /* p: 초기값으로 rng_range(&w->rng, 0, e->cells - 1), biome = e->tiles[p].biome 이용 */
                    region = e->region_map[p];
                int habitat = k == 0   ? biome == 0
                              : k == 1 ? biome == 1 /* int habitat의 초기값·계산식을 이어 구성함 */
                              : k == 2 ? biome == 3
                              : k == 3 ? biome == 2 || biome == 5
                              : k == 4 ? biome == 4 || biome == 8 /* int habitat의 초기값·계산식을 이어 구성함 */
                                       : biome == 6 || biome == 9;
                CoreHabitatView *r = &e->regions[region];
                int total = 0; /* 합계(total): 초기값으로 0 이용 */
                for (int n = 0; n < e->region_count; n++)
                    total += e->regions[n].count;
                if (!habitat || total >= 360 || e->visible[p] || e->protected_cells[p] || w->grid.block[p] || /* !habitat || total >= 360 || e->visible[p] || e->protected_cells[p] || w->grid.block[p] || 조건에 따라 분기함 */
                    (!w->grid.cost[p] && !EXP_ANIMALS[kind].swim_milli) || r->count >= r->count_cap ||
                    r->biomass + EXP_ANIMALS[kind].biomass > r->capacity)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                int slot;
                for (slot = 0; slot < e->animal_count && e->animals[slot].alive; slot++) /* slot = 0부터 slot < e->animal_count && e->animals[slot].alive 동안 반복함 */
                    ;
                if (slot >= CORE_EXP_MAX_ANIMALS)
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                if (slot == e->animal_count)
                    e->animal_count++;
                CoreAnimalView *a = &e->animals[slot]; /* 동물(a): 초기값으로 &e->animals[slot] 이용 */
                *a = (CoreAnimalView){0};
                a->id = e->next_animal_id++;
                a->kind = kind; /* a의 종류(kind): 종류(kind) 저장 */
                a->hp = EXP_ANIMALS[kind].hp;
                a->alive = 1;
                a->age = 120; /* a의 age: 120 저장 */
                a->region = region;
                a->x_milli = p % w->grid.width * 1000 + 500;
                a->y_milli = p / w->grid.width * 1000 + 500; /* a의 세로좌표천분값(y_milli): p / w->grid.width * 1000 + 500 저장 */
                a->phantom_slot = phantom_slot;
                expansion_ecology_recount(w);
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
