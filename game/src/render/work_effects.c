/* 실제 근무 중에만 표시하는 새 작업 원화. 저장 상태·난수·생산량은 건드리지 않습니다. */
#include "app.h"
#include "gpu_bridge.h"
#include <math.h> /* math.h의 선언을 이용함 */

void game_work_effect(GameApp *a, const CoreBuildingView *b, Rectangle dest) { /* 작업 효과 관련 처리를 수행함 */
    int kind = game_work_effect_kind(b->type);
    if (!kind || kind == 9 || !b->operating || b->state != CORE_BSTATE_ACTIVE || !b->working_now || /* !kind || kind == 9 || !b->operating || b->state != CORE_BSTATE_ACTIVE || !b->worki… 조건으로 완공·가동 상태를 구분함 */
        a->work_effect_count >= 256 || !a->assets.work_effects.id)
        return;
    if (kind == 21 && a->session.summary.raid_id) /* kind == 21 && a->session.summary.raid_id 조건에 따라 분기함 */
        return;
    if (kind >= 18 && kind <= 21) {
        int present = 0; /* present: 초기값으로 0 이용 */
        for (int i = 0; i < a->session.villager_count; i++) {
            CoreVillagerView *v = &a->session.villagers[i];
            if (v->inside_building == b->id) /* v->inside_building == b->id 조건에 따라 분기함 */
                present |=
                    kind == 18 ? ((v->flags & CORE_VF_SICK) || v->health < 85) : v->workplace_id == b->id; /* present |의 초기값·계산식을 이어 구성함 */
        }
        if (!present)
            return; /* 현재 함수 처리를 끝냄 */
    }
    float x = dest.x + dest.width * .5f, y = dest.y + dest.height * .7f;
    if (kind == 5 || kind == 6) { /* kind == 5 || kind == 6 조건에 따라 분기함 */
        int found = 0, width = a->session.summary.map_width, radius = kind == 6 ? 8 : 12;
        float nearest = 1e30f, origin_x = x, origin_y = y;
        for (int yy = b->y - radius; yy < b->y + b->h + radius; yy++) /* int yy = b->y - radius부터 yy < b->y + b->h + radius 동안 반복함 */
            for (int xx = b->x - radius; xx < b->x + b->w + radius; xx++) {
                if (xx < 0 || yy < 0 || xx >= width || yy >= a->session.summary.map_height)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                CoreExpansionTileView *t = &a->session.exp_tiles[yy * width + xx];
                int valid = kind == 5 ? t->tree_kind && t->tree_logs_milli > 0 &&
                                            t->tree_age >= core_expansion_tree_mature_age(t->tree_kind) /* CoreExpansionTileView *t의 초기값·계산식을 이어 구성함 */
                                      : t->tree_kind && t->tree_age <= 1000;
                float tx = (xx + .5f) * 16, ty = (yy + .8f) * 16;
                float distance = (tx - origin_x) * (tx - origin_x) + (ty - origin_y) * (ty - origin_y); /* 거리(distance): 초기값으로 (tx - origin_x) * (tx - origin_x) + (ty - origin_y) * (ty - origin_y) 이용 */
                if (valid && distance < nearest &&
                    (!a->session.visibility || a->session.visibility[yy * width + xx] >= 2)) {
                    x = tx; /* 가로좌표(x): tx 저장 */
                    y = ty;
                    found = 1;
                    nearest = distance; /* 최근접대상(nearest): 거리(distance) 저장 */
                }
            }
        if (!found) /* 발견여부(found) 중 누락된 인자가 있는지 확인함 */
            return;
    }
    Vector2 screen = GetWorldToScreen2D((Vector2){x, y}, game_gpu_screen_camera(a)); /* 2차원 벡터(screen): 초기값으로 카메라로 변환한 화면 좌표 이용 */
    if (screen.x < -80 || screen.y < -80 || screen.x > GetScreenWidth() + 80 ||
        screen.y > GetScreenHeight() + 80)
        return; /* 현재 함수 처리를 끝냄 */
    int frame = ((int)floorf(a->session.visual_time * 6) + b->id * 3) % 4;
    float size = kind == 4 ? 20.0f : kind == 7 || kind == 8 ? 16.0f : 14.0f;
    Rectangle source = {frame * 64.0f, (kind - 1) * 64.0f, 64, 64}; /* 사각형(source): 배열·구조체 초기 항목을 지정함 */
    Rectangle target = {x - size * .5f, y - size * .65f, size, size};
    uint32_t owner = 0x60000000u | (uint32_t)b->id;
    float depth = kind == 5 || kind == 6 ? y + .1f : (b->y + b->h) * 16.0f + .1f; /* 깊이(depth): 초기값으로 kind == 5 || kind == 6 ? y + .1f : (b->y + b->h) * 16.0f + .1f 이용 */
    if (!game_gpu_lamp(a->assets.work_effects, source, target, WHITE, depth, 0, owner))
        DrawTexturePro(a->assets.work_effects, source, target, (Vector2){0, 0}, 0, WHITE);
    a->work_effect_count++; /* a의 작업 효과 개수(work_effect_count)를 1 증가시킴 */
}

