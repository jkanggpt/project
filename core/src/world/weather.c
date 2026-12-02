/*
 * nature.c — 날씨, 자연 사건, 난방, 병 (설명은 nature.h)
 */
#include "expansion.h"
#include "nature.h"

static int season_now(const World *world) { return exp_season(world); } /* season_now: 현재 계절 번호 반환 */
static int day_in_season(const World *world) { return (exp_day(world) - 1) % 12 + 1; } /* day_in_season: (exp_day(world) - 1) % 12 + 1 반환 */

#include <stdlib.h>

#include "difficulty.h" /* difficulty.h의 선언을 이용함 */
#include "placement.h"
#include "population.h"
#include "world.h" /* world.h의 선언을 이용함 */

/* 계절별 농장 생산 % (봄, 여름, 가을, 겨울). 겨울에는 농장이 멈춥니다 → 가을에 비축 */
static const int32_t FARM_SEASON_PERCENT[CORE_SEASON_COUNT] = {100, 120, 110, 0};
/* 계절별 집 한 채의 하룻밤 난방 목재 (겨울은 두 배) */
static const int32_t HEATING_BY_SEASON[CORE_SEASON_COUNT] = {1, 0, 1, 2};
/* 계절별 비(겨울은 눈)가 올 확률 (천분율) */
static const int32_t WET_CHANCE[CORE_SEASON_COUNT] = {350, 150, 400, 550};
/* 난이도별 사건 확률·피해 배율 (%) — 평화, 보통, 혹독 */

/* 현재 사건 일정은 services/events.c에서 처리합니다. */

static const int32_t EVENT_WEATHER[CORE_NATURE_COUNT] = {-1,
                                                         CORE_WEATHER_CLEAR,
                                                         -1, /* 사건 날씨(EVENT_WEATHER)의 순서에 맞춰 -1 초기 데이터를 배치함 */
                                                         CORE_WEATHER_STORM,
                                                         CORE_WEATHER_SNOW,
                                                         -1, /* 사건 날씨(EVENT_WEATHER)의 순서에 맞춰 -1 초기 데이터를 배치함 */
                                                         CORE_WEATHER_CLEAR,
                                                         CORE_WEATHER_CLEAR};

void nature_init(Nature *nature) { /* 자연 처리를 초기화함 */
    nature->weather = CORE_WEATHER_CLEAR;
    nature->event = CORE_NATURE_NONE;
    nature->event_days = 0; /* nature의 사건 일수(event_days): 0 저장 */
    nature->forecast = CORE_NATURE_NONE;
    nature->forecast_days = 0;
    nature->calm_days = 0; /* nature의 calm 일수(calm_days): 0 저장 */
    nature->cold_houses = 0;
}

/* ---- 효과 질문 -------------------------------------------------------- */

int32_t nature_farm_percent(const World *world) { /* 자연 농장 백분율 관련 처리를 수행함 */
    int32_t percent = FARM_SEASON_PERCENT[season_now(world)];
    if (world->nature.weather == CORE_WEATHER_RAIN) { /* world->nature.weather == CORE_WEATHER_RAIN 조건에 따라 분기함 */
        percent = percent * 110 / 100;
    }
    if (world->nature.event == CORE_NATURE_DROUGHT) { /* world->nature.event == CORE_NATURE_DROUGHT 조건에 따라 분기함 */
        percent = percent * 50 / 100;
    } else if (world->nature.event == CORE_NATURE_BUMPER) {
        percent = percent * 150 / 100; /* 백분율(percent): percent * 150 / 100 저장 */
    }
    return percent; /* 백분율(percent) 반환 */
}

int32_t nature_walk_percent(const World *world) { /* 자연 걷기 백분율 관련 처리를 수행함 */
    if (world->nature.event == CORE_NATURE_STORM) /* world->nature.event == CORE_NATURE_STORM 조건에 따라 분기함 */
        return 90;
    switch (world->nature.weather) {
    case CORE_WEATHER_SNOW: /* CORE_WEATHER_SNOW인 경우를 처리함 */
        return 85;
    case CORE_WEATHER_STORM:
        return 80; /* 80 반환 */
    default:
        return 100; /* 100 반환 */
    }
}

