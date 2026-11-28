/* panels.c — 제목·설정·저장·연구·거래·주민 관리 화면을 C로 구성합니다. */
#include "app.h"
#include "format.h"
#include "platform.h"
#include "render/gpu_bridge.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Rectangle rect(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; }
static void command(GameApp *a, int rc, int reason) { game_app_result(a, rc, reason, 0); }
static void notices(GameApp *a) {
    float bottom = (a->play.build_open ? a->play.drawer.y : a->play.dock.y) - 12;
    float y = bottom;
    int shown = 0;
    a->notice_top = a->notice_bottom = (int)bottom;
    for (int i = a->notice_count - 1; i >= 0 && shown < (a->message[0] ? 2 : 3); i--) {
        GameNotice *n = &a->notices[i];
        if (n->age > 16)
            continue;
        float height = 44;
        y -= height;
        if (y < a->play.top.height + 12)
            break;
        Rectangle area = rect(12, y, 390, height);
        if (a->toast_area_count < 8)
            a->toast_areas[a->toast_area_count++] = area;
        ui_box(area, Fade(UI_PANEL, n->age > 13 ? (16 - n->age) / 3 : .94f));
        ui_wrap(&a->ui, rect(22, y + 5, 370, 34), UI_TEXT, n->text);
        if (CheckCollisionPointRec(GetMousePosition(), area)) {
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", n->text);
            if (a->panel == PANEL_NONE && !a->raid_alert_id && n->has_position &&
                IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
                a->camera.target = (Vector2){(n->x + .5f) * 16, (n->y + .5f) * 16};
        }
        y -= 6;
        shown++;
        a->notice_top = (int)y;
    }
}
static int row_button(GameApp *a, Rectangle box, float *y, const char *label, int enabled) {
    int pressed = ui_button(&a->ui, rect(box.x + 32, *y, box.width - 64, 42), label, enabled, 0, NULL);
    *y += 52;
    return pressed;
}
static Rectangle modal(GameApp *a, const char *title, float wanted_width, float wanted_height) {
    float w = fminf(wanted_width, GetScreenWidth() - 40.0f),
          h = fminf(wanted_height, GetScreenHeight() - 40.0f);
    Rectangle box = rect((GetScreenWidth() - w) / 2, (GetScreenHeight() - h) / 2, w, h);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 9, 16, 185});
    ui_box(box, UI_PANEL);
    ui_text(&a->ui, box.x + 28, box.y + 20, UI_GOLD, "%s", title);
    if (a->panel != PANEL_TITLE &&
        ui_button(&a->ui, rect(box.x + box.width - 100, box.y + 12, 80, 38), u8"닫기", 1, 0, NULL))
        game_app_close(a);
    return box;
}
static void leave(GameApp *a, int action) {
    int rc = game_app_save(a, 0);
    if (rc < 0 && a->in_game && a->session.summary.outcome != CORE_OUTCOME_LOST && !a->automated) {
        a->confirm_action = action;
        (void)snprintf(a->confirm_text, sizeof(a->confirm_text),
                       u8"자동 저장을 할 수 없습니다. %s\n저장되지 않은 진행을 남기고 %s?",
                       fmt_result_message(rc), action == 1 ? u8"제목으로 돌아갈까요" : u8"종료할까요");
        game_app_open(a, PANEL_CONFIRM);
        return;
    }
    if (action == 1) {
        a->in_game = 0;
        a->panel = PANEL_TITLE;
        a->speed = 0;
    } else
        a->quit = 1;
}
static void pause_menu(GameApp *a) {
    Rectangle b = modal(a, u8"일시정지", 620, 620);
    float y = b.y + 82;
    if (row_button(a, b, &y, u8"계속하기", 1))
        game_app_close(a);
    if (a->test_tools.active && row_button(a, b, &y, u8"창작 도구 (F10)", 1))
        game_test_tools_open(a);
    if (row_button(a, b, &y, u8"저장하기", !a->session.summary.raid_id))
        game_app_open(a, PANEL_SAVE);
    if (row_button(a, b, &y, u8"불러오기", 1))
        game_app_open(a, PANEL_LOAD);
    if (row_button(a, b, &y, u8"설정", 1))
        game_app_open(a, PANEL_SETTINGS);
    if (row_button(a, b, &y, u8"도움말", 1))
        game_app_open(a, PANEL_HELP);
    if (row_button(a, b, &y, u8"제목 화면", 1))
        leave(a, 1);
    if (row_button(a, b, &y, u8"게임 종료", 1))
        leave(a, 2);
}
static void slots(GameApp *a, int saving) {
    Rectangle b = modal(a, saving ? u8"저장하기" : u8"불러오기", 1000, 610);
    float y = b.y + 102;
    int slot;
    for (slot = saving ? 1 : 0; slot <= 3; slot++) {
        char path[GAME_PATH_BYTES], summary[512], label[600];
        CoreSaveInfoView info;
        int ok, backup = 0;
        game_app_slot_path(a, slot, 0, path);
        ok = core_peek_save(path, a->session.defs, &info) == CORE_OK;
        if (ok)
            (void)snprintf(summary, sizeof(summary), u8"%s · %d년 %s · %d일 %02d:%02d · %s · %d명",
                           info.castle_name, info.year, fmt_season_name(info.season), info.day,
                           info.minute_of_day / 60, info.minute_of_day % 60,
                           core_expansion_rank_name(info.rank), info.population);
        else {
            (void)snprintf(summary, sizeof(summary), "%s",
                           info.result == CORE_ERR_FILE_OPEN ? u8"빈 슬롯" : fmt_result_message(info.result));
            game_app_slot_path(a, slot, 1, path);
            backup = core_peek_save(path, a->session.defs, &info) == CORE_OK;
        }
        (void)snprintf(label, sizeof(label), u8"%s%d · %s%s", slot ? u8"슬롯 " : u8"자동 저장 ", slot,
                       summary, backup ? u8" (예비 파일 있음)" : "");
        if (ui_button(&a->ui, rect(b.x + 28, y, b.width - 56, 80), "", saving || ok || backup, 0, NULL)) {
            if (saving) {
                game_app_slot_path(a, slot, 0, path);
                if (platform_file_exists(path)) {
                    a->confirm_action = 4;
                    a->backup_slot = slot;
                    (void)snprintf(a->confirm_text, sizeof(a->confirm_text),
                                   u8"슬롯 %d의 이전 저장을 덮어쓸까요? 이전 파일은 .bak으로 남습니다.",
                                   slot);
                    game_app_open(a, PANEL_CONFIRM);
                } else
                    (void)game_app_save(a, slot);
            } else
                (void)game_app_load(a, slot, !ok && backup);
        }
        ui_text(&a->ui, b.x + 44, y + 10, UI_TEXT, slot ? u8"슬롯 %d" : u8"자동 저장", slot);
        ui_clip_begin((int)b.x + 170, (int)y, (int)b.width - 210, 80);
        ui_text(&a->ui, b.x + 176, y + 10, UI_TEXT, "%s", ok ? info.castle_name : summary);
        if (ok)
            ui_text(&a->ui, b.x + 176, y + 44, UI_MUTED, u8"%d일 · %s · 주민 %d명", info.day,
                    core_expansion_rank_name(info.rank), info.population);
        else if (backup)
            ui_text(&a->ui, b.x + 176, y + 44, UI_GOLD, u8"예비 저장으로 복구할 수 있어요");
        ui_clip_end();
        if (CheckCollisionPointRec(GetMousePosition(), rect(b.x + 28, y, b.width - 56, 80)))
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", label);
        y += 96;
    }
    ui_small(&a->ui, b.x + 28, b.y + b.height - 50, UI_MUTED,
             u8"매일 자동 저장 · 손상된 파일은 예비 저장으로 복구할 수 있어요.");
}
static void settings(GameApp *a) {
    Rectangle b = modal(a, u8"설정", 760, 650);
    GameUi *u = &a->ui;
    float x = b.x + 28, y = b.y + 76, width = b.width - 56, row = fmaxf(48, ui_font_size(u) + 16);
    static const char *const tabs[3] = {u8"화면", u8"조작·정보", u8"음량"};
    for (int i = 0; i < 3; i++)
        if (ui_button(u, rect(x + i * width / 3, y, width / 3 - 6, row), tabs[i], 1,
                      a->play.settings_tab == i, NULL)) {
            a->play.settings_tab = i;
            a->scroll = 0;
        }
    y += row + 20;
    Rectangle view = rect(x, y, width, b.y + b.height - y - 24);
    float content = a->play.settings_tab == 0   ? row * 6 + 60
                    : a->play.settings_tab == 1 ? row * 5 + 44
                                                : row * 4 + 56;
    int maximum = (int)fmaxf(0, content - view.height);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), view))
        a->scroll -= (int)(GetMouseWheelMove() * row);
    a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
    y -= a->scroll;
    ui_clip_begin((int)view.x, (int)view.y, (int)view.width, (int)view.height);
    if (a->play.settings_tab == 0) {
        ui_text(u, x, y, UI_TEXT, u8"글자 크기");
        if (ui_button(u, rect(x + width - 230, y - 6, 110, row - 8), u8"기본", 1, a->settings.ui_scale == 1,
                      NULL))
            a->settings.ui_scale = 1;
        if (ui_button(u, rect(x + width - 114, y - 6, 110, row - 8), u8"크게", 1, a->settings.ui_scale == 2,
                      NULL))
            a->settings.ui_scale = 2;
        y += row;
        int fullscreen = a->settings.fullscreen;
        ui_checkbox(u, rect(x, y, width, row - 8), u8"전체 화면", &fullscreen, NULL);
        if (fullscreen != a->settings.fullscreen) {
            ToggleFullscreen();
            a->settings.fullscreen = IsWindowFullscreen();
        }
        y += row;
        ui_checkbox(u, rect(x, y, width, row - 8), u8"종이결 약하게", &a->settings.quiet_paper, NULL);
        y += row;
        ui_checkbox(u, rect(x, y, width, row - 8), u8"테두리 대비 높이기", &a->settings.high_contrast, NULL);
        y += row;
        ui_checkbox(u, rect(x, y, width, row - 8), u8"화면 움직임 줄이기", &a->settings.reduced_motion, NULL);
        y += row;
        ui_checkbox(u, rect(x, y, width, row - 8), u8"풍경 효과 낮게", &a->settings.low_effects, NULL);
    } else if (a->play.settings_tab == 1) {
        ui_checkbox(u, rect(x, y, width, row - 8), u8"가장자리에서 지도 이동", &a->settings.edge_scroll,
                    NULL);
        y += row;
        ui_checkbox(u, rect(x, y, width, row - 8), u8"상단 큰 수량 줄여 쓰기", &a->settings.compact_numbers,
                    u8"비용·거래·승급 조건은 항상 정확한 수량입니다.");
        y += row + 8;
        ui_text(u, x, y, UI_TEXT, u8"지도 상태 표시");
        y += row;
        static const char *const modes[3] = {u8"위험 위주", u8"선택 대상", u8"전체"};
        for (int i = 0; i < 3; i++)
            if (ui_button(u, rect(x + i * width / 3, y, width / 3 - 6, row - 8), modes[i], 1,
                          a->settings.status_mode == i, NULL))
                a->settings.status_mode = i;
        y += row + 12;
        ui_wrap(u, rect(x, y, width, row * 2), UI_MUTED,
                u8"자원 고정은 게임 상단의 '자원'에서 바꿉니다. Tab으로 이동하고 Enter로 선택합니다.");
    } else {
        ui_text(u, x, y, UI_TEXT, u8"전체 음량 %d%%", (int)(a->settings.master_volume * 100));
        y += row;
        ui_slider(u, rect(x, y, width - 8, row - 8), &a->settings.master_volume);
        y += row + 16;
        ui_text(u, x, y, UI_TEXT, u8"효과음 %d%%", (int)(a->settings.sfx_volume * 100));
        y += row;
        ui_slider(u, rect(x, y, width - 8, row - 8), &a->settings.sfx_volume);
    }
    ui_clip_end();
    ui_scrollbar(u, view, &a->scroll, maximum);
    if (a->assets.audio_ready)
        SetMasterVolume(a->settings.master_volume);
}
static void research(GameApp *a) {
    Rectangle b = modal(a, u8"연구", 1050, 760);
    GameUi *u = &a->ui;
    float width = b.width - 48, x = b.x + 24, y = b.y + 72;
    for (int branch = 0; branch < CORE_BRANCH_COUNT; branch++)
        if (ui_button(u, rect(x + branch * width / 3, y, width / 3 - 6, 40), fmt_branch_name(branch), 1,
                      a->play.research_branch == branch, NULL)) {
            a->play.research_branch = branch;
            a->scroll = 0;
        }
    y += 54;
    Rectangle list = rect(x, y, width, b.y + b.height - y - 24);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * 72);
    if (a->scroll < 0)
        a->scroll = 0;
    float at = y - a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    for (int i = 0; i < CORE_MAX_RESEARCH; i++) {
        CoreResearchView r;
        if (core_get_research(a->session.world, i, &r) != CORE_OK)
            break;
        if (r.branch != a->play.research_branch)
            continue;
        const char *effect = core_expansion_research_effect(i);
        float title_h = ui_wrap_height(u, width - 188, core_expansion_research_name(i));
        float effect_h = ui_wrap_height(u, width - 28, effect);
        float height = title_h + effect_h + 132;
        if (at + height >= list.y && at < list.y + list.height) {
            ui_box(rect(x, at, width - 8, height - 10), UI_BG);
            ui_wrap(u, rect(x + 12, at + 10, width - 188, title_h + 4), UI_TEXT,
                    core_expansion_research_name(i));
            const char *state = r.state == CORE_RSTATE_DONE        ? u8"완료"
                                : r.state == CORE_RSTATE_ACTIVE    ? u8"연구 중"
                                : r.state == CORE_RSTATE_AVAILABLE ? u8"시작"
                                                                   : u8"잠김";
            char tip[256];
            snprintf(tip, sizeof(tip), u8"%s 필요%s%s", core_expansion_rank_name(r.required_rank),
                     r.requires >= 0 ? u8" · 선행 연구: " : "",
                     r.requires >= 0 ? core_expansion_research_name(r.requires) : "");
            if (ui_button(u, rect(x + width - 162, at + 8, 142, 40), state, r.state == CORE_RSTATE_AVAILABLE,
                          r.state == CORE_RSTATE_ACTIVE, tip)) {
                int32_t reason = 0;
                int rc = core_start_research(a->session.world, i, &reason);
                command(a, rc, reason);
            }
            float yy = at + title_h + 24;
            ui_wrap(u, rect(x + 12, yy, width - 28, effect_h + 4), UI_TEXT, effect);
            yy += effect_h + 12;
            ui_item(u, a->assets.resources[CORE_RES_GOLD], rect(x + 12, yy, 190, 38), u8"금화", r.cost_gold,
                    UI_TEXT);
            ui_item(u, a->assets.resources[CORE_RES_MANA], rect(x + 230, yy, 200, 38), u8"마정석",
                    r.cost_mana, UI_TEXT);
            yy += 44;
            if (r.state == CORE_RSTATE_ACTIVE || r.state == CORE_RSTATE_DONE)
                ui_meter(u, rect(x + 12, yy, width - 36, 40), u8"진행",
                         r.state == CORE_RSTATE_DONE ? r.points : r.progress, r.points, UI_GOOD);
            else
                ui_wrap(u, rect(x + 12, yy, width - 36, 36), UI_MUTED, tip);
        }
        at += height;
    }
    int maximum = (int)fmaxf(0, at + a->scroll - list.y - list.height);
    if (a->scroll > maximum)
        a->scroll = maximum;
    ui_clip_end();
    ui_scrollbar(u, list, &a->scroll, maximum);
}
static void rank_panel(GameApp *a) {
    Rectangle b = modal(a, u8"영지 · 승급과 세금", 940, 740);
    CoreExpansionRankView r;
    CoreSummaryView *s = &a->session.summary;
    GameUi *u = &a->ui;
    if (core_expansion_rank(a->session.world, &r) != CORE_OK)
        return;
    float x = b.x + 28, width = b.width - 56, y = b.y + 76, line = ui_font_size(u) + 16;
    ui_text(u, x, y, UI_TEXT, "%s", core_expansion_rank_name(s->rank));
    ui_pips(u, rect(x + width - 232, y + 6, 224, 18), s->rank + 1, 6, UI_GOLD);
    y += line;
    Rectangle list = rect(x, y, width, b.y + b.height - y - line * 2 - 38);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * line);
    if (a->scroll < 0)
        a->scroll = 0;
    float at = y - a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    if (s->promotion_state) {
        ui_meter(u, rect(x + 8, at, width - 16, line), u8"승급 공사", 144 - s->promotion_remaining, 144,
                 UI_GOLD);
        at += line + 8;
        ui_text(u, x + 8, at, UI_MUTED, u8"남은 시간 %.1f시간", s->promotion_remaining / 6.0);
        at += line;
    }
    if (s->rank < 5) {
        ui_text(u, x + 8, at, UI_TEXT, u8"다음 · %s", r.name);
        at += line;
        CoreRankRequirementView rows[18];
        int count = core_expansion_rank_requirements(a->session.world, rows, 18);
        for (int i = 0; i < count; i++) {
            CoreRankRequirementView *row = &rows[i];
            float label_h = ui_wrap_height(u, width - 230, row->label);
            float height = fmaxf(line, label_h + 16);
            if (at + height >= list.y && at < list.y + list.height) {
                if (ui_button(u, rect(x, at, width - 8, height - 6), "", row->type_count != 0, row->satisfied,
                              row->type_count ? u8"필요한 시설 보기" : NULL)) {
                    if (row->building_id) {
                        CoreBuildingView *target = game_building(&a->session, row->building_id);
                        if (target) {
                            game_select(a, 1, target->id);
                            a->camera.target = (Vector2){(target->x + target->w * .5f) * 16,
                                                         (target->y + target->h * .5f) * 16};
                        }
                    } else {
                        a->build_type = row->types[0];
                        a->category = a->session.building_defs[a->build_type].category;
                        a->play.build_open = 1;
                        a->build_scroll = 0;
                    }
                    game_app_close(a);
                    return;
                }
                ui_text(u, x + 10, at + 8, row->satisfied ? UI_GOOD : UI_BAD, row->satisfied ? "+" : "!");
                ui_wrap(u, rect(x + 40, at + 8, width - 230, label_h + 4), UI_TEXT, row->label);
                if (row->required > 0)
                    ui_text(u, x + width - 184, at + 8, row->satisfied ? UI_GOOD : UI_BAD, "%d / %d",
                            row->current, row->required);
                else
                    ui_text(u, x + width - 184, at + 8, UI_MUTED, u8"해당 없음");
            }
            at += height;
        }
        if (ui_button(u, rect(x, at + 10, width - 8, line), u8"승급하기", r.ready, 1,
                      r.ready ? NULL : u8"부족한 조건을 먼저 채우세요.")) {
            int32_t reason = 0;
            int rc = core_rank_up(a->session.world, &reason);
            command(a, rc, reason);
        }
        at += line + 24;
    } else {
        float height =
            ui_wrap_height(u, width - 24, u8"왕성입니다. 모든 건물을 사용하며 계속 다스릴 수 있습니다.");
        ui_wrap(u, rect(x + 8, at, width - 24, height + 4), UI_GOOD,
                u8"왕성입니다. 모든 건물을 사용하며 계속 다스릴 수 있습니다.");
        at += height + 24;
    }
    int maximum = (int)fmaxf(0, at + a->scroll - list.y - list.height);
    if (a->scroll > maximum)
        a->scroll = maximum;
    ui_clip_end();
    ui_scrollbar(u, list, &a->scroll, maximum);
    y = b.y + b.height - line * 2 - 24;
    ui_text(u, x, y, UI_TEXT, u8"세금 · 정착 주민 한 명당 / 일");
    y += line;
    for (int tax = 1; tax <= 4; tax++)
        if (ui_button(u, rect(x + (tax - 1) * width / 4, y, width / 4 - 6, line - 6),
                      TextFormat(u8"%d금", tax), 1, s->tax == tax,
                      u8"하루 한 번 변경하며 다음 정산에 반영합니다. 계약 일꾼은 제외합니다."))
            command(a, core_expansion_set_tax(a->session.world, tax), 0);
}
static void market(GameApp *a, int contracts) {
    Rectangle b = modal(a, contracts ? u8"계약 주민 · 12일 선불 고용" : u8"거래 · 개별 자원 거래", 1080, 760);
    GameSession *s = &a->session;
    float y;
    int i;
    if (contracts) {
        GameUi *u = &a->ui;
        static const char *const fields[] = {u8"농업", u8"임업", u8"광업", u8"축산", u8"어업", u8"수렵",
                                             u8"가공", u8"경비", u8"의료", u8"교역", u8"학술", u8"마법"};
        static const char *const abilities[] = {u8"힘", u8"민첩", u8"체력", u8"손재주", u8"지능"};
        CoreCandidateView candidates[15];
        int32_t count = 0;
        core_expansion_copy_candidates(s->world, candidates, 15, &count);
        float x = b.x + 24, width = b.width - 48, line = ui_font_size(u) + 12;
        y = ui_paragraph(u, x, b.y + 76, width, UI_MUTED,
                         u8"12일 선불 · 이동 시간 포함 · 추가 임금과 세금 없음");
        Rectangle list = rect(x, y + 6, width, b.y + b.height - y - 30);
        float row = 3 * line + 86;
        int maximum = (int)fmaxf(0, count * row - list.height);
        if (!u->input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
            a->scroll -= (int)(GetMouseWheelMove() * 72);
        a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
        y = list.y - a->scroll;
        ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
        if (!count)
            ui_wrap(u, rect(x + 8, y + 12, width - 16, 160), UI_TEXT,
                    u8"직원이 있는 가판대·시장·교역소에서 계약 일꾼을 고용할 수 있어요. 후보는 1·4·7…일에 "
                    u8"바뀝니다.");
        for (i = 0; i < count; i++, y += row) {
            CoreCandidateView *c = &candidates[i];
            if (y + row < list.y || y > list.y + list.height)
                continue;
            ui_box(rect(x, y, width - 8, row - 12), UI_BG);
            game_portrait(a, c->appearance, rect(x + 8, y + 8, 64, 64));
            ui_text(u, x + 86, y + 10, UI_TEXT, "%s", c->name);
            ui_text(u, x + 86, y + 12 + line, UI_MUTED, u8"%s · %d세", fields[c->field], c->age);
            char label[96];
            snprintf(label, sizeof(label), c->hired ? u8"고용 완료" : u8"고용 %d금", c->fee);
            if (ui_button(
                    u, rect(x + width - 200, y + 14, 180, line), label,
                    !c->hired && s->summary.resources[CORE_RES_GOLD] >= c->fee, c->hired,
                    u8"후보는 1·4·7…일 갱신. 가판대 1명·시장 3명·교역소 8명 상한이며 합산하지 않습니다.")) {
                int32_t id = 0;
                command(a, core_expansion_hire(s->world, c->person_id, &id), 0);
            }
            float cell = (width - 28) / 5, stat_y = y + line + 80;
            for (int stat = 0; stat < 5; stat++) {
                float xx = x + 12 + stat * cell;
                ui_text(u, xx, stat_y, UI_TEXT, u8"%s %d", abilities[stat], c->stats[stat]);
                ui_pips(u, rect(xx, stat_y + line, cell - 8, 8), c->stats[stat], 10,
                        game_stat_color(c->stats[stat]));
            }
            ui_text(u, x + 12, y + row - line - 10, UI_MUTED, u8"주 분야 근무 %.1f일",
                    c->skills[c->field] / 540.0);
        }
        ui_clip_end();
        ui_scrollbar(u, list, &a->scroll, maximum);
    } else {
        GameUi *u = &a->ui;
        CoreMarketView m;
        core_get_market(s->world, &m);
        float x = b.x + 24, width = b.width - 48;
        if (!m.open) {
            ui_wrap(u, rect(x, b.y + 86, width, 120), UI_TEXT,
                    u8"거래 시설과 직원이 필요해요. 가판대·시장·교역소를 짓고 일꾼을 배치하세요.");
            if (ui_button(u, rect(x, b.y + 242, width, 44), u8"거래 시설 건설", 1, 0, NULL)) {
                game_app_close(a);
                a->play.build_open = 1;
                a->play.family = 3;
                a->category = 3;
            }
            return;
        }
        int chosen = a->play.market_resource;
        if (chosen <= 0 || chosen >= CORE_RES_COUNT || !core_expansion_tradable(s->world, chosen)) {
            for (int resource = 1; resource < CORE_RES_COUNT; resource++)
                if (core_expansion_tradable(s->world, resource)) {
                    chosen = a->play.market_resource = resource;
                    break;
                }
        }
        float left = fminf(240, width * .31f);
        Rectangle list = rect(x, b.y + 80, left, b.height - 108);
        int goods = 0;
        for (int resource = 1; resource < CORE_RES_COUNT; resource++)
            goods += core_expansion_tradable(s->world, resource);
        float row = fmaxf(46, ui_font_size(u) + 14);
        int maximum = (int)fmaxf(0, goods * row - list.height);
        if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
            a->scroll -= (int)(GetMouseWheelMove() * row);
        a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
        float yy = list.y - a->scroll;
        ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
        for (int display = 1; display < CORE_RES_COUNT; display++) {
            int resource = core_expansion_display_resource(display);
            if (!core_expansion_tradable(s->world, resource))
                continue;
            if (yy + row >= list.y && yy < list.y + list.height) {
                if (ui_button(u, rect(x, yy, left - 8, row - 6), "", 1, resource == chosen,
                              fmt_resource_name(resource)))
                    a->play.market_resource = resource;
                Texture2D t = a->assets.resources[resource];
                DrawTexturePro(t, rect(0, 0, (float)t.width, (float)t.height), rect(x + 6, yy + 4, 32, 32),
                               (Vector2){0, 0}, 0, WHITE);
                ui_text(u, x + 46, yy + 8, UI_TEXT, "%s", fmt_resource_name(resource));
            }
            yy += row;
        }
        ui_clip_end();
        ui_scrollbar(u, list, &a->scroll, maximum);
        x += left + 12;
        width -= left + 12;
        Rectangle order = rect(x, b.y + 80, width, b.height - 108);
        if (!u->input_blocked && CheckCollisionPointRec(GetMousePosition(), order))
            a->play.market_scroll -= (int)(GetMouseWheelMove() * row);
        if (a->play.market_scroll < 0)
            a->play.market_scroll = 0;
        y = order.y - a->play.market_scroll;
        ui_clip_begin((int)order.x, (int)order.y, (int)order.width, (int)order.height);
        y = ui_paragraph(u, x, y, width, UI_TEXT, "%s", fmt_resource_name(chosen));
        y = ui_paragraph(u, x, y, width, UI_MUTED, u8"보유 %d · 시장 재고 %d", s->summary.resources[chosen],
                         core_expansion_market_stock(s->world, chosen));
        for (int sell = 0; sell < 2; sell++)
            if (ui_button(u, rect(x + sell * width / 2, y, width / 2 - 6, row - 6),
                          sell ? u8"팔기" : u8"사기", 1, a->play.trade_sell == sell, NULL))
                a->play.trade_sell = sell;
        y += row + 12;
        ui_text(u, x, y, UI_TEXT, u8"수량");
        ui_textbox(u, rect(x + 88, y - 4, width - 88, row - 4), 420, a->play.trade_quantity,
                   sizeof(a->play.trade_quantity), 1);
        char *end;
        long quantity = strtol(a->play.trade_quantity, &end, 10);
        int valid = *a->play.trade_quantity && !*end && quantity > 0 && quantity <= 1000000000;
        CoreTradeQuote q = {0};
        if (valid)
            core_expansion_quote(s->world, chosen, a->play.trade_sell ? -(int)quantity : (int)quantity, &q);
        y += row + 12;
        if (valid) {
            ui_item(u, a->assets.resources[CORE_RES_GOLD], rect(x, y, width, row),
                    a->play.trade_sell ? u8"받을 금화" : u8"지불 금화", q.total_gold, UI_TEXT);
            y += row;
            y = ui_paragraph(u, x, y, width, UI_MUTED, u8"오늘 더 거래할 수량 %d", q.remaining) + 12;
            if (ui_button(u, rect(x, y, width, row), a->play.trade_sell ? u8"팔기 확정" : u8"사기 확정",
                          !q.reason, 1,
                          u8"현재 시세와 반올림 잔액을 포함한 코어의 실제 견적입니다. 적용할 때 다시 "
                          u8"검사합니다.")) {
                int32_t reason = 0, gold = 0;
                int rc = core_trade(s->world, chosen, a->play.trade_sell ? -(int)quantity : (int)quantity,
                                    &gold, &reason);
                command(a, rc, reason);
            }
            y += row + 12;
            y = ui_paragraph(u, x, y, width, q.reason ? UI_BAD : UI_MUTED, "%s",
                             q.reason ? fmt_deny_reason(q.reason) : u8"주문 전에 실제 총액을 확인하세요.");
        } else
            y = ui_paragraph(u, x, y, width, UI_BAD, u8"1~1,000,000,000 사이의 정수를 입력하세요.");
        ui_clip_end();
        int order_maximum = (int)fmaxf(0, y + a->play.market_scroll - order.y - order.height);
        ui_scrollbar(u, order, &a->play.market_scroll, order_maximum);
    }
}

static const GameSession *roster_session;
static int roster_column, roster_reverse;
static int villager_compare(const void *left, const void *right) {
    const CoreVillagerView *a = &roster_session->villagers[*(const int *)left];
    const CoreVillagerView *b = &roster_session->villagers[*(const int *)right];
    int result;
    if (roster_column == 0)
        result = (a->personal_id > b->personal_id) - (a->personal_id < b->personal_id);
    else if (roster_column == 1)
        result = strcmp(a->name, b->name);
    else if (roster_column == 2)
        result = (a->job > b->job) - (a->job < b->job);
    else
        result = (a->happiness > b->happiness) - (a->happiness < b->happiness);
    if (!result)
        result = (a->id > b->id) - (a->id < b->id);
    return roster_reverse ? -result : result;
}
static void villagers(GameApp *a) {
    Rectangle b = modal(a, u8"주민", 1120, 760);
    GameSession *s = &a->session;
    GameUi *u = &a->ui;
    float x = b.x + 24, width = b.width - 48, y = b.y + 74, row = fmaxf(82, ui_font_size(u) * 2 + 30);
    CoreImmigrationView imm;
    core_expansion_immigration(s->world, &imm);
    char immigration[512];
    snprintf(immigration, sizeof(immigration),
             u8"정착 주민 %d · 다음 검사 %d일 06시\n행복 %d/%d · 빈집 %d · 급수 %d/%d · 식량 %.1f/%.1f\n특별 "
             u8"이주 %d/2회 · 최근 도착 %d일 · 부족 조건: %s%s%s%s%s%s%s",
             imm.permanent, imm.next_day, imm.happiness, imm.required_happiness, imm.vacant, imm.water_served,
             imm.permanent, imm.food_available / 1000.0, imm.food_needed / 1000.0, imm.special_waves,
             imm.last_day, imm.reasons & 1 ? u8"대기 기간 " : "", imm.reasons & 2 ? u8"집 " : "",
             imm.reasons & 4 ? u8"우물 " : "", imm.reasons & 8 ? u8"도로 " : "",
             imm.reasons & 16 ? u8"식량 " : "", imm.reasons & 32 ? u8"재난 " : "",
             imm.reasons & 64 ? u8"행복 " : "");
    float label_width = a->settings.ui_scale == 2 ? 196.0f : 136.0f;
    ui_text(u, x, y + 6, UI_TEXT, u8"이름 찾기");
    ui_textbox(u, rect(x + label_width, y, width - label_width - 180, 40), 410, a->play.search,
               sizeof(a->play.search), 0);
    if (ui_button(u, rect(x + width - 164, y, 164, 40), a->play.immigration_open ? u8"목록" : u8"이주", 1,
                  a->play.immigration_open, immigration)) {
        a->play.immigration_open = !a->play.immigration_open;
        a->scroll = 0;
    }
    y += 52;
    if (a->play.immigration_open) {
        Rectangle view = rect(x + 8, y, width - 16, b.y + b.height - y - 24);
        float height = ui_wrap_height(u, view.width, immigration);
        int maximum = (int)fmaxf(0, height - view.height);
        if (!u->input_blocked && CheckCollisionPointRec(GetMousePosition(), view))
            a->scroll -= (int)(GetMouseWheelMove() * 48);
        a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
        ui_clip_begin((int)view.x, (int)view.y, (int)view.width, (int)view.height);
        ui_wrap(u, rect(view.x, view.y - a->scroll, view.width, height + 4), UI_TEXT, immigration);
        ui_clip_end();
        ui_scrollbar(u, view, &a->scroll, maximum);
        return;
    }
    static const char *const labels[] = {u8"번호", u8"이름", u8"일터", u8"행복"};
    for (int i = 0; i < 4; i++)
        if (ui_button(u, rect(x + i * width / 4, y, width / 4 - 6, 40), labels[i], 1, a->sort_column == i,
                      u8"다시 누르면 반대 순서로 정렬합니다.")) {
            if (a->sort_column == i)
                a->sort_reverse = !a->sort_reverse;
            else {
                a->sort_column = i;
                a->sort_reverse = 0;
            }
        }
    if (s->villager_count > a->play.resident_capacity) {
        int *order = realloc(a->play.resident_order, (size_t)s->villager_count * sizeof(int));
        if (!order) {
            ui_text(u, x, y + 64, UI_BAD, u8"목록 메모리를 마련하지 못했어요.");
            return;
        }
        a->play.resident_order = order;
        a->play.resident_capacity = s->villager_count;
    }
    int count = 0;
    for (int i = 0; i < s->villager_count; i++)
        if (!a->play.search[0] || strstr(s->villagers[i].name, a->play.search))
            a->play.resident_order[count++] = i;
    roster_session = s;
    roster_column = a->sort_column;
    roster_reverse = a->sort_reverse;
    if (count > 1)
        qsort(a->play.resident_order, (size_t)count, sizeof(int), villager_compare);
    Rectangle list = rect(x, y + 54, width, b.y + b.height - y - 78);
    int maximum = (int)fmaxf(0, count * row - list.height);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * row);
    a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
    y = list.y - a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    if (!count)
        ui_text(u, x + 12, y + 16, UI_MUTED, u8"이 이름의 주민이 없어요.");
    for (int i = 0; i < count; i++, y += row) {
        CoreVillagerView *v = &s->villagers[a->play.resident_order[i]];
        if (y + row < list.y || y > list.y + list.height)
            continue;
        char workplace[120], tip[400];
        game_building_label(s, v->workplace_id, workplace, sizeof(workplace));
        snprintf(tip, sizeof(tip), u8"%s · %s\n건강 %d/100 · 행복 %d/100 · 기분 %+d\n%s", v->name, workplace,
                 v->health, v->happiness, v->mood, fmt_villager_state(v->state));
        if (ui_button(u, rect(x, y, width - 6, row - 8), "", 1, a->selected_villager == v->id, tip)) {
            GameActor *actor = game_actor(s, v->id);
            game_select(a, 2, v->id);
            if (actor)
                a->camera.target = (Vector2){actor->position.x * 16, actor->position.y * 16};
            game_app_close(a);
        }
        game_portrait(a, v->appearance, rect(x + 8, y + 8, 56, 56));
        ui_text(u, x + 76, y + 8, UI_TEXT, "%s", v->name);
        ui_text(u, x + 76, y + 10 + ui_font_size(u), UI_MUTED, "%s", workplace);
        float state_x = x + width * .58f;
        ui_wrap(u, rect(state_x, y + 8, width * .4f - 18, row - 26), UI_TEXT, fmt_villager_state(v->state));
        ui_bar(rect(state_x, y + row - 22, width * .4f - 18, 8), v->health / 100.0f,
               v->health < 40 ? UI_BAD : UI_GOOD);
    }
    ui_clip_end();
    ui_scrollbar(u, list, &a->scroll, maximum);
}
static int shift_occupied(GameApp *a, int building, int shift, int resident) {
    for (int i = 0; i < a->session.villager_count; i++) {
        CoreVillagerView *v = &a->session.villagers[i];
        if (v->workplace_id != building || v->id == resident)
            continue;
        CoreWorkSchedule schedule;
        core_expansion_schedule(a->session.world, v->id, &schedule);
        if (schedule.shift == shift)
            return 1;
    }
    return 0;
}
static void assign(GameApp *a) {
    Rectangle b = modal(a, u8"일꾼 직접 배치", 1080, 760);
    GameSession *s = &a->session;
    int building = a->selected_building, source_count = building ? s->villager_count : s->building_count,
        valid = 0;
    CoreBuildingView *fixed = game_building(s, building);
    CoreVillagerView *selected = game_villager(s, a->selected_villager);
    int tower = fixed && s->building_defs[fixed->type].category == CORE_CAT_TOWERS;
    if (a->assign_shift < 0 || a->assign_shift > 1)
        a->assign_shift = 0;
    if (tower)
        for (int shift = 0; shift < 2; shift++) {
            if (ui_button(&a->ui, rect(b.x + 28 + shift * 240, b.y + 66, 230, 34),
                          shift ? u8"야간 18:00~06:00" : u8"주간 06:00~18:00", 1, a->assign_shift == shift,
                          u8"빈 근무조를 선택한 뒤 주민을 누르세요."))
                a->assign_shift = shift;
        }
    if (!building && selected) {
        game_portrait(a, selected->appearance, rect(b.x + 28, b.y + 62, 45, 45));
        ui_small(&a->ui, b.x + 86, b.y + 72, UI_GOLD, u8"%s · 방어탑은 주간/야간을 선택하세요",
                 selected->name);
    }
    for (int i = 0; i < source_count; i++) {
        if (building) {
            if (!s->villagers[i].incoming && s->villagers[i].state != CORE_VS_LEAVING)
                valid++;
        } else if (s->buildings[i].worker_slots && s->buildings[i].state == CORE_BSTATE_ACTIVE)
            valid++;
    }
    Rectangle list = rect(b.x + 28, b.y + 119, b.width - 56, b.height - 151);
    int maximum = (int)fmaxf(0, valid * 80.0f - list.height);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * 80);
    if (a->scroll < 0)
        a->scroll = 0;
    if (a->scroll > maximum)
        a->scroll = maximum;
    float y = list.y - a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    for (int i = 0; i < source_count; i++) {
        CoreVillagerView *v = building ? &s->villagers[i] : selected;
        CoreBuildingView *job = building ? fixed : &s->buildings[i];
        if (!v || !job || (!building && (!job->worker_slots || job->state != CORE_BSTATE_ACTIVE)) ||
            (building && (v->incoming || v->state == CORE_VS_LEAVING)))
            continue;
        float row = y;
        y += 80;
        if (row + 72 < list.y || row > list.y + list.height)
            continue;
        char work[120], tip[400];
        game_building_label(s, building ? v->workplace_id : job->id, work, sizeof(work));
        int32_t efficiency = 100;
        core_expansion_efficiency(s->world, v->id, job->type, &efficiency);
        int field = job->job_field, minutes = field >= 0 ? v->skill_minutes[field] : 0;
        snprintf(tip, sizeof(tip), u8"%s · 현재 일터 %s · 배치 대상 %s · E %.2f · 숙련 %.1f일 · %s", v->name,
                 work, core_expansion_building_name(job->type), efficiency / 100.0, minutes / 540.0,
                 fmt_villager_state(v->state));
        int is_tower = s->building_defs[job->type].category == CORE_CAT_TOWERS;
        if (is_tower && !building) {
            ui_box(rect(list.x, row, list.width, 72), UI_BG);
            for (int shift = 0; shift < 2; shift++)
                if (ui_button(&a->ui, rect(list.x + list.width - 166 + shift * 80, row + 18, 74, 36),
                              shift ? u8"야간" : u8"주간", !shift_occupied(a, job->id, shift, v->id), 0,
                              NULL)) {
                    int rc = core_expansion_assign_shift(s->world, v->id, job->id, shift);
                    command(a, rc, 0);
                    if (rc == CORE_OK)
                        game_app_close(a);
                }
        } else if (ui_button(&a->ui, rect(list.x, row, list.width, 72), "",
                             !is_tower || !shift_occupied(a, job->id, a->assign_shift, v->id), 0, tip)) {
            int rc = is_tower ? core_expansion_assign_shift(s->world, v->id, job->id, a->assign_shift)
                              : core_assign_worker(s->world, v->id, job->id);
            command(a, rc, 0);
            if (rc == CORE_OK)
                game_app_close(a);
        }
        game_portrait(a, v->appearance, rect(list.x + 5, row + 5, 62, 62));
        ui_small(&a->ui, list.x + 79, row + 7, UI_TEXT, u8"%s · %s", v->name, work);
        int values[5] = {v->strength, v->agility, v->vitality, v->dexterity, v->intellect};
        game_stat_numbers(a, values, list.x + 79, row + 40, 40);
        ui_small(&a->ui, list.x + 310, row + 40, UI_MUTED, u8"E %.2f · 숙련 %.1f일 · %s", efficiency / 100.0,
                 minutes / 540.0, fmt_villager_state(v->state));
    }
    ui_clip_end();
    if (maximum > 0)
        ui_bar(rect(b.x + b.width - 18, list.y, 4, list.height), a->scroll / (float)maximum, UI_GOLD);
}

