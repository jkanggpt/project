/* play.c — 지도 공간을 먼저 확보하는 양피지 작업대와 접이식 정보창 */
#include "app.h"
#include "format.h"
#include "render/gpu_bridge.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Rectangle area(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; }
static const char *const family_names[6] = {u8"생활", u8"식량", u8"생산", u8"도로", u8"문화", u8"방어"};
static const int categories[6][4] = {{1, 5, 0, 0}, {7, 8, 11, 15}, {9, 10, 12, 0},
                                     {6, 3, 0, 0}, {13, 14, 0, 0}, {4, 16, 17, 0}};
static const char *const category_names[18] = {
    u8"특수", u8"주거",      u8"자원", u8"저장·거래", u8"성벽·성문", u8"의료·위생",
    u8"도로", u8"농업",      u8"축산", u8"임업",      u8"광업",      u8"어업",
    u8"가공", u8"문화·교육", u8"마법", u8"수렵",      u8"방어탑",    u8"군사"};
void game_ui_reset(GameApp *a) {
    free(a->play.resident_order);
    memset(&a->play, 0, sizeof(a->play));
    a->play.market_resource = CORE_RES_FOOD;
    snprintf(a->play.trade_quantity, sizeof(a->play.trade_quantity), "10");
}
static int active_notices(GameApp *a, char lines[6][256]) {
    CoreSummaryView *s = &a->session.summary;
    CoreEventLayers layers = {0};
    int count = 0;
    core_expansion_events(a->session.world, &layers);
    if (s->nature_event)
        snprintf(lines[count++], 256, u8"%s · %d일 남음", fmt_nature_name(s->nature_event),
                 s->nature_days_left);
    if (layers.plague_days)
        snprintf(lines[count++], 256, u8"역병 · %d일 남음 · 의료진과 약초를 확인하세요", layers.plague_days);
    if (layers.economic_days)
        snprintf(lines[count++], 256, u8"%s · %d일 남음", fmt_nature_name(layers.economic_event),
                 layers.economic_days);
    if (s->raid_id)
        snprintf(lines[count++], 256, u8"%s 습격 · 남은 적 %d명 · 남은 공격 %.1f시간",
                 game_faction_name(a->session.raid.type - 1), s->raid_enemies_left,
                 fmaxf(0, (a->session.raid.assault_end_tick - s->tick) / 6.0f));
    else if (s->threat_type)
        snprintf(lines[count++], 256, u8"%s 위협 · %d일 %d시간 후", fmt_threat_name(s->threat_type),
                 s->threat_ticks_left / 144, s->threat_ticks_left % 144 / 6);
    if (s->season == CORE_SEASON_AUTUMN || s->season == CORE_SEASON_WINTER) {
        int days = s->season == CORE_SEASON_WINTER ? 13 - s->day_of_season : 12;
        snprintf(lines[count++], 256, u8"겨울 대비 · 식량 %d / %d (%d일분)", s->resources[CORE_RES_FOOD],
                 s->population * days, days);
    }
    return count;
}

