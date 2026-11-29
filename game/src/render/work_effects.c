/* 저장 상태나 난수를 건드리지 않는 실제 근무 효과. 시설당6개, 화면 전체256개 이하입니다. */
#include "app.h"
#include "gpu_bridge.h"
#include <math.h>

void game_work_effect(GameApp *a, const CoreBuildingView *b, Rectangle dest) {
    int total = a->work_effect_count;
    int kind = game_work_effect_kind(b->type);
    if (!kind || kind == 9 || !b->operating || b->state != CORE_BSTATE_ACTIVE || !b->working_now ||
        total >= 256)
        return;
    if (kind == 21 && a->session.summary.raid_id)
        return;
    if (kind == 18 || kind == 19 || kind == 20 || kind == 21) {
        int present = 0;
        for (int i = 0; i < a->session.villager_count; i++) {
            CoreVillagerView *v = &a->session.villagers[i];
            if (v->inside_building != b->id)
                continue;
            present |= kind == 18 ? ((v->flags & CORE_VF_SICK) || v->health < 85) : v->workplace_id == b->id;
        }
        if (!present)
            return;
    }
    float x = dest.x + dest.width * .5f, y = dest.y + dest.height * .7f;
    if (kind == 5 || kind == 6) {
        int found = 0, width = a->session.summary.map_width, radius = kind == 6 ? 8 : 12;
        for (int yy = b->y - radius; yy < b->y + b->h + radius && !found; yy++)
            for (int xx = b->x - radius; xx < b->x + b->w + radius; xx++) {
                if (xx < 0 || yy < 0 || xx >= width || yy >= a->session.summary.map_height)
                    continue;
                CoreExpansionTileView *t = &a->session.exp_tiles[yy * width + xx];
                int valid = kind == 5 ? t->tree_kind && t->tree_logs_milli > 0 &&
                                            t->tree_age >= core_expansion_tree_mature_age(t->tree_kind)
                                      : t->tree_kind && t->tree_age <= 1000;
                if (valid) {
                    x = (xx + .5f) * 16;
                    y = (yy + .8f) * 16;
                    found = 1;
                    break;
                }
            }
        if (!found)
            return;
    }
    Vector2 screen = GetWorldToScreen2D((Vector2){x, y}, game_gpu_screen_camera(a));
    if (screen.x < -80 || screen.y < -80 || screen.x > GetScreenWidth() + 80 ||
        screen.y > GetScreenHeight() + 80)
        return;
    static const Color colors[24] = {{0},
                                     {181, 137, 76, 255},
                                     {134, 178, 75, 255},
                                     {175, 222, 216, 255},
                                     {105, 191, 231, 255},
                                     {191, 143, 87, 255},
                                     {99, 179, 88, 255},
                                     {172, 172, 161, 255},
                                     {213, 183, 117, 255},
                                     {165, 117, 77, 255},
                                     {98, 180, 112, 255},
                                     {213, 190, 113, 255},
                                     {209, 167, 103, 255},
                                     {186, 135, 90, 255},
                                     {245, 179, 77, 255},
                                     {185, 118, 245, 255},
                                     {242, 206, 91, 255},
                                     {222, 211, 178, 255},
                                     {121, 217, 167, 255},
                                     {215, 169, 114, 255},
                                     {205, 185, 143, 255},
                                     {178, 191, 209, 255},
                                     {230, 184, 132, 255},
                                     {185, 187, 244, 255}};
    float time = a->session.visual_time;
    for (int i = 0; i < (a->settings.low_effects ? 3 : 6) && total < 256; i++, total++) {
        float p = fmodf(time * .7f + b->id * .173f + i * .167f, 1);
        float dx = sinf(b->id * 1.31f + i * 2.7f) * 5,
              dy = kind == 1 || kind == 7 || kind == 11 ? 4 * p - 5 * p * p : -p * 9;
        Vector2 point = {x + dx * p, y + dy};
        Color c = Fade(colors[kind], .7f * (1 - p));
        if (kind == 6) {
            DrawLineEx(point, (Vector2){point.x, point.y - 3}, .6f, c);
            DrawLineEx((Vector2){point.x, point.y - 2}, (Vector2){point.x + 2, point.y - 3}, .6f, c);
        } else if (kind == 15 || kind == 23 || kind == 14) {
            DrawLineEx((Vector2){point.x - 1, point.y}, (Vector2){point.x + 1, point.y}, .6f, c);
            DrawLineEx((Vector2){point.x, point.y - 1}, (Vector2){point.x, point.y + 1}, .6f, c);
        } else if (kind == 17 || kind == 16 || kind == 20)
            DrawRectanglePro((Rectangle){point.x, point.y, 2, 1.4f}, (Vector2){1, .7f}, p * 80, c);
        else if (kind == 3 || kind == 4 || kind == 13 || kind == 22)
            DrawCircleV(point, kind == 13 ? 1.3f : .8f, c);
        else
            DrawLineEx(point, (Vector2){point.x + 1.4f, point.y + .6f}, .8f, c);
    }
    a->work_effect_count = total;
}