static void ledger(GameApp *a) {
    Rectangle b = modal(a, u8"자원 장부", 920, 710);
    CoreLedgerView l;
    GameUi *u = &a->ui;
    core_get_ledger(a->session.world, &l);
    float x = b.x + 24, width = b.width - 48, y = b.y + 72;
    int r = a->play.ledger_resource;
    if (r < 0 || r >= CORE_RES_COUNT)
        r = 0;
    for (int i = 0; i < CORE_RES_COUNT; i++) {
        int resource = core_expansion_display_resource(i);
        Rectangle button = rect(x + i % 8 * width / 8, y + i / 8 * 42, width / 8 - 4, 38);
        if (ui_button(u, button, "", 1, r == resource, fmt_resource_name(resource)))
            a->play.ledger_resource = resource;
        Texture2D icon = a->assets.resources[resource];
        DrawTexturePro(icon, rect(0, 0, (float)icon.width, (float)icon.height),
                       rect(button.x + (button.width - 32) / 2, button.y + 2, 32, 32), (Vector2){0, 0}, 0,
                       WHITE);
    }
    y += 94;
    ui_text(u, x + 8, y, UI_TEXT, "%s", fmt_resource_name(r));
    if (a->settings.ui_scale == 1) {
        ui_text(u, x + width - 258, y, UI_MUTED, u8"오늘");
        ui_text(u, x + width - 118, y, UI_MUTED, u8"어제");
    }
    y += 40;
    Rectangle list = rect(x, y, width, b.y + b.height - y - 28);
    float row = a->settings.ui_scale == 2 ? 100.0f : 40.0f;
    int maximum = (int)fmaxf(0, CORE_LEDGER_COUNT * row - list.height);
    if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * row);
    a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height);
    for (int i = 0; i < CORE_LEDGER_COUNT; i++) {
        float yy = y + i * row - a->scroll;
        if (yy + row < list.y || yy > list.y + list.height)
            continue;
        if (i % 2 == 0)
            DrawRectangleRec(rect(x, yy, width, row), Fade(UI_EDGE, .07f));
        ui_text(u, x + 8, yy + 6, UI_TEXT, "%s", fmt_ledger_name(i));
        if (a->settings.ui_scale == 2) {
            ui_text(u, x + 8, yy + 50, l.today[r][i] < 0 ? UI_BAD : UI_GOOD, u8"오늘 %+d", l.today[r][i]);
            ui_text(u, x + width / 2, yy + 50, UI_MUTED, u8"어제 %+d", l.yesterday[r][i]);
        } else {
            ui_text(u, x + width - 258, yy + 6, l.today[r][i] < 0 ? UI_BAD : UI_GOOD, "%+d", l.today[r][i]);
            ui_text(u, x + width - 118, yy + 6, UI_MUTED, "%+d", l.yesterday[r][i]);
        }
    }
    ui_clip_end();
    ui_scrollbar(u, list, &a->scroll, maximum);
}
static void outcome(GameApp *a) {
    Rectangle b = modal(
        a, a->session.summary.outcome == CORE_OUTCOME_WON ? u8"왕성 달성!" : u8"성채의 마지막 날", 790, 650);
    CoreRunStatsView r;
    float y = b.y + 82;
    GameUi *u = &a->ui;
    (void)core_get_run_stats(a->session.world, &r);
    if (r.outcome == CORE_OUTCOME_LOST) {
        ui_text(u, b.x + 32, y, UI_BAD, "%s", fmt_lose_reason(r.lose_reason));
        y += 50;
    }
    ui_text(u, b.x + 32, y, UI_TEXT, u8"다스린 날 %d일 / 최다 주민 %d명", r.days, r.peak_population);
    y += 42;
    ui_text(u, b.x + 32, y, UI_TEXT, u8"견딘 습격 %d회 / 쓰러뜨린 적 %d명", r.raids_survived,
            r.enemies_killed);
    y += 42;
    ui_text(u, b.x + 32, y, UI_TEXT, u8"지은 건물 %d채 / 끝낸 연구 %d개", r.buildings_built, r.research_done);
    y += 70;
    if (r.outcome == CORE_OUTCOME_WON && row_button(a, b, &y, u8"계속 다스리기", 1)) {
        a->panel = PANEL_NONE;
        a->speed = 1;
    }
    if (row_button(a, b, &y, u8"새 게임", 1))
        game_app_open(a, PANEL_NEW);
    if (row_button(a, b, &y, u8"제목 화면", 1)) {
        a->in_game = 0;
        a->panel = PANEL_TITLE;
    }
}
static void confirm(GameApp *a) {
    Rectangle b = modal(a, u8"확인", 760, 410);
    float y = b.y + 260;
    ui_wrap(&a->ui, rect(b.x + 32, b.y + 86, b.width - 64, 150), UI_TEXT, a->confirm_text);
    if (ui_button(&a->ui, rect(b.x + 32, y, (b.width - 80) / 2, 44),
                  a->confirm_action == 5   ? u8"추방"
                  : a->confirm_action == 4 ? u8"덮어쓰기"
                  : a->confirm_action == 3 ? u8"복구해서 열기"
                                           : u8"진행",
                  1, 0, NULL)) {
        int action = a->confirm_action;
        if (action == 1) {
            a->in_game = 0;
            a->panel = PANEL_TITLE;
        } else if (action == 5) {
            int rc = core_expansion_expel(a->session.world, a->confirm_entity);
            game_app_result(a, rc, 0, 0);
            game_app_close(a);
            game_session_refresh(&a->session);
        } else if (action == 2)
            a->quit = 1;
        else if (action == 3)
            (void)game_app_load(a, a->backup_slot, 1);
        else if (action == 4) {
            (void)game_app_save(a, a->backup_slot);
            game_app_close(a);
        }
    }
    if (ui_button(&a->ui, rect(b.x + b.width / 2 + 8, y, (b.width - 80) / 2, 44), u8"취소", 1, 0, NULL))
        game_app_close(a);
}
void game_render_interface(GameApp *a) {
    a->toast_area_count = 0;
    if (a->in_game) {
        a->ui.input_blocked = a->panel != PANEL_NONE || a->raid_alert_id;
        game_ui_play(a);
        if (!a->play.resources && !a->play.notice_open)
            notices(a);
        game_tutorial_draw(a); /* 튜토리얼 안내: HUD 위, 창 아래 */
        game_test_tools_badge(a);
        a->ui.input_blocked = a->raid_alert_id != 0 && a->panel != PANEL_TEST_TOOLS;
    }
    switch (a->panel) {
    case PANEL_TITLE:
        game_main_menu_title(a);
        break;
    case PANEL_NEW:
        game_main_menu_new_game(a);
        break;
    case PANEL_TEST_TOOLS:
        game_test_tools_draw(a);
        break;
    case PANEL_PAUSE:
        pause_menu(a);
        break;
    case PANEL_SAVE:
        slots(a, 1);
        break;
    case PANEL_LOAD:
        slots(a, 0);
        break;
    case PANEL_SETTINGS:
        settings(a);
        break;
    case PANEL_RESEARCH:
        research(a);
        break;
    case PANEL_RANK:
        rank_panel(a);
        break;
    case PANEL_MARKET:
        market(a, 0);
        break;
    case PANEL_MERCHANT:
        market(a, 1);
        break;
    case PANEL_VILLAGERS:
        villagers(a);
        break;
    case PANEL_ASSIGN:
        assign(a);
        break;
    case PANEL_LEDGER:
        ledger(a);
        break;
    case PANEL_OUTCOME:
        outcome(a);
        break;
    case PANEL_CONFIRM:
        confirm(a);
        break;
    case PANEL_HELP: {
        static const char *const topics[] = {u8"조작", u8"시작", u8"건설", u8"주민", u8"전투", u8"목표"};
        static const char *const bodies[] = {
            u8"지도 이동 · WASD 또는 화살표\n가운데 버튼으로 끌어도 됩니다. 휠로 확대합니다.\n\n시간 · "
            u8"스페이스로 정지·재개, 1·2·3으로 배속을 바꿉니다.\n\n건설 · B로 작업대를 열고, 건물을 고른 뒤 "
            u8"지도에 놓습니다. R은 회전, 우클릭은 취소입니다. 도로와 성벽은 끌어서 잇습니다.\n\n선택 · "
            u8"지도에서 주민이나 시설을 누르면 요약이 열립니다. 상세에서 모든 계산과 관리 행동을 볼 수 "
            u8"있습니다.\n\nTab은 조작 이동, Enter는 선택입니다. 입력칸에서는 Ctrl+A·C·V·X와 "
            u8"방향키·Home·End·Delete를 쓸 수 있습니다. Esc는 닫기 또는 메뉴입니다.",
            u8"처음에는 벌목지·채집장·텃밭으로 생산을 시작하세요. 막사와 우물도 필요합니다. 원목과 가공 "
            u8"목재는 다른 재료입니다.\n\n개척지에서는 5~8일과 10~13일에 각각 두 명이 조건 없이 이주합니다. "
            u8"이후 이주는 주거·급수·식량·행복과 재난 상태를 살펴보세요. 주민 창의 이주 조건에서 현재 값을 "
            u8"확인합니다.\n\n우물은 반경 8칸, 최대 18명에게 공급합니다. 주민이 실제로 일터에 도착해야 "
            u8"생산합니다.\n\n처음이라면 제목 화면의 튜토리얼로 기본 조작을 배울 수 있습니다.",
            u8"건설 작업대는 생활·식량·생산·도로·문화·방어로 나뉩니다. 각 묶음 안에 원래의 세부 분류가 "
            u8"있습니다. 건물을 고르면 정확한 비용과 부족 수량을 보여 줍니다.\n\n촌락부터는 건물 입구를 "
            u8"성채의 도로망과 연결하세요. 도로와 성문을 지워 연결이 끊기면 철거가 "
            u8"거절됩니다.\n\n경작지·농장·관개농장은 봄·여름의 실제 노동을 모아 25일 08시에 한 번 "
            u8"수확합니다. 텃밭은 매일 생산하며 겨울에는 절반입니다.\n\n선택한 시설의 상세에서 "
            u8"생산식·범위·직원·실제 작업·연간 수확과 분배 대기를 구분해 확인합니다.",
            u8"주민은 초상과 이름으로 찾습니다. 이름 검색과 번호·이름·일터·행복 순 정렬을 쓸 수 "
            u8"있습니다.\n\n요약은 건강·포만·식수·휴식·위생·안전·행복·주거를 보여 줍니다. 현재 기분은 "
            u8"-200~200의 별도 값이며 가운데가 0인 미터로 표시합니다.\n\n직원이 배치되어 있어도 출근 "
            u8"중·비번·식사 등으로 현장 작업 인원은 다를 수 있습니다.\n\n고용은 이동 시간을 포함한 12일 선불 "
            u8"계약입니다. 계약 일꾼은 승급 인구와 세금에서 제외됩니다.\n\n능력치·직종 숙련·효율의 자세한 "
            u8"값과 추방은 상세에서 확인합니다.",
            u8"적을 실제로 발견하면 경보가 울리고 시간이 멈춥니다. 확인하면 경보 전의 속도로 돌아갑니다. "
            u8"병영은 자동으로 출동합니다.\n\n주민은 가까운 보호구역으로 피하며 그 안에서 안전 욕구를 "
            u8"회복합니다. 방어탑은 주간과 야간 근무를 따로 배치할 수 있습니다.\n\n습격과 재난은 상단 아래의 "
            u8"알림에서 확인하세요. 기록에는 현재 진행 중인 사건과 최근 소식이 남습니다.\n\n매일 자동 "
            u8"저장하며 메뉴에서 직접 저장할 수도 있습니다. 불러오기에는 빈 슬롯과 손상 파일·예비 복구 "
            u8"상태를 구분해서 표시합니다.",
            u8"처음 목표는 일반 게임에서도 진행됩니다. 시설을 짓고 인원을 배치하며 성채를 키워 보세요. 다음 "
            u8"승급의 정확한 조건은 '영지'에서 확인합니다."};
        Rectangle b = modal(a, u8"도움말", 1000, 730);
        GameUi *u = &a->ui;
        float x = b.x + 24, width = b.width - 48, y = b.y + 74;
        for (int i = 0; i < 6; i++)
            if (ui_button(u, rect(x + i * width / 6, y, width / 6 - 4, 40), topics[i], 1,
                          a->play.help_topic == i, NULL)) {
                a->play.help_topic = i;
                a->scroll = 0;
            }
        int topic = a->play.help_topic >= 0 && a->play.help_topic < 6 ? a->play.help_topic : 0;
        Rectangle view = rect(x + 8, y + 56, width - 16, b.height - 156);
        float content = ui_wrap_height(u, view.width, bodies[topic]) +
                        (topic == 5 ? CORE_TUTORIAL_COUNT * 48.0f + 32 : 0);
        int maximum = (int)fmaxf(0, content - view.height);
        if (!a->ui.input_blocked && CheckCollisionPointRec(GetMousePosition(), view))
            a->scroll -= (int)(GetMouseWheelMove() * 48);
        a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
        ui_clip_begin((int)view.x, (int)view.y, (int)view.width, (int)view.height);
        ui_wrap(u, rect(view.x, view.y - a->scroll, view.width, content + 4), UI_TEXT, bodies[topic]);
        if (topic == 5) {
            float yy = view.y - a->scroll + ui_wrap_height(u, view.width, bodies[topic]) + 24;
            for (int i = 0; i < CORE_TUTORIAL_COUNT; i++, yy += 48)
                ui_text(u, view.x, yy, a->session.summary.tutorial_done & (1 << i) ? UI_GOOD : UI_MUTED,
                        u8"%s %s", a->session.summary.tutorial_done & (1 << i) ? "+" : "-",
                        core_expansion_goal_name(i));
        }
        ui_clip_end();
        ui_scrollbar(u, view, &a->scroll, maximum);
        break;
    }
    case PANEL_NONE:
        break;
    }
    if (a->message[0] && a->panel != PANEL_TEST_TOOLS && !a->play.resources && !a->play.notice_open) {
        float toast_y = (a->play.build_open ? a->play.drawer.y : a->play.dock.y) - 56;
        if (a->notice_top < a->notice_bottom)
            toast_y = (float)a->notice_top - 44;
        ui_box(rect(12, toast_y, fminf(GetScreenWidth() - 32.0f, 620), 38), (Color){23, 20, 30, 245});
        ui_small(&a->ui, 22, toast_y + 8, UI_GOLD, "%s", a->message);
        Rectangle feedback = rect(12, toast_y, fminf(GetScreenWidth() - 32.0f, 620), 38);
        if (a->toast_area_count < 8)
            a->toast_areas[a->toast_area_count++] = feedback;
        if (CheckCollisionPointRec(GetMousePosition(), feedback))
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", a->message);
    }
    if (a->stress)
        ui_small(&a->ui, GetScreenWidth() - 330.0f, GetScreenHeight() - 34.0f, UI_GOLD,
                 u8"FPS %d · 주민 %d · 적 %d", GetFPS(), a->session.villager_count, a->session.enemy_count);
    game_ui_building_hover(a);
    if (a->in_game && a->panel == PANEL_NONE && !a->ui.tooltip[0]) {
        Vector2 screen = GetMousePosition(), point = GetScreenToWorld2D(screen, game_gpu_screen_camera(a));
        int x = (int)floorf(point.x / 16), y = (int)floorf(point.y / 16);
        GameSession *s = &a->session;
        static const char *const biomes[] = {u8"초원", u8"숲",   u8"타이가", u8"산악", u8"습지",
                                             u8"설원", u8"사막", u8"호수",   u8"늪",   u8"사바나"};
        if (!game_ui_covers(a, screen) && x >= 0 && y >= 0 && x < s->summary.map_width &&
            y < s->summary.map_height && s->exp_tiles) {
            CoreExpansionTileView *tile = &s->exp_tiles[y * s->summary.map_width + x];
            if (tile->explored) {
                if (tile->water_id) {
                    CoreWaterView water;
                    if (core_expansion_water(s->world, tile->water_id, &water) == CORE_OK)
                        snprintf(a->ui.tooltip, sizeof(a->ui.tooltip),
                                 u8"%s 수역 #%d · 호수 판정\n면적 %d칸 · 공동 어획 한도 %.2f/일\n물가는 인접 "
                                 u8"생물군계에 따라 연결됩니다.",
                                 water.cold ? u8"차가운" : u8"따뜻한", water.id, water.area,
                                 water.capacity_milli / 1000.0);
                } else if (tile->tree_kind && tile->tree_logs_milli) {
                    static const char *const names[] = {u8"자작나무", u8"소나무", u8"참나무", u8"마력수"};
                    int mature = core_expansion_tree_mature_age(tile->tree_kind);
                    snprintf(a->ui.tooltip, sizeof(a->ui.tooltip),
                             u8"%s · %s\n성장 %.1f/%d일 · 원목 잔량 %.1f\n생물군계: %s",
                             names[tile->tree_kind - 1],
                             tile->tree_age < mature * 3 / 10 ? u8"묘목"
                             : tile->tree_age < mature        ? u8"유목"
                                                              : u8"성목",
                             tile->tree_age / 1000.0, mature / 1000, tile->tree_logs_milli / 1000.0,
                             biomes[tile->biome]);
                } else
                    snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s (%d,%d)", biomes[tile->biome], x, y);
                if (!tile->water_id) {
                    size_t used = strlen(a->ui.tooltip);
                    snprintf(a->ui.tooltip + used, sizeof(a->ui.tooltip) - used,
                             u8"\n토양 점토 %.1f / 최초 %.1f · 해안 보정 %d%%\n채토장에서만 채굴하며 자연 "
                             u8"재생하지 않습니다.",
                             tile->clay_milli / 1000.0, tile->clay_initial_milli / 1000.0,
                             tile->clay_shore_percent);
                }
            }
        }
    }
    if (a->panel != PANEL_TEST_TOOLS)
        game_raid_alert(a);
    ui_tooltip(&a->ui);
}
