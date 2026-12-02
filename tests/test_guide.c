/* test_guide.c — 튜토리얼 안내: 단계 진행, 권하는 자리, 습격 미루기, 저장 */
#include "expansion.h"
#include "test_util.h"
#include "tutorial.h" /* tutorial.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

/* 튜토리얼 게임과 같은 지도 (game/src/ui/tutorial.c 의 시드·난이도) */
#define GUIDE_TEST_SEED 42

static CoreGuideView guide(World *w) { /* 안내 관련 처리를 수행함 */
    CoreGuideView g; /* g 저장 공간을 선언함 */
    memset(&g, 0, sizeof(g));
    (void)core_guide_view(w, &g);
    return g; /* g 반환 */
}

/* 지금 단계가 권하는 자리에 그 건물을 짓습니다 */
static int build_at_hint(World *w) { /* build_at_hint 함수의 처리 범위를 정의함 */
    CoreGuideView g = guide(w);
    int32_t id = 0, reason = 0, rc; /* 식별자(id): 초기값으로 0, reason = 0, rc 이용 */
    if (g.target != CORE_GUIDE_TARGET_BUILD || g.hint_x < 0)
        return 0;
    rc = core_place_building(w, g.target_id, g.hint_x, g.hint_y, &id, &reason); /* rc: core_place_building 반환값 저장 */
    if (rc != CORE_OK)
        fprintf(stderr, "  step %d: type %d at %d,%d rc=%d reason=%d\n", (int)g.step, (int)g.target_id,
                (int)g.hint_x, (int)g.hint_y, (int)rc, (int)reason); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    return rc == CORE_OK;
}

static int road_ok(const World *w, int32_t x, int32_t y) { /* 도로 성공여부 관련 처리를 수행함 */
    CorePlacementView v;
    if (core_can_place(w, CORE_BLD_ROAD, x, y, &v) != CORE_OK)
        return 0; /* 0 반환 */
    return v.result == CORE_PLACE_OK || v.result == CORE_PLACE_ALREADY_THERE;
}

/* (x0,y0) 에서 (x1,y1) 까지 흙길을 놓을 수 있는 칸으로 가장 짧은 길을 찾아 한 칸씩 놓습니다 */
static int connect_with_road(World *w, int32_t x0, int32_t y0, int32_t x1, int32_t y1) { /* connect with 도로 관련 처리를 수행함 */
    static const int DX[4] = {1, -1, 0, 0}, DY[4] = {0, 0, 1, -1};
    int32_t width = 0, height = 0, head = 0, tail = 0, found = 0; /* 너비(width): 초기값으로 0, height = 0, head = 0, tail = 0, found = 0 이용 */
    if (core_get_map_size(w, &width, &height) != CORE_OK)
        return 0;
    int32_t cells = width * height, *from = malloc((size_t)cells * sizeof(int32_t)), /* 전체칸수(cells): 초기값으로 width * height, *from = malloc((size_t)cells * sizeof(int32_t)) 이용 */
            *queue = malloc((size_t)cells * sizeof(int32_t));
    if (!from || !queue) {
        free(from); /* from의 동적 메모리를 해제함 */
        free(queue);
        return 0; /* 0 반환 */
    }
    for (int32_t i = 0; i < cells; i++)
        from[i] = -2; /* from[i]: -2 저장 */
    from[y0 * width + x0] = -1;
    queue[tail++] = y0 * width + x0;
    while (head < tail && !found) { /* head < tail && !found인 동안 반복함 */
        int32_t p = queue[head++];
        for (int k = 0; k < 4; k++) {
            int32_t x = p % width + DX[k], y = p / width + DY[k], n = y * width + x; /* 가로좌표(x): 초기값으로 p % width + DX[k], y = p / width + DY[k], n = y * width + x 이용 */
            if (x < 0 || y < 0 || x >= width || y >= height || from[n] != -2 || !road_ok(w, x, y))
                continue;
            from[n] = p; /* from[n]: p 저장 */
            queue[tail++] = n;
            if (x == x1 && y == y1)
                found = 1; /* 발견여부(found): 1 저장 */
        }
    }
    int ok = found; /* 성공여부(ok): 초기값으로 발견여부(found) 이용 */
    for (int32_t p = y1 * width + x1; found && p >= 0; p = from[p]) {
        int32_t placed = 0, reason = 0;
        if (core_place_line(w, CORE_BLD_ROAD, p % width, p / width, p % width, p / width, &placed, &reason) != /* core_place_line(w, CORE_BLD_ROAD, p % width, p / width, p % width, p / width, &placed, &reason)… 조건에 따라 분기함 */
                CORE_OK &&
            reason != CORE_PLACE_ALREADY_THERE)
            ok = 0; /* 성공여부(ok): 0 저장 */
    }
    free(from);
    free(queue); /* 대기열(queue)의 동적 메모리를 해제함 */
    return ok;
}

