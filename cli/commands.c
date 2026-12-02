/*
 * commands.c — 대화형 메뉴 명령들 (설명은 commands.h)
 */
#include "commands.h"

#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>

#include "console.h"
#include "format.h" /* format.h의 선언을 이용함 */

#define CLI_MORNING_MINUTE (6 * 60)

/* 모든 현행 건물에 읽을 수 있는 지도 기호를 제공합니다. */
char cli_building_symbol(int32_t type) { /* 콘솔 건물 symbol 관련 처리를 수행함 */
    static const char symbols[CORE_CAT_COUNT] = {'K', 'H', 'R', 'W', '#', '&', '=', 'F', 'P',
                                                 'L', 'M', 'f', 'C', 'E', 'A', 'h', 'T', 'B'}; /* static const char symbols[CORE_CAT_COUNT]의 초기값·계산식을 이어 구성함 */
    CoreExpansionBuildingInfo info;
    if (core_expansion_building_info(type, &info) != CORE_OK)
        return '?'; /* '?' 반환 */
    if (type == CORE_BLD_GATE || type == CORE_BLD_PALISADE_GATE || type == CORE_BLD_STONE_GATE ||
        type == CORE_BLD_IRON_GATE)
        return '+'; /* '+' 반환 */
    return info.category >= 0 && info.category < CORE_CAT_COUNT ? symbols[info.category] : '?';
}

