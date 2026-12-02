/* sample_rules.c — 분리 난수·서식 추첨·상인 방문/저장 실제 표본 */
#include "expansion.h"
#include "platform.h"
#include "species_weights_expected.h" /* species_weights_expected.h의 선언을 이용함 */
#include "storage.h"
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
static int cycle(const CoreWanderingMerchantView *m) { /* cycle 함수의 처리 범위를 정의함 */
    unsigned char edge[15][15] = {{0}};
    for (int i = 0; i < m->offer_count; i++) {
        CoreBarterRecipe r; /* r 저장 공간을 선언함 */
        core_expansion_barter_recipe(m->recipe_ids[i], &r);
        edge[r.pay_resource][r.get_resource] = 1; /* edge[r.pay_resource][r.get_resource]: 1 저장 */
    }
    for (int k = 0; k < 15; k++)
        for (int i = 0; i < 15; i++) /* int i = 0부터 i < 15 동안 반복함 */
            for (int j = 0; j < 15; j++)
                edge[i][j] |= edge[i][k] && edge[k][j];
    for (int i = 0; i < 15; i++) /* int i = 0부터 i < 15 동안 반복함 */
        if (edge[i][i])
            return 1;
    return 0; /* 0 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    const char *directory = argc > 1 ? argv[1] : "build/reports/rule-samples"; /* 폴더(directory): 초기값으로 argc > 1 ? argv[1] : "build/reports/rule-samples" 이용 */
    int visits = argc > 2 ? atoi(argv[2]) : 1000;
    if (visits < 1 || visits > 100000)
        return 2; /* 2 반환 */
    game_make_dirs(directory);
    char path[1024];
    snprintf(path, sizeof(path), "%s/species_samples.csv", directory); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    FILE *species = platform_fopen_utf8(path, "wb");
    snprintf(path, sizeof(path), "%s/forecast_samples.csv", directory);
    FILE *forecast = platform_fopen_utf8(path, "wb"); /* 파일 스트림(forecast): 초기값으로 한글 경로로 연 파일 스트림 이용 */
    snprintf(path, sizeof(path), "%s/merchant_samples.csv", directory);
    FILE *merchant = platform_fopen_utf8(path, "wb");
    if (!species || !forecast || !merchant) /* 파일 스트림(species)·파일 스트림(forecast)·파일 스트림(merchant) 중 0 또는 널인 값이 있는지 확인함 */
        return 2;
    CoreNewGameParams p = {0};
    p.ruleset = 1; /* p의 ruleset: 1 저장 */
    p.seed = 42;
    strcpy(p.castle_name, u8"전수 표본");
    World *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
    if (core_create(&p, NULL, &w) != CORE_OK)
        return 2;
    int errors = 0, seen[85] = {0}; /* 오류수(errors): 초기값으로 0, seen[85] = {0} 이용 */
    fputs("biome,kind,expected_pct,observed_pct,samples,error\n", species);
    int tile = grid_index(&w->grid, 10, 10);
    CoreExpansionTileView saved = w->expansion->tiles[tile]; /* 타일 정보(saved): 초기값으로 w->expansion->tiles[tile] 이용 */
    int terrain = w->grid.terrain[tile], cold = w->expansion->water_cold[0];
    for (int biome = 0; biome < 11; biome++) {
        int count[CORE_EXP_ANIMALS] = {0}; /* count[CORE_EXP_ANIMALS]: 모든 필드를 0으로 초기화함 */
        w->expansion->tiles[tile].biome = biome == 10 ? 7 : biome;
        w->expansion->tiles[tile].water_id = biome == 7 || biome == 10 ? 1 : 0;
        w->expansion->water_cold[0] = biome == 7; /* w->expansion->water_cold[0]: biome == 7 저장 */
        w->grid.terrain[tile] = biome == 7 || biome == 10 ? CORE_TERRAIN_WATER : CORE_TERRAIN_GRASS;
        for (int i = 0; i < 100000; i++) {
            int kind = expansion_wild_kind(w, 10, 10); /* 종류(kind): 초기값으로 expansion_wild_kind 반환값 이용 */
            if (kind < 0 || kind >= CORE_EXP_ANIMALS) {
                errors++;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            count[kind]++; /* count[kind]를 1 증가시킴 */
        }
        for (int kind = 0; kind < CORE_EXP_ANIMALS; kind++) {
            double actual = count[kind] / 1000.0; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
            int bad = fabs(actual - EXPECTED_WEIGHTS[biome][kind]) > 1;
            errors += bad;
            fprintf(species, "%d,%d,%d,%.3f,100000,%d\n", biome, kind, EXPECTED_WEIGHTS[biome][kind], actual, /* 지정 스트림에 서식 문자열을 기록함 */
                    bad); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
    }
    w->expansion->tiles[tile] = saved; /* w->expansion->tiles[tile]: 타일 정보(saved) 저장 */
    w->grid.terrain[tile] = (uint8_t)terrain;
    w->expansion->water_cold[0] = (uint8_t)cold;
    fputs("band,kind,expected_pct,observed_pct,samples,error\n", forecast); /* 문자열을 지정 스트림에 기록함 */
    Rng rng;
    rng_seed(&rng, 124, 245);
    for (int band = 0; band < 4; band++) /* int band = 0부터 band < 4 동안 반복함 */
        for (int kind = 0; kind < 3; kind++) {
            int chance = expansion_forecast_probability(band, kind), count = 0;
            for (int i = 0; i < 100000; i++) /* int i = 0부터 i < 100000 동안 반복함 */
                count += rng_range(&rng, 0, 99) < chance;
            int bad = abs(count - chance * 1000) > 1000;
            errors += bad; /* 오류수(errors): bad 더함 */
            fprintf(forecast, "%d,%d,%d,%.3f,100000,%d\n", band, kind, chance, count / 1000.0, bad);
        }
    fputs("visit,rank,offers,mana,cycle,delay_days,save_hash_equal,error\n", merchant); /* 문자열을 지정 스트림에 기록함 */
    for (int i = 0; i < visits; i++) {
        w->rank = i % 5 + 1;
        CoreWanderingMerchantView *m = &w->expansion->wandering; /* m: 초기값으로 &w->expansion->wandering 이용 */
        memset(m, 0, sizeof(*m));
        m->visit_id = i;
        m->next_target_tick = 1; /* m의 다음값 목표 틱(next_target_tick): 1 저장 */
        w->clock.tick = 1;
        expansion_merchant_tick(w);
        int bad = m->state == CORE_MERCHANT_DORMANT, offers = m->offer_count, mana = 0, cyc = cycle(m); /* bad: 초기값으로 m->state == CORE_MERCHANT_DORMANT, offers = m->offer_count, mana = 0, cyc… 이용 */
        for (int k = 0; k < offers; k++) {
            CoreBarterRecipe r;
            core_expansion_barter_recipe(m->recipe_ids[k], &r); /* 물물교환 recipe 처리에 core_expansion_barter_recipe 함수를 이용함 */
            bad += r.rank > w->rank;
            mana += r.get_resource == CORE_RES_MANA;
            seen[r.id - 1]++; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            for (int j = k + 1; j < offers; j++)
                bad += m->recipe_ids[k] == m->recipe_ids[j]; /* bad: m->recipe_ids[k] == m->recipe_ids[j] 더함 */
        }
        bad +=
            offers != (int[]){0, 3, 4, 5, 5, 6}[w->rank] || mana != (int[]){0, 1, 1, 2, 2, 3}[w->rank] || cyc; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        m->x_milli = m->target_x * 1000 + 500;
        m->y_milli = m->target_y * 1000 + 500;
        expansion_merchant_tick(w); /* 상인 처리를 틱 처리를 수행함 (expansion_merchant_tick) */
        bad += m->state != CORE_MERCHANT_TRADING;
        snprintf(path, sizeof(path), "%s/merchant.sav", directory);
        uint64_t before = 0, after = 1; /* 이전(before): 초기값으로 0, after = 1 이용 */
        World *copy = NULL;
        int32_t line = 0;
        core_state_hash(w, &before); /* 현재 월드의 의미 상태 해시를 계산함 */
        int rc = core_save(w, path);
        if (rc == CORE_OK)
            rc = core_load(path, NULL, &copy, &line); /* rc: 월드 불러오기 성공·실패 코드 저장 */
        if (rc == CORE_OK)
            core_state_hash(copy, &after);
        int equal = rc == CORE_OK && before == after; /* equal: 초기값으로 rc == CORE_OK && before == after 이용 */
        bad += !equal;
        core_destroy(copy);
        int arrived = m->arrived_tick; /* arrived: 초기값으로 m의 arrived 틱(arrived_tick) 이용 */
        w->clock.tick = m->expires_tick;
        expansion_merchant_tick(w);
        m->x_milli = m->entry_x * 1000 + 500; /* m의 가로좌표천분값(x_milli): m->entry_x * 1000 + 500 저장 */
        m->y_milli = m->entry_y * 1000 + 500;
        expansion_merchant_tick(w);
        int delay = (m->next_target_tick - arrived) / 144; /* delay: 초기값으로 (m->next_target_tick - arrived) / 144 이용 */
        bad += delay < 24 || delay > 36;
        errors += bad;
        fprintf(merchant, "%d,%d,%d,%d,%d,%d,%d,%d\n", i + 1, w->rank, offers, mana, cyc, delay, equal, bad); /* 지정 스트림에 서식 문자열을 기록함 */
        if (i % 100 == 99) {
            printf("visits=%d errors=%d\n", i + 1, errors);
            fflush(stdout); /* 대기 중인 출력을 스트림에 반영함 */
        }
        if (bad) {
            fprintf(stderr, "visit failure i=%d state=%d rc=%d line=%d validate=%d\n", i, m->state, rc, line, /* 지정 스트림에 서식 문자열을 기록함 */
                    core_validate(w));
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    snprintf(path, sizeof(path), "%s/recipe_frequency.csv", directory); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    FILE *frequency = platform_fopen_utf8(path, "wb");
    if (frequency) {
        fputs("recipe,offers\n", frequency); /* 문자열을 지정 스트림에 기록함 */
        for (int id = 0; id < 85; id++)
            fprintf(frequency, "%d,%d\n", id + 1, seen[id]);
        fclose(frequency); /* 파일 스트림을 닫음 */
    }
    fclose(species);
    fclose(forecast); /* 파일 스트림을 닫음 */
    fclose(merchant);
    core_destroy(w);
    printf("content samples errors=%d\n", errors); /* 콘솔에 서식 문자열을 출력함 */
    return errors ? 1 : 0;
}