int32_t nature_heating_per_house(const World *world) { /* 자연 heating per house 관련 처리를 수행함 */
    int32_t wood = HEATING_BY_SEASON[season_now(world)];
    if (world->nature.event == CORE_NATURE_COLD_SNAP) {
        wood += 1; /* 목재(wood): 1 더함 */
    }
    wood -= world->research.heating_minus; /* 연구 "따뜻한 불씨" */
    return wood > 0 ? wood : 0;
}

/* 난방이 필요한 집 (다 지었고 누가 사는 집) */
static int needs_heating(const Building *building) { /* 욕구 heating 관련 처리를 수행함 */
    return building->type == CORE_BLD_HOUSE && building->state == CORE_BSTATE_ACTIVE &&
           building->resident_count > 0; /* needs_heating 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}

void nature_winter_needs(const World *world, int32_t *out_food, int32_t *out_wood) { /* 자연 winter 욕구 관련 처리를 수행함 */
    int32_t season = season_now(world); /* 계절(season): 초기값으로 season_now 반환값 이용 */
    int32_t days;
    int32_t houses = 0;
    int32_t i; /* i 저장 공간을 선언함 */
    *out_food = 0;
    *out_wood = 0;
    if (season == CORE_SEASON_AUTUMN) { /* season == CORE_SEASON_AUTUMN 조건에 따라 분기함 */
        days = CLOCK_DAYS_PER_SEASON; /* 겨울 내내 */
    } else if (season == CORE_SEASON_WINTER) {
        days = CLOCK_DAYS_PER_SEASON - day_in_season(world) + 1; /* 남은 겨울 (오늘 포함) */
    } else {
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (i = 0; i < world->building_count; i++) {
        houses += needs_heating(world->buildings[i]); /* houses: needs_heating 반환값 더함 */
    }
    *out_food = (world->villager_count * NATURE_FOOD_PER_DAY_X10 * days + 9) / 10;
    *out_wood = houses * HEATING_BY_SEASON[CORE_SEASON_WINTER] * days; /* 출력값 목재(out_wood): houses * HEATING_BY_SEASON[CORE_SEASON_WINTER] * days 저장 */
}

/* ---- 하루 결산 -------------------------------------------------------- */

static void set_weather(World *world, int32_t weather) { /* 날씨 처리를 설정함 */
    if (world->nature.weather != weather) {
        world->nature.weather = weather; /* world->nature.weather: 날씨(weather) 저장 */
        events_push_count(&world->events, CORE_EVT_WEATHER_CHANGED, weather); /* 사건목록 push 개수 처리에 events_push_count 함수를 이용함 */
    }
}

static void roll_weather(World *world) { /* roll 날씨 관련 처리를 수행함 */
    int32_t season = season_now(world);
    int32_t event_weather = EVENT_WEATHER[world->nature.event];
    int32_t weather = CORE_WEATHER_CLEAR; /* 날씨(weather): 초기값으로 코어 날씨 초기화(CORE_WEATHER_CLEAR) 이용 */
    if (world->nature.event != CORE_NATURE_NONE && event_weather >= 0) {
        weather = event_weather;
    } else if (rng_chance_permille(&world->rng, WET_CHANCE[season])) { /* 앞 조건이 아니면 rng_chance_permille(&world->rng, WET_CHANCE[season]) 조건에 따라 분기함 */
        weather = season == CORE_SEASON_WINTER ? CORE_WEATHER_SNOW : CORE_WEATHER_RAIN;
    }
    set_weather(world, weather); /* 날씨 처리를 설정함 (set_weather) */
}

/* 지난밤 난방: 집마다 목재를 쓰고, 모자란 집은 춥습니다 (그 집 주민의 기분이 떨어짐) */

/* 진행 중인 사건을 하루 진행하고, 예보된 사건을 시작합니다 */

/* 내일의 사건을 고릅니다: 내일 계절에 일어날 수 있는 사건들의 확률을 차례로 더해 한 번 굴립니다 */

/* 가을 첫날과 닷새째: 겨울을 나기에 모자라면 미리 알립니다 */

void nature_daily(World *world) { /* 자연 처리를 하루 처리를 수행함 */
    expansion_advance_events(world);
    roll_weather(world); /* roll 날씨 처리에 roll_weather 함수를 이용함 */
}

/* ---- 병 -------------------------------------------------------------- */

int nature_make_sick(World *world, Villager *villager) { /* 자연 생성 sick 관련 처리를 수행함 */
    if (villager->sick_ticks > 0 || villager->state == CORE_VS_LEAVING) {
        return 0; /* 0 반환 */
    }
    /* 체력이 좋을수록 빨리 낫습니다: 체력 1 → 1.4배, 5 → 1배, 10 → 0.5배 */
    villager->sick_ticks = NATURE_SICK_TICKS * (15 - villager->stats.vitality) / 10;
    villager->sick_ticks =
        villager->sick_ticks * (100 - world->research.healing_pct) / 100; /* 연구 "약초 마법" */
    if (villager->sick_ticks < 1) {
        villager->sick_ticks = 1; /* villager의 sick 틱수(sick_ticks): 1 저장 */
    }
    villager->heal_ticks = 0;
    villager->flags |= CORE_VF_SICK; /* villager의 표식(flags): 코어 vf sick(CORE_VF_SICK) 비트 표식을 합침 */
    events_push_villager(&world->events, CORE_EVT_VILLAGER_SICK, villager->id, 0, 0, villager->name);
    return 1; /* 1 반환 */
}

void nature_cure(World *world, Villager *villager, int by_healer) { /* 자연 cure 관련 처리를 수행함 */
    villager->sick_ticks = 0; /* villager의 sick 틱수(sick_ticks): 0 저장 */
    villager->heal_ticks = 0;
    villager->flags &= ~CORE_VF_SICK;
    if (by_healer) { /* by_healer 조건에 따라 분기함 */
        villager->health = villager->health + 20 > 100 ? 100 : villager->health + 20;
    }
    events_push_villager(&world->events, CORE_EVT_VILLAGER_CURED, villager->id, by_healer, 0, villager->name); /* 사건목록 push 주민 처리에 events_push_villager 함수를 이용함 */
}

void nature_sick_tick(World *world, Villager *villager) { /* 자연 sick 처리를 틱 처리를 수행함 */
    if (villager->sick_ticks <= 0) { /* villager->sick_ticks <= 0 조건에 따라 분기함 */
        return;
    }
    /* 앓는 동안 두 시간마다 건강이 1 줄어듭니다 (사흘이면 약 36) */
    if (world->clock.tick % 12 == 0) {
        villager->health--; /* villager->health--를 1 감소시킴 */
    }
    villager->sick_ticks--;
    if (villager->sick_ticks == 0) { /* villager->sick_ticks == 0 조건에 따라 분기함 */
        nature_cure(world, villager, 0); /* 자연 cure 처리에 nature_cure 함수를 이용함 */
    }
}

Building *nature_open_healer(const World *world, const Villager *villager) { /* 자연 열기 healer 관련 처리를 수행함 */
    Building *best = NULL;
    int32_t best_distance = 0;
    int32_t i; /* i 저장 공간을 선언함 */
    if (world->bank.amount[CORE_RES_HERBS] <= 0) {
        return NULL; /* 널 포인터 반환 */
    }
    for (i = 0; i < world->building_count; i++) {
        Building *building = world->buildings[i]; /* 건물(building): 초기값으로 world->buildings[i] 이용 */
        int32_t distance;
        if (building->type != CORE_BLD_HEALER || building->state != CORE_BSTATE_ACTIVE ||
            building->worker_count == 0 || building->door_x < 0) { /* if의 조건식에 building->worker_count == 0 || building->door_x < 0) { 항목을 결합함 */
            continue;
        }
        distance = abs(building->door_x - villager->loc_x) + abs(building->door_y - villager->loc_y); /* 거리(distance): 정수 절댓값 저장 */
        if (best == NULL || distance < best_distance) {
            best = building;
            best_distance = distance; /* 최선값 거리(best_distance): 거리(distance) 저장 */
        }
    }
    return best; /* 건물(best) 반환 */
}
