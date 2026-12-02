/* 업적 조회·상황 안내는 코어를 읽고 명령만 전달합니다. */
#include "app.h"
#include "format.h"
#include "render/gpu_bridge.h" /* render/gpu_bridge.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>

static int achievement_order(const void *left, const void *right) { /* 업적 order 관련 처리를 수행함 */
    const CoreAchievementView *a = left, *b = right; /* a: 초기값으로 left, *b = right 이용 */
    int priority_a = a->state == CORE_ACHIEVEMENT_READY ? 0 : a->state == CORE_ACHIEVEMENT_PROGRESS ? 1 : 2;
    int priority_b = b->state == CORE_ACHIEVEMENT_READY ? 0 : b->state == CORE_ACHIEVEMENT_PROGRESS ? 1 : 2;
    if (priority_a != priority_b) return priority_a - priority_b; /* priority_a != priority_b 조건에 따라 분기함 */
    if (a->unlock_rank != b->unlock_rank) return a->unlock_rank - b->unlock_rank;
    return a->id - b->id; /* a->id - b->id 반환 */
}
void game_achievements_panel(GameApp *a) { /* 업적 패널 관련 처리를 수행함 */
    float width = fminf(1050, GetScreenWidth() - 32.0f), height = fminf(760, GetScreenHeight() - 32.0f); /* 너비(width): 초기값으로 두 값의 최솟값 이용 */
    Rectangle box = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
    ui_box(box, UI_PANEL);
    if (ui_button(&a->ui, (Rectangle){box.x + width - 78, box.y + 12, 64, 34}, u8"닫기", 1, 0, NULL)) /* ui_button(&a->ui, (Rectangle){box.x + width - 78, box.y + 12, 64, 34}, u8"닫기", 1, 0, NULL) 조건에 따라 분기함 */
        game_app_close(a);
    CoreAchievementView entries[CORE_ACHIEVEMENT_COUNT];
    int count = 0; /* 개수(count): 초기값으로 0 이용 */
    if (core_achievement_list(a->session.world, entries, CORE_ACHIEVEMENT_COUNT, &count) != CORE_OK)
        return;
    int visible = 0, completed = 0, pending = 0; /* 현재시야(visible): 초기값으로 0, completed = 0, pending = 0 이용 */
    for (int i = 0; i < count; i++)
        if (entries[i].state != CORE_ACHIEVEMENT_LOCKED) {
            completed += entries[i].state == CORE_ACHIEVEMENT_CLAIMED || entries[i].state == CORE_ACHIEVEMENT_READY; /* completed: entries[i].state == CORE_ACHIEVEMENT_CLAIMED || entries[i].state == CORE_… 더함 */
            pending += entries[i].state == CORE_ACHIEVEMENT_READY;
            entries[visible++] = entries[i]; /* entries[visible++]: entries[i] 저장 */
        }
    count = visible;
    qsort(entries, (size_t)count, sizeof(*entries), achievement_order); /* 비교 함수가 정한 순서로 배열을 정렬함 */
    ui_text(&a->ui, box.x + 24, box.y + 20, UI_GOLD, u8"활성 %d개 · 완료 %d개 · 수령 대기 %d개",
             visible, completed, pending);
    uint32_t signature = 2166136261u; /* 변경서명(signature): 초기값으로 2166136261u 이용 */
    for (int i = 0; i < count; i++) { signature=(signature^(uint32_t)entries[i].id)*16777619u;signature=(signature^(uint32_t)entries[i].state)*16777619u; }
    if (a->achievement_signature && signature != a->achievement_signature)
        for (int i = 0; i < count; i++) /* int i = 0부터 i < count 동안 반복함 */
            if (entries[i].id == a->achievement_anchor_id)
                a->scroll = i * 120 + a->achievement_anchor_offset;
    a->achievement_signature = signature; /* a의 업적 변경서명(achievement_signature): 변경서명(signature) 저장 */
    float old_font = a->ui.font_size;
    a->ui.font_size = 16;
    int maximum = (int)fmaxf(0, count * 120.0f - (height - 100)); /* 최댓값(maximum): 초기값으로 0·count * 120.0f - (height - 100) 중 큰 값 이용 */
    a->scroll -= (int)(GetMouseWheelMove() * 72);
    a->scroll = a->scroll < 0 ? 0 : a->scroll > maximum ? maximum : a->scroll;
    int anchor = a->scroll / 120; /* anchor: 초기값으로 a->scroll / 120 이용 */
    if (anchor < count) {
        a->achievement_anchor_id = entries[anchor].id;
        a->achievement_anchor_offset = a->scroll % 120; /* a의 업적 anchor 오프셋(achievement_anchor_offset): a->scroll % 120 저장 */
    }
    Rectangle clip = {box.x + 16, box.y + 65, width - 32, height - 85};
    ui_clip_begin((int)clip.x, (int)clip.y, (int)clip.width, (int)clip.height); /* 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    for (int i = 0; i < count; i++) {
        CoreAchievementView *v = &entries[i];
        float y = clip.y + i * 120 - a->scroll; /* 세로좌표(y): 초기값으로 clip.y + i * 120 - a->scroll 이용 */
        if (y + 116 < clip.y || y > clip.y + clip.height)
            continue;
        Color color = v->state == CORE_ACHIEVEMENT_READY ? UI_GOOD : UI_GOLD; /* 색상(color): 초기값으로 v->state == CORE_ACHIEVEMENT_READY ? UI_GOOD : UI_GOLD 이용 */
        DrawRectangleLinesEx((Rectangle){clip.x, y, clip.width - 10, 112}, 1, Fade(color, .55f));
        ui_text(&a->ui, clip.x + 10, y + 8, color, "%02d · %s", v->id, v->name);
        ui_small(&a->ui, clip.x + 10, y + 32, UI_MUTED, u8"%s 해금 · %d / %d · 금화 %d · 마정석 %d", /* 작은 글씨로 안내 문구를 표시함 */
                 core_expansion_rank_name(v->unlock_rank), v->current, v->target, v->reward_gold,
                 v->reward_mana);
        ui_wrap(&a->ui, (Rectangle){clip.x + 10, y + 57, clip.width - 155, 48}, UI_TEXT, v->guide); /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
        const char *label = v->state == CORE_ACHIEVEMENT_READY     ? u8"보상 받기"
                            : v->state == CORE_ACHIEVEMENT_CLAIMED ? u8"수령 완료"
                                                                   : u8"진행 중"; /* ui_wrap 호출의 후속 인자를 지정함: : u8"진행 중" */
        Rectangle button = {clip.x + clip.width - 139, y + 65, 118, 34};
        int pointer = CheckCollisionPointRec(GetMousePosition(), clip);
        if (ui_button(&a->ui, button, label, pointer && v->state == CORE_ACHIEVEMENT_READY, 0, /* ui_button(&a->ui, button, label, pointer && v->state == CORE_ACHIEVEMENT_READY, 0 조건에 따라 분기함 */
                      u8"금화와 마정석 보관 공간이 모두 있어야 받을 수 있습니다.")) {
            int reason = 0, rc = core_achievement_claim(a->session.world, v->id, &reason);
            game_app_result(a, rc, reason, 0); /* 코어 명령의 성공·실패를 화면 알림으로 반영함 */
            game_session_refresh(&a->session);
            game_session_events(&a->session);
            a->ui.consumed=1; /* a->ui.consumed: 1 저장 */
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    }
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
    a->ui.font_size = old_font;
}
typedef struct ContextCard { /* ContextCard 구조체의 멤버 구성을 정의함 */
    char text[256];
    int building, panel;
    Color color; /* 색상(color) 저장 공간을 선언함 */
} ContextCard;
static void card(ContextCard *cards, int *count, const char *text, int building, int panel, Color color) { /* card 함수의 처리 범위를 정의함 */
    if (*count >= 3) /* *count >= 3 조건에 따라 분기함 */
        return;
    ContextCard *c = &cards[(*count)++];
    snprintf(c->text, sizeof(c->text), "%s", text); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    c->building = building;
    c->panel = panel;
    c->color = color; /* c의 색상(color): 색상(color) 저장 */
}
void game_context_cards(GameApp *a) { /* 문맥 cards 관련 처리를 수행함 */
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    CoreEventLayers layers = {0};
    core_expansion_events(s->world, &layers);
    ContextCard cards[3]; /* cards[3] 저장 공간을 선언함 */
    int count = 0;
    if (s->dragon.state == CORE_DRAGON_ACTIVE)
        card(cards, &count, u8"최종 결전 · 영주관·대공탑으로 드래곤을 공격하세요. 군사는 착지 때 공격합니다.", /* card 함수를 호출함 */
             0, PANEL_BATTLE, UI_BAD);
    else if (s->dragon.state == CORE_DRAGON_ANNOUNCED && (s->dragon.warning_mask & 0x38))
        card(cards, &count, u8"드래곤 결전이 임박했습니다. 영주관 수리·대공 사수·지상 방어를 점검하세요.", /* card 함수를 호출함 */
             0, PANEL_BATTLE, UI_BAD);
    if (s->summary.rank_ready) {
        char text[192]; /* text[192] 저장 공간을 선언함 */
        snprintf(text, sizeof(text), u8"승급 가능 · %s · 클릭하여 승급 조건을 확인하세요.",
                 core_expansion_rank_name(s->summary.rank + 1));
        card(cards, &count, text, 0, PANEL_RANK, UI_GOOD); /* card 함수를 호출함 */
    } else if (s->summary.promotion_state) {
        char text[160];
        snprintf(text, sizeof(text), u8"영지 승급 중 · %d%% · 클릭하여 진행을 확인하세요.", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                 (144 - s->summary.promotion_remaining) * 100 / 144);
        card(cards, &count, text, 0, PANEL_RANK, UI_GOLD); /* card 함수를 호출함 */
    }
    CoreAchievementView entries[CORE_ACHIEVEMENT_COUNT];
    int n = 0; /* n: 초기값으로 0 이용 */
    core_achievement_list(s->world, entries, CORE_ACHIEVEMENT_COUNT, &n);
    for (int i = 0; i < n; i++)
        if (entries[i].state == CORE_ACHIEVEMENT_READY) { /* entries[i].state == CORE_ACHIEVEMENT_READY 조건에 따라 분기함 */
            card(cards, &count, u8"달성한 업적이 있습니다. 업적 창에서 보상을 받으세요.", 0,
                 PANEL_ACHIEVEMENTS, UI_GOOD);
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    int medical = 0, qualified = 0, staffed = 0, blocked = 0;
    for (int i = 0; i < s->building_count; i++) { /* int i = 0부터 i < s->building_count 동안 반복함 */
        CoreBuildingView *b = &s->buildings[i];
        if (b->state != CORE_BSTATE_ACTIVE)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (b->blocked_reason && !blocked)
            blocked = b->id;
        if (b->type != CORE_BLD_HEALER && b->type != CORE_BLD_CLINIC && b->type != CORE_BLD_HOSPITAL) /* b->type != CORE_BLD_HEALER && b->type != CORE_BLD_CLINIC && b->type != CORE_BLD_HOSPITAL 조건에 따라 분기함 */
            continue;
        if (!medical)
            medical = b->id; /* 의료(medical): b의 식별자(id) 저장 */
        CoreMedicalView m = {0};
        core_expansion_medical(s->world, b->id, &m);
        if (m.qualified) { /* m.qualified 조건에 따라 분기함 */
            qualified = b->id;
            if (b->working_now)
                staffed = b->id; /* staffed: b의 식별자(id) 저장 */
        }
    }
    int herbs_needed = layers.plague_days ? 3 : 2; /* 약초 needed(herbs_needed): 초기값으로 layers.plague_days ? 3 : 2 이용 */
    int clinic_id = qualified ? qualified : medical;
    for (int i = 0; i < s->villager_count && clinic_id; i++)
        if (s->villagers[i].flags & CORE_VF_SICK) { /* s->villagers[i].flags & CORE_VF_SICK 조건에 따라 분기함 */
            int required = core_expansion_healing_herbs(s->world, s->villagers[i].id, clinic_id);
            if (required > herbs_needed)
                herbs_needed = required; /* 약초 needed(herbs_needed): required 저장 */
        }
    if (layers.plague_days) {
        if (!medical) /* 의료(medical) 중 0 또는 널인 값이 있는지 확인함 */
            card(cards, &count,
                 s->summary.rank < 1 ? u8"역병 발생 · 치료소 해금에 필요한 승급을 확인하세요."
                                     : u8"역병 발생 · 치료소를 건설하고 의료 일꾼을 배치하세요.", /* card 호출의 후속 인자를 지정함: : u8"역병 발생 · 치료소를 건설하고 의료 일꾼을 배치하세요." */
                 0, s->summary.rank < 1 ? PANEL_RANK : PANEL_NONE, UI_BAD);
        else if (!qualified)
            card(cards, &count, u8"역병 발생 · 의료시설의 일꾼을 배치하고 자격·근무조를 확인하세요.", medical, /* card 함수를 호출함 */
                 PANEL_ASSIGN, UI_BAD);
        else if (s->summary.resources[CORE_RES_HERBS] < herbs_needed)
            card(cards, &count, u8"역병 발생 · 약초가 부족합니다. 채집장·거래로 약초를 확보하세요.", /* card 함수를 호출함 */
                 qualified, PANEL_MARKET, UI_BAD);
        else
            card(cards, &count, u8"역병 발생 · 의료진의 치료 진행과 환자 상태를 확인하세요.", qualified, /* card 함수를 호출함 */
                 PANEL_NONE, UI_BAD);
    }
    if (s->summary.raid_id) /* s->summary.raid_id 조건에 따라 분기함 */
        card(cards, &count,
             s->raid.phase == CORE_RAID_RETREAT ? u8"적이 철수 중입니다. 시야 밖으로 모두 나가면 종료됩니다."
                                                : u8"습격 중 · 방어 인력과 보호구역을 점검하세요.", /* card 호출의 후속 인자를 지정함: : u8"습격 중 · 방어 인력과 보호구역을 점검하세요." */
             0, PANEL_RANK, UI_BAD);
    int32_t daily[CORE_RES_COUNT] = {0};
    core_expansion_daily_requirements(s->world, daily); /* 합류 주민과 시설의 일일 필수 자원을 집계함 */
    if ((int64_t)s->summary.resources[CORE_RES_FOOD] * 1000 < (int64_t)daily[CORE_RES_FOOD] * 3)
        card(cards, &count, u8"식량이 3일분 미만입니다. 생산과 거래를 확인하세요.", 0, PANEL_MARKET, UI_BAD);
    if (s->summary.season == CORE_SEASON_WINTER && /* s->summary.season == CORE_SEASON_WINTER && 조건에 따라 분기함 */
        (int64_t)s->summary.resources[CORE_RES_WOOD] * 1000 < daily[CORE_RES_WOOD])
        card(cards, &count, u8"겨울 난방 연료가 부족합니다. 석탄·원목·목재를 확보하세요.", 0, PANEL_MARKET,
             UI_BAD); /* card 호출의 후속 인자를 지정함: UI_BAD) */
    if (s->summary.sick_count && !layers.plague_days) {
        if (!medical)
            card(cards, &count, u8"치료 시설이 없습니다. 치료소를 건설하세요.", 0, PANEL_NONE, UI_GOLD); /* card 함수를 호출함 */
        else if (!qualified)
            card(cards, &count, u8"의료 자격을 갖춘 근무자가 없습니다. 인력을 배치하세요.", medical,
                 PANEL_ASSIGN, UI_GOLD); /* PANEL_ASSIGN, UI_GOLD) 열거 항목을 정의함 */
        else if (s->summary.resources[CORE_RES_HERBS] < herbs_needed)
            card(cards, &count, u8"치료용 약초가 부족합니다. 채집과 거래를 확인하세요.", qualified,
                 PANEL_MARKET, UI_GOLD); /* PANEL_MARKET, UI_GOLD) 열거 항목을 정의함 */
        else if (!staffed)
            card(cards, &count, u8"의료진이 출근 중입니다. 치료 시설의 근무 상태를 확인하세요.", qualified,
                 PANEL_NONE, UI_GOLD); /* PANEL_NONE, UI_GOLD) 열거 항목을 정의함 */
        else if (!layers.plague_days)
            card(cards, &count, u8"역병은 끝났지만 아픈 주민이 남았습니다. 치료를 이어가세요.", qualified,
                 PANEL_NONE, UI_GOLD); /* PANEL_NONE, UI_GOLD) 열거 항목을 정의함 */
    }
    if (blocked)
        card(cards, &count, u8"시설 운영이 막혔습니다. 입구·연결 도로와 작업 조건을 확인하세요.", blocked, /* card 함수를 호출함 */
             PANEL_NONE, UI_GOLD);
    float old = a->ui.font_size;
    a->ui.font_size = 16; /* a->ui.font_size: 16 저장 */
    float y = 142 + game_battle_header_height(a), width = fminf(390, GetScreenWidth() * .36f);
    if (width < 320)
        width = 320; /* 너비(width): 320 저장 */
    for (int i = 0; i < count; i++) {
        ContextCard *c = &cards[i];
        float h = fminf(72, ui_wrap_height(&a->ui, width - 20, c->text) + 16); /* 높이(h): 초기값으로 72·ui_wrap_height(&a->ui, width - 2… 중 작은 값 이용 */
        Rectangle r = {12, y, width, h};
        if (y + h > GetScreenHeight() - 260 ||
            (a->tutorial.active && !a->tutorial.view.finished && CheckCollisionRecs(r, a->tutorial.panel))) /* if의 조건식에 (a->tutorial.active && !a->tutorial.view.finished && CheckCollisionRecs(r,… 항목을 결합함 */
            break;
        ui_box(r, Fade(UI_PANEL, .94f));
        DrawRectangleLinesEx(r, 1, Fade(c->color, .65f)); /* 지정 두께로 사각형 테두리를 그림 */
        ui_wrap(&a->ui, (Rectangle){22, y + 8, width - 20, h - 12}, c->color, c->text);
        if (a->toast_area_count < 8)
            a->toast_areas[a->toast_area_count++] = r; /* a->toast_areas[a->toast_area_count++]: 사각형(r) 저장 */
        if (CheckCollisionPointRec(GetMousePosition(), r) && !a->ui.input_blocked && !a->ui.consumed &&
            IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            a->ui.consumed = 1; /* a->ui.consumed: 1 저장 */
            CoreBuildingView *b = game_building(s, c->building);
            if (b) {
                game_select(a, 1, b->id); /* 지도에서 대상 건물·주민을 선택함 */
                a->camera.target = (Vector2){(b->x + b->w * .5f) * 16, (b->y + b->h * .5f) * 16};
            } else if (!c->panel) {
                a->category = s->building_defs[CORE_BLD_HEALER].category; /* a의 분류(category): s->building_defs[CORE_BLD_HEALER].category 저장 */
                a->build_scroll = 0;
                if (s->summary.rank >= 1)
                    a->build_type = CORE_BLD_HEALER; /* a의 build 종류(build_type): 코어 bld healer(CORE_BLD_HEALER) 저장 */
            }
            if (c->panel == PANEL_BATTLE) {
                a->battle.automatic = 0; /* a->battle.automatic: 0 저장 */
                a->battle.tab = 0;
            }
            if (c->panel) /* c->panel 조건에 따라 분기함 */
                game_app_open(a, (GamePanel)c->panel);
        }
        y += h + 6; /* 세로좌표(y): h + 6 더함 */
    }
    a->status_height = (int)(y - 142);
    a->ui.font_size = old; /* a->ui.font_size: 이전값(old) 저장 */
}
void game_placement_tooltip(GameApp *a) { /* 배치 tooltip 관련 처리를 수행함 */
    if (a->build_type < 0 || a->demolish || a->panel != PANEL_NONE) /* a->build_type < 0 || a->demolish || a->panel != PANEL_NONE 조건에 따라 분기함 */
        return;
    Vector2 mouse = GetMousePosition();
    if (game_tutorial_covers(a, mouse)) /* game_tutorial_covers(a, mouse) 조건에 따라 분기함 */
        return;
    if (mouse.y < 135 || mouse.y > GetScreenHeight() - 253 || mouse.x > GetScreenWidth() - 350)
        return; /* 현재 함수 처리를 끝냄 */
    for (int i = 0; i < a->toast_area_count; i++)
        if (CheckCollisionPointRec(mouse, a->toast_areas[i]))
            return; /* 현재 함수 처리를 끝냄 */
    Vector2 p = GetScreenToWorld2D(mouse, game_gpu_screen_camera(a));
    CoreBuildingDefView *d = &a->session.building_defs[a->build_type];
    int x = (int)floorf(p.x / 16) - ((a->rotation & 1 ? d->h : d->w) - 1) / 2; /* 가로좌표(x): 초기값으로 (int)floorf(p.x / 16) - ((a->rotation & 1 ? d->h : d->w) - 1) / 2 이용 */
    int y = (int)floorf(p.y / 16) - ((a->rotation & 1 ? d->w : d->h) - 1) / 2;
    CorePlacementView preview = {0};
    if (core_can_place_rotated(a->session.world, a->build_type, x, y, a->rotation, &preview) != CORE_OK) /* core_can_place_rotated(a->session.world, a->build_type, x, y, a->rotation, &preview) != CORE_OK 조건에 따라 분기함 */
        return;
    char lines[2200] = {0};
    size_t used = 0; /* 사용량(used): 초기값으로 0 이용 */
    for (int r = 0; r < CORE_RES_COUNT; r++)
        if (preview.cost[r] > a->session.summary.resources[r]) {
            int n = snprintf(lines + used, sizeof(lines) - used, u8"부족: %s %d개 (필요 %d / 보유 %d)\n", /* n: 초기값으로 snprintf(lines + used, sizeof(lines) - used, u8"부족: %s %d개 (필요 %d / 보유 %d… 이용 */
                             fmt_resource_name(r), preview.cost[r] - a->session.summary.resources[r],
                             preview.cost[r], a->session.summary.resources[r]);
            if (n > 0) /* n > 0 조건에 따라 분기함 */
                used += (size_t)n;
        }
    if (preview.result != CORE_PLACE_OK && preview.result != CORE_PLACE_CANNOT_AFFORD) /* preview.result != CORE_PLACE_OK && preview.result != CORE_PLACE_CANNOT_AFFORD 조건에 따라 분기함 */
        used += (size_t)snprintf(lines + used, sizeof(lines) - used, u8"배치 불가: %s\n",
                                 fmt_place_result(preview.result));
    if (used) { /* used 조건에 따라 분기함 */
        char terrain[4096];
        snprintf(terrain, sizeof(terrain), "%s", a->ui.tooltip);
        size_t prefix = strlen(lines); /* prefix: 초기값으로 문자열 바이트 길이 이용 */
        memcpy(a->ui.tooltip, lines, prefix);
        a->ui.tooltip[prefix++] = '\n';
        size_t length = strlen(terrain), room = sizeof(a->ui.tooltip) - prefix - 1; /* 길이(length): 초기값으로 strlen(terrain), room = sizeof(a->ui.tooltip) - prefix - 1 이용 */
        if (length > room)
            length = room;
        while (length && ((unsigned char)terrain[length] & 0xC0) == 0x80) /* length && ((unsigned char)terrain[length] & 0xC0) == 0x80인 동안 반복함 */
            length--;
        memcpy(a->ui.tooltip + prefix, terrain, length);
        a->ui.tooltip[prefix + length] = 0; /* a->ui.tooltip[prefix + length]: 0 저장 */
        a->ui.tooltip_bad = 2; /* a->ui.tooltip_bad: 2 저장 */
    }
}