void cli_print_events(CoreWorld *world) { /* 콘솔 print 사건목록 관련 처리를 수행함 */
    CoreEventView event;
    char text[200];
    int32_t produced[CORE_RES_COUNT]; /* produced[CORE_RES_COUNT] 저장 공간을 선언함 */
    int32_t i;
    memset(produced, 0, sizeof(produced));
    while (core_poll_event(world, &event) == 1) { /* core_poll_event(world, &event) == 1인 동안 반복함 */
        if (event.type == CORE_EVT_PRODUCED) {
            if (event.b >= 0 && event.b < CORE_RES_COUNT) {
                produced[event.b] += event.c; /* 생산은 너무 많아서 합계만 */
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        fmt_event(&event, text, sizeof(text));
        printf(u8"  · %s\n", text); /* 콘솔에 서식 문자열을 출력함 */
    }
    for (i = 0; i < CORE_RES_COUNT; i++) {
        if (produced[i] > 0) { /* produced[i] > 0 조건에 따라 분기함 */
            printf(u8"  · 생산: %s +%d\n", fmt_resource_name(i), (int)produced[i]); /* 콘솔에 서식 문자열을 출력함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

static void print_result(const char *action, int32_t rc) { /* print 결과 관련 처리를 수행함 */
    if (rc == CORE_OK) {
        printf("%s: %s\n", action, fmt_result_message(rc)); /* 콘솔에 서식 문자열을 출력함 */
    } else {
        printf(u8"%s 실패: %s (%s)\n", action, fmt_result_message(rc), core_result_name(rc)); /* 콘솔에 서식 문자열을 출력함 */
    }
}

/* 기존 게임을 새 게임으로 바꿉니다 (기존 것은 해제) */

/* ticks 만큼 한 틱씩 진행하며 걷기를 흉내 냅니다 */
static int32_t advance(CliContext *context, int32_t ticks) { /* 진행 관련 처리를 수행함 */
    int32_t i;
    for (i = 0; i < ticks; i++) { /* i = 0부터 i < ticks 동안 반복함 */
        int rc = game_session_step(context->session, 1440.0f / context->session->config.ticks_per_day);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

/* ---- 명령 ------------------------------------------------------------ */

static int cmd_status(CliContext *context) { /* cmd 처리상태 관련 처리를 수행함 */
    CoreSummaryView summary;
    char date[96]; /* date[96] 저장 공간을 선언함 */
    int32_t i;
    int32_t rc = core_get_summary(context->world, &summary);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        print_result(u8"상태 읽기", rc);
        return 1; /* 1 반환 */
    }
    fmt_date(&summary, date, sizeof(date));
    printf("\n=== %s ===\n", summary.castle_name); /* 콘솔에 서식 문자열을 출력함 */
    printf(u8"날짜   : %s\n", date);
    printf(u8"난이도 : %s   시드: %d\n", fmt_difficulty_name(summary.difficulty), (int)summary.seed);
    printf(u8"등급   : %s%s (방어 점수 %d, 끝낸 연구 %d)\n", fmt_rank_name(summary.rank), /* 콘솔에 서식 문자열을 출력함 */
           summary.rank_ready ? u8" — 지금 승급할 수 있습니다 (메뉴 20)" : "", (int)summary.defense,
           (int)summary.research_done);
    { /* symbols의 순서에 맞춰 { 초기 데이터를 배치함 */
        CoreGuideView guide;
        /* 튜토리얼 세이브를 콘솔에서 불러왔을 때도 같은 안내를 보여 줍니다 */
        if (core_guide_view(context->world, &guide) == CORE_OK && guide.active && !guide.finished) {
            printf(u8"튜토리얼 %d/%d: %s — %s", (int)guide.step + 1, (int)guide.count, guide.title,
                   guide.body); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
            if (guide.progress_need > 0)
                printf(u8" (%s %d/%d)", guide.progress_label, (int)guide.progress, (int)guide.progress_need);
            printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
        }
    }
    if (summary.outcome == CORE_OUTCOME_WON) { /* summary.outcome == CORE_OUTCOME_WON 조건에 따라 분기함 */
        printf(u8"결과   : 승리! 왕성이 되었습니다. 계속 다스릴 수 있습니다.\n");
    } else if (summary.outcome == CORE_OUTCOME_LOST) {
        printf(u8"결과   : 패배 — %s. 시간이 더는 흐르지 않습니다. (새 게임: 메뉴 14)\n", /* 콘솔에 서식 문자열을 출력함 */
               fmt_lose_reason(summary.lose_reason));
    }
    printf(u8"주민   : %d명 (집 없음 %d, 일하는 사람 %d / 일자리 %d, 집 자리 %d), 평균 기분 %d\n", /* 콘솔에 서식 문자열을 출력함 */
           (int)summary.population, (int)summary.homeless, (int)summary.employed, (int)summary.job_slots,
           (int)summary.housing_capacity, (int)summary.average_mood);
    printf(u8"자원   :"); /* 콘솔에 서식 문자열을 출력함 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        printf(" %s %d", fmt_resource_name(i), (int)summary.resources[i]);
        if (summary.resource_capacity[i] > 0) { /* summary.resource_capacity[i] > 0 조건에 따라 분기함 */
            printf("/%d", (int)summary.resource_capacity[i]);
        }
        if (summary.resource_delta[i] != 0) { /* summary.resource_delta[i] != 0 조건에 따라 분기함 */
            printf("(%+d)", (int)summary.resource_delta[i]);
        }
        printf(i + 1 < CORE_RES_COUNT ? "," : "\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    printf(u8"날씨   : %s, 농장 %d%%", fmt_weather_name(summary.weather), (int)summary.farm_percent);
    if (summary.nature_event != CORE_NATURE_NONE) { /* summary.nature_event != CORE_NATURE_NONE 조건에 따라 분기함 */
        printf(u8", %s (%d일 남음)", fmt_nature_name(summary.nature_event), (int)summary.nature_days_left);
    }
    if (summary.forecast_event != CORE_NATURE_NONE) { /* summary.forecast_event != CORE_NATURE_NONE 조건에 따라 분기함 */
        printf(u8", 내일 %s 예보", fmt_nature_name(summary.forecast_event));
    }
    printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
    if (summary.winter_food_need > 0 || summary.winter_wood_need > 0) {
        printf(u8"겨울   : 봄까지 식량 %d / %d, 목재 %d / %d (집 한 채 하룻밤 난방 %d)\n",
               (int)summary.resources[CORE_RES_FOOD], (int)summary.winter_food_need, /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
               (int)summary.resources[CORE_RES_WOOD], (int)summary.winter_wood_need,
               (int)summary.heating_per_house); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    if (summary.sick_count > 0 || summary.cold_houses > 0) {
        printf(u8"걱정   : 아픈 주민 %d명, 추운 집 %d채\n", (int)summary.sick_count, /* 콘솔에 서식 문자열을 출력함 */
               (int)summary.cold_houses);
    }
    if (summary.raid_id != 0) { /* summary.raid_id != 0 조건에 따라 분기함 */
        printf(u8"습격   : %s 습격 중! 남은 적 %d명 (경비병 %d명)\n", fmt_threat_name(summary.raid_type),
               (int)summary.raid_enemies_left, (int)summary.guards);
    } else if (summary.threat_type != CORE_THREAT_NONE) { /* 앞 조건이 아니면 summary.threat_type != CORE_THREAT_NONE 조건에 따라 분기함 */
        printf(u8"위협   : %s %d명, %s쪽에서 %d일 %d시간 뒤 (경비병 %d명)\n",
               fmt_threat_name(summary.threat_type), (int)summary.threat_strength,
               fmt_direction_name(summary.threat_direction), (int)(summary.threat_ticks_left / 144), /* fmt 방향 이름 처리에 fmt_direction_name 함수를 이용함 */
               (int)(summary.threat_ticks_left % 144 / 6), (int)summary.guards);
    }
    if (summary.merchant_days_left > 0) { /* summary.merchant_days_left > 0 조건에 따라 분기함 */
        printf(u8"상인   : 떠돌이 상인이 %d일 더 머뭅니다 (메뉴 17)\n", (int)summary.merchant_days_left);
    }
    if (summary.research_active >= 0) { /* summary.research_active >= 0 조건에 따라 분기함 */
        CoreResearchView research;
        if (core_get_research(context->world, summary.research_active, &research) == CORE_OK) {
            printf(u8"연구   : %s %d/%d점 (일하는 마법사 %d명)\n", fmt_research_name(research.key), /* 콘솔에 서식 문자열을 출력함 */
                   (int)summary.research_progress, (int)summary.research_points, (int)summary.research_mages); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
    }
    if (summary.tutorial_done != (1 << CORE_TUTORIAL_COUNT) - 1) { /* summary.tutorial_done != (1 << CORE_TUTORIAL_COUNT) - 1 조건에 따라 분기함 */
        printf(u8"초기 업적 (전체 목록·보상은 업적 메뉴):");
        for (i = 0; i < CORE_TUTORIAL_COUNT; i++) {
            printf(" [%s] %s", (summary.tutorial_done >> i) & 1 ? "v" : " ", fmt_tutorial_name(i)); /* 콘솔에 서식 문자열을 출력함 */
        }
        printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    return 1; /* 1 반환 */
}

static int cmd_map(CliContext *context) { /* cmd 지도 관련 처리를 수행함 */
    static const char TERRAIN_SYMBOLS[CORE_TERRAIN_COUNT] = {'.', 'T', '^', '~', '*'}; /* TERRAIN_SYMBOLS[CORE_TERRAIN_COUNT]: 배열·구조체 초기 항목을 지정함 */
    CoreSummaryView summary;
    CoreBuildingView *buildings = NULL;
    uint8_t *terrain; /* 지형(terrain) 저장 공간을 선언함 */
    uint8_t *roads;
    char *canvas;
    int32_t count = 0; /* 개수(count): 초기값으로 0 이용 */
    int32_t cells;
    int32_t x;
    int32_t y; /* 세로좌표(y) 저장 공간을 선언함 */
    int32_t i;
    if (core_get_summary(context->world, &summary) != CORE_OK) {
        return 1; /* 1 반환 */
    }
    cells = summary.map_width * summary.map_height;
    /* 지도 크기와 건물 수는 실행 중에 정해지므로 동적으로 할당합니다 */
    terrain = (uint8_t *)malloc((size_t)cells);
    roads = (uint8_t *)malloc((size_t)cells);
    canvas = (char *)malloc((size_t)cells); /* canvas: 할당한 메모리 포인터 저장 */
    buildings =
        (CoreBuildingView *)malloc((size_t)(summary.building_count_hint + 1) * sizeof(CoreBuildingView));
    if (terrain == NULL || roads == NULL || canvas == NULL || buildings == NULL || /* terrain == NULL || roads == NULL || canvas == NULL || buildings == NULL || 조건에 따라 분기함 */
        core_copy_terrain(context->world, terrain, cells) != CORE_OK ||
        core_copy_roads(context->world, roads, cells) != CORE_OK ||
        core_copy_buildings(context->world, buildings, summary.building_count_hint + 1, &count) != CORE_OK) { /* 건물목록 처리를 복사함 (core_copy_buildings) */
        printf(u8"지도를 읽을 수 없습니다.\n");
        free(terrain);
        free(roads); /* 도로목록(roads)의 동적 메모리를 해제함 */
        free(canvas);
        free(buildings);
        return 1; /* 1 반환 */
    }
    for (i = 0; i < cells; i++) {
        canvas[i] = roads[i] ? '=' : (terrain[i] < CORE_TERRAIN_COUNT ? TERRAIN_SYMBOLS[terrain[i]] : '?'); /* canvas[i]: roads[i] ? '=' : (terrain[i] < CORE_TERRAIN_COUNT ? TERRAIN_SYMBOLS[terra… 저장 */
    }
    for (i = 0; i < count; i++) {
        const CoreBuildingView *b = &buildings[i]; /* 건물 조회값(b): 초기값으로 &buildings[i] 이용 */
        for (y = b->y; y < b->y + b->h; y++) {
            for (x = b->x; x < b->x + b->w; x++) {
                char symbol = cli_building_symbol(b->type); /* symbol: 초기값으로 cli_building_symbol 반환값 이용 */
                /* 짓는 중이면 소문자 */
                canvas[y * summary.map_width + x] =
                    (b->state == CORE_BSTATE_CONSTRUCTING && symbol >= 'A' && symbol <= 'Z')
                        ? (char)(symbol + 32) /* canvas[y * summary.map_width + x]의 초기값·계산식을 이어 구성함 */
                        : symbol; /* canvas[y * summary.map_width + x]의 초기값·계산식을 이어 구성함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    for (y = 0; y < summary.map_height; y++) {
        fwrite(&canvas[y * summary.map_width], 1, (size_t)summary.map_width, stdout);
        putchar('\n'); /* putchar 함수를 호출함 */
    }
    printf(u8"지형: . %s  T %s  ^ %s  ~ %s  * %s   도로 =   (소문자 = 짓는 중)\n", fmt_terrain_name(0),
           fmt_terrain_name(1), fmt_terrain_name(2), fmt_terrain_name(3), fmt_terrain_name(4)); /* fmt 지형 이름 처리에 fmt_terrain_name 함수를 이용함 */
    printf(u8"건물:");
    for (i = 0; i < CORE_BLD_COUNT - 1; i++) {
        printf(" %c %s", cli_building_symbol(i), fmt_building_name(i)); /* 콘솔에 서식 문자열을 출력함 */
    }
    printf("\n");
    free(terrain); /* 지형(terrain)의 동적 메모리를 해제함 */
    free(roads);
    free(canvas);
    free(buildings); /* 건물 조회값(buildings)의 동적 메모리를 해제함 */
    return 1;
}

static int cmd_advance_ticks(CliContext *context) { /* cmd 진행 틱수 관련 처리를 수행함 */
    CoreConfigView config;
    int ticks = 0;
    int32_t rc; /* rc 저장 공간을 선언함 */
    (void)core_get_config(&config);
    printf(u8"한 틱은 게임 속 %d분입니다.\n", (int)config.minutes_per_tick);
    if (!read_int(u8"몇 틱 진행할까요?", 1, config.max_ticks_per_call, &ticks)) { /* !read_int(u8"몇 틱 진행할까요?", 1, config.max_ticks_per_call, &ticks) 조건에 따라 분기함 */
        return 0;
    }
    rc = advance(context, ticks); /* rc: advance 반환값 저장 */
    if (rc != CORE_OK) {
        print_result(u8"시간 진행", rc); /* print 결과 처리에 print_result 함수를 이용함 */
    }
    cli_print_events(context->world);
    return cmd_status(context); /* cmd_status 반환값 반환 */
}

static int cmd_next_morning(CliContext *context) { /* cmd 다음값 morning 관련 처리를 수행함 */
    CoreSummaryView summary; /* 월드 요약(summary) 저장 공간을 선언함 */
    CoreConfigView config;
    int32_t minutes;
    int32_t rc; /* rc 저장 공간을 선언함 */
    (void)core_get_config(&config);
    rc = core_get_summary(context->world, &summary);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        print_result(u8"상태 읽기", rc);
        return 1; /* 1 반환 */
    }
    /* 다음 날 06:00 까지 남은 분 */
    minutes = 24 * 60 - summary.minute_of_day + CLI_MORNING_MINUTE;
    if (summary.minute_of_day < CLI_MORNING_MINUTE) {
        minutes = CLI_MORNING_MINUTE - summary.minute_of_day; /* 게임분(minutes): CLI_MORNING_MINUTE - summary.minute_of_day 저장 */
    }
    rc = advance(context, minutes / config.minutes_per_tick);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        print_result(u8"시간 진행", rc);
    }
    cli_print_events(context->world); /* 콘솔 print 사건목록 처리에 cli_print_events 함수를 이용함 */
    return cmd_status(context);
}

static void print_cost(const int32_t cost[CORE_RES_COUNT]) { /* print 비용 관련 처리를 수행함 */
    int32_t i;
    int printed = 0;
    for (i = 0; i < CORE_RES_COUNT; i++) { /* i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
        if (cost[i] > 0) {
            printf("%s%s %d", printed ? ", " : "", fmt_resource_name(i), (int)cost[i]);
            printed = 1; /* printed: 1 저장 */
        }
    }
    if (!printed) { /* printed 중 누락된 인자가 있는지 확인함 */
        printf(u8"무료"); /* 콘솔에 서식 문자열을 출력함 */
    }
}

static int cmd_build(CliContext *context) { /* cmd_build 함수의 처리 범위를 정의함 */
    CoreBuildingDefView def;
    CorePlacementView preview;
    int type = 0; /* 종류(type): 초기값으로 0 이용 */
    int x = 0;
    int y = 0;
    int32_t id = 0; /* 식별자(id): 초기값으로 0 이용 */
    int32_t reason = 0;
    int32_t rc;
    int32_t i; /* i 저장 공간을 선언함 */

    printf(u8"지을 수 있는 건물:\n");
    for (i = 1; i < CORE_BLD_COUNT; i++) {
        if (core_get_building_def(context->world, i, &def) != CORE_OK) { /* core_get_building_def(context->world, i, &def) != CORE_OK 조건에 따라 분기함 */
            continue;
        }
        printf(u8"%2d) %-10s %dx%d  비용: ", (int)i, fmt_building_name(i), (int)def.w, (int)def.h); /* 콘솔에 서식 문자열을 출력함 */
        print_cost(def.cost);
        printf(def.available ? "\n" : u8"  (등급 부족)\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    if (!read_int(u8"종류 번호", 1, CORE_BLD_COUNT - 1, &type) || !read_int(u8"왼쪽 위 x", 0, 255, &x) ||
        !read_int(u8"왼쪽 위 y", 0, 255, &y)) { /* if의 조건식에 !read_int(u8"왼쪽 위 y", 0, 255, &y)) { 항목을 결합함 */
        return 0;
    }
    (void)core_can_place(context->world, type, x, y, &preview); /* place 처리를 가능 여부를 판정함 (core_can_place) */
    if (preview.terrain_count >= 0) {
        printf(u8"작업 반경 안 지형 %d칸 → 생산성 %d%%\n", (int)preview.terrain_count,
               (int)preview.productivity); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    rc = core_place_building(context->world, type, x, y, &id, &reason);
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        printf(u8"%s%s 짓기 시작했습니다 (번호 %d).\n", fmt_building_name(type),
               fmt_josa(fmt_building_name(type), u8"을", u8"를"), (int)id);
    } else if (rc == CORE_ERR_REJECTED) { /* 앞 조건이 아니면 rc == CORE_ERR_REJECTED 조건에 따라 분기함 */
        printf(u8"지을 수 없습니다: %s\n", fmt_place_result(reason));
    } else {
        print_result(u8"건설", rc); /* print 결과 처리에 print_result 함수를 이용함 */
    }
    cli_print_events(context->world);
    return 1; /* 1 반환 */
}

static int cmd_build_line(CliContext *context) { /* cmd build 줄 관련 처리를 수행함 */
    int kind = 0; /* 종류(kind): 초기값으로 0 이용 */
    int x0 = 0;
    int y0 = 0;
    int x1 = 0; /* x1: 초기값으로 0 이용 */
    int y1 = 0;
    int32_t placed = 0;
    int32_t reason = 0; /* 사유(reason): 초기값으로 0 이용 */
    int32_t type;
    printf(u8"1) 도로  2) 성벽\n");
    if (!read_int(u8"종류", 1, 2, &kind) || !read_int(u8"시작 x", 0, 255, &x0) || /* !read_int(u8"종류", 1, 2, &kind) || !read_int(u8"시작 x", 0, 255, &x0) || 조건에 따라 분기함 */
        !read_int(u8"시작 y", 0, 255, &y0) || !read_int(u8"끝 x", 0, 255, &x1) ||
        !read_int(u8"끝 y", 0, 255, &y1)) {
        return 0; /* 0 반환 */
    }
    type = kind == 1 ? CORE_BLD_ROAD : CORE_BLD_WALL;
    (void)core_place_line(context->world, type, x0, y0, x1, y1, &placed, &reason); /* 줄 처리를 배치함 (core_place_line) */
    printf(u8"%s %d칸을 놓았습니다.", fmt_building_name(type), (int)placed);
    if (reason != CORE_PLACE_OK) {
        printf(u8" (놓지 못한 칸: %s)", fmt_place_result(reason)); /* 콘솔에 서식 문자열을 출력함 */
    }
    printf("\n");
    return 1; /* 1 반환 */
}

static int cmd_demolish(CliContext *context) { /* cmd 철거 관련 처리를 수행함 */
    int id = 0; /* 식별자(id): 초기값으로 0 이용 */
    int32_t rc;
    if (!read_int(u8"철거할 건물 번호 (0 = 도로 한 칸)", 0, 2147483647, &id)) {
        return 0; /* 0 반환 */
    }
    if (id == 0) {
        int x = 0; /* 가로좌표(x): 초기값으로 0 이용 */
        int y = 0;
        if (!read_int(u8"도로 x", 0, 255, &x) || !read_int(u8"도로 y", 0, 255, &y)) {
            return 0; /* 0 반환 */
        }
        rc = core_remove_road(context->world, x, y);
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        rc = core_demolish(context->world, id);
    }
    print_result(u8"철거", rc); /* print 결과 처리에 print_result 함수를 이용함 */
    cli_print_events(context->world);
    return 1; /* 1 반환 */
}

/* 주민 뷰 전체를 새로 할당한 배열로 (호출한 쪽이 free) */
static CoreVillagerView *copy_villagers(CoreWorld *world, int32_t *out_count) { /* 주민목록 처리를 복사함 */
    CoreSummaryView summary;
    CoreVillagerView *views; /* 주민 조회값(views) 저장 공간을 선언함 */
    (void)core_get_summary(world, &summary);
    views = (CoreVillagerView *)malloc((size_t)(summary.villager_count_hint + 1) * sizeof(CoreVillagerView));
    if (views == NULL || /* views == NULL || 조건에 따라 분기함 */
        core_copy_villagers(world, views, summary.villager_count_hint + 1, out_count) != CORE_OK) {
        free(views);
        return NULL; /* 널 포인터 반환 */
    }
    return views; /* 주민 조회값(views) 반환 */
}

static int cmd_villagers(CliContext *context) { /* cmd 주민목록 관련 처리를 수행함 */
    int32_t count = 0; /* 개수(count): 초기값으로 0 이용 */
    int32_t i;
    CoreVillagerView *views = copy_villagers(context->world, &count);
    if (views == NULL) { /* views == NULL 조건에 따라 분기함 */
        printf(u8"주민 목록을 읽을 수 없습니다.\n");
        return 1; /* 1 반환 */
    }
    printf(u8"번호  이름          나이 상태           일터          기분 배고픔 피로 집\n");
    for (i = 0; i < count; i++) { /* i = 0부터 i < count 동안 반복함 */
        const CoreVillagerView *v = &views[i];
        printf("%4d  %-12s  %3d  %-14s %-12s  %3d  %3d  %3d  %s\n", (int)v->id, v->name, (int)v->age,
               fmt_villager_state(v->state), v->job >= 0 ? fmt_building_name(v->job) : "-", (int)v->mood, /* fmt 주민 상태 처리에 fmt_villager_state 함수를 이용함 */
               (int)v->hunger, (int)v->rest, v->home_id != 0 ? u8"있음" : u8"없음");
    }
    free(views); /* 주민 조회값(views)의 동적 메모리를 해제함 */
    return 1;
}

static int cmd_buildings(CliContext *context) { /* cmd 건물목록 관련 처리를 수행함 */
    static const char *const STATES[3] = {u8"짓는 중", u8"운영 중", u8"무너짐"};
    CoreSummaryView summary;
    CoreBuildingView *views; /* 건물 조회값(views) 저장 공간을 선언함 */
    int32_t count = 0;
    int32_t i;
    (void)core_get_summary(context->world, &summary); /* 월드 요약을 출력 구조체로 읽음 */
    views = (CoreBuildingView *)malloc((size_t)(summary.building_count_hint + 1) * sizeof(CoreBuildingView));
    if (views == NULL ||
        core_copy_buildings(context->world, views, summary.building_count_hint + 1, &count) != CORE_OK) { /* 건물목록 처리를 복사함 (core_copy_buildings) */
        free(views);
        printf(u8"건물 목록을 읽을 수 없습니다.\n");
        return 1; /* 1 반환 */
    }
    printf(u8"번호  종류          위치       상태     일꾼   거주   생산성\n");
    for (i = 0; i < count; i++) { /* i = 0부터 i < count 동안 반복함 */
        const CoreBuildingView *b = &views[i];
        if (b->type == CORE_BLD_WALL) {
            continue; /* 성벽은 너무 많아서 생략 */
        }
        printf("%4d  %-12s (%2d,%2d)   %-8s %d/%d    %d/%d    %d%%", (int)b->id, fmt_building_name(b->type),
               (int)b->x, (int)b->y, STATES[b->state % 3], (int)b->workers, (int)b->worker_slots, /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
               (int)b->residents, (int)b->resident_slots, (int)b->productivity);
        if (b->state == CORE_BSTATE_CONSTRUCTING && b->build_total > 0) {
            printf("  (%d%%)", (int)(b->build_progress * 100 / b->build_total)); /* 콘솔에 서식 문자열을 출력함 */
        }
        printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    free(views);
    return 1; /* 1 반환 */
}

static int cmd_assign(CliContext *context) { /* cmd 처리를 배정함 */
    int villager = 0; /* 주민(villager): 초기값으로 0 이용 */
    int building = 0;
    if (!read_int(u8"주민 번호", 1, 2147483647, &villager) ||
        !read_int(u8"건물 번호", 1, 2147483647, &building)) { /* if의 조건식에 !read_int(u8"건물 번호", 1, 2147483647, &building)) { 항목을 결합함 */
        return 0;
    }
    print_result(u8"일꾼 배치", core_assign_worker(context->world, villager, building)); /* print 결과 처리에 print_result 함수를 이용함 */
    cli_print_events(context->world);
    return 1; /* 1 반환 */
}

static int cmd_unassign(CliContext *context) { /* cmd_unassign 함수의 처리 범위를 정의함 */
    int villager = 0; /* 주민(villager): 초기값으로 0 이용 */
    if (!read_int(u8"주민 번호", 1, 2147483647, &villager)) {
        return 0; /* 0 반환 */
    }
    print_result(u8"일꾼 빼기", core_unassign_worker(context->world, villager));
    return 1; /* 1 반환 */
}

static int cmd_ledger(CliContext *context) { /* cmd 장부 관련 처리를 수행함 */
    CoreLedgerView ledger; /* 장부(ledger) 저장 공간을 선언함 */
    int32_t r;
    int32_t c;
    if (core_get_ledger(context->world, &ledger) != CORE_OK) { /* core_get_ledger(context->world, &ledger) != CORE_OK 조건에 따라 분기함 */
        printf(u8"장부를 읽을 수 없습니다.\n");
        return 1; /* 1 반환 */
    }
    printf(u8"어제 하루 장부 (0 인 항목은 생략)\n");
    for (r = 0; r < CORE_RES_COUNT; r++) { /* r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        int32_t net = 0;
        printf("  %-6s:", fmt_resource_name(r));
        for (c = 0; c < CORE_LEDGER_COUNT; c++) { /* c = 0부터 c < CORE_LEDGER_COUNT 동안 반복함 */
            if (ledger.yesterday[r][c] != 0) {
                printf(" %s %+d", fmt_ledger_name(c), (int)ledger.yesterday[r][c]);
                net += ledger.yesterday[r][c]; /* 그물(net): ledger.yesterday[r][c] 더함 */
            }
        }
        printf("  = %+d\n", (int)net); /* 콘솔에 서식 문자열을 출력함 */
    }
    return 1; /* 1 반환 */
}

static int cmd_market(CliContext *context) { /* cmd 거래소 관련 처리를 수행함 */
    CoreMarketView market; /* 거래소(market) 저장 공간을 선언함 */
    int resource = 0;
    int lots = 0;
    int32_t gold = 0; /* 금화(gold): 초기값으로 0 이용 */
    int32_t reason = 0;
    int32_t r;
    int32_t rc; /* rc 저장 공간을 선언함 */
    (void)core_get_market(context->world, &market);
    printf(u8"시장 가격 (한 묶음 = %d개)%s\n", CORE_MARKET_LOT,
           market.open ? "" : u8" — 지금은 거래할 수 없음"); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    if (!market.open) {
        printf(u8"  이유: %s\n", fmt_deny_reason(market.closed_reason)); /* 콘솔에 서식 문자열을 출력함 */
    }
    for (r = 0; r < CORE_RES_COUNT; r++) {
        if (market.base_price[r] > 0) { /* market.base_price[r] > 0 조건에 따라 분기함 */
            printf(u8"  %d) %-6s 살 때 %3d  팔 때 %3d  (기준 %d, 지금 %d%%)\n", (int)r, fmt_resource_name(r),
                   (int)market.buy_price[r], (int)market.sell_price[r], (int)market.base_price[r],
                   (int)market.trend[r]); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
    }
    if (!market.open) { /* market의 열기(open) 값이 비어 있는지 확인함 */
        return 1;
    }
    if (!read_int(u8"자원 번호", 0, CORE_RES_COUNT - 1, &resource) || /* !read_int(u8"자원 번호", 0, CORE_RES_COUNT - 1, &resource) || 조건에 따라 분기함 */
        !read_int(u8"묶음 수 (사면 +, 팔면 -)", -CORE_MARKET_MAX_LOTS, CORE_MARKET_MAX_LOTS, &lots)) {
        return 0; /* 0 반환 */
    }
    if (lots == 0) {
        return 1; /* 1 반환 */
    }
    rc = core_trade(context->world, resource, lots, &gold, &reason);
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        printf(u8"거래했습니다: 금화 %+d\n", (int)gold);
    } else if (rc == CORE_ERR_REJECTED) {
        printf(u8"거래할 수 없습니다: %s\n", fmt_deny_reason(reason)); /* 콘솔에 서식 문자열을 출력함 */
    } else {
        print_result(u8"거래", rc); /* print 결과 처리에 print_result 함수를 이용함 */
    }
    return 1; /* 1 반환 */
}

static int cmd_merchant(CliContext *context) { /* cmd 상인 관련 처리를 수행함 */
    CoreWanderingMerchantView m; /* m 저장 공간을 선언함 */
    int choice = 0, reason = 0;
    if (core_expansion_merchant_view(context->world, &m) != CORE_OK)
        return 1; /* 1 반환 */
    if (m.state != CORE_MERCHANT_TRADING) {
        printf(u8"지금은 떠돌이 상인이 없습니다.\n");
        return 1; /* 1 반환 */
    }
    printf(u8"떠돌이 상인 · 남은 시간 %d분\n", (m.expires_tick - context->session->summary.tick) * 10);
    for (int i = 0; i < m.offer_count; i++) { /* int i = 0부터 i < m.offer_count 동안 반복함 */
        CoreBarterRecipe r;
        core_expansion_barter_recipe(m.recipe_ids[i], &r);
        printf(u8"%d) %s %d → %s %d · 남은 횟수 %d\n", i + 1, fmt_resource_name(r.pay_resource), r.pay_count, /* 콘솔에 서식 문자열을 출력함 */
               fmt_resource_name(r.get_resource), r.get_count, m.remaining[i]);
    }
    if (!read_int(u8"받아들일 제안 (0 = 그만)", 0, m.offer_count, &choice)) /* !read_int(u8"받아들일 제안 (0 = 그만)", 0, m.offer_count, &choice) 조건에 따라 분기함 */
        return 0;
    if (!choice)
        return 1; /* 1 반환 */
    if (m.last_nonce == INT32_MAX) {
        printf(u8"이 방문의 거래 번호를 모두 사용했습니다.\n");
        return 1; /* 1 반환 */
    }
    int rc = core_expansion_merchant_trade(context->world, m.visit_id, m.recipe_ids[choice - 1],
                                           m.last_nonce + 1, &reason); /* int rc의 초기값·계산식을 이어 구성함 */
    if (rc == CORE_ERR_REJECTED)
        printf(u8"거래할 수 없습니다: %s\n", fmt_deny_reason(reason));
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        print_result(u8"거래", rc);
    return 1; /* 1 반환 */
}

static int cmd_repair(CliContext *context) { /* cmd_repair 함수의 처리 범위를 정의함 */
    int id = 0; /* 식별자(id): 초기값으로 0 이용 */
    int32_t cost[CORE_RES_COUNT];
    int32_t reason = 0;
    int32_t rc; /* rc 저장 공간을 선언함 */
    int32_t i;
    if (!read_int(u8"고칠 건물 번호", 1, 2147483647, &id)) {
        return 0; /* 0 반환 */
    }
    if (core_get_repair_cost(context->world, id, cost, CORE_RES_COUNT) == CORE_OK) {
        printf(u8"수리 비용:"); /* 콘솔에 서식 문자열을 출력함 */
        for (i = 0; i < CORE_RES_COUNT; i++) {
            if (cost[i] > 0) {
                printf(" %s %d", fmt_resource_name(i), (int)cost[i]); /* 콘솔에 서식 문자열을 출력함 */
            }
        }
        printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    rc = core_repair(context->world, id, &reason);
    if (rc == CORE_ERR_REJECTED) { /* rc == CORE_ERR_REJECTED 조건에 따라 분기함 */
        printf(u8"고칠 수 없습니다: %s\n", fmt_deny_reason(reason));
    } else {
        print_result(u8"수리", rc); /* print 결과 처리에 print_result 함수를 이용함 */
    }
    cli_print_events(context->world);
    return 1; /* 1 반환 */
}

/* 연구 나무를 보여 주고, 고른 연구를 시작합니다 */
static int cmd_research(CliContext *context) { /* cmd 연구 관련 처리를 수행함 */
    CoreResearchView view;
    char effect[96]; /* effect[96] 저장 공간을 선언함 */
    int32_t count = 0;
    int32_t reason = 0;
    int32_t rc; /* rc 저장 공간을 선언함 */
    int index = 0;
    printf(u8"\n번호 | 갈래 | 연구 | 효과 | 비용 | 점수 | 필요 등급 | 상태\n");
    while (core_get_research(context->world, count, &view) == CORE_OK) { /* core_get_research(context->world, count, &view) == CORE_OK인 동안 반복함 */
        snprintf(effect, sizeof(effect), "%s", core_expansion_research_effect(count));
        printf(u8"%2d | %s | %s | %s | 금화 %d, 마정석 %d | %d | %s | %s", (int)count,
               fmt_branch_name(view.branch), fmt_research_name(view.key), effect, (int)view.cost_gold, /* fmt branch 이름 처리에 fmt_branch_name 함수를 이용함 */
               (int)view.cost_mana, (int)view.points, fmt_rank_name(view.required_rank),
               fmt_research_state(view.state));
        if (view.state == CORE_RSTATE_ACTIVE) { /* view.state == CORE_RSTATE_ACTIVE 조건에 따라 분기함 */
            printf(" (%d/%d)", (int)view.progress, (int)view.points);
        }
        printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
        count++;
    }
    printf(u8"연구는 도서관·마법 공방·마탑의 실제 근무로 점수를 모아 끝냅니다. 한 번에 하나만 할 수 " /* 콘솔에 서식 문자열을 출력함 */
           u8"있습니다.\n");
    if (!read_int(u8"시작할 연구 번호 (취소: -1)", -1, count - 1, &index) || index < 0) {
        return 1; /* 1 반환 */
    }
    rc = core_start_research(context->world, index, &reason);
    if (rc == CORE_ERR_REJECTED) { /* rc == CORE_ERR_REJECTED 조건에 따라 분기함 */
        printf(u8"시작할 수 없습니다: %s\n", fmt_deny_reason(reason));
    } else {
        print_result(u8"연구 시작", rc); /* print 결과 처리에 print_result 함수를 이용함 */
    }
    cli_print_events(context->world);
    return 1; /* 1 반환 */
}

/* 다음 등급의 조건을 보여 주고, 채웠으면 공물을 바쳐 승급합니다 */
static int cmd_rank_up(CliContext *context) { /* cmd 등급 up 관련 처리를 수행함 */
    CoreExpansionRankView rank;
    CoreRankRequirementView rows[24]; /* rows[24] 저장 공간을 선언함 */
    int reason = 0, answer = 0;
    if (core_expansion_rank(context->world, &rank) != CORE_OK)
        return 1; /* 1 반환 */
    printf(u8"\n지금 등급: %s\n", fmt_rank_name(context->session->summary.rank));
    if (rank.target >= 6) {
        printf(u8"이미 가장 높은 등급(왕성)입니다.\n"); /* 콘솔에 서식 문자열을 출력함 */
        return 1;
    }
    printf(u8"다음 등급: %s\n", rank.name); /* 콘솔에 서식 문자열을 출력함 */
    int n = core_expansion_rank_requirements(context->world, rows, 24);
    for (int i = 0; i < n; i++)
        printf(u8"  [%s] %s %d / %d\n", rows[i].satisfied ? "v" : " ", rows[i].label, rows[i].current, /* 콘솔에 서식 문자열을 출력함 */
               rows[i].required);
    printf(u8"해금: ");
    for (int type = 1; type < CORE_BLD_COUNT; type++) /* int type = 1부터 type < CORE_BLD_COUNT 동안 반복함 */
        if (rank.unlocks[type / 64] & (UINT64_C(1) << (type % 64)))
            printf("%s ", fmt_building_name(type));
    printf("\n"); /* 콘솔에 서식 문자열을 출력함 */
    if (!rank.ready) {
        printf(u8"아직 승급할 수 없습니다.\n");
        return 1; /* 1 반환 */
    }
    if (!read_int(u8"공물을 바치고 승급을 시작할까요? (1 = 예, 0 = 아니요)", 0, 1, &answer))
        return 0; /* 0 반환 */
    if (answer)
        print_result(u8"승급", core_rank_up(context->world, &reason));
    cli_print_events(context->world); /* 콘솔 print 사건목록 처리에 cli_print_events 함수를 이용함 */
    return 1;
}

static int cmd_save(CliContext *context) { /* cmd 처리를 저장함 */
    char path[CLI_PATH_BYTES];
    int32_t rc;
    if (!read_text(u8"저장할 파일 이름", context->save_path, path, sizeof(path))) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        return 0;
    }
    rc = game_session_checkpoint(context->session, 0); /* rc: game_session_checkpoint 반환값 저장 */
    if (rc == CORE_OK)
        rc = core_save(context->world, path);
    if (rc == CORE_ERR_REJECTED) { /* rc == CORE_ERR_REJECTED 조건에 따라 분기함 */
        printf(u8"습격 중에는 저장할 수 없습니다. 습격이 끝난 뒤에 저장하세요.\n");
        return 1; /* 1 반환 */
    }
    print_result(u8"저장", rc);
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        strcpy(context->save_path, path);
    }
    return 1; /* 1 반환 */
}

int cli_load_game(CliContext *context, const char *path) { /* 콘솔 불러오기 게임 관련 처리를 수행함 */
    int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
    int32_t rc = game_session_load(context->session, path, &line);
    if (rc != CORE_OK) {
        print_result(u8"불러오기", rc); /* print 결과 처리에 print_result 함수를 이용함 */
        if (line > 0) {
            printf(u8"  문제가 있는 줄: %d\n", (int)line); /* 콘솔에 서식 문자열을 출력함 */
        }
        return 0; /* 0 반환 */
    }
    context->world = context->session->world;
    if (strlen(path) < sizeof(context->save_path)) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        strcpy(context->save_path, path);
    }
    printf(u8"'%s' 에서 불러왔습니다.\n", path); /* 콘솔에 서식 문자열을 출력함 */
    return 1;
}

/* 불러올 수 없는 세이브의 까닭을 알려 줍니다 */
static void print_save_problem(const CoreSaveInfoView *info) { /* print 저장 problem 관련 처리를 수행함 */
    print_result(u8"불러오기", info->result);
    if (info->result == CORE_ERR_VERSION) { /* info->result == CORE_ERR_VERSION 조건에 따라 분기함 */
        printf(u8"  이 파일은 세이브 형식 %d, 이 게임은 형식 %d 입니다.\n", (int)info->version,
               CORE_SAVE_VERSION);
    } else if (info->error_line > 0) { /* 앞 조건이 아니면 info->error_line > 0 조건에 따라 분기함 */
        printf(u8"  문제가 있는 줄: %d\n", (int)info->error_line); /* 콘솔에 서식 문자열을 출력함 */
    }
}

/* 먼저 요약(core_peek_save)으로 확인하고, 망가졌으면 예비 파일(<이름>.bak)을 제안합니다 */
static int cmd_load(CliContext *context) { /* cmd 처리를 불러옴 */
    char path[CLI_PATH_BYTES];
    char backup[CLI_PATH_BYTES + 8]; /* backup[CLI_PATH_BYTES + 8] 저장 공간을 선언함 */
    char text[256];
    CoreSaveInfoView info;
    CoreSaveInfoView backup_info; /* backup 정보(backup_info) 저장 공간을 선언함 */
    int answer = 0;
    if (!read_text(u8"불러올 파일 이름", context->save_path, path, sizeof(path))) {
        return 0; /* 0 반환 */
    }
    if (core_peek_save(path, context->defs, &info) == CORE_OK) {
        fmt_save_info(&info, text, sizeof(text)); /* fmt 저장 정보 처리에 fmt_save_info 함수를 이용함 */
        printf("  %s\n", text);
        if (cli_load_game(context, path)) {
            return cmd_status(context); /* cmd_status 반환값 반환 */
        }
        return 1; /* 1 반환 */
    }
    print_save_problem(&info);
    snprintf(backup, sizeof(backup), "%s.bak", path); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    if (info.result == CORE_ERR_FILE_OPEN || core_peek_save(backup, context->defs, &backup_info) != CORE_OK) {
        return 1; /* 1 반환 */
    }
    fmt_save_info(&backup_info, text, sizeof(text));
    printf(u8"예비 파일(.bak, 그 전에 저장한 것)은 불러올 수 있습니다:\n  %s\n", text); /* 콘솔에 서식 문자열을 출력함 */
    printf(u8"1) 예비 파일로 불러오기  0) 그만두기\n");
    if (!read_int(u8"선택", 0, 1, &answer)) {
        return 0; /* 0 반환 */
    }
    if (answer == 1 && cli_load_game(context, backup)) {
        strcpy(context->save_path, path); /* 다음 저장은 원래 이름으로 (망가진 파일을 바꿈) */
        return cmd_status(context);
    }
    return 1; /* 1 반환 */
}

static int cmd_new_game(CliContext *context) { /* cmd 새값 게임 관련 처리를 수행함 */
    CoreNewGameParams params; /* 새 게임 설정(params) 저장 공간을 선언함 */
    int seed = 0;
    int difficulty = 0;
    int32_t rc; /* rc 저장 공간을 선언함 */

    memset(&params, 0, sizeof(params));
    for (;;) {
        if (!read_text(u8"성채 이름", u8"바람언덕", params.castle_name, sizeof(params.castle_name))) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
            return 0;
        }
        if (core_check_castle_name(params.castle_name) != CORE_OK) { /* core_check_castle_name(params.castle_name) != CORE_OK 조건에 따라 분기함 */
            printf(u8"이름에 쓸 수 없는 글자가 있거나 너무 깁니다 (%d바이트까지). 다시 입력하세요.\n",
                   CORE_NAME_BYTES - 1);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!read_int(u8"지도 시드", 0, 2147483647, &seed)) {
            return 0; /* 0 반환 */
        }
        printf(u8"난이도: 0) 평화  1) 보통  2) 혹독\n");
        if (!read_int(u8"난이도", 0, CORE_DIFF_COUNT - 1, &difficulty)) { /* !read_int(u8"난이도", 0, CORE_DIFF_COUNT - 1, &difficulty) 조건에 따라 분기함 */
            return 0;
        }
        params.seed = seed; /* params의 시드(seed): 시드(seed) 저장 */
        params.difficulty = difficulty;
        rc = game_session_new(context->session, params.castle_name, seed, difficulty);
        if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
            break;
        }
        print_result(u8"새 게임", rc); /* print 결과 처리에 print_result 함수를 이용함 */
        if (rc != CORE_ERR_INVALID_ARG) {
            return 1; /* 메모리 부족 등: 메뉴로 돌아감 */
        }
        printf(u8"이름에 쓸 수 없는 글자가 있습니다. 다시 입력하세요.\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    context->world = context->session->world;
    printf(u8"새 게임을 시작했습니다.\n"); /* 콘솔에 서식 문자열을 출력함 */
    cli_print_events(context->world);
    return cmd_status(context); /* cmd_status 반환값 반환 */
}

static int cmd_quit(CliContext *context) { /* cmd_quit 함수의 처리 범위를 정의함 */
    context->running = 0; /* context의 running: 0 저장 */
    return 1;
}

static int cmd_achievements(CliContext *context) { /* cmd 업적 관련 처리를 수행함 */
    CoreAchievementView list[CORE_ACHIEVEMENT_COUNT];
    int count = 0;
    int rc = core_achievement_list(context->world, list, CORE_ACHIEVEMENT_COUNT, &count); /* rc: 초기값으로 core_achievement_list 반환값 이용 */
    if (rc != CORE_OK) {
        printf("%s\n", fmt_result_message(rc));
        return 1; /* 1 반환 */
    }
    const char *states[4] = {u8"잠김", u8"진행 중", u8"보상 가능", u8"수령 완료"};
    for (int i = 0; i < count; i++) { /* int i = 0부터 i < count 동안 반복함 */
        CoreAchievementView *v = &list[i];
        if (v->state == CORE_ACHIEVEMENT_LOCKED)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        printf(u8"%2d. %s [%s] %d/%d · 금화%d 마정석%d · %s\n    %s\n", v->id, v->name, states[v->state],
               v->current, v->target, v->reward_gold, v->reward_mana,
               core_expansion_rank_name(v->unlock_rank), v->guide); /* 등급 이름 처리에 core_expansion_rank_name 함수를 이용함 */
    }
    int id = 0, reason = 0;
    if (!read_int(u8"받을 업적 번호 (0=돌아가기)", 0, CORE_ACHIEVEMENT_COUNT, &id)) /* !read_int(u8"받을 업적 번호 (0=돌아가기)", 0, CORE_ACHIEVEMENT_COUNT, &id) 조건에 따라 분기함 */
        return 0;
    if (id) {
        rc = core_achievement_claim(context->world, id, &reason); /* rc: core_achievement_claim 반환값 저장 */
        printf("%s %s\n", fmt_result_message(rc), reason ? fmt_deny_reason(reason) : "");
        cli_print_events(context->world); /* 콘솔 print 사건목록 처리에 cli_print_events 함수를 이용함 */
    }
    return 1; /* 1 반환 */
}
/* 메뉴 명령 표. 0번은 언제나 종료입니다 */
static const CliCommand COMMANDS[] = {
    {u8"종료", cmd_quit, 0},
    {u8"상태 보기", cmd_status, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"상태 보기", cmd_status, 1} 초기 데이터를 배치함 */
    {u8"지도 보기", cmd_map, 1},
    {u8"시간 진행 (틱 단위)", cmd_advance_ticks, 1},
    {u8"다음 날 아침까지 진행", cmd_next_morning, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"다음 날 아침까지 진행", cmd_next_morning, 1} 초기 데이터를 배치함 */
    {u8"건물 짓기", cmd_build, 1},
    {u8"도로·성벽 줄 놓기", cmd_build_line, 1},
    {u8"철거하기", cmd_demolish, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"철거하기", cmd_demolish, 1} 초기 데이터를 배치함 */
    {u8"주민 목록", cmd_villagers, 1},
    {u8"건물 목록", cmd_buildings, 1},
    {u8"일꾼 배치", cmd_assign, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"일꾼 배치", cmd_assign, 1} 초기 데이터를 배치함 */
    {u8"일꾼 빼기", cmd_unassign, 1},
    {u8"저장하기", cmd_save, 1},
    {u8"불러오기", cmd_load, 0}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"불러오기", cmd_load, 0} 초기 데이터를 배치함 */
    {u8"새 게임", cmd_new_game, 0},
    {u8"장부 보기 (어제 하루)", cmd_ledger, 1},
    {u8"시장 거래", cmd_market, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"시장 거래", cmd_market, 1} 초기 데이터를 배치함 */
    {u8"떠돌이 상인과 거래", cmd_merchant, 1},
    {u8"건물 수리", cmd_repair, 1},
    {u8"연구", cmd_research, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"연구", cmd_research, 1} 초기 데이터를 배치함 */
    {u8"승급", cmd_rank_up, 1},
    {u8"업적 · 보상 받기", cmd_achievements, 1}, /* 명령목록(COMMANDS)의 순서에 맞춰 {u8"업적 · 보상 받기", cmd_achievements, 1} 초기 데이터를 배치함 */
};
#define COMMAND_COUNT ((int)(sizeof(COMMANDS) / sizeof(COMMANDS[0])))

static void print_menu(const CliContext *context) { /* print 메뉴 관련 처리를 수행함 */
    int i;
    printf(u8"\n--- 메뉴 ---\n");
    for (i = 1; i < COMMAND_COUNT; i++) { /* i = 1부터 i < COMMAND_COUNT 동안 반복함 */
        if (COMMANDS[i].needs_world && context->world == NULL) {
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        printf("%d) %s\n", i, COMMANDS[i].label); /* 콘솔에 서식 문자열을 출력함 */
    }
    printf("0) %s\n", COMMANDS[0].label); /* 콘솔에 서식 문자열을 출력함 */
}

void cli_run_menu(CliContext *context) { /* 콘솔 run 메뉴 관련 처리를 수행함 */
    context->running = 1; /* context의 running: 1 저장 */
    while (context->running) {
        int choice = 0;
        const CliCommand *command; /* 명령(command) 저장 공간을 선언함 */
        print_menu(context);
        if (!read_int(u8"번호를 고르세요", 0, COMMAND_COUNT - 1, &choice)) {
            break; /* 입력이 끝남 */
        }
        command = &COMMANDS[choice];
        if (command->needs_world && context->world == NULL) { /* command->needs_world && context->world == NULL 조건에 따라 분기함 */
            printf(u8"먼저 새 게임을 시작하거나 불러오세요.\n");
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!command->run(context)) {
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