void game_render_work_preview(GameApp *a) { /* 작업 미리보기 처리를 그림 */
    static const char *const names[24] = {"", /* static const char *const names[24]: 배열·구조체 초기 항목을 지정함 */
                                          u8"수확",
                                          u8"과수 수확",
                                          u8"온실 재배", /* 이름목록(names)의 순서에 맞춰 u8"온실 재배" 초기 데이터를 배치함 */
                                          u8"관개",
                                          u8"벌목",
                                          u8"조림", /* 이름목록(names)의 순서에 맞춰 u8"조림" 초기 데이터를 배치함 */
                                          u8"채석",
                                          u8"채광",
                                          "", /* 이름목록(names)의 순서에 맞춰 "" 초기 데이터를 배치함 */
                                          u8"채집",
                                          u8"축산",
                                          u8"제재", /* 이름목록(names)의 순서에 맞춰 u8"제재" 초기 데이터를 배치함 */
                                          u8"벽돌 굽기",
                                          u8"금속 제련",
                                          u8"마법 제작", /* 이름목록(names)의 순서에 맞춰 u8"마법 제작" 초기 데이터를 배치함 */
                                          u8"거래",
                                          u8"교육",
                                          u8"치료", /* 이름목록(names)의 순서에 맞춰 u8"치료" 초기 데이터를 배치함 */
                                          u8"수렵 준비",
                                          u8"창고·물류",
                                          u8"군사 훈련", /* 이름목록(names)의 순서에 맞춰 u8"군사 훈련" 초기 데이터를 배치함 */
                                          u8"복지·문화",
                                          u8"관측"};
    float width = (GetScreenWidth() - 36) / 2.0f, height = (GetScreenHeight() - 64) / 11.0f; /* 너비(width): 초기값으로 (GetScreenWidth() - 36) / 2.0f, height = (GetScreenHeight() - 64) / 11.0f 이용 */
    ui_text(&a->ui, 16, 12, UI_GOLD, u8"새로 그린 작업22종 · 각4프레임 · 실제 근무 중 표시");
    for (int kind = 1, slot = 0; kind <= 23; kind++) {
        if (kind == 9) /* kind == 9 조건에 따라 분기함 */
            continue;
        Rectangle box = {12 + (slot % 2) * (width + 12), 52 + (slot / 2) * height, width, height - 4};
        ui_box(box, (Color){35, 53, 43, 255}); /* 패널의 바탕과 테두리를 그림 */
        ui_small(&a->ui, box.x + 8, box.y + box.height * .4f, UI_TEXT, "%s", names[kind]);
        float size = fminf(48, box.height - 8), step = width * .70f / 4;
        for (int f = 0; f < 4; f++) /* int f = 0부터 f < 4 동안 반복함 */
            DrawTexturePro(a->assets.work_effects, (Rectangle){f * 64.0f, (kind - 1) * 64.0f, 64, 64},
                           (Rectangle){box.x + width * .28f + f * step, box.y + 4, size, size},
                           (Vector2){0, 0}, 0, WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
        slot++; /* 슬롯(slot)를 1 증가시킴 */
    }
}
