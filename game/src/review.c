/* 조명 검수 장면: 실제 GameSession·월드 렌더러·재료 쌍을 그대로 쓰고 저장하지 않습니다.
   건물 네 방향, 불·용광로, 농장, 세 종류의 길, 물·항구·등대, 나무·바위, 밤 군중과 구름 경계를
   한 화면 근처에 모읍니다. 게임 규칙 대신 검수용 배치를 직접 만듭니다. */
#include "review.h"
#include "app.h"
#include "expansion.h" /* expansion.h의 선언을 이용함 */
#include "format.h"
#include "population.h"
#include "render/gpu_bridge.h" /* render/gpu_bridge.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <string.h> /* string.h의 선언을 이용함 */

static int review_help = 1, review_clean;
int game_review_interface_visible(void) { return !review_clean; } /* game_review_interface_visible: !review_clean 반환 */
void game_review_set_clean(int clean) { /* 검토 설정 clean 관련 처리를 수행함 */
    review_clean = clean;
    review_help = !clean; /* 검토 help(review_help): !clean 저장 */
}
static void clear_cell(World *w, int x, int y, int terrain) { /* 칸 처리를 초기화함 */
    if (!grid_in_bounds(&w->grid, x, y)) /* 대상 칸이 지도 경계 안에 있는지 분기함 */
        return;
    int p = grid_index(&w->grid, x, y);
    w->grid.terrain[p] = (uint8_t)terrain; /* w->grid.terrain[p]: (uint8_t)terrain 저장 */
    w->grid.road[p] = 0;
    w->expansion->tiles[p].tree_kind = 0;
    w->expansion->tiles[p].tree_logs_milli = 0; /* w->expansion->tiles[p].tree_logs_milli: 0 저장 */
    w->expansion->tiles[p].rock_variant = 0;
    w->expansion->tiles[p].explored = 1;
    if (terrain == CORE_TERRAIN_WATER) /* terrain == CORE_TERRAIN_WATER 조건에 따라 분기함 */
        w->expansion->tiles[p].biome = CORE_BIOME_LAKE;
}
static Building *place(World *w, int type, int x, int y, int rotation) { /* place 함수의 처리 범위를 정의함 */
    const ExpansionBuildingSpec *spec = expansion_spec(type);
    int bw = (rotation & 1) ? spec->h : spec->w, bh = (rotation & 1) ? spec->w : spec->h;
    for (int yy = y; yy < y + bh; yy++) /* int yy = y부터 yy < y + bh 동안 반복함 */
        for (int xx = x; xx < x + bw; xx++)
            if (!grid_in_bounds(&w->grid, xx, yy) || w->grid.occupant[grid_index(&w->grid, xx, yy)])
                return NULL; /* 널 포인터 반환 */
    Building *b = entity_add_building(w, type);
    if (!b)
        return NULL; /* 널 포인터 반환 */
    b->x = x;
    b->y = y;
    b->w = bw; /* b의 월드(w): bw 저장 */
    b->h = bh;
    b->rotation = rotation;
    b->hp = spec->hp; /* b의 체력(hp): spec의 체력(hp) 저장 */
    b->state = CORE_BSTATE_ACTIVE;
    b->operating = 1;
    b->auto_assign = 1; /* b의 auto 배치(auto_assign): 1 저장 */
    b->mode_day = -1;
    b->crop_year = exp_year(w);
    b->door_x = x + bw / 2; /* b의 door 가로좌표(door_x): x + bw / 2 저장 */
    b->door_y = y + bh;
    for (int yy = y; yy < y + bh; yy++)
        for (int xx = x; xx < x + bw; xx++) /* int xx = x부터 xx < x + bw 동안 반복함 */
            w->grid.occupant[grid_index(&w->grid, xx, yy)] = b->id;
    return b; /* 건물(b) 반환 */
}
static void road(World *w, int x0, int x1, int y, int kind) { /* 도로 관련 처리를 수행함 */
    for (int x = x0; x <= x1; x++) /* int x = x0부터 x <= x1 동안 반복함 */
        if (grid_in_bounds(&w->grid, x, y) && !w->grid.occupant[grid_index(&w->grid, x, y)])
            w->grid.road[grid_index(&w->grid, x, y)] = (uint8_t)kind; /* w->grid.road[grid_index(&w->grid, x, y)]: (uint8_t)kind 저장 */
}
int game_review_start(GameApp *a, int seed, int crowd) { /* 검토 처리를 시작함 */
    if (game_session_new(&a->session, u8"조명 검수", seed, 0) != CORE_OK) /* game_session_new(&a->session, u8"조명 검수", seed, 0) != CORE_OK 조건에 따라 분기함 */
        return 0;
    World *w = a->session.world;
    int kx = w->keep_x, ky = w->keep_y; /* kx: 초기값으로 w->keep_x, ky = w->keep_y 이용 */
    w->rank = 5;
    for (int r = 0; r < CORE_RES_COUNT; r++)
        w->bank.amount[r] = r == CORE_RES_GOLD ? 100000 : eco_bank_limit(&w->bank, r); /* w->bank.amount[r]: r == CORE_RES_GOLD ? 100000 : eco_bank_limit(&w->bank, r) 저장 */
    /* 오전 11시: 주민이 밖을 다니는 시각입니다. 밤·낮 표시는 검수 상태가 따로 정합니다. */
    w->clock.tick = (w->clock.tick / CLOCK_TICKS_PER_DAY) * CLOCK_TICKS_PER_DAY + 66;
    for (int y = ky + 3; y <= ky + 27; y++)
        for (int x = kx - 24; x <= kx + 26; x++) /* int x = kx - 24부터 x <= kx + 26 동안 반복함 */
            clear_cell(w, x, y, CORE_TERRAIN_GRASS);
    for (int y = ky + 15; y <= ky + 27; y++)
        for (int x = kx + 13; x <= kx + 26; x++) /* int x = kx + 13부터 x <= kx + 26 동안 반복함 */
            clear_cell(w, x, y, CORE_TERRAIN_WATER);
    /* 나무·바위 줄: 원래 자연 원화와 그림자·잎 흔들림을 함께 봅니다. */
    for (int i = 0; i < 9; i++) {
        int p = grid_index(&w->grid, kx - 23 + (i % 3) * 2, ky + 18 + (i / 3) * 3);
        CoreExpansionTileView *t = &w->expansion->tiles[p]; /* 타일 정보(t): 초기값으로 &w->expansion->tiles[p] 이용 */
        t->tree_kind = 1 + i % 3;
        t->tree_age = 4000;
        t->tree_logs_milli = 8000; /* t의 나무 원목 천분단위(tree_logs_milli): 8000 저장 */
        if (i % 3 == 2)
            t->rock_variant = 1 + i % 2, t->tree_kind = 0, t->tree_logs_milli = 0; /* t의 rock_variant: 1 + i % 2, t->tree_kind = 0, t->tree_logs_milli = 0 저장 */
    }
    static const int row1[] = {CORE_BLD_HOUSE, CORE_BLD_HOUSE,    CORE_BLD_HOUSE,     CORE_BLD_HOUSE,
                               CORE_BLD_TAVERN, CORE_BLD_KILN,    CORE_BLD_SMELTER,   CORE_BLD_MAGE_TOWER}; /* CORE_BLD_TAVERN, CORE_BLD_KILN, CORE_BLD_SMELTER, CORE_BLD_MAGE_TOWER} 열거 항목을 정의함 */
    static const int row2[] = {CORE_BLD_MARKET,  CORE_BLD_BARRACKS, CORE_BLD_COTTAGE, CORE_BLD_MANSION,
                               CORE_BLD_WINDMILL, CORE_BLD_HUNTER_CAMP, CORE_BLD_GATHERER, CORE_BLD_TOWER};
    static const int row3[] = {CORE_BLD_FARM, CORE_BLD_CROPLAND, CORE_BLD_ORCHARD, CORE_BLD_GARDEN}; /* row3[]: 배열·구조체 초기 항목을 지정함 */
    int x = kx - 22;
    for (int i = 0; i < 8; i++) {
        Building *b = place(w, row1[i], x, ky + 4, i < 4 ? i : 0); /* 건물(b): 초기값으로 place 반환값 이용 */
        x += b ? b->w + 2 : 3;
    }
    x = kx - 22; /* 가로좌표(x): kx - 22 저장 */
    for (int i = 0; i < 8; i++) {
        Building *b = place(w, row2[i], x, ky + 10, row2[i] == CORE_BLD_COTTAGE ? 1 : 0);
        x += b ? b->w + 2 : 3; /* 가로좌표(x): b ? b->w + 2 : 3 더함 */
    }
    x = kx - 22;
    for (int i = 0; i < 4; i++) { /* int i = 0부터 i < 4 동안 반복함 */
        Building *b = place(w, row3[i], x, ky + 17, 0);
        x += b ? b->w + 1 : 3; /* 가로좌표(x): b ? b->w + 1 : 3 더함 */
    }
    Building *port = place(w, CORE_BLD_PORT, kx + 11, ky + 17, 0);
    Building *lighthouse = place(w, CORE_BLD_LIGHTHOUSE, kx + 11, ky + 22, 0); /* 건물(lighthouse): 초기값으로 place 반환값 이용 */
    (void)place(w, CORE_BLD_STONE_GATE, kx + 4, ky + 22, 0);
    for (int i = 1; i <= 3; i++) {
        (void)place(w, CORE_BLD_WALL, kx + 4 - i, ky + 22, 0); /* place 함수를 호출함 */
        (void)place(w, CORE_BLD_WALL, kx + 6 + i, ky + 22, 0);
    }
    road(w, kx - 23, kx + 12, ky + 9, 1); /* 도로 처리에 road 함수를 이용함 */
    road(w, kx - 23, kx + 12, ky + 15, 2);
    road(w, kx - 23, kx + 12, ky + 3, 4);
    expansion_water_bodies(w); /* 이어진 수역의 구역 번호를 재구축함 */
    expansion_rebuild(w);
    /* 군중은 지구 전체의 빈 칸에 흩어 세워 등불 수천 겹침과 그림자 예산을 함께 봅니다. */
    for (int tries = 0; w->villager_count < crowd && tries < crowd * 8; tries++) {
        int sx = kx - 23 + (tries * 37) % 36, sy = ky + 3 + (tries * 13) % 15;
        if (!grid_in_bounds(&w->grid, sx, sy) || w->grid.occupant[grid_index(&w->grid, sx, sy)] || /* 대상 칸이 지도 경계 안에 있는지 분기함 */
            w->grid.terrain[grid_index(&w->grid, sx, sy)] == CORE_TERRAIN_WATER)
            continue;
        if (!population_create(w, sx, sy)) /* !population_create(w, sx, sy) 조건에 따라 분기함 */
            break;
    }
    expansion_assign(w); /* 비어 있는 일터와 주민의 배치를 갱신함 */
    /* 배 선원의 등불을 보도록 항구에 일꾼을 직접 배치합니다(등대는 일꾼 자리 없이 가동). */
    Building *staffed[2] = {lighthouse, port};
    for (int k = 0, next = 0; k < 2; k++)
        for (int n = 0; staffed[k] && n < expansion_spec(staffed[k]->type)->workers && next < w->villager_count; /* int n = 0부터 staffed[k] && n < expansion_spec(staffed[k]->type)->workers && next… 동안 반복함 */
             next++) {
            Villager *v = w->villagers[next];
            if (v->workplace) /* v->workplace 조건에 따라 분기함 */
                continue;
            entity_link_worker(staffed[k], v, 4);
            n++; /* n를 1 증가시킴 */
        }
    expansion_capacity(w);
    for (int i = 0; i < w->villager_count; i++) { /* int i = 0부터 i < w->villager_count 동안 반복함 */
        Villager *v = w->villagers[i];
        v->needs.hunger = v->needs.rest = 100;
        v->health = 100; /* v의 건강도(health): 100 저장 */
        v->happiness = 90;
        v->meal_day = exp_day(w); /* v의 meal 일(meal_day): 현재 일자 저장 */
    }
    expansion_boats_tick(w);
    expansion_ensure_building_serials(w); /* 건물 종류별 표시 일련번호를 보장함 */
    expansion_visibility(w);
    if (game_session_refresh(&a->session) != CORE_OK)
        return 0; /* 0 반환 */
    game_gpu_review_enable(1);
    a->camera.target = (Vector2){(kx + 1) * 16.0f, (ky + 14) * 16.0f};
    a->camera.zoom = 2; /* a->camera.zoom: 2 저장 */
    a->speed = 1;
    printf("LIGHTING REVIEW: buildings=%d villagers=%d boats=%d seed=%d\n", a->session.building_count,
           a->session.villager_count, a->session.boat_count, seed); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    return 1;
}
void game_review_update(GameApp *a) { /* 검토 처리를 갱신함 */
    if (IsKeyPressed(KEY_H))
        review_help = !review_help;
    if (IsKeyPressed(KEY_U)) /* IsKeyPressed(KEY_U) 조건에 따라 분기함 */
        review_clean = !review_clean;
    /* 검수 중에는 알림·자동 안내가 장면을 가리지 않게 합니다. */
    a->notice_count = 0;
    game_gpu_review_input(); /* GPU 검토 입력 처리에 game_gpu_review_input 함수를 이용함 */
}
void game_review_draw_help(GameApp *a) { /* 검토 그리기 help 관련 처리를 수행함 */
    static const char *const views[] = {u8"최종 조명", u8"알베도(명암 완화)", u8"법선",  u8"태양 그림자", /* static const char *const views[]: 배열·구조체 초기 항목을 지정함 */
                                        u8"지역광 차폐",  u8"물 반사",          u8"재료(높이·발광·거칠기)",
                                        u8"칸별 광원 수"};
    GameReviewStatus st = game_gpu_review_status(); /* st: 초기값으로 game_gpu_review_status 반환값 이용 */
    Rectangle box = {12, 12, st.clock && review_help ? 560.0f : 430.0f, review_help ? 236.0f : 40.0f};
    DrawRectangleRec(box, (Color){18, 22, 28, 214});
    DrawRectangleLinesEx(box, 1, (Color){120, 132, 140, 255}); /* 지정 두께로 사각형 테두리를 그림 */
    ui_text(&a->ui, 24, 20, (Color){236, 226, 196, 255}, u8"조명 검수 · %s · %s", st.phase_name,
            views[st.view & 7]);
    if (!review_help && review_clean) /* !review_help && review_clean 조건에 따라 분기함 */
        return;
    if (!review_help)
        return; /* 현재 함수 처리를 끝냄 */
    const Color text = {214, 220, 222, 255};
    ui_small(&a->ui, 24, 52, text, u8"F7  밤 → 새벽 → 낮 → 해질녘 → 날짜 시각");
    ui_small(&a->ui, 24, 74, text, u8"F8  진단 보기 바꾸기 (%d/8)", (st.view & 7) + 1); /* 작은 글씨로 안내 문구를 표시함 */
    if (st.clock)
        ui_small(&a->ui, 24, 96, text, u8"[ ] 시각 · - = 날짜  %s %d일 %02d:%02d · %s %.0f° 고도 %.0f° · 달 %.0f%%",
                 fmt_season_name(st.day_of_year / 12), st.day_of_year % 12 + 1, (int)st.minute / 60, /* fmt 계절 이름 처리에 fmt_season_name 함수를 이용함 */
                 (int)st.minute % 60, st.moon ? u8"달" : u8"해", st.azimuth, st.elevation,
                 st.moon_illumination * 100);
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        ui_small(&a->ui, 24, 96, text, u8"방향키  태양 방위 %.0f° · 고도 %.0f°", st.azimuth, st.elevation);
    ui_small(&a->ui, 24, 118, text, u8"오른쪽 마우스  누르는 동안 시험 횃불");
    ui_small(&a->ui, 24, 140, text, u8"가운데 마우스·휠  이동·확대, H 도움말, U 게임 UI 숨기기"); /* 작은 글씨로 안내 문구를 표시함 */
    ui_small(&a->ui, 24, 166, (Color){190, 200, 170, 255}, u8"광원 %d · 등불 %d · 그림자 체적 %d",
             st.lights, st.carried, st.casters);
    ui_small(&a->ui, 24, 188, (Color){190, 200, 170, 255}, u8"주민 %d · 건물 %d · 배 %d", /* 작은 글씨로 안내 문구를 표시함 */
             a->session.villager_count, a->session.building_count, a->session.boat_count);
    ui_small(&a->ui, 24, 210, (Color){170, 176, 180, 255}, u8"저장하지 않는 검수 장면입니다."); /* 작은 글씨로 안내 문구를 표시함 */
}
