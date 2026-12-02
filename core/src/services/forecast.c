/* expansion_services_services.c — 실제 사건과 같은 날짜별 계획을 복제해 예측합니다.
 */
#include "expansion.h"
#include "nature.h"
#include <string.h> /* string.h의 선언을 이용함 */
void expansion_event_rng(const World *w, int day, int stream, Rng *out) { /* 사건 난수 관련 처리를 수행함 */
    rng_seed(out, (uint64_t)(uint32_t)w->seed ^ ((uint64_t)(uint32_t)day << 32),
             (uint64_t)(unsigned)(stream + 123)); /* rng_seed 호출의 후속 인자를 지정함: (uint64_t)(unsigned)(stream + 123)) */
}
typedef struct Plan {
    int event, days, calm, plague, plague_cd, economic, economic_days, economic_cd; /* 사건(event)·일수(days)·calm·plague·plague_cd·economic·economic 일수(economic_days)·economic_cd 저장 공간을 선언함 */
} Plan;
static Plan plan_read(const World *w) { /* 계획 처리를 읽음 */
    return (Plan){w->nature.event, /* (Plan){w->nature.event 반환 */
                  w->nature.event_days,
                  w->nature.calm_days,
                  w->expansion->plague_days, /* return 호출의 후속 인자를 지정함: w->expansion->plague_days */
                  w->expansion->plague_cooldown,
                  w->expansion->economic_event,
                  w->expansion->economic_days, /* return 호출의 후속 인자를 지정함: w->expansion->economic_days */
                  w->expansion->economic_cooldown};
}
static void plan_day(const World *w, int day, Plan *p, int starts[3], int ends[3]) { /* 계획 일 관련 처리를 수행함 */
    Rng rng;
    expansion_event_rng(w, day, 1, &rng);
    int season = ((day - 1) / 12) % 4; /* 계절(season): 초기값으로 ((day - 1) / 12) % 4 이용 */
    memset(starts, 0, 3 * sizeof(int));
    memset(ends, 0, 3 * sizeof(int));
    const CoreDragonRaidView *dragon = &w->battle.saved.dragon; /* 드래곤 상태(dragon): 초기값으로 &w->battle.saved.dragon 이용 */
    int blocked = (day >= 223 && dragon->state != CORE_DRAGON_DEFEATED) ||
                  (day - 1) * 144 < dragon->grace_until_tick;
    if (p->event && --p->days <= 0) { /* p->event && --p->days <= 0 조건에 따라 분기함 */
        ends[0] = p->event;
        p->event = p->days = p->calm = 0;
    } else if (!p->event) /* 앞 조건이 아니면 p의 사건(event) 값이 비어 있는지 확인함 */
        p->calm++;
    if (!blocked && !p->event && p->calm >= 3 && rng_chance_permille(&rng, 35)) {
        int choices[4] = {CORE_NATURE_STORM}, count = 1; /* choices[4]: 배열·구조체 초기 항목을 지정함 */
        if (season < 2) {
            choices[count++] = CORE_NATURE_DROUGHT;
            choices[count++] = CORE_NATURE_BUMPER; /* choices[count++]: 코어 자연 bumper(CORE_NATURE_BUMPER) 저장 */
        }
        if (season == 3)
            choices[count++] = CORE_NATURE_COLD_SNAP; /* choices[count++]: 코어 자연 cold snap(CORE_NATURE_COLD_SNAP) 저장 */
        p->event = choices[rng_range(&rng, 0, count - 1)];
        p->days = p->event == CORE_NATURE_STORM     ? rng_range(&rng, 1, 3)
                  : p->event == CORE_NATURE_DROUGHT ? rng_range(&rng, 3, 6) /* p->days의 초기값·계산식을 이어 구성함 */
                                                    : rng_range(&rng, 2, 5);
        starts[0] = p->event; /* starts[0]: p의 사건(event) 저장 */
    }
    if (p->plague && --p->plague == 0) {
        p->plague_cd = 12; /* p의 plague_cd: 12 저장 */
        ends[1] = CORE_NATURE_PLAGUE;
    } else if (!p->plague && p->plague_cd > 0)
        p->plague_cd--; /* p->plague_cd--를 1 감소시킴 */
    if (!blocked && !p->plague && !p->plague_cd && rng_chance_permille(&rng, 8)) {
        p->plague = rng_range(&rng, 3, 6);
        starts[1] = CORE_NATURE_PLAGUE; /* starts[1]: 코어 자연 plague(CORE_NATURE_PLAGUE) 저장 */
    }
    if (p->economic_days && --p->economic_days == 0) {
        ends[2] = p->economic; /* ends[2]: p의 economic 저장 */
        p->economic = 0;
        p->economic_cd = 3;
    } else if (!p->economic_days && p->economic_cd > 0) /* 앞 조건이 아니면 !p->economic_days && p->economic_cd > 0 조건에 따라 분기함 */
        p->economic_cd--;
    if (!blocked && !p->economic_days && !p->economic_cd && rng_chance_permille(&rng, 10)) {
        p->economic = rng_range(&rng, 0, 1) ? CORE_NATURE_MINE_COLLAPSE : CORE_NATURE_TRADE_BOOM; /* p의 economic: rng_range(&rng, 0, 1) ? CORE_NATURE_MINE_COLLAPSE : CORE_NATURE_TRADE_BOOM 저장 */
        p->economic_days =
            p->economic == CORE_NATURE_MINE_COLLAPSE ? rng_range(&rng, 1, 3) : rng_range(&rng, 3, 6);
        starts[2] = p->economic; /* starts[2]: p의 economic 저장 */
    }
}
static void forecast_resolve(World *w, const int starts[3]); /* forecast_resolve 함수의 인자·반환형을 선언함 */
void expansion_advance_events(World *w) { /* 진행 사건목록 관련 처리를 수행함 */
    Plan p = plan_read(w);
    int starts[3], ends[3]; /* starts[3]·ends[3] 저장 공간을 선언함 */
    plan_day(w, exp_day(w), &p, starts, ends);
    forecast_resolve(w, starts);
    w->nature.event = p.event; /* w->nature.event: p의 사건(event) 저장 */
    w->nature.event_days = p.days;
    w->nature.calm_days = p.calm;
    w->nature.forecast = w->nature.forecast_days = 0; /* w->nature.forecast: w->nature.forecast_days = 0 저장 */
    w->expansion->plague_days = p.plague;
    w->expansion->plague_cooldown = p.plague_cd;
    w->expansion->economic_event = p.economic; /* w->expansion->economic_event: p의 economic 저장 */
    w->expansion->economic_days = p.economic_days;
    w->expansion->economic_cooldown = p.economic_cd;
    for (int i = 0; i < 3; i++) { /* int i = 0부터 i < 3 동안 반복함 */
        if (ends[i])
            events_push_count(&w->events, CORE_EVT_NATURE_ENDED, ends[i]);
        if (starts[i]) /* starts[i] 조건에 따라 분기함 */
            events_push_pair(&w->events, CORE_EVT_NATURE_STARTED, starts[i],
                             i == 0   ? p.days
                             : i == 1 ? p.plague /* events_push_pair 호출의 후속 인자를 지정함: : i == 1 ? p.plague */
                                      : p.economic_days);
    }
    if (starts[1]) { /* starts[1] 조건에 따라 분기함 */
        int base = w->villager_count / 8 + 1;
        int count = base + base * exp_clamp(w->pests.saved.density, 0, 40) / 100;
        int tries = w->villager_count * 2; /* tries: 초기값으로 w->villager_count * 2 이용 */
        while (count > 0 && tries-- > 0 && w->villager_count)
            if (nature_make_sick(w, w->villagers[rng_range(&w->rng, 0, w->villager_count - 1)]))
                count--; /* count--를 1 감소시킴 */
    }
    if (p.plague) {
        int sick = 0; /* sick: 초기값으로 0 이용 */
        for (int i = 0; i < w->villager_count; i++)
            sick += w->villagers[i]->sick_ticks > 0;
        for (int i = 0; i < sick && w->villager_count; i++) /* int i = 0부터 i < sick && w->villager_count 동안 반복함 */
            if (rng_chance_permille(&w->rng, exp_clamp(450 + 3 * w->pests.saved.density, 450, 650)))
                (void)nature_make_sick(w, w->villagers[rng_range(&w->rng, 0, w->villager_count - 1)]); /* 자연 생성 sick 처리에 nature_make_sick 함수를 이용함 */
    }
    if (p.event && p.event != CORE_NATURE_BUMPER)
        w->expansion->disaster_day = exp_day(w); /* w->expansion->disaster_day: 현재 일자 저장 */
}
void expansion_finish_events(World *w) { /* 사건목록 처리를 마무리함 */
    if(w->nature.event) events_push_count(&w->events, CORE_EVT_NATURE_ENDED, w->nature.event); /* w->nature.event 조건에 따라 분기함 */
    if(w->expansion->plague_days) { events_push_count(&w->events, CORE_EVT_NATURE_ENDED, CORE_NATURE_PLAGUE); w->expansion->plague_cooldown=12; }
    if(w->expansion->economic_event) { events_push_count(&w->events, CORE_EVT_NATURE_ENDED, w->expansion->economic_event); w->expansion->economic_cooldown=3; }
    w->nature.event=w->nature.event_days=w->nature.calm_days=w->nature.forecast=w->nature.forecast_days=0; /* w->nature.event: w->nature.event_days=w->nature.calm_days=w->nature.forecast=w->nature.for… 저장 */
    w->expansion->plague_days=w->expansion->economic_event=w->expansion->economic_days=0;
}
static int forecast_factor(const World *w, const Building *b) { /* 예보 factor 관련 처리를 수행함 */
    int total = 0;
    if (b->state != CORE_BSTATE_ACTIVE)
        return 0; /* 0 반환 */
    for (int i = 0; i < b->worker_count; i++)
        if (b->workers[i]->stats.intellect >= 5 && expansion_working_present(w, b, b->workers[i]))
            total += expansion_work_percent(w, b->workers[i], b->type) * 10; /* 합계(total): expansion_work_percent(w, b->workers[i], b->type) * 10 더함 */
    return total / 4;
}
int expansion_forecast_probability(int band, int which) { /* 예보 확률 관련 처리를 수행함 */
    static const int rates[4][3] = {{92, 2, 5}, {82, 6, 10}, {72, 10, 15}, {62, 15, 20}};
    return band >= 0 && band < 4 && which >= 0 && which < 3 ? rates[band][which] : 0; /* band >= 0 && band < 4 && which >= 0 && which < 3 ? rates[band][which] : 0 반환 */
}
int expansion_forecast_jitter(Rng *r, int band) { /* 예보 jitter 관련 처리를 수행함 */
    static const int weights[4][7] = {{0, 0, 15, 70, 15, 0, 0}, /* static const int weights[4][7]: 배열·구조체 초기 항목을 지정함 */
                                      {0, 5, 20, 50, 20, 5, 0},
                                      {0, 15, 20, 30, 20, 15, 0},
                                      {10, 15, 15, 20, 15, 15, 10}}; /* choices의 순서에 맞춰 {10, 15, 15, 20, 15, 15, 10}} 초기 데이터를 배치함 */
    int roll = rng_range(r, 0, 99);
    for (int i = 0; i < 7; i++)
        if ((roll -= weights[band][i]) < 0) /* (roll -= weights[band][i]) < 0 조건에 따라 분기함 */
            return i - 3;
    return 0; /* 0 반환 */
}
static int forecast_choice(Rng *rng, int stream, int day, int exclude) { /* 예보 choice 관련 처리를 수행함 */
    int choices[4], n = 0, season = ((day - 1) / 12) % 4; /* int choices[4], n: 0, season = ((day - 1) / 12) % 4 저장 */
    if (stream == 0) {
        choices[n++] = CORE_NATURE_STORM;
        if (season < 2) { /* season < 2 조건에 따라 분기함 */
            choices[n++] = CORE_NATURE_DROUGHT;
            choices[n++] = CORE_NATURE_BUMPER; /* choices[n++]: 코어 자연 bumper(CORE_NATURE_BUMPER) 저장 */
        }
        if (season == 3)
            choices[n++] = CORE_NATURE_COLD_SNAP; /* choices[n++]: 코어 자연 cold snap(CORE_NATURE_COLD_SNAP) 저장 */
    } else if (stream == 1)
        choices[n++] = CORE_NATURE_PLAGUE;
    else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        choices[n++] = CORE_NATURE_MINE_COLLAPSE;
        choices[n++] = CORE_NATURE_TRADE_BOOM; /* choices[n++]: 코어 자연 거래 boom(CORE_NATURE_TRADE_BOOM) 저장 */
    }
    for (int i = 0; i < n; i++)
        if (choices[i] == exclude) { /* choices[i] == exclude 조건에 따라 분기함 */
            choices[i] = choices[--n];
            i--; /* i--를 1 감소시킴 */
        }
    return n ? choices[rng_range(rng, 0, n - 1)] : exclude; /* n ? choices[rng_range(rng, 0, n - 1)] : exclude 반환 */
}
static int forecast_key(const World *w, int day, int type) { /* 예보 키 관련 처리를 수행함 */
    return 1 + (int)(expansion_map_hash(w->seed, day, type + 724) % 2147483646u); /* 1 + (int)(expansion_map_hash(w->seed, day, type + 724) % 2147483646u) 반환 */
}
static void forecast_add(Building *b, int type, int start, int end, int chance, int key, int source_type, /* 예보 처리를 추가함 */
                         int source_day, int status) { /* forecast_add 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (b->forecast_count >= CORE_EXP_FORECAST_MAX)
        return;
    for (int i = 0; i < b->forecast_count; i++) /* int i = 0부터 i < b->forecast_count 동안 반복함 */
        if (b->forecast_meta[i][0] == key ||
            (b->forecast_entries[i][0] == type && b->forecast_entries[i][1] == start))
            return; /* 현재 함수 처리를 끝냄 */
    int i = b->forecast_count++;
    memcpy(b->forecast_entries[i], (int[]){type, start, end, chance}, 4 * sizeof(int));
    memcpy(b->forecast_meta[i], (int[]){key, source_type, source_day, status}, 4 * sizeof(int)); /* (int[]){key, source_type, source_day, status} 내용을 b->forecast_meta[i]로 복사함 */
}
static void forecast_resolve(World *w, const int starts[3]) { /* 예보 resolve 관련 처리를 수행함 */
    int today = exp_day(w); /* today: 초기값으로 현재 일자 이용 */
    for (int j = 0; j < w->building_count; j++) {
        Building *b = w->buildings[j];
        if (b->type != CORE_BLD_OBSERVATORY) /* b->type != CORE_BLD_OBSERVATORY 조건에 따라 분기함 */
            continue;
        for (int i = 0; i < b->forecast_count; i++) {
            int *meta = b->forecast_meta[i], *entry = b->forecast_entries[i]; /* meta: 초기값으로 b->forecast_meta[i], *entry = b->forecast_entries[i] 이용 */
            if (!(meta[3] & 7)) {
                for (int k = 0; k < 3; k++)
                    if (starts[k] && meta[2] == today && meta[1] == starts[k]) /* starts[k] && meta[2] == today && meta[1] == starts[k] 조건에 따라 분기함 */
                        meta[3] = (meta[3] & 8) | (entry[0] == starts[k] ? 1 : 3);
                if (!(meta[3] & 7) && today > entry[2])
                    meta[3] = (meta[3] & 8) | 2; /* meta[3]: (meta[3] & 8) | 2 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
void expansion_forecast_refresh(World *w, Building *b) { /* 예보 처리를 갱신함 */
    if (b->type != CORE_BLD_OBSERVATORY) /* b->type != CORE_BLD_OBSERVATORY 조건에 따라 분기함 */
        return;
    int factor = forecast_factor(w, b), today = exp_day(w);
    if (!factor || b->forecast_day == today) /* !factor || b->forecast_day == today 조건에 따라 분기함 */
        return;
    int horizon = exp_clamp(12 + (12 * (factor < 3000 ? factor : 3000) + 500) / 1000, 12, 48);
    int old[24][4], old_meta[24][4], old_count = b->forecast_count; /* int old[24][4], old_meta[24][4], old_count: b의 예보 개수(forecast_count) 저장 */
    memcpy(old, b->forecast_entries, sizeof(old));
    memcpy(old_meta, b->forecast_meta, sizeof(old_meta));
    b->forecast_day = today; /* b의 예보 일(forecast_day): today 저장 */
    b->forecast_horizon = horizon;
    b->forecast_count = 0;
    memset(b->forecast_entries, 0, sizeof(b->forecast_entries)); /* b의 예보 entries(forecast_entries) 메모리를 0으로 채움 */
    memset(b->forecast_meta, 0, sizeof(b->forecast_meta));
    for (int i = 0; i < old_count; i++)
        if (old[i][1] <= today && old[i][2] >= today - 2) /* old[i][1] <= today && old[i][2] >= today - 2 조건에 따라 분기함 */
            forecast_add(b, old[i][0], old[i][1], old[i][2], old[i][3], old_meta[i][0], old_meta[i][1],
                         old_meta[i][2], old_meta[i][3]);
    int actual[49][3] = {{0}}, ends[3]; /* int actual[49][3]: 배열·구조체 초기 항목을 지정함 */
    Plan p = plan_read(w);
    for (int d = 1; d <= horizon; d++)
        plan_day(w, today + d, &p, actual[d], ends); /* 계획 일 처리에 plan_day 함수를 이용함 */
    Rng rng;
    expansion_event_rng(w, today, b->id + 1240, &rng);
    for (int d = 1; d <= horizon; d++) /* int d = 1부터 d <= horizon 동안 반복함 */
        for (int stream = 0; stream < 3; stream++)
            if (actual[d][stream]) {
                int band = (d - 1) / 12, source = actual[d][stream]; /* 구간(band): 초기값으로 (d - 1) / 12, source = actual[d][stream] 이용 */
                if (rng_range(&rng, 0, 99) >= expansion_forecast_probability(band, 0))
                    continue;
                int type = source; /* 종류(type): 초기값으로 원본(source) 이용 */
                if (rng_range(&rng, 0, 99) < expansion_forecast_probability(band, 1) && stream != 1)
                    type = forecast_choice(&rng, stream, today + d, source);
                int center = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                    exp_clamp(today + d + expansion_forecast_jitter(&rng, band), today + 1, today + horizon);
                int season = ((center - 1) / 12) % 4;
                if (((type == CORE_NATURE_DROUGHT || type == CORE_NATURE_BUMPER) && season >= 2) || /* ((type == CORE_NATURE_DROUGHT || type == CORE_NATURE_BUMPER) && season >= 2) || 조건에 따라 분기함 */
                    (type == CORE_NATURE_COLD_SNAP && season != 3))
                    center = today + d;
                int spread = band == 0 ? 1 : band == 3 ? 3 : 2; /* spread: 초기값으로 band == 0 ? 1 : band == 3 ? 3 : 2 이용 */
                int start = exp_clamp(center - spread, today + 1, today + horizon),
                    end = exp_clamp(center + spread, today + 1, today + horizon);
                int key = forecast_key(w, today + d, source), revised = 0; /* 키(key): 초기값으로 forecast_key(w, today + d, source), revised = 0 이용 */
                for (int i = 0; i < old_count; i++)
                    if (old_meta[i][0] == key &&
                        (old[i][0] != type || old[i][1] != start || old[i][2] != end)) /* if의 조건식에 (old[i][0] != type || old[i][1] != start || old[i][2] != end)) 항목을 결합함 */
                        revised = 8;
                forecast_add(b, type, start, end, expansion_forecast_probability(band, 0), key, source,
                             today + d, revised); /* forecast_add 호출의 후속 인자를 지정함: today + d, revised) */
            }
    for (int band = 0; band < 4 && band * 12 < horizon; band++)
        for (int stream = 0; stream < 3; stream++) { /* int stream = 0부터 stream < 3 동안 반복함 */
            if (rng_range(&rng, 0, 99) >= expansion_forecast_probability(band, 2))
                continue;
            for (int attempt = 0; attempt < 64; attempt++) { /* int attempt = 0부터 attempt < 64 동안 반복함 */
                int d = rng_range(&rng, band * 12 + 1, exp_clamp(band * 12 + 12, 1, horizon));
                int type = forecast_choice(&rng, stream, today + d, 0), spread = band == 0   ? 1
                                                                                 : band == 3 ? 3 /* int type의 초기값·계산식을 이어 구성함 */
                                                                                             : 2;
                int start = exp_clamp(d - spread, 1, horizon), end = exp_clamp(d + spread, 1, horizon),
                    valid = 1; /* 유효여부(valid): 1 저장 */
                for (int dd = start; dd <= end; dd++)
                    if (actual[dd][stream] == type)
                        valid = 0; /* 유효여부(valid): 0 저장 */
                int season = ((today + d - 1) / 12) % 4;
                if ((type == CORE_NATURE_DROUGHT || type == CORE_NATURE_BUMPER) && season >= 2)
                    valid = 0; /* 유효여부(valid): 0 저장 */
                if (type == CORE_NATURE_COLD_SNAP && season != 3)
                    valid = 0;
                if (!valid) /* 유효여부(valid) 중 0 또는 널인 값이 있는지 확인함 */
                    continue;
                int key = forecast_key(w, today * 128 + d, stream + 1000);
                forecast_add(b, type, today + start, today + end, expansion_forecast_probability(band, 0), /* 예보 처리를 추가함 (forecast_add) */
                             key, 0, 0, 0);
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        }
    for (int i = 1; i < b->forecast_count; i++) /* int i = 1부터 i < b->forecast_count 동안 반복함 */
        for (int j = i; j > 0 && b->forecast_entries[j][1] < b->forecast_entries[j - 1][1]; j--) {
            int temp[4];
            memcpy(temp, b->forecast_entries[j], sizeof(temp)); /* b->forecast_entries[j] 내용을 temp로 복사함 */
            memcpy(b->forecast_entries[j], b->forecast_entries[j - 1], sizeof(temp));
            memcpy(b->forecast_entries[j - 1], temp, sizeof(temp));
            memcpy(temp, b->forecast_meta[j], sizeof(temp)); /* b->forecast_meta[j] 내용을 temp로 복사함 */
            memcpy(b->forecast_meta[j], b->forecast_meta[j - 1], sizeof(temp));
            memcpy(b->forecast_meta[j - 1], temp, sizeof(temp)); /* temp 내용을 b->forecast_meta[j - 1]로 복사함 */
        }
}
void expansion_forecast_daily(World *w) { /* 예보 처리를 하루 처리를 수행함 */
    for (int i = 0; i < w->building_count; i++)
        expansion_forecast_refresh(w, w->buildings[i]); /* 예보 처리를 갱신함 (expansion_forecast_refresh) */
}
CORE_API int32_t core_expansion_forecast(const CoreWorld *w, int32_t id, CoreForecastView *out) { /* 예보 관련 처리를 수행함 */
    if (!w || !out) /* 월드(w)·난수 상태(out) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_NULL_ARG;
    const Building *b = entity_find_building(w, id);
    if (!w->expansion || !b || b->type != CORE_BLD_OBSERVATORY) /* !w->expansion || !b || b->type != CORE_BLD_OBSERVATORY 조건에 따라 분기함 */
        return CORE_ERR_INVALID_ARG;
    *out = (CoreForecastView){0};
    out->last_day = b->forecast_day; /* out의 마지막값 일(last_day): b의 예보 일(forecast_day) 저장 */
    out->stale = b->forecast_day < exp_day(w);
    out->reason = b->state != CORE_BSTATE_ACTIVE ? 1 : !forecast_factor(w, b) ? 2 : 0;
    out->horizon = b->forecast_horizon; /* out의 horizon: b의 예보 horizon(forecast_horizon) 저장 */
    out->count = b->forecast_count;
    for (int i = 0; i < out->count; i++)
        out->entries[i] = (CoreForecastEntry){b->forecast_entries[i][0],        b->forecast_entries[i][1], /* out->entries[i]: (CoreForecastEntry){b->forecast_entries[i][0], b->forecast_entries[i][1] 저장 */
                                              b->forecast_entries[i][2],        b->forecast_entries[i][3],
                                              b->forecast_meta[i][0],           b->forecast_meta[i][3] & 7,
                                              (b->forecast_meta[i][3] & 8) != 0}; /* out->entries[i]의 초기값·계산식을 이어 구성함 */
    return CORE_OK;
}
