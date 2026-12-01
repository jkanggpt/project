/* 업적 조회·상황 안내는 코어를 읽고 명령만 전달합니다. */
#include "app.h"
#include "format.h"
#include "render/gpu_bridge.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int achievement_order(const void *left, const void *right) {
    const CoreAchievementView *a = left, *b = right;
    int priority_a = a->state == CORE_ACHIEVEMENT_READY ? 0 : a->state == CORE_ACHIEVEMENT_PROGRESS ? 1 : 2;
    int priority_b = b->state == CORE_ACHIEVEMENT_READY ? 0 : b->state == CORE_ACHIEVEMENT_PROGRESS ? 1 : 2;
    if (priority_a != priority_b) return priority_a - priority_b;
    if (a->unlock_rank != b->unlock_rank) return a->unlock_rank - b->unlock_rank;
    return a->id - b->id;
}
void game_achievements_panel(GameApp *a) {
    float width = fminf(1050, GetScreenWidth() - 32.0f), height = fminf(760, GetScreenHeight() - 32.0f);
    Rectangle box = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
    ui_box(box, UI_PANEL);
    if (ui_button(&a->ui, (Rectangle){box.x + width - 78, box.y + 12, 64, 34}, u8"닫기", 1, 0, NULL))
        game_app_close(a);
    CoreAchievementView entries[CORE_ACHIEVEMENT_COUNT];
    int count = 0;
    if (core_achievement_list(a->session.world, entries, CORE_ACHIEVEMENT_COUNT, &count) != CORE_OK)
        return;
    int visible = 0, completed = 0, pending = 0;
    for (int i = 0; i < count; i++)
        if (entries[i].state != CORE_ACHIEVEMENT_LOCKED) {
            completed += entries[i].state == CORE_ACHIEVEMENT_CLAIMED || entries[i].state == CORE_ACHIEVEMENT_READY;
            pending += entries[i].state == CORE_ACHIEVEMENT_READY;
            entries[visible++] = entries[i];
        }
    count = visible;
    qsort(entries, (size_t)count, sizeof(*entries), achievement_order);
    ui_text(&a->ui, box.x + 24, box.y + 20, UI_GOLD, u8"활성 %d개 · 완료 %d개 · 수령 대기 %d개",
             visible, completed, pending);
    uint32_t signature = 2166136261u;
    for (int i = 0; i < count; i++) { signature=(signature^(uint32_t)entries[i].id)*16777619u;signature=(signature^(uint32_t)entries[i].state)*16777619u; }
    if (a->achievement_signature && signature != a->achievement_signature)
        for (int i = 0; i < count; i++)
            if (entries[i].id == a->achievement_anchor_id)
                a->scroll = i * 120 + a->achievement_anchor_offset;
    a->achievement_signature = signature;
    float old_font = a->ui.font_size;
    a->ui.font_size = 16;
    int maximum = (int)fmaxf(0, count * 120.0f - (height - 100));
    a->scroll -= (int)(GetMouseWheelMove() * 72);
    a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
    int anchor = a->scroll / 120;
    if (anchor < count) {
        a->achievement_anchor_id = entries[anchor].id;
        a->achievement_anchor_offset = a->scroll % 120;
    }
    Rectangle clip = {box.x + 16, box.y + 65, width - 32, height - 85};
    ui_clip_begin((int)clip.x, (int)clip.y, (int)clip.width, (int)clip.height);
    for (int i = 0; i < count; i++) {
        CoreAchievementView *v = &entries[i];
        float y = clip.y + i * 120 - a->scroll;
        if (y + 116 < clip.y || y > clip.y + clip.height)
            continue;
        Color color = v->state == CORE_ACHIEVEMENT_READY ? UI_GOOD : UI_GOLD;
        DrawRectangleLinesEx((Rectangle){clip.x, y, clip.width - 10, 112}, 1, Fade(color, .55f));
        ui_text(&a->ui, clip.x + 10, y + 8, color, "%02d · %s", v->id, v->name);
        ui_small(&a->ui, clip.x + 10, y + 32, UI_MUTED, u8"%s 해금 · %d / %d · 금화 %d · 마정석 %d",
                 core_expansion_rank_name(v->unlock_rank), v->current, v->target, v->reward_gold,
                 v->reward_mana);
        ui_wrap(&a->ui, (Rectangle){clip.x + 10, y + 57, clip.width - 155, 48}, UI_TEXT, v->guide);
        const char *label = v->state == CORE_ACHIEVEMENT_READY     ? u8"보상 받기"
                            : v->state == CORE_ACHIEVEMENT_CLAIMED ? u8"수령 완료"
                                                                   : u8"진행 중";
        Rectangle button = {clip.x + clip.width - 139, y + 65, 118, 34};
        int pointer = CheckCollisionPointRec(GetMousePosition(), clip);
        if (ui_button(&a->ui, button, label, pointer && v->state == CORE_ACHIEVEMENT_READY, 0,
                      u8"금화와 마정석 보관 공간이 모두 있어야 받을 수 있습니다.")) {
            int reason = 0, rc = core_achievement_claim(a->session.world, v->id, &reason);
            game_app_result(a, rc, reason, 0);
            game_session_refresh(&a->session);
            game_session_events(&a->session);
            a->ui.consumed=1;
            break;
        }
    }
    ui_clip_end();
    a->ui.font_size = old_font;
}
typedef struct ContextCard {
    char text[256];
    int building, panel;
    Color color;
} ContextCard;
static void card(ContextCard *cards, int *count, const char *text, int building, int panel, Color color) {
    if (*count >= 3)
        return;
    ContextCard *c = &cards[(*count)++];
    snprintf(c->text, sizeof(c->text), "%s", text);
    c->building = building;
    c->panel = panel;
    c->color = color;
}
void game_context_cards(GameApp *a) {
    GameSession *s = &a->session;
    CoreEventLayers layers = {0};
    core_expansion_events(s->world, &layers);
    ContextCard cards[3];
    int count = 0;
    if (s->dragon.state == CORE_DRAGON_ACTIVE)
        card(cards, &count, u8"최종 결전 · 영주관·대공탑으로 드래곤을 공격하세요. 군사는 착지 때 공격합니다.",
             0, PANEL_BATTLE, UI_BAD);
    else if (s->dragon.state == CORE_DRAGON_ANNOUNCED && (s->dragon.warning_mask & 0x38))
        card(cards, &count, u8"드래곤 결전이 임박했습니다. 영주관 수리·대공 사수·지상 방어를 점검하세요.",
             0, PANEL_BATTLE, UI_BAD);
    if (s->summary.rank_ready) {
        char text[192];
        snprintf(text, sizeof(text), u8"승급 가능 · %s · 클릭하여 승급 조건을 확인하세요.",
                 core_expansion_rank_name(s->summary.rank + 1));
        card(cards, &count, text, 0, PANEL_RANK, UI_GOOD);
    } else if (s->summary.promotion_state) {
        char text[160];
        snprintf(text, sizeof(text), u8"영지 승급 중 · %d%% · 클릭하여 진행을 확인하세요.",
                 (144 - s->summary.promotion_remaining) * 100 / 144);
        card(cards, &count, text, 0, PANEL_RANK, UI_GOLD);
    }
    CoreAchievementView entries[CORE_ACHIEVEMENT_COUNT];
    int n = 0;
    core_achievement_list(s->world, entries, CORE_ACHIEVEMENT_COUNT, &n);
    for (int i = 0; i < n; i++)
        if (entries[i].state == CORE_ACHIEVEMENT_READY) {
            card(cards, &count, u8"달성한 업적이 있습니다. 업적 창에서 보상을 받으세요.", 0,
                 PANEL_ACHIEVEMENTS, UI_GOOD);
            break;
        }
    int medical = 0, qualified = 0, staffed = 0, blocked = 0;
    for (int i = 0; i < s->building_count; i++) {
        CoreBuildingView *b = &s->buildings[i];
        if (b->state != CORE_BSTATE_ACTIVE)
            continue;
        if (b->blocked_reason && !blocked)
            blocked = b->id;
        if (b->type != CORE_BLD_HEALER && b->type != CORE_BLD_CLINIC && b->type != CORE_BLD_HOSPITAL)
            continue;
        if (!medical)
            medical = b->id;
        CoreMedicalView m = {0};
        core_expansion_medical(s->world, b->id, &m);
        if (m.qualified) {
            qualified = b->id;
            if (b->working_now)
                staffed = b->id;
        }
    }
    int herbs_needed = layers.plague_days ? 3 : 2;
    int clinic_id = qualified ? qualified : medical;
    for (int i = 0; i < s->villager_count && clinic_id; i++)
        if (s->villagers[i].flags & CORE_VF_SICK) {
            int required = core_expansion_healing_herbs(s->world, s->villagers[i].id, clinic_id);
            if (required > herbs_needed)
                herbs_needed = required;
        }
    if (layers.plague_days) {
        if (!medical)
            card(cards, &count,
                 s->summary.rank < 1 ? u8"역병 발생 · 치료소 해금에 필요한 승급을 확인하세요."
                                     : u8"역병 발생 · 치료소를 건설하고 의료 일꾼을 배치하세요.",
                 0, s->summary.rank < 1 ? PANEL_RANK : PANEL_NONE, UI_BAD);
        else if (!qualified)
            card(cards, &count, u8"역병 발생 · 의료시설의 일꾼을 배치하고 자격·근무조를 확인하세요.", medical,
                 PANEL_ASSIGN, UI_BAD);
        else if (s->summary.resources[CORE_RES_HERBS] < herbs_needed)
            card(cards, &count, u8"역병 발생 · 약초가 부족합니다. 채집장·거래로 약초를 확보하세요.",
                 qualified, PANEL_MARKET, UI_BAD);
        else
            card(cards, &count, u8"역병 발생 · 의료진의 치료 진행과 환자 상태를 확인하세요.", qualified,
                 PANEL_NONE, UI_BAD);
    }
    if (s->summary.raid_id)
        card(cards, &count,
             s->raid.phase == CORE_RAID_RETREAT ? u8"적이 철수 중입니다. 시야 밖으로 모두 나가면 종료됩니다."
                                                : u8"습격 중 · 방어 인력과 보호구역을 점검하세요.",
             0, PANEL_RANK, UI_BAD);
    int32_t daily[CORE_RES_COUNT] = {0};
    core_expansion_daily_requirements(s->world, daily);
    if ((int64_t)s->summary.resources[CORE_RES_FOOD] * 1000 < (int64_t)daily[CORE_RES_FOOD] * 3)
        card(cards, &count, u8"식량이 3일분 미만입니다. 생산과 거래를 확인하세요.", 0, PANEL_MARKET, UI_BAD);
    if (s->summary.season == CORE_SEASON_WINTER &&
        (int64_t)s->summary.resources[CORE_RES_WOOD] * 1000 < daily[CORE_RES_WOOD])
        card(cards, &count, u8"겨울 난방 연료가 부족합니다. 석탄·원목·목재를 확보하세요.", 0, PANEL_MARKET,
             UI_BAD);
    if (s->summary.sick_count && !layers.plague_days) {
        if (!medical)
            card(cards, &count, u8"치료 시설이 없습니다. 치료소를 건설하세요.", 0, PANEL_NONE, UI_GOLD);
        else if (!qualified)
            card(cards, &count, u8"의료 자격을 갖춘 근무자가 없습니다. 인력을 배치하세요.", medical,
                 PANEL_ASSIGN, UI_GOLD);
        else if (s->summary.resources[CORE_RES_HERBS] < herbs_needed)
            card(cards, &count, u8"치료용 약초가 부족합니다. 채집과 거래를 확인하세요.", qualified,
                 PANEL_MARKET, UI_GOLD);
        else if (!staffed)
            card(cards, &count, u8"의료진이 출근 중입니다. 치료 시설의 근무 상태를 확인하세요.", qualified,
                 PANEL_NONE, UI_GOLD);
        else if (!layers.plague_days)
            card(cards, &count, u8"역병은 끝났지만 아픈 주민이 남았습니다. 치료를 이어가세요.", qualified,
                 PANEL_NONE, UI_GOLD);
    }
    if (blocked)
        card(cards, &count, u8"시설 운영이 막혔습니다. 입구·연결 도로와 작업 조건을 확인하세요.", blocked,
             PANEL_NONE, UI_GOLD);
    float old = a->ui.font_size;
    a->ui.font_size = 16;
    float y = 142 + game_battle_header_height(a), width = fminf(390, GetScreenWidth() * .36f);
    if (width < 320)
        width = 320;
    for (int i = 0; i < count; i++) {
        ContextCard *c = &cards[i];
        float h = fminf(72, ui_wrap_height(&a->ui, width - 20, c->text) + 16);
        Rectangle r = {12, y, width, h};
        if (y + h > GetScreenHeight() - 260 ||
            (a->tutorial.active && !a->tutorial.view.finished && CheckCollisionRecs(r, a->tutorial.panel)))
            break;
        ui_box(r, Fade(UI_PANEL, .94f));
        DrawRectangleLinesEx(r, 1, Fade(c->color, .65f));
        ui_wrap(&a->ui, (Rectangle){22, y + 8, width - 20, h - 12}, c->color, c->text);
        if (a->toast_area_count < 8)
            a->toast_areas[a->toast_area_count++] = r;
        if (CheckCollisionPointRec(GetMousePosition(), r) && !a->ui.input_blocked && !a->ui.consumed &&
            IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            a->ui.consumed = 1;
            CoreBuildingView *b = game_building(s, c->building);
            if (b) {
                game_select(a, 1, b->id);
                a->camera.target = (Vector2){(b->x + b->w * .5f) * 16, (b->y + b->h * .5f) * 16};
            } else if (!c->panel) {
                a->category = s->building_defs[CORE_BLD_HEALER].category;
                a->build_scroll = 0;
                if (s->summary.rank >= 1)
                    a->build_type = CORE_BLD_HEALER;
            }
            if (c->panel == PANEL_BATTLE) {
                a->battle.automatic = 0;
                a->battle.tab = 0;
            }
            if (c->panel)
                game_app_open(a, (GamePanel)c->panel);
        }
        y += h + 6;
    }
    a->status_height = (int)(y - 142);
    a->ui.font_size = old;
}
void game_placement_tooltip(GameApp *a) {
    if (a->build_type < 0 || a->demolish || a->panel != PANEL_NONE)
        return;
    Vector2 mouse = GetMousePosition();
    if (game_tutorial_covers(a, mouse))
        return;
    if (mouse.y < 135 || mouse.y > GetScreenHeight() - 253 || mouse.x > GetScreenWidth() - 350)
        return;
    for (int i = 0; i < a->toast_area_count; i++)
        if (CheckCollisionPointRec(mouse, a->toast_areas[i]))
            return;
    Vector2 p = GetScreenToWorld2D(mouse, game_gpu_screen_camera(a));
    CoreBuildingDefView *d = &a->session.building_defs[a->build_type];
    int x = (int)floorf(p.x / 16) - ((a->rotation & 1 ? d->h : d->w) - 1) / 2;
    int y = (int)floorf(p.y / 16) - ((a->rotation & 1 ? d->w : d->h) - 1) / 2;
    CorePlacementView preview = {0};
    if (core_can_place_rotated(a->session.world, a->build_type, x, y, a->rotation, &preview) != CORE_OK)
        return;
    char lines[2200] = {0};
    size_t used = 0;
    for (int r = 0; r < CORE_RES_COUNT; r++)
        if (preview.cost[r] > a->session.summary.resources[r]) {
            int n = snprintf(lines + used, sizeof(lines) - used, u8"부족: %s %d개 (필요 %d / 보유 %d)\n",
                             fmt_resource_name(r), preview.cost[r] - a->session.summary.resources[r],
                             preview.cost[r], a->session.summary.resources[r]);
            if (n > 0)
                used += (size_t)n;
        }
    if (preview.result != CORE_PLACE_OK && preview.result != CORE_PLACE_CANNOT_AFFORD)
        used += (size_t)snprintf(lines + used, sizeof(lines) - used, u8"배치 불가: %s\n",
                                 fmt_place_result(preview.result));
    if (used) {
        char terrain[4096];
        snprintf(terrain, sizeof(terrain), "%s", a->ui.tooltip);
        size_t prefix = strlen(lines);
        memcpy(a->ui.tooltip, lines, prefix);
        a->ui.tooltip[prefix++] = '\n';
        size_t length = strlen(terrain), room = sizeof(a->ui.tooltip) - prefix - 1;
        if (length > room)
            length = room;
        while (length && ((unsigned char)terrain[length] & 0xC0) == 0x80)
            length--;
        memcpy(a->ui.tooltip + prefix, terrain, length);
        a->ui.tooltip[prefix + length] = 0;
        a->ui.tooltip_bad = 2;
    }
}