void game_ui_layout(GameApp *a) {
    GamePlayUi *p = &a->play;
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight();
    float line = a->settings.ui_scale == 2 ? 48.0f : 36.0f;
    float top = 2 * line + 8, dock = line + 40;
    p->top = area(0, 0, w, top);
    p->dock = area(0, h - dock, w, dock);
    float drawer_height = a->settings.ui_scale == 2 ? 234.0f : 210.0f;
    p->drawer =
        p->build_open ? area(8, h - dock - drawer_height - 8, w - 16, drawer_height) : area(0, 0, 0, 0);
    int selection = a->build_type >= 0 || a->selected_building || a->selected_villager || a->selection_kind;
    float inspector_width = fminf(w * .43f, a->settings.ui_scale == 2 ? 440.0f : 360.0f);
    p->inspector = selection ? area(w - inspector_width - 8, top + 8, inspector_width,
                                    fmaxf(80, (p->build_open ? p->drawer.y : p->dock.y) - top - 16))
                             : area(0, 0, 0, 0);
    p->map = area(0, top, w, h - top - dock);
    p->minimap = p->minimap_open ? area(12, top + 12, 192, 192) : area(0, 0, 0, 0);
    char alerts[6][256];
    p->alert = a->in_game && !a->tutorial.active && active_notices(a, alerts)
                   ? area(12, top + 8, fminf(400, w * .5f), line + 8)
                   : area(0, 0, 0, 0);
    p->tools_badge = a->test_tools.active
                         ? area(12, top + 8 + (p->alert.width ? p->alert.height + 8 : 0), 196, 38)
                         : area(0, 0, 0, 0);
    if (p->minimap_open)
        p->minimap.y += (p->alert.width ? p->alert.height + 8 : 0) + (a->test_tools.active ? 46 : 0);
}
static Rectangle floating(const GameApp *a) {
    float w = fminf(720, GetScreenWidth() - 32.0f),
          h = fminf(520, GetScreenHeight() - a->play.top.height - 72);
    return area((GetScreenWidth() - w) / 2, a->play.top.height + 8, w, h);
}
int game_ui_covers(const GameApp *a, Vector2 point) {
    const GamePlayUi *p = &a->play;
    if (CheckCollisionPointRec(point, p->top) || CheckCollisionPointRec(point, p->dock) ||
        (p->build_open && CheckCollisionPointRec(point, p->drawer)) ||
        (p->inspector.width && CheckCollisionPointRec(point, p->inspector)) ||
        (p->minimap_open && CheckCollisionPointRec(point, p->minimap)) ||
        (p->alert.width && CheckCollisionPointRec(point, p->alert)) ||
        ((p->resources || p->notice_open) && CheckCollisionPointRec(point, floating(a))))
        return 1;
    for (int i = 0; i < a->toast_area_count; i++)
        if (CheckCollisionPointRec(point, a->toast_areas[i]))
            return 1;
    return game_tutorial_covers(a, point);
}
static void icon(Texture2D texture, Rectangle target) {
    if (texture.id)
        DrawTexturePro(texture, area(0, 0, (float)texture.width, (float)texture.height), target,
                       (Vector2){0, 0}, 0, WHITE);
}
static void resources(GameApp *a) {
    GameUi *u = &a->ui;
    float w = (float)GetScreenWidth(), row = a->play.top.height / 2;
    int count = a->settings.ui_scale == 2 && w < 1100 ? 4 : 6;
    float cell = (w - 104) / count;
    int32_t daily[CORE_RES_COUNT] = {0};
    core_expansion_daily_requirements(a->session.world, daily);
    for (int i = 0; i < count; i++) {
        int r = a->settings.pinned_resources[i];
        if (r < 0 || r >= CORE_RES_COUNT)
            r = i;
        float x = 8 + i * cell;
        char number[64];
        ui_number(number, sizeof(number), a->session.summary.resources[r]);
        if (a->settings.compact_numbers && a->session.summary.resources[r] >= 10000)
            snprintf(number, sizeof(number), "%.1fk", a->session.summary.resources[r] / 1000.0);
        icon(a->assets.resources[r], area(x, 6, 28, 28));
        Color color =
            daily[r] > 0 && (int64_t)a->session.summary.resources[r] * 1000 <= daily[r] ? UI_BAD : UI_TEXT;
        ui_text(u, x + 32, 8, color, "%s", number);
        if (CheckCollisionPointRec(GetMousePosition(), area(x, 0, cell, row)))
            snprintf(u->tooltip, sizeof(u->tooltip),
                     u8"%s %d\n어제 변화 %+d · 하루 필수 소비 %.2f\n전체 자원에서 저장 한도와 고정 항목을 "
                     u8"바꿉니다.",
                     fmt_resource_name(r), a->session.summary.resources[r],
                     a->session.summary.resource_delta[r], daily[r] / 1000.0);
    }
    if (ui_button(u, area(w - 92, 4, 84, row - 8), u8"자원", 1, a->play.resources,
                  u8"15개 자원·저장 한도·고정 항목")) {
        a->play.resources = !a->play.resources;
        a->play.notice_open = 0;
    }
    game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_RESOURCES, area(4, 4, w - 8, row - 4));
}
static void header(GameApp *a) {
    GameUi *u = &a->ui;
    CoreSummaryView *s = &a->session.summary;
    float w = a->play.top.width, y = a->play.top.height / 2, bh = y - 8;
    ui_box(a->play.top, UI_BG);
    resources(a);
    if (ui_button(u, area(8, y, 80, bh), u8"메뉴", 1, 0, u8"Esc: 메뉴"))
        game_app_open(a, PANEL_PAUSE);
    ui_text(u, 100, y + 4, UI_TEXT, u8"%s %d일 %02d:%02d", fmt_season_name(s->season), s->day_of_season,
            s->minute_of_day / 60, s->minute_of_day % 60);
    float x = w - 430;
    if (ui_button(u, area(x, y, 50, bh), a->speed ? "||" : ">", 1, !a->speed, u8"스페이스: 정지·재개"))
        a->speed = a->speed ? 0 : 1;
    for (int speed = 1; speed <= 3; speed++)
        if (ui_button(u, area(x + 54 + (speed - 1) * 48, y, 44, bh), TextFormat("%d", speed), 1,
                      a->speed == speed, u8"시간 배속: 1·2·3"))
            a->speed = speed;
    game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_SPEED, area(x, y, 196, bh));
    if (ui_button(u, area(w - 222, y, 90, bh), u8"지도", 1, a->play.minimap_open, u8"탐험한 지형 지도"))
        a->play.minimap_open = !a->play.minimap_open;
    if (ui_button(u, area(w - 128, y, 120, bh), TextFormat(u8"주민 %d", s->population), 1, 0,
                  u8"주민·일터·건강"))
        game_app_open(a, PANEL_VILLAGERS);
}
static void dock(GameApp *a) {
    static const char *const names[] = {u8"건설", u8"영지", u8"연구", u8"거래", u8"고용", u8"장부", u8"기록"};
    static const GamePanel panels[] = {PANEL_NONE,   PANEL_RANK,     PANEL_RESEARCH,
                                       PANEL_MARKET, PANEL_MERCHANT, PANEL_LEDGER};
    Rectangle dock_area = a->play.dock;
    float width = (dock_area.width - 16) / 7;
    ui_box(dock_area, UI_BG);
    for (int i = 0; i < 7; i++) {
        Rectangle r = area(8 + i * width, dock_area.y + 8, width - 6, dock_area.height - 16);
        if (ui_button(&a->ui, r, "", 1,
                      i == 0   ? a->play.build_open
                      : i == 6 ? a->play.notice_open
                               : 0,
                      names[i])) {
            if (!i)
                a->play.build_open = !a->play.build_open;
            else if (i == 6) {
                a->play.notice_open = !a->play.notice_open;
                a->play.resources = 0;
            } else
                game_app_open(a, panels[i]);
        }
        Rectangle picture = area(r.x + (r.width - 28) / 2, r.y + 4, 28, 28);
        if (i == 1)
            icon(a->assets.territory_icon, picture);
        else if (i == 3)
            icon(a->assets.resources[CORE_RES_GOLD], picture);
        else if (i == 4)
            icon(a->assets.merchant_portrait, picture);
        else if (i == 0 || i == 2) {
            Rectangle source;
            Texture2D t = game_building_preview(a, i ? CORE_BLD_LIBRARY : CORE_BLD_LOGGING_SITE, &source);
            DrawTexturePro(t, source, picture, (Vector2){0, 0}, 0, WHITE);
        } else {
            DrawRectangleLinesEx(picture, 2, UI_EDGE);
            for (int line = 0; line < 3; line++) {
                DrawRectangle((int)picture.x + 6, (int)picture.y + 6 + line * 6, i == 5 ? 5 + line * 4 : 16,
                              2, UI_EDGE);
            }
        }
        float text_width = MeasureTextEx(a->assets.font, names[i], ui_font_size(&a->ui), 0).x;
        ui_text(&a->ui, r.x + (r.width - text_width) / 2, r.y + 32, UI_TEXT, "%s", names[i]);
        if (i == 1)
            game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_RANK, r);
        if (i == 5)
            game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_LEDGER, r);
    }
}
static void build_drawer(GameApp *a) {
    GameUi *u = &a->ui;
    GamePlayUi *p = &a->play;
    Rectangle box = p->drawer;
    float x = box.x + 8, y = box.y + 8, family_width = (box.width - 128) / 6;
    ui_box(box, UI_PANEL);
    float step = a->settings.ui_scale == 2 ? 48.0f : 40.0f;
    for (int i = 0; i < 6; i++) {
        if (ui_button(u, area(x + i * family_width, y, family_width - 4, step - 6), family_names[i], 1,
                      p->family == i, NULL)) {
            p->family = i;
            a->category = categories[i][0];
            a->build_scroll = 0;
        }
        for (int c = 0; c < 4 && categories[i][c]; c++)
            game_tutorial_anchor(a, GAME_ANCHOR_TAB + categories[i][c],
                                 area(x + i * family_width, y, family_width - 4, step - 6));
    }
    if (ui_color_button(u, area(box.x + box.width - 112, y, 104, step - 6), u8"철거", 1, a->demolish,
                        UI_BAD)) {
        a->demolish = !a->demolish;
        a->build_type = -1;
    }
    y += step;
    int count = 0;
    while (count < 4 && categories[p->family][count])
        count++;
    float tab = fminf(160, (box.width - 140) / count);
    for (int i = 0; i < count; i++) {
        int category = categories[p->family][i];
        Rectangle button = area(x + i * tab, y, tab - 4, step - 6);
        const char *label = category_names[category];
        if (a->settings.ui_scale == 2) {
            if (category == 5)
                label = u8"의료위생";
            if (category == 3)
                label = u8"저장거래";
            if (category == 4)
                label = u8"성벽·문";
            if (category == 13)
                label = u8"문화교육";
        }
        if (ui_button(u, button, label, 1, a->category == category, NULL)) {
            a->category = category;
            a->build_scroll = 0;
        }
        game_tutorial_anchor(a, GAME_ANCHOR_TAB + category, button);
    }
    if (ui_button(u, area(box.x + box.width - 112, y, 104, step - 6), u8"회전",
                  a->build_type >= 0 || a->selected_building, 0, NULL)) {
        CoreBuildingView *b = game_building(&a->session, a->selected_building);
        if (a->build_type >= 0)
            a->rotation = (a->rotation + 1) % 4;
        else if (b) {
            int32_t reason = 0;
            int rc = core_rotate_building(a->session.world, b->id, (b->rotation + 1) % 4, &reason);
            game_app_result(a, rc, reason, 1);
        }
    }
    int list[CORE_BLD_COUNT], total = 0;
    for (int order = 0; order < CORE_BLD_COUNT - 1; order++) {
        int type = core_expansion_display_building(order);
        if (type > 0 && a->session.building_defs[type].category == a->category)
            list[total++] = type;
    }
    int columns = (int)((box.width - 100) / 156), max;
    if (columns < 1)
        columns = 1;
    max = total > columns ? total - columns : 0;
    if (a->build_scroll > max)
        a->build_scroll = max;
    y += step;
    float card = (box.width - 100) / columns;
    for (int i = 0; i < columns && a->build_scroll + i < total; i++) {
        int type = list[a->build_scroll + i];
        CoreBuildingDefView *d = &a->session.building_defs[type];
        Rectangle r = area(x + i * card, y, card - 6, 106), source;
        Texture2D picture = game_building_preview(a, type, &source);
        int unlocked =
            a->session.summary.rank >= d->required_rank || (a->test_tools.flags & CORE_TEST_UNLOCK_BUILD);
        int affordable = 1;
        for (int k = 0; k < CORE_RES_COUNT; k++)
            if (d->cost[k] > a->session.summary.resources[k])
                affordable = 0;
        if (a->test_tools.flags & CORE_TEST_FREE_BUILD)
            affordable = 1;
        if (ui_button(u, r, "", 1, a->build_type == type, core_expansion_building_name(type))) {
            a->build_type = type;
            a->demolish = 0;
            a->play.details = 0;
            a->inspector_scroll = 0;
            if (GetScreenWidth() < 1100)
                p->build_open = 0;
        }
        if (picture.id) {
            float scale = fminf(66 / source.width, 66 / source.height);
            DrawTexturePro(picture, source,
                           area(r.x + (r.width - source.width * scale) / 2, r.y + 4, source.width * scale,
                                source.height * scale),
                           (Vector2){0, 0}, 0, unlocked ? WHITE : (Color){133, 126, 105, 255});
        }
        float font = ui_font_size(u);
        const char *name = core_expansion_building_name(type);
        ui_clip_begin((int)r.x + 4, (int)r.y, (int)r.width - 8, (int)r.height);
        float measure = MeasureTextEx(a->assets.font, name, font, 0).x;
        ui_text(u, r.x + fmaxf(6, (r.width - measure) / 2), r.y + 70,
                !unlocked    ? UI_MUTED
                : affordable ? UI_TEXT
                             : UI_BAD,
                "%s", name);
        ui_clip_end();
        if (!unlocked)
            ui_text(u, r.x + 6, r.y + 4, UI_BAD, "!");
        else if (!affordable)
            ui_text(u, r.x + 6, r.y + 4, UI_BAD, "-");
        game_tutorial_anchor(a, GAME_ANCHOR_CARD + type, r);
    }
    if (ui_button(u, area(box.x + box.width - 84, y + 16, 34, 36), "<", a->build_scroll > 0, 0, NULL))
        a->build_scroll--;
    if (ui_button(u, area(box.x + box.width - 44, y + 16, 34, 36), ">", a->build_scroll < max, 0, NULL))
        a->build_scroll++;
}
static void minimap(GameApp *a) {
    Rectangle r = a->play.minimap;
    int width = a->session.summary.map_width, height = a->session.summary.map_height;
    if (!a->session.exp_tiles || width < 1 || height < 1)
        return;
    ui_box(r, UI_PANEL);
    Rectangle content = area(r.x + 8, r.y + 8, r.width - 16, r.height - 16);
    const int samples = 44;
    for (int y = 0; y < samples; y++)
        for (int x = 0; x < samples; x++) {
            int index = y * height / samples * width + x * width / samples;
            const CoreExpansionTileView *tile = &a->session.exp_tiles[index];
            Color c = !tile->explored   ? (Color){61, 58, 52, 255}
                      : tile->water_id  ? (Color){77, 133, 141, 255}
                      : tile->tree_kind ? (Color){69, 94, 54, 255}
                                        : (Color){149, 163, 100, 255};
            DrawRectangleRec(area(content.x + x * content.width / samples,
                                  content.y + y * content.height / samples, ceilf(content.width / samples),
                                  ceilf(content.height / samples)),
                             c);
        }
    for (int i = 0; i < a->session.building_count; i++) {
        CoreBuildingView *b = &a->session.buildings[i];
        if (b->x >= 0 && b->y >= 0 && b->x < width && b->y < height &&
            a->session.exp_tiles[b->y * width + b->x].explored)
            DrawRectangle((int)(content.x + (float)b->x / width * content.width),
                          (int)(content.y + (float)b->y / height * content.height), 4, 4, UI_EDGE);
    }
    Camera2D camera = game_gpu_screen_camera(a);
    Vector2 top = GetScreenToWorld2D((Vector2){a->play.map.x, a->play.map.y}, camera);
    Vector2 bottom =
        GetScreenToWorld2D((Vector2){a->play.map.width, a->play.map.y + a->play.map.height}, camera);
    ui_clip_begin((int)content.x, (int)content.y, (int)content.width, (int)content.height);
    DrawRectangleLinesEx(area(content.x + top.x / (width * 16) * content.width,
                              content.y + top.y / (height * 16) * content.height,
                              (bottom.x - top.x) / (width * 16) * content.width,
                              (bottom.y - top.y) / (height * 16) * content.height),
                         2, (Color){255, 237, 192, 255});
    ui_clip_end();
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), content) &&
        IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        a->camera.target = (Vector2){(GetMouseX() - content.x) / content.width * width * 16,
                                     (GetMouseY() - content.y) / content.height * height * 16};
}
void game_ui_resource_panel(GameApp *a) {
    Rectangle b = floating(a);
    GameUi *u = &a->ui;
    ui_box(b, UI_PANEL);
    ui_text(u, b.x + 16, b.y + 12, UI_TEXT, u8"전체 자원");
    if (ui_button(u, area(b.x + b.width - 90, b.y + 8, 78, 36), u8"닫기", 1, 0, NULL))
        a->play.resources = 0;
    ui_text(u, b.x + 16, b.y + 52, UI_MUTED, u8"상단 고정");
    for (int slot = 0; slot < 6; slot++)
        if (ui_button(u, area(b.x + (a->settings.ui_scale == 2 ? 204 : 148) + slot * 44, b.y + 46, 40, 36),
                      TextFormat("%d", slot + 1), 1, a->play.pin_slot == slot,
                      u8"바꿀 칸을 고른 뒤 아래 자원의 +를 누르세요."))
            a->play.pin_slot = slot;
    int large = a->settings.ui_scale == 2;
    float row = large ? 104.0f : 40.0f;
    Rectangle list = area(b.x + 12, b.y + 86, b.width - 24, b.height - 98);
    int maximum = (int)fmaxf(0, row * CORE_RES_COUNT - list.height);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * row);
    a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    for (int i = 0; i < CORE_RES_COUNT; i++) {
        int r = core_expansion_display_resource(i), pinned = -1;
        float y = list.y + i * row - a->scroll;
        if (y + row < list.y || y > list.y + list.height)
            continue;
        for (int k = 0; k < 6; k++)
            if (a->settings.pinned_resources[k] == r)
                pinned = k;
        icon(a->assets.resources[r], area(list.x + 4, y + 2, 32, 32));
        ui_text(u, list.x + 44, y + 6, UI_TEXT, "%s", fmt_resource_name(r));
        int capacity = a->session.summary.resource_capacity[r];
        char value[64], limit[64];
        ui_number(value, sizeof(value), a->session.summary.resources[r]);
        ui_number(limit, sizeof(limit), capacity);
        if (large) {
            ui_text(u, list.x + 204, y + 6, UI_TEXT, "%s", value);
            ui_text(u, list.x + 44, y + 54, UI_MUTED, u8"한도 %s", capacity ? limit : u8"무제한");
        } else
            ui_text(u, list.x + 190, y + 6, UI_TEXT, "%s / %s", value, capacity ? limit : u8"무제한");
        ui_text(u, list.x + list.width - 180, y + 6,
                a->session.summary.resource_delta[r] < 0 ? UI_BAD : UI_GOOD, "%+d",
                a->session.summary.resource_delta[r]);
        if (ui_button(u, area(list.x + list.width - 76, y, 72, row - 4),
                      pinned >= 0 ? TextFormat("%d", pinned + 1) : "+", 1, pinned >= 0,
                      u8"선택한 상단 칸에 이 자원을 고정합니다. 이미 고정된 자원은 두 칸을 맞바꿉니다.")) {
            int slot = a->play.pin_slot;
            if (pinned >= 0)
                a->settings.pinned_resources[pinned] = a->settings.pinned_resources[slot];
            a->settings.pinned_resources[slot] = r;
        }
    }
    ui_clip_end();
    ui_scrollbar(u, list, &a->scroll, maximum);
}
void game_ui_history(GameApp *a) {
    Rectangle b = floating(a);
    GameUi *u = &a->ui;
    ui_box(b, UI_PANEL);
    ui_text(u, b.x + 16, b.y + 12, UI_TEXT, u8"알림 기록 · 최근 64개");
    if (ui_button(u, area(b.x + b.width - 90, b.y + 8, 78, 36), u8"닫기", 1, 0, NULL))
        a->play.notice_open = 0;
    Rectangle list = area(b.x + 16, b.y + 58, b.width - 32, b.height - 74);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->play.notice_scroll -= (int)(GetMouseWheelMove() * 54);
    if (a->play.notice_scroll < 0)
        a->play.notice_scroll = 0;
    float y = list.y - a->play.notice_scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    char alerts[6][256];
    int active = active_notices(a, alerts);
    for (int i = 0; i < active; i++) {
        float height = ui_wrap_height(u, list.width - 12, alerts[i]) + 20;
        ui_wrap(u, area(list.x + 4, y + 6, list.width - 12, height - 12), UI_BAD, alerts[i]);
        y += height;
    }
    for (int i = 0; i < a->play.history_count; i++) {
        int index = (a->play.history_head - i - 1 + 64) % 64;
        float height = ui_wrap_height(u, list.width - 12, a->play.history[index]) + 18;
        if (y + height >= list.y && y < list.y + list.height) {
            ui_wrap(u, area(list.x + 4, y + 6, list.width - 12, height - 12), UI_TEXT,
                    a->play.history[index]);
            DrawRectangle((int)list.x, (int)(y + height - 2), (int)list.width, 2, Fade(UI_EDGE, .25f));
        }
        y += height;
    }
    if (!a->play.history_count && !active)
        ui_text(u, list.x + 4, list.y + 8, UI_MUTED, u8"아직 새 소식이 없어요.");
    int maximum = (int)fmaxf(0, y + a->play.notice_scroll - list.y - list.height);
    if (a->play.notice_scroll > maximum)
        a->play.notice_scroll = maximum;
    ui_clip_end();
    ui_scrollbar(u, list, &a->play.notice_scroll, maximum);
}
void game_ui_play(GameApp *a) {
    GamePlayUi *p = &a->play;
    int blocked = a->ui.input_blocked;
    if (p->resources || p->notice_open)
        a->ui.input_blocked = 1;
    if (a->tutorial.active && a->tutorial.expanded)
        p->build_open = 0;
    if (a->tutorial.active && !a->tutorial.expanded && !a->tutorial.view.finished &&
        (a->tutorial.view.target == CORE_GUIDE_TARGET_BUILD ||
         a->tutorial.view.target == CORE_GUIDE_TARGET_LINE)) {
        int type = a->tutorial.view.target_id;
        if (type >= 0 && type < CORE_BLD_COUNT) {
            int category = a->session.building_defs[type].category;
            if (!p->build_open && a->build_type != type) {
                p->build_open = 1;
                a->category = category;
            }
            for (int f = 0; f < 6; f++)
                for (int c = 0; c < 4; c++)
                    if (categories[f][c] == a->category)
                        p->family = f;
        }
    }
    if (p->family < 0 || p->family >= 6)
        p->family = 0;
    if (!a->category)
        a->category = categories[p->family][0];
    for (int f = 0; f < 6; f++)
        for (int c = 0; c < 4; c++)
            if (categories[f][c] && categories[f][c] == a->category)
                p->family = f;
    game_ui_layout(a);
    header(a);
    dock(a);
    if (p->build_open)
        build_drawer(a);
    if (p->inspector.width)
        game_ui_inspector(a);
    if (p->alert.width) {
        char alerts[6][256], tip[1600] = "";
        int count = active_notices(a, alerts);
        for (int i = 0; i < count; i++) {
            size_t used = strlen(tip);
            snprintf(tip + used, sizeof(tip) - used, "%s%s", i ? "\n" : "", alerts[i]);
        }
        if (ui_color_button(&a->ui, p->alert, TextFormat(u8"! 진행 중인 알림 %d", count), 1, 0, UI_BAD)) {
            p->notice_open = !p->notice_open;
            p->resources = 0;
        }
        if (CheckCollisionPointRec(GetMousePosition(), p->alert))
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", tip);
    }
    if (p->minimap_open)
        minimap(a);
    a->ui.input_blocked = blocked;
    if (p->resources)
        game_ui_resource_panel(a);
    if (p->notice_open)
        game_ui_history(a);
}
