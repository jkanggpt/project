/* inspector.c — 먼저 필요한 상태와 행동을 보여 주고 전체 계산은 상세에 둡니다. */
#include "app.h"
#include "format.h"
#include <math.h>
#include <stdio.h>
static Rectangle rect(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; }
static void command(GameApp *a, int rc, int reason) { game_app_result(a, rc, reason, 0); }
static float paragraph(GameUi *u, float x, float y, float w, Color c, const char *text) {
    float h = ui_wrap_height(u, w, text);
    ui_wrap(u, rect(x, y, w, h + 4), c, text);
    return y + h + 12;
}
static float summary(GameApp *a, CoreBuildingView *b, CoreVillagerView *v, float x, float y, float w) {
    GameUi *u = &a->ui;
    float row = ui_font_size(u) + 16;
    if (v && a->build_type < 0) {
        game_portrait(a, v->appearance, rect(x, y, 64, 64));
        ui_text(u, x + 76, y + 4, UI_TEXT, "%s", v->name);
        y = paragraph(u, x + 76, y + 34, w - 76, UI_MUTED, fmt_villager_state(v->state)) + 12;
        const int values[8] = {v->health,  v->hunger, v->water,     v->rest,
                               v->hygiene, v->safety, v->happiness, v->housing};
        static const char *const labels[8] = {u8"건강", u8"포만", u8"식수", u8"휴식",
                                              u8"위생", u8"안전", u8"행복", u8"주거"};
        float cell = (w - 12) / 2;
        for (int i = 0; i < 8; i++) {
            float xx = x + i % 2 * (cell + 12), yy = y + i / 2 * (row + 4);
            ui_text(u, xx, yy, UI_TEXT, "%s", labels[i]);
            char value[16];
            snprintf(value, sizeof(value), "%d", values[i]);
            float measured = MeasureTextEx(a->assets.font, value, ui_font_size(u), 0).x;
            ui_text(u, xx + cell - measured, yy, values[i] < 30 ? UI_BAD : UI_TEXT, "%s", value);
            ui_bar(rect(xx, yy + row - 8, cell, 8), values[i] / 100.0f, values[i] < 30 ? UI_BAD : UI_GOOD);
            if (CheckCollisionPointRec(GetMousePosition(), rect(xx, yy, cell, row)))
                snprintf(u->tooltip, sizeof(u->tooltip), u8"%s %d / 100", labels[i], values[i]);
        }
        y += 4 * (row + 4);
        ui_text(u, x, y, UI_TEXT, u8"현재 기분 %+d", v->mood);
        y += row - 8;
        ui_signed_meter(u, rect(x, y, w, 12), v->mood, 200);
        y += 28;
        char label[128];
        game_building_label(&a->session, v->home_id, label, sizeof(label));
        y = paragraph(u, x, y, w, UI_TEXT, TextFormat(u8"집 · %s", label));
        if (ui_button(u, rect(x, y, w, 38), u8"집 보기", v->home_id != 0, 0, label))
            game_select(a, 1, v->home_id);
        y += 48;
        game_building_label(&a->session, v->workplace_id, label, sizeof(label));
        y = paragraph(u, x, y, w, UI_TEXT, TextFormat(u8"일터 · %s", label));
        if (ui_button(u, rect(x, y, w, 38), u8"일터 바꾸기", 1, 0, NULL))
            game_app_open(a, PANEL_ASSIGN);
        y += 48;
        if (ui_button(u, rect(x, y, w, 38), u8"능력·숙련·관리", 1, 0, NULL)) {
            a->play.details = 1;
            a->inspector_scroll = 0;
        }
        return y + 48;
    }
    int type = a->build_type >= 0 ? a->build_type : b ? b->type : -1;
    if (type < 0)
        return y;
    CoreExpansionBuildingInfo info;
    core_expansion_building_info(type, &info);
    CoreBuildingDefView *d = &a->session.building_defs[type];
    if (a->build_type >= 0) {
        y = paragraph(u, x, y, w, UI_TEXT, info.name);
        int unlocked =
            a->session.summary.rank >= d->required_rank || (a->test_tools.flags & CORE_TEST_UNLOCK_BUILD);
        int first_missing = -1;
        for (int i = 0; i < CORE_RES_COUNT; i++) {
            int r = core_expansion_display_resource(i);
            if (!d->cost[r])
                continue;
            int stock = a->session.summary.resources[r];
            ui_item(u, a->assets.resources[r], rect(x, y, w, row), fmt_resource_name(r), d->cost[r],
                    stock >= d->cost[r] ? UI_TEXT : UI_BAD);
            if (stock < d->cost[r] && first_missing < 0)
                first_missing = r;
            y += row;
        }
        if (first_missing >= 0)
            y = paragraph(u, x, y, w, UI_BAD,
                          TextFormat(u8"%s %d개 부족", fmt_resource_name(first_missing),
                                     d->cost[first_missing] - a->session.summary.resources[first_missing]));
        y = paragraph(u, x, y, w, unlocked ? UI_GOOD : UI_BAD,
                      TextFormat(u8"%s · %s", core_expansion_rank_name(d->required_rank),
                                 unlocked ? u8"해금됨" : u8"등급 필요"));
        y = paragraph(u, x, y, w, UI_TEXT, u8"지도에 배치 · R 회전\n우클릭으로 취소");
        return paragraph(u, x, y, w, UI_MUTED,
                         TextFormat(u8"%d×%d칸 · 직원 %d명\n공사 %d시간 · 유지 %d금/일", d->w, d->h,
                                    d->worker_slots, info.build_hours, d->upkeep));
    }
    Rectangle source;
    Texture2D picture = game_building_preview(a, type, &source);
    if (picture.id && source.width > 0 && source.height > 0) {
        float scale = fminf(w / source.width, 64 / source.height);
        DrawTexturePro(
            picture, source,
            rect(x + (w - source.width * scale) / 2, y, source.width * scale, source.height * scale),
            (Vector2){0, 0}, 0, WHITE);
    }
    y += 72;
    y = paragraph(u, x, y, w, UI_TEXT, info.name);
    y = paragraph(u, x, y, w,
                  b->state == CORE_BSTATE_CONSTRUCTING ? UI_GOLD
                  : b->operating                       ? UI_GOOD
                                                       : UI_MUTED,
                  b->state == CORE_BSTATE_CONSTRUCTING ? u8"공사 중"
                  : b->operating                       ? u8"가동 중"
                                                       : u8"가동 대기 · 상세에서 조건 확인");
    if (b->hp < b->max_hp) {
        ui_meter(u, rect(x, y, w, row), u8"내구", b->hp, b->max_hp, UI_BAD);
        y += row + 8;
    }
    if (b->worker_slots) {
        ui_text(u, x, y, UI_TEXT, u8"직원 %d / %d", b->workers, b->worker_slots);
        y += row;
        if (b->worker_slots <= 8) {
            ui_pips(u, rect(x, y, w, 16), b->workers, b->worker_slots, UI_GOOD);
            y += 28;
        }
        ui_text(u, x, y, UI_MUTED, u8"현장 작업 %d명", b->working_now);
        y += row;
        if (ui_button(u, rect(x, y, w, 38), u8"직원 배치", 1, 0, NULL))
            game_app_open(a, PANEL_ASSIGN);
        y += 48;
    }
    if (b->resident_slots) {
        ui_meter(u, rect(x, y, w, row), u8"거주", b->residents, b->resident_slots, UI_GOLD);
        y += row + 8;
    }
    if (b->state == CORE_BSTATE_CONSTRUCTING) {
        ui_meter(u, rect(x, y, w, row), u8"공사", b->build_progress, b->build_total, UI_GOLD);
        y += row + 8;
    }
    if (b->hp < b->max_hp) {
        if (ui_button(u, rect(x, y, w, 38), u8"수리", !a->session.summary.raid_id, 0, NULL)) {
            int32_t reason = 0;
            int rc = core_repair(a->session.world, b->id, &reason);
            command(a, rc, reason);
        }
        y += 48;
    }
    if (ui_button(u, rect(x, y, w, 38), u8"생산·시설·관리", 1, 0, NULL)) {
        a->play.details = 1;
        a->inspector_scroll = 0;
    }
    return y + 48;
}
void game_ui_inspector(GameApp *a) {
    Rectangle viewport = a->play.inspector;
    float x = viewport.x + 8, y = viewport.y + 58, width = viewport.width - 16;
    GameUi *u = &a->ui;
    GameSession *s = &a->session;
    CoreBuildingView *b = game_building(s, a->selected_building);
    CoreVillagerView *v = game_villager(s, a->selected_villager);
    int blocked = u->input_blocked;
    ui_box(viewport, UI_PANEL);
    if (ui_button(u, rect(viewport.x + 8, viewport.y + 8, (viewport.width - 64) / 2, 36), u8"요약", 1,
                  !a->play.details, NULL)) {
        a->play.details = 0;
        a->inspector_scroll = 0;
    }
    if (ui_button(
            u,
            rect(viewport.x + 12 + (viewport.width - 64) / 2, viewport.y + 8, (viewport.width - 64) / 2, 36),
            u8"상세", 1, a->play.details, NULL)) {
        a->play.details = 1;
        a->inspector_scroll = 0;
    }
    if (ui_button(u, rect(viewport.x + viewport.width - 44, viewport.y + 8, 36, 36), "x", 1, 0,
                  u8"선택 해제")) {
        a->build_type = -1;
        game_select(a, 0, 0);
        return;
    }
    viewport.y += 54;
    viewport.height -= 60;
    if (!blocked && CheckCollisionPointRec(GetMousePosition(), viewport)) {
        a->inspector_scroll -= (int)(GetMouseWheelMove() * 50);
        if (a->inspector_scroll < 0)
            a->inspector_scroll = 0;
    }
    y -= a->inspector_scroll;
    ui_clip_begin((int)viewport.x, (int)viewport.y, (int)viewport.width, (int)viewport.height);
    if (!a->play.details && (b || v || a->build_type >= 0)) {
        y = summary(a, b, v, x + 8, y, width - 24);
    } else if (a->build_type >= 0 && !a->demolish) {
        CoreExpansionBuildingInfo info;
        core_expansion_building_info(a->build_type, &info);
        CoreBuildingView candidate = {0};
        candidate.type = a->build_type;
        candidate.x = a->build_preview_x;
        candidate.y = a->build_preview_y;
        candidate.rotation = a->rotation;
        candidate.w = (a->rotation & 1) ? info.h : info.w;
        candidate.h = (a->rotation & 1) ? info.w : info.h;
        candidate.state = CORE_BSTATE_ACTIVE;
        candidate.worker_slots = info.workers;
        candidate.job_field = info.job_field;
        ui_text(u, x + 8, y, UI_GOLD, u8"%s · 건설 후보", info.name);
        y += 40;
        y = game_facility_details(a, &candidate, x + 8, y, width - 24);
    } else if (game_ui_merchant_details(a, x + 8, &y, width - 24)) {
    } else if (game_unit_details(a, x + 8, &y, width - 24)) {
    } else if (b) {
        ui_text(u, x + 8, y, UI_GOLD, "%s #%d", core_expansion_building_name(b->type), b->type_serial);
        y += 40;
        ui_small(u, x + 8, y, UI_TEXT, u8"체력 %d/%d · 거주 %d/%d", b->hp, b->max_hp, b->residents,
                 b->resident_slots);
        y += 30;
        y = game_ui_services_details(a, b, x + 8, y, width - 24);
        y = game_facility_details(a, b, x + 8, y, width - 24);
        {
            CoreExpansionBuildingInfo info;
            (void)core_expansion_building_info(b->type, &info);
            y = ui_paragraph(u, x + 8, y, width - 24, UI_MUTED, "%s", info.description);
            if (b->type == CORE_BLD_KEEP)
                ui_small(u, x + 8, y, UI_TEXT, u8"정면 고정 · 유지비 %d금/일", b->upkeep);
            else if (b->kind_flags & CORE_EXP_WALL)
                ui_small(u, x + 8, y, UI_TEXT, u8"주변 벽 자동 연결 · 유지비 %d금/일", b->upkeep);
            else
                ui_small(u, x + 8, y, UI_TEXT, u8"회전 %d° · 유지비 %d금/일", b->rotation * 90, b->upkeep);
            y += 32;
            if (b->type == CORE_BLD_SMELTER) {
                int mode;
                for (mode = 0; mode < 2; mode++)
                    if (ui_button(u, rect(x + 8 + mode * 150, y, 145, 34),
                                  mode ? u8"금괴 모드" : u8"철괴 모드", 1, b->mode == mode,
                                  u8"하루 한 번 변경합니다."))
                        command(a, core_expansion_set_smelter(s->world, b->id, mode), 0);
                y += 42;
            }
            if (b->type == CORE_BLD_RANCH || b->type == CORE_BLD_PASTURE) {
                static const int kinds[7] = {7, 9, 8, 10, 32, 33, 34};
                int counts[7] = {0}, total = 0;
                for (int n = 0; n < s->animal_count; n++)
                    if (s->animals[n].alive && s->animals[n].owner == b->id)
                        for (int k = 0; k < 7; k++)
                            if (s->animals[n].kind == kinds[k]) {
                                counts[k]++;
                                total++;
                            }
                ui_small(u, x + 8, y, UI_TEXT, u8"실제 가축 %d/%d", total,
                         b->type == CORE_BLD_RANCH ? 6 : 16);
                y += 28;
                for (int k = 0; k < 7; k++) {
                    CoreLivestockInfo data;
                    CoreAnimalInfo species;
                    core_expansion_livestock_info(kinds[k], b->type, &data);
                    core_expansion_animal_info(kinds[k], &species);
                    if (counts[k]) {
                        int young = 0, age = 0;
                        for (int n = 0; n < s->animal_count; n++)
                            if (s->animals[n].alive && s->animals[n].owner == b->id &&
                                s->animals[n].kind == kinds[k]) {
                                young += s->animals[n].age < data.mature_days;
                                if (s->animals[n].age > age)
                                    age = s->animals[n].age;
                            }
                        ui_small(u, x + 8, y, UI_MUTED, u8"%s 새끼%d/성체%d · %d/%d일", species.name, young,
                                 counts[k] - young, age, data.life_days);
                        y += 23;
                        ui_small(u, x + 8, y, UI_MUTED, u8"번식 %.2f/%d일 · 다음%d마리%s",
                                 b->breeding_progress[data.slot] / 1000.0, data.period_days, data.babies,
                                 data.allowed ? "" : u8" (기존 보유분만 유지)");
                        y += 23;
                    }
                }
                ui_small(u, x + 8, y, UI_MUTED, u8"지급 사료 %.3f · 실제 효율 %.2f", b->feed_milli / 1000.0,
                         b->labor_milli / 1000.0);
                y += 28;
                int button = 0;
                for (int k = 0; k < 7; k++) {
                    CoreLivestockInfo data;
                    CoreAnimalInfo species;
                    core_expansion_livestock_info(kinds[k], b->type, &data);
                    if (!data.allowed)
                        continue;
                    core_expansion_animal_info(kinds[k], &species);
                    char label[80];
                    snprintf(label, sizeof(label), u8"%s %d금", species.name, data.price);
                    if (ui_button(
                            u, rect(x + 8 + button % 2 * 150, y + button / 2 * 40, 145, 34), label,
                            s->summary.resources[CORE_RES_GOLD] >= data.price &&
                                total < (b->type == CORE_BLD_RANCH ? 6 : 16),
                            0,
                            u8"새끼를 구매합니다. 사료를 먼저 지불하며 종별 성숙/번식/노화 규칙을 따릅니다."))
                        command(a, core_expansion_buy_animal(s->world, b->id, kinds[k]), 0);
                    button++;
                }
                y += ((button + 1) / 2) * 40 + 8;
            }
        }
        if (b->state == CORE_BSTATE_CONSTRUCTING) {
            ui_bar(rect(x + 8, y, width - 24, 12), b->build_progress / (float)b->build_total, UI_GOLD);
            y += 30;
        }
        if (b->worker_slots) {
            if (ui_button(u, rect(x + 8, y, width - 24, 36),
                          b->auto_assign ? u8"자동 배치: 켜짐" : u8"자동 배치: 꺼짐", 1, 0, NULL))
                command(a, core_set_auto_assign(s->world, b->id, !b->auto_assign), 0);
            y += 44;
            if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"일꾼 직접 배치", 1, 0, NULL))
                game_app_open(a, PANEL_ASSIGN);
            y += 44;
        }
        if (b->hp < b->max_hp) {
            int32_t reason = 0;
            if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"수리", !s->summary.raid_id, 0,
                          u8"수리 비용은 필요한 자재에 비례합니다.")) {
                int rc = core_repair(s->world, b->id, &reason);
                command(a, rc, reason);
            }
            y += 44;
        }
        if (b->type != CORE_BLD_KEEP &&
            ui_button(u, rect(x + 8, y, width - 24, 36), u8"철거 (비용 절반 환불)", 1, 0, NULL))
            command(a, core_demolish(s->world, b->id), 0);
    } else if (v) {
        if (a->profile_home) {
            if (ui_button(u, rect(x + 8, y, width - 24, 32), u8"거주 건물로 돌아가기", 1, 0, NULL)) {
                int home = a->profile_home;
                a->profile_home = 0;
                game_select(a, 1, home);
            }
            y += 42;
        }
        y = game_person_details(a, v, x + 8, y, width - 24);
        if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"일터 직접 선택", 1, 0, NULL))
            game_app_open(a, PANEL_ASSIGN);
        y += 44;
        if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"일터에서 빼기", v->workplace_id != 0, 0, NULL))
            command(a, core_unassign_worker(s->world, v->id), 0);
        y += 44;
        if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"자동 배치에 맡기기", 1, 0, NULL))
            command(a, core_release_worker(s->world, v->id), 0);
        y += 44;
        CoreExileView check;
        core_expansion_can_expel(s->world, v->id, &check);
        const char *why = check.reason == CORE_EXILE_FLOOR8
                              ? u8"영구 주민은 떠날 예정인 인원을 제외해도 8명 이상이어야 합니다."
                          : check.reason == CORE_EXILE_NO_PATH ? u8"지도 경계까지 걸어갈 경로가 없습니다."
                          : check.reason ? u8"이미 떠나는 주민이거나 추방할 수 없습니다."
                                         : u8"일터와 주거를 해제하고 실제로 영지를 떠납니다.";
        if (CheckCollisionPointRec(GetMousePosition(), rect(x + 8, y, width - 24, 36)))
            snprintf(u->tooltip, sizeof(u->tooltip), "%s", why);
        if (ui_color_button(u, rect(x + 8, y, width - 24, 36), u8"추방", !check.reason, 0, UI_BAD)) {
            a->confirm_action = 5;
            a->confirm_entity = v->id;
            snprintf(
                a->confirm_text, sizeof(a->confirm_text),
                u8"%s 주민을 추방하시겠습니까? 승인 후 일터와 주거가 해제되며 영지 경계까지 걸어서 떠납니다.",
                v->name);
            game_app_open(a, PANEL_CONFIRM);
        }
        DrawRectangleLinesEx(rect(x + 8, y, width - 24, 36), 1, UI_BAD);
    } else {
        ui_text(u, x + 8, y, UI_GOLD, u8"성채 안내");
        y += 40;
        if (a->tutorial.active && !a->tutorial.view.finished)
            ui_wrap(u, rect(x + 8, y, width - 24, 220), UI_TEXT,
                    u8"튜토리얼 중입니다. 왼쪽 아래 안내를 따라 하세요. 할 일이 있는 단추와 지도 자리는 "
                    u8"금색 테두리로 깜빡입니다.\n\n아래 처음 목표는 튜토리얼과 함께 채워집니다.");
        else
            y = ui_paragraph(
                u, x + 8, y, width - 24, UI_TEXT, "%s",
                u8"벌목지·채집장·텃밭으로 시작하고 막사와 우물을 마련하세요. 원목과 가공 목재는 "
                u8"다릅니다.\n\n촌락부터 제재소·경작지·저장고를 도로로 연결해 확장하세요. 주민이 일터에 "
                u8"도착해야 생산합니다.");
        ui_text(u, x + 8, y, UI_GOLD, u8"처음 목표");
        y += 38;
        {
            int i;
            for (i = 0; i < CORE_TUTORIAL_COUNT; i++) {
                ui_small(u, x + 8, y, s->summary.tutorial_done & (1 << i) ? UI_GOOD : UI_MUTED, "[%s] %s",
                         s->summary.tutorial_done & (1 << i) ? u8"완료" : " ", core_expansion_goal_name(i));
                y += 32;
            }
        }
    }
    int max_scroll = (int)fmaxf(0, y + a->inspector_scroll - viewport.y - viewport.height + 24);
    if (a->inspector_scroll > max_scroll)
        a->inspector_scroll = max_scroll;
    ui_clip_end();
    ui_scrollbar(u, viewport, &a->inspector_scroll, max_scroll);
    u->input_blocked = blocked;
}