/* 안내가 표시하는 대로 영주관 문 앞에서 건물 입구까지 도로를 잇습니다 (연결 도로가 모자라면 다음 건물도) */
static int lay_roads(World *w) { /* lay 도로 관련 처리를 수행함 */
    CoreGuideView g = guide(w);
    for (int i = 0; i < 6 && g.step == GUIDE_ROADS; i++) { /* int i = 0부터 i < 6 && g.step == GUIDE_ROADS 동안 반복함 */
        if (g.goal_x < 0 || !connect_with_road(w, g.hint_x, g.hint_y, g.goal_x, g.goal_y))
            return 0;
        if (core_tick(w, 1) != CORE_OK) /* 도로망은 다음 틱에 다시 셉니다 */
            return 0;
        g = guide(w); /* g: guide 반환값 저장 */
    }
    return g.step > GUIDE_ROADS; /* g.step > GUIDE_ROADS 반환 */
}

void test_guide_start_and_info_steps(void) { /* test_guide_start_and_info_steps의 회귀 검증 절차를 정의함 */
    World *w = test_make_world(GUIDE_TEST_SEED, CORE_DIFF_PEACEFUL); /* 월드(w): 초기값으로 test_make_world 반환값 이용 */
    CHECK(w);
    CoreGuideView g = guide(w);
    CHECK_EQ(g.active, 0); /* 일반 게임 */
    CHECK_EQ(g.count, GUIDE_STEP_COUNT);
    CHECK_EQ(core_guide_next(w), CORE_ERR_REJECTED);
    CHECK_EQ(core_guide_skip(w), CORE_ERR_REJECTED); /* core_guide_skip(w)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(core_guide_view(NULL, &g), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_guide_start(w), CORE_OK);
    CHECK_EQ(core_guide_start(w), CORE_ERR_REJECTED); /* 두 번 켜지 않음 */
    g = guide(w);
    CHECK_EQ(g.active, 1);
    CHECK_EQ(g.step, GUIDE_WELCOME); /* g의 단계(step)의 기대값 안내 welcome(GUIDE_WELCOME) 일치 여부를 검사함 */
    CHECK_EQ(g.kind, CORE_GUIDE_INFO);
    CHECK_EQ(g.pause, 1);
    CHECK(g.title[0] && g.body[0]); /* g.title[0] && g.body[0] 조건이 참인지 검사함 */
    CHECK_EQ(core_guide_next(w), CORE_OK);
    CHECK_EQ(guide(w).target_id, CORE_GUIDE_UI_MAP);
    CHECK_EQ(core_guide_next(w), CORE_OK); /* core_guide_next(w)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(guide(w).target_id, CORE_GUIDE_UI_SPEED);
    CHECK_EQ(core_guide_next(w), CORE_OK);
    g = guide(w); /* g: guide 반환값 저장 */
    CHECK_EQ(g.step, GUIDE_GARDEN);
    CHECK_EQ(g.kind, CORE_GUIDE_ACTION);
    CHECK_EQ(g.target, CORE_GUIDE_TARGET_BUILD); /* g의 목표(target)의 기대값 코어 안내 목표 build(CORE_GUIDE_TARGET_BUILD) 일치 여부를 검사함 */
    CHECK_EQ(g.target_id, CORE_BLD_GARDEN);
    CHECK(g.hint_x >= 0 && g.hint_y >= 0 && g.hint_w == 2 && g.hint_h == 2);
    CHECK_EQ(core_guide_next(w), CORE_ERR_REJECTED); /* 행동 단계는 해내야 넘어감 */
    CHECK_EQ(test_validate_verbose(w), 0);
    CHECK_EQ(core_guide_skip(w), CORE_OK);
    CHECK_EQ(guide(w).active, 0); /* guide(w).active의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(test_validate_verbose(w), 0);
    core_destroy(w);

    /* 하루가 지난 게임에서는 켜지 않음 */
    w = test_make_world(GUIDE_TEST_SEED, CORE_DIFF_PEACEFUL);
    CHECK(w);
    CHECK_EQ(core_tick(w, 144), CORE_OK); /* core_tick(w, 144)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_guide_start(w), CORE_ERR_REJECTED);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

/* 공개 API만으로 튜토리얼을 처음부터 끝까지 (권하는 자리가 실제로 지을 수 있는 자리인지도 확인) */
void test_guide_full_playthrough(void) { /* test_guide_full_playthrough의 회귀 검증 절차를 정의함 */
    World *w = test_make_world(GUIDE_TEST_SEED, CORE_DIFF_PEACEFUL);
    CHECK(w); /* w 조건이 참인지 검사함 */
    CHECK_EQ(core_guide_start(w), CORE_OK);
    for (int i = 0; i < 3; i++)
        CHECK_EQ(core_guide_next(w), CORE_OK); /* core_guide_next(w)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(guide(w).step, GUIDE_GARDEN);
    CHECK(build_at_hint(w));
    CHECK_EQ(guide(w).step, GUIDE_SHACK); /* guide(w).step의 기대값 안내 shack(GUIDE_SHACK) 일치 여부를 검사함 */
    CHECK(build_at_hint(w));
    CoreGuideView g = guide(w);
    CHECK_EQ(g.step, GUIDE_WELL); /* 처음부터 있는 우물을 가리키는 정보 단계 */
    CHECK_EQ(g.target, CORE_GUIDE_TARGET_BUILDING);
    CHECK(entity_find_building(w, g.target_id) &&
          entity_find_building(w, g.target_id)->type == CORE_BLD_WELL); /* 식별자에 해당하는 건물을 찾음 */
    CHECK_EQ(core_guide_next(w), CORE_OK);
    CHECK_EQ(guide(w).step, GUIDE_LOGGING);
    CHECK(build_at_hint(w)); /* build_at_hint(w) 조건이 참인지 검사함 */
    g = guide(w);
    CHECK_EQ(g.step, GUIDE_ASSIGN);
    CHECK_EQ(g.target, CORE_GUIDE_TARGET_BUILDING); /* g의 목표(target)의 기대값 코어 안내 목표 건물(CORE_GUIDE_TARGET_BUILDING) 일치 여부를 검사함 */
    Building *work = entity_find_building(w, g.target_id);
    CHECK(work);
    for (int t = 0; t < 144 * 3 && work->state != CORE_BSTATE_ACTIVE; t += 6) /* int t = 0부터 t < 144 * 3 && work->state != CORE_BSTATE_ACTIVE 동안 반복함 */
        CHECK_EQ(core_tick(w, 6), CORE_OK);
    CHECK_EQ(work->state, CORE_BSTATE_ACTIVE);
    int assigned = 0; /* assigned: 초기값으로 0 이용 */
    for (int i = 0; i < w->villager_count && !assigned; i++)
        assigned = core_assign_worker(w, w->villagers[i]->id, work->id) == CORE_OK;
    CHECK(assigned); /* assigned 조건이 참인지 검사함 */
    g = guide(w);
    CHECK_EQ(g.step, GUIDE_ROADS);
    CHECK_EQ(g.target, CORE_GUIDE_TARGET_LINE); /* g의 목표(target)의 기대값 코어 안내 목표 줄(CORE_GUIDE_TARGET_LINE) 일치 여부를 검사함 */
    CHECK_EQ(g.progress_need, 10);
    CHECK(lay_roads(w));
    CHECK_EQ(guide(w).step, GUIDE_RESOURCES); /* guide(w).step의 기대값 안내 자원목록(GUIDE_RESOURCES) 일치 여부를 검사함 */
    CHECK(guide_holds_raids(w));
    CHECK_EQ(core_guide_next(w), CORE_OK);
    g = guide(w); /* g: guide 반환값 저장 */
    CHECK_EQ(g.step, GUIDE_DEFENSE);
    CHECK_EQ(g.target_id, CORE_BLD_OUTPOST);
    CHECK_EQ(g.progress, 0); /* g의 진행도(progress)의 기대값 0 일치 여부를 검사함 */
    CHECK(build_at_hint(w));
CHECK_EQ(guide(w).step, GUIDE_RANK_PANEL);
    CHECK(!guide_holds_raids(w)); /* 방어를 마치면 습격이 다시 옴 */
    CHECK_EQ(core_guide_next(w), CORE_OK);
    g = guide(w);
    CHECK_EQ(g.step, GUIDE_PROMOTE); /* g의 단계(step)의 기대값 안내 promote(GUIDE_PROMOTE) 일치 여부를 검사함 */
    CHECK_EQ(g.progress_need, 8);
    CHECK_EQ(test_validate_verbose(w), 0);
    w->rank = 1; /* 승급 조건을 채우는 며칠은 다른 테스트가 봅니다 */
    g = guide(w);
    CHECK_EQ(g.step, GUIDE_DONE);
    CHECK_EQ(g.kind, CORE_GUIDE_INFO); /* g의 종류(kind)의 기대값 코어 안내 정보(CORE_GUIDE_INFO) 일치 여부를 검사함 */
    CHECK_EQ(core_guide_next(w), CORE_OK);
    g = guide(w);
    CHECK_EQ(g.active, 1); /* g의 활성여부(active)의 기대값 1 일치 여부를 검사함 */
    CHECK_EQ(g.finished, 1);
    CHECK_EQ(g.step, GUIDE_STEP_COUNT);
    CHECK_EQ(core_guide_next(w), CORE_ERR_REJECTED); /* core_guide_next(w)의 기대값 코어 err rejected(CORE_ERR_REJECTED) 일치 여부를 검사함 */
    CHECK_EQ(test_validate_verbose(w), 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

/* 방어 단계 전에는 습격 차례가 와도 하루씩 미루고, 안내를 끄면 다시 옴 */
void test_guide_holds_raids_until_defense(void) { /* test_guide_holds_raids_until_defense의 회귀 검증 절차를 정의함 */
    World *w = test_make_world(GUIDE_TEST_SEED, CORE_DIFF_PEACEFUL);
    CHECK(w); /* w 조건이 참인지 검사함 */
    CHECK_EQ(core_guide_start(w), CORE_OK);
    CHECK(guide_holds_raids(w));
    w->expansion->next_raid_tick = w->clock.tick + 1; /* w->expansion->next_raid_tick: w->clock.tick + 1 저장 */
    CHECK_EQ(core_tick(w, 2), CORE_OK);
    CHECK_EQ(w->threat.raid.id, 0);
    CHECK(w->expansion->next_raid_tick > w->clock.tick + 100); /* w->expansion->next_raid_tick > w->clock.tick + 100 조건이 참인지 검사함 */
    CHECK_EQ(core_guide_skip(w), CORE_OK);
    CHECK(!guide_holds_raids(w));
    w->expansion->next_raid_tick = w->clock.tick + 1; /* w->expansion->next_raid_tick: w->clock.tick + 1 저장 */
    CHECK_EQ(core_tick(w, 2), CORE_OK);
    CHECK(w->threat.raid.id != 0);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}

/* 저장 → 불러오기 후 같은 단계, 같은 해시. 일반 게임의 해시는 안내 상태와 상관없음 */
void test_guide_save_roundtrip(void) { /* test_guide_save_roundtrip의 회귀 검증 절차를 정의함 */
    char path[160];
    World *w = test_make_world(GUIDE_TEST_SEED, CORE_DIFF_PEACEFUL), *loaded = NULL; /* 월드(w): 초기값으로 test_make_world(GUIDE_TEST_SEED, CORE_DIFF_PEACEFUL), *loaded = NULL 이용 */
    uint64_t before = 0, after = 0, plain = 0;
    int32_t line = 0;
    CHECK(w); /* w 조건이 참인지 검사함 */
    CHECK_EQ(core_state_hash(w, &plain), CORE_OK);
    CHECK_EQ(core_guide_start(w), CORE_OK);
    CHECK_EQ(core_guide_next(w), CORE_OK); /* core_guide_next(w)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_guide_next(w), CORE_OK);
    CHECK_EQ(core_state_hash(w, &before), CORE_OK);
    CHECK(before != plain); /* before != plain 조건이 참인지 검사함 */
    (void)snprintf(path, sizeof(path), "%s.sav", test_current_name());
    CHECK_EQ(core_save(w, path), CORE_OK);
    CHECK_EQ(core_load(path, NULL, &loaded, &line), CORE_OK); /* core_load(path, NULL, &loaded, &line)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(loaded);
    CHECK_EQ(core_state_hash(loaded, &after), CORE_OK);
    CHECK(before == after); /* before == after 조건이 참인지 검사함 */
    CHECK_EQ(guide(loaded).step, GUIDE_TIME);
    CHECK_EQ(guide(loaded).active, 1);
    CHECK_EQ(core_guide_next(loaded), CORE_OK); /* core_guide_next(loaded)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(guide(loaded).step, GUIDE_GARDEN);
    core_destroy(loaded);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
    (void)remove(path);
}
