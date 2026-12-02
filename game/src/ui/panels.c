/* panels.c — 제목·설정·저장·연구·거래·주민 관리 화면을 C로 구성합니다. */
#include "app.h"
#include "format.h"
#include "platform.h" /* platform.h의 선언을 이용함 */
#include "render/gpu_bridge.h"
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static Rectangle rect(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; } /* rect: (Rectangle){x, y, w, h} 반환 */
static void command(GameApp *a, int rc, int reason) { game_app_result(a, rc, reason, 0); } /* 명령 관련 처리를 수행함 */
static void cost_text(const CoreBuildingDefView *d, char *text, size_t size) { /* 비용 문자열 관련 처리를 수행함 */
    size_t used = 0; /* 사용량(used): 초기값으로 0 이용 */
    int i;
    text[0] = '\0';
    for (int display = 0; display < CORE_RES_COUNT; display++) { /* int display = 0부터 display < CORE_RES_COUNT 동안 반복함 */
        i = core_expansion_display_resource(display);
        if (d->cost[i] > 0 && used < size) {
            int n = snprintf(text + used, size - used, "%s%s %d", used ? " / " : "", fmt_resource_name(i), /* n: 초기값으로 snprintf 반환값 이용 */
                             d->cost[i]);
            if (n < 0 || (size_t)n >= size - used)
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            used += (size_t)n; /* 사용량(used): (size_t)n 더함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static void hud(GameApp *a) { /* hud 함수의 처리 범위를 정의함 */
    GameUi *u = &a->ui;
    CoreSummaryView *s = &a->session.summary; /* 월드 요약(s): 초기값으로 &a->session.summary 이용 */
    int i;
    char text[160], hint[512];
    float width = (float)GetScreenWidth(); /* 너비(width): 초기값으로 창 너비 이용 */
    ui_box(rect(0, 0, width, 132), UI_BG);
    if (ui_button(u, rect(10, 9, 76, 36), u8"메뉴", 1, 0, u8"Esc: 일시정지 메뉴"))
        game_app_open(a, PANEL_PAUSE); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
    ui_text(u, 100, 16, UI_GOLD, u8"%s · %s", s->castle_name, core_expansion_rank_name(s->rank));
    if (width < 1100)
        DrawTextEx(a->assets.font, /* DrawTextEx 함수를 호출함 */
                   TextFormat(u8"%d년 %s %d일  %02d:%02d", s->year, fmt_season_name(s->season),
                              s->day_of_season, s->minute_of_day / 60, s->minute_of_day % 60),
                   (Vector2){width<=1024?360.0f:100.0f,width<=1024?16.0f:45.0f}, 14, 0, UI_MUTED); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
    else
        ui_small(u, 100, width < 1100 ? 44.0f : 48.0f, UI_MUTED, u8"%d년 %s %d일  %02d:%02d  (시드 %d)",
                 s->year, fmt_season_name(s->season), s->day_of_season, s->minute_of_day / 60, /* ui_small 호출의 후속 인자를 지정함: s->year, fmt_season_name(s->season), s->day_of_season, s->minute_of_d… */
                 s->minute_of_day % 60, s->seed);
    float speed_x=width-298;
    int speed_columns=width<=1024?3:6; /* 속도 열수(speed_columns): 초기값으로 width<=1024?3:6 이용 */
    for(i=0;i<=5;i++) {
        snprintf(text,sizeof(text),i?"%dx":"||",i*(a->test_tools.active?a->test_tools.multiplier:1));
        if(ui_button(u,rect(speed_x+(i%speed_columns)*48,4.0f+(i/speed_columns)*34.0f,42,30),text,1,a->speed==i,u8"스페이스: 정지 · 숫자 1~5: 배속"))a->speed=i; /* ui_button(u,rect(speed_x+(i%speed_columns)*48,4.0f+(i/speed_columns)*34.0f,42,30),text,1,a->spe… 조건에 따라 분기함 */
    }
    game_tutorial_anchor(a,GAME_ANCHOR_UI+CORE_GUIDE_UI_SPEED,rect(speed_x,4,288,30));
    { /* 순서에 맞춰 { 초기 데이터를 배치함 */
        static const char *const labels[] = {u8"영지", u8"연구", u8"거래", u8"고용",
                                             u8"주민", u8"장부", u8"업적"};
        static const GamePanel panels[] = {PANEL_RANK,      PANEL_RESEARCH, PANEL_MARKET,      PANEL_MERCHANT, /* panels[]: 배열·구조체 초기 항목을 지정함 */
                                           PANEL_VILLAGERS, PANEL_LEDGER,   PANEL_ACHIEVEMENTS};
        float menu_x = width <= 1024 ? 10.0f : 540.0f;
        float button_w = (width - menu_x - 8) / 7; /* 버튼 너비(button_w): 초기값으로 (width - menu_x - 8) / 7 이용 */
        if (button_w > 90)
            button_w = 90;
        for (i = 0; i < 7; i++) { /* i = 0부터 i < 7 동안 반복함 */
            Rectangle button = rect(menu_x + i * button_w, 43.0f, button_w - 5, 36);
            if (ui_button(u, button, labels[i], 1, 0, NULL))
                game_app_open(a, panels[i]); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
            if (panels[i] == PANEL_RANK)
                game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_RANK, button);
            else if (panels[i] == PANEL_LEDGER) /* 앞 조건이 아니면 panels[i] == PANEL_LEDGER 조건에 따라 분기함 */
                game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_LEDGER, button); /* 튜토리얼 anchor 처리에 game_tutorial_anchor 함수를 이용함 */
        }
    }
    float hud_font = u->font_size; /* hud 글꼴(hud_font): 초기값으로 u의 글꼴 크기(font_size) 이용 */
    if (width < 1100)
        u->font_size = 14;
    int32_t daily[CORE_RES_COUNT] = {0}; /* daily[CORE_RES_COUNT]: 모든 필드를 0으로 초기화함 */
    core_expansion_daily_requirements(a->session.world, daily);
    for (int display = 0; display < CORE_RES_COUNT; display++) {
        i = core_expansion_display_resource(display); /* i: core_expansion_display_resource 반환값 저장 */
        Texture2D icon = a->assets.resources[i];
        float x = 10 + display % 8 * (width - 20) / 8, ry = 75 + display / 8 * 27.0f;
        if (icon.id) /* icon.id 조건에 따라 분기함 */
            DrawTexturePro(icon, (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                           rect(x, ry, 20, 20), (Vector2){0, 0}, 0, WHITE);
        const char *name = fmt_resource_name(i); /* 이름(name): 초기값으로 fmt_resource_name 반환값 이용 */
        float label_width = MeasureTextEx(a->assets.font, name, u->font_size - 3, 0).x;
        ui_small(u, x + 24, ry + 1, UI_TEXT, "%s", name);
        Color amount_color = daily[i] > 0 && (int64_t)s->resources[i] * 1000 <= daily[i] ? UI_BAD : UI_TEXT; /* 색상(amount_color): 초기값으로 daily[i] > 0 && (int64_t)s->resources[i] * 1000 <= daily[i] ? UI_BAD : UI… 이용 */
        ui_small(u, x + 30 + label_width, ry + 1, amount_color, "%d", s->resources[i]);
        (void)snprintf(hint, sizeof(hint),
                       u8"%s\n어제 변화 %+d / 저장 한도 %d (0은 제한 없음)\n하루 필수 소비 %.2f 이하이면 " /* 일일(daily)의 순서에 맞춰 u8"%s\n어제 변화 %+d / 저장 한도 %d (0은 제한 없음)\n하루 필수 소비 %.2f 이하이면 " 초기 데이터를 배치함 */
                       u8"재고 숫자가 빨강입니다.\n주민 식사·가축 사료·급여·유지비·겨울 난방 기준입니다.",
                       fmt_resource_name(i), s->resource_delta[i], s->resource_capacity[i],
                       daily[i] / 1000.0); /* fmt_resource_name 호출의 후속 인자를 지정함: daily[i] / 1000.0) */
        if (CheckCollisionPointRec(GetMousePosition(), rect(x, ry, (width - 20) / 8, 25)))
            (void)snprintf(u->tooltip, sizeof(u->tooltip), "%s", hint); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    }
    ui_small(u, 10 + 7 * (width - 20) / 8, 96, UI_TEXT, u8"인구%d · 행복%d", s->population,
             s->average_happiness); /* ui_small 호출의 후속 인자를 지정함: s->average_happiness) */
    game_tutorial_anchor(a, GAME_ANCHOR_UI + CORE_GUIDE_UI_RESOURCES, rect(6, 72, width - 12, 56));
    {
        CoreImmigrationView status; /* 처리상태(status) 저장 공간을 선언함 */
        core_expansion_immigration(a->session.world, &status);
        static const char *const labels[] = {u8"재이주 대기",    u8"이주 조건 부족", u8"다음 06시 검사",
                                             u8"이주단 이동 중", u8"특별 이주 대기", u8"개척지 보충"}; /* labels의 순서에 맞춰 u8"이주단 이동 중", u8"특별 이주 대기", u8"개척지 보충"} 초기 데이터를 배치함 */
        char next[96];
        int remaining = status.next_day > s->day ? status.next_day - s->day : 0;
        if (status.status == 0) /* status.status == 0 조건에 따라 분기함 */
            snprintf(next, sizeof(next), u8"이주 대기 %d일", remaining);
        else if (status.status == 4)
            snprintf(next, sizeof(next), u8"특별이주 D-%d", remaining); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        else if (status.status == 5 && status.permanent >= 8)
            snprintf(next, sizeof(next), u8"보충 인원 충족");
        else if (status.status == 5) /* 앞 조건이 아니면 status.status == 5 조건에 따라 분기함 */
            snprintf(next, sizeof(next), u8"보충이주 D-%d", remaining);
        else
            snprintf(next, sizeof(next), "%s", labels[status.status]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        ui_small(u, 10 + 7 * (width - 20) / 8, 115, UI_MUTED, "%s", next);
        if (CheckCollisionPointRec(GetMousePosition(),
                                   rect(10 + 7 * (width - 20) / 8, 96, (width - 20) / 8, 36))) { /* 사각형 처리에 rect 함수를 이용함 */
            snprintf(u->tooltip, sizeof(u->tooltip),
                     u8"%s · 최근 도착 %d일 / 다음 검사 %d일 06시\n행복도 %d/%d · 빈집 %d · 우물 %d/%d · "
                     u8"\n식량 %.1f/%.1f · 특별 이주 %d/2 · 보충 예정 %d일\n부족: %s%s%s%s%s%s", /* labels의 순서에 맞춰 u8"\n식량 %.1f/%.1f · 특별 이주 %d/2 · 보충 예정 %d일\n부족: %s%s%s%s%s%s" 초기 데이터를 배치함 */
                     labels[status.status], status.last_day, status.next_day, status.happiness,
                     status.required_happiness, status.vacant, status.water_served, status.permanent,
                     status.food_available / 1000.0, status.food_needed / 1000.0, status.special_waves, /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                     status.refill_day, status.reasons & 1 ? u8"대기 기간 " : "",
                     status.reasons & 2 ? u8"주거 " : "", status.reasons & 4 ? u8"우물 " : "",
                     status.reasons & 16 ? u8"식량 " : "", status.reasons & 32 ? u8"역병·재난 " : "", /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                     status.reasons & 64 ? u8"행복도" : ""); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
    }
    u->font_size = hud_font; /* u의 글꼴 크기(font_size): hud 글꼴(hud_font) 저장 */
    game_context_cards(a);
}
static void build_bar(GameApp *a) { /* build_bar 함수의 처리 범위를 정의함 */
    static const int groups[] = {1, 7, 9, 10, 11, 15, 8, 12, 3, 5, 13, 14, 17, 16, 4, 6};
    static const char *const names[] = {u8"특수",      u8"주거",   u8"자원", u8"저장·거래", u8"성벽·성문",
                                        u8"의료·위생", u8"도로",   u8"농업", u8"축산",      u8"임업", /* 이름목록(names)의 순서에 맞춰 u8"의료·위생", u8"도로", u8"농업", u8"축산", u8"임업" 초기 데이터를 배치함 */
                                        u8"광업",      u8"어업",   u8"가공", u8"문화·교육", u8"마법",
                                        u8"채렵",      u8"방어탑", u8"군사"};
    static const Color colors[6] = {{133, 127, 121, 255}, {117, 164, 95, 255}, {63, 157, 175, 255}, /* colors[6]: 배열·구조체 초기 항목을 지정함 */
                                    {89, 116, 212, 255},  {161, 75, 199, 255}, {229, 184, 66, 255}};
    GameUi *u = &a->ui;
    float y = GetScreenHeight() - 248.0f, width = (float)GetScreenWidth(), tab = (width - 126) / 8; /* 세로좌표(y): 초기값으로 GetScreenHeight() - 248.0f, width = (float)GetScreenWidth(), tab = (width… 이용 */
    ui_box(rect(0, y, width, 248), UI_BG);
    for (int i = 0; i < 16; i++) {
        Rectangle r = rect(8 + i % 8 * tab, y + 5 + i / 8 * 29, tab - 4, 26); /* 사각형(r): 초기값으로 rect 반환값 이용 */
        if (ui_button(u, r, names[groups[i]], 1, a->category == groups[i], NULL)) {
            a->category = groups[i];
            a->build_scroll = 0; /* a의 build 스크롤(build_scroll): 0 저장 */
        }
        game_tutorial_anchor(a, GAME_ANCHOR_TAB + groups[i], r); /* 튜토리얼 anchor 처리에 game_tutorial_anchor 함수를 이용함 */
    }
    if (ui_button(u, rect(width - 112, y + 5, 104, 26), u8"철거 X", 1, a->demolish,
                  u8"도로 연결을 보존하는 철거")) { /* 색상(colors)의 순서에 맞춰 u8"도로 연결을 보존하는 철거")) { 초기 데이터를 배치함 */
        a->demolish = !a->demolish;
        a->build_type = -1; /* a의 build 종류(build_type): -1 저장 */
    }
    CoreBuildingView *selected = game_building(&a->session, a->selected_building);
    int rotate = a->build_type >= 0 ? a->build_type : selected ? selected->type : -1; /* rotate: 초기값으로 a->build_type >= 0 ? a->build_type : selected ? selected->type : -1 이용 */
    CoreExpansionBuildingInfo info = {0};
    if (rotate >= 0)
        core_expansion_building_info(rotate, &info); /* 건물 종류의 표시 수치를 조회함 */
    int can_rotate =
        rotate >= 0 && rotate != CORE_BLD_KEEP && !(info.flags & (CORE_EXP_WALL | CORE_EXP_ROAD));
    if (ui_button(u, rect(width - 112, y + 34, 104, 26), u8"회전 R", can_rotate, 0, NULL)) { /* ui_button(u, rect(width - 112, y + 34, 104, 26), u8"회전 R", can_rotate, 0, NULL) 조건에 따라 분기함 */
        if (a->build_type >= 0)
            a->rotation = (a->rotation + 1) % 4;
        else if (selected) { /* 앞 조건이 아니면 selected 조건에 따라 분기함 */
            int32_t reason = 0;
            game_app_result(
                a, /* game_app_result 호출의 후속 인자를 지정함: a */
                core_rotate_building(a->session.world, selected->id, (selected->rotation + 1) % 4, &reason),
                reason, 1); /* core_rotate_building 호출의 후속 인자를 지정함: reason, 1) */
        }
    }
    int list[CORE_BLD_COUNT], count = 0; /* int list[CORE_BLD_COUNT], count: 0 저장 */
    for (int order = 0; order < CORE_BLD_COUNT - 1; order++) {
        int type = core_expansion_display_building(order);
        if (type > 0 && a->session.building_defs[type].category == a->category) /* type > 0 && a->session.building_defs[type].category == a->category 조건에 따라 분기함 */
            list[count++] = type;
    }
    int columns = (int)((width - 16 + 8) / 168); /* 열수(columns): 초기값으로 (int)((width - 16 + 8) / 168) 이용 */
    if (columns < 1)
        columns = 1;
    float card = fminf(192, (width - 16 - (columns - 1) * 8) / columns); /* card: 초기값으로 192·(width - 16 - (columns - 1) * 8)… 중 작은 값 이용 */
    int max = count - columns;
    if (max < 0)
        max = 0; /* 최댓값(max): 0 저장 */
    if (a->build_scroll > max)
        a->build_scroll = max;
    float old_font = u->font_size; /* 이전값 글꼴(old_font): 초기값으로 u의 글꼴 크기(font_size) 이용 */
    u->font_size = 15;
    for (int column = 0; column < columns && a->build_scroll + column < count; column++) {
        int type = list[a->build_scroll + column]; /* 종류(type): 초기값으로 list[a->build_scroll + column] 이용 */
        CoreBuildingDefView display = a->session.building_defs[type];
        if (a->test_tools.flags & CORE_TEST_FREE_BUILD)
            memset(display.cost, 0, sizeof(display.cost)); /* display의 비용(cost) 메모리를 0으로 채움 */
        if (a->test_tools.flags & CORE_TEST_INSTANT_BUILD)
            display.build_ticks = 0;
        const CoreBuildingDefView *d = &display; /* d: 초기값으로 display 이용 */
        core_expansion_building_info(type, &info);
        int group = d->required_rank, missing = 0;
        char cost[700], tip[1800], description[512]; /* cost[700]·tip[1800]·description[512] 저장 공간을 선언함 */
        fmt_building_description(a->session.world, type, description, sizeof(description));
        cost_text(d, cost, sizeof(cost));
        for (int r = 0; r < CORE_RES_COUNT; r++) /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
            missing |= a->session.summary.resources[r] < d->cost[r];
        if (a->test_tools.flags & CORE_TEST_FREE_BUILD)
            missing = 0; /* missing: 0 저장 */
        int unlocked =
                a->session.summary.rank >= d->required_rank || (a->test_tools.flags & CORE_TEST_UNLOCK_BUILD),
            locked = core_expansion_build_locked(a->session.world) && /* locked: core_expansion_build_locked(a->session.world) && 저장 */
                     !(a->test_tools.flags & CORE_TEST_FREE_BUILD);
        snprintf(tip, sizeof(tip),
                 u8"%s 해금%s\n%s · 기본 %d×%d칸\n%s\n직원 %d · 공사 %.1f시간 · 유지 %d금/일\n비용: %s\n%s", /* 색상(colors)의 순서에 맞춰 u8"%s 해금%s\n%s · 기본 %d×%d칸\n%s\n직원 %d · 공사 %.1f시간 · 유지 %d금/일\n비용: %s\n%s" 초기 데이터를 배치함 */
                 core_expansion_rank_name(d->required_rank), unlocked ? u8" · 충족" : u8" · 등급 부족",
                 info.name, d->w, d->h, description, d->worker_slots, d->build_ticks / 6.0, d->upkeep, cost,
                 locked    ? u8"습격 중 건설 불가" /* core_expansion_rank_name 호출의 후속 인자를 지정함: locked ? u8"습격 중 건설 불가" */
                 : missing ? u8"건설 재료 부족"
                           : u8"배치 시 지형·도로·시야를 다시 검사합니다.");
        Rectangle r = rect(8 + column * (card + 8), y + 66, card, 148); /* 사각형(r): 초기값으로 rect 반환값 이용 */
        game_tutorial_anchor(a, GAME_ANCHOR_CARD + type, r);
        Color fill = colors[group < 0 ? 0 : group];
        DrawRectangleRounded(r, .08f, 4, Fade(fill, .18f)); /* DrawRectangleRounded 함수를 호출함 */

        Rectangle source = {0};
        Texture2D texture = game_building_preview(a, type, &source);
        float scale = fminf((r.width - 22) / source.width, 67 / source.height); /* 배율(scale): 초기값으로 (r.width - 22) / source.width·67 / source.height 중 작은 값 이용 */
        DrawTexturePro(texture, source,
                       rect(r.x + (r.width - source.width * scale) / 2, r.y + 5, source.width * scale,
                            source.height * scale), /* rect 호출의 후속 인자를 지정함: source.height * scale) */
                       (Vector2){0, 0}, 0, WHITE);
        ui_wrap(u, rect(r.x + 7, r.y + 74, r.width - 14, 23), UI_TEXT, info.name);
        float cx = r.x + 8, cy = r.y + 92; /* cx: 초기값으로 r.x + 8, cy = r.y + 92 이용 */
        for (int order = 0; order < CORE_RES_COUNT; order++) {
            int resource = core_expansion_display_resource(order);
            if (!d->cost[resource]) /* !d->cost[resource] 조건에 따라 분기함 */
                continue;
            char amount[24];
            snprintf(amount, sizeof(amount), "%d", d->cost[resource]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            float need = 20 + MeasureTextEx(a->assets.font, amount, 12, 0).x + 8;
            if (cx + need > r.x + r.width - 5) {
                cx = r.x + 8; /* cx: r.x + 8 저장 */
                cy += 18;
            }
            Texture2D icon = a->assets.resources[resource]; /* 텍스처(icon): 초기값으로 a->assets.resources[resource] 이용 */
            DrawTexturePro(icon, rect(0, 0, (float)icon.width, (float)icon.height), rect(cx, cy, 16, 16),
                           (Vector2){0, 0}, 0, WHITE);
            DrawTextEx(a->assets.font, amount, (Vector2){cx + 19, cy + 2}, 12, 0, /* DrawTextEx 함수를 호출함 */
                       a->session.summary.resources[resource] < d->cost[resource] ? UI_BAD : UI_TEXT);
            cx += need; /* cx: 필요량(need) 더함 */
        }
        if (!unlocked)
            DrawRectangleRounded(r, .08f, 4, (Color){19, 25, 35, 115}); /* DrawRectangleRounded 함수를 호출함 */
        DrawRectangleLinesEx(r, a->build_type == type ? 3.0f : 1.5f, fill);

        if (CheckCollisionPointRec(GetMousePosition(), r)) {
            snprintf(u->tooltip, sizeof(u->tooltip), "%s", tip); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            u->tooltip_bad = !unlocked;
            if (!u->input_blocked && !u->consumed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
                u->consumed = 1; /* u의 consumed: 1 저장 */
                if (unlocked && !locked) {
                    a->build_type = type;
                    a->demolish = 0; /* a의 철거(demolish): 0 저장 */
                } else
                    game_app_notice(a, locked ? u8"습격 중 건설 불가" : u8"해금 등급 부족"); /* 화면에 표시할 알림 문구를 등록함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    u->font_size = old_font;
    if (ui_button(u, rect(width - 84, y + 218, 34, 25), "<", a->build_scroll > 0, 0, NULL))
        a->build_scroll--; /* a->build_scroll--를 1 감소시킴 */
    if (ui_button(u, rect(width - 44, y + 218, 34, 25), ">", a->build_scroll < max, 0, NULL))
        a->build_scroll++;
    if (a->build_type >= 0) /* a->build_type >= 0 조건에 따라 분기함 */
        ui_small(u, 12, y + 224, UI_GOLD, u8"%s · R 회전 · 좌클릭 배치 · 우클릭 취소",
                 core_expansion_building_name(a->build_type));
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        ui_small(u, 12, y + 224, UI_MUTED, u8"WASD 이동 · 휠 확대 · V 주민 · F1 도움말");
}
static void inspector(GameApp *a) { /* inspector 함수의 처리 범위를 정의함 */
    float x = GetScreenWidth() - 340.0f, y = 145, width = 326;
    float battle_height = game_battle_header_height(a);
    y += battle_height; /* 세로좌표(y): 전투 높이(battle_height) 더함 */
    GameUi *u = &a->ui;
    GameSession *s = &a->session;
    CoreBuildingView *b = game_building(s, a->selected_building); /* 건물 조회값(b): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
    CoreVillagerView *v = game_villager(s, a->selected_villager);
    int blocked = u->input_blocked;
    Rectangle viewport = rect(x - 6, 135 + battle_height, 346, GetScreenHeight() - 388.0f - battle_height); /* 사각형(viewport): 초기값으로 rect 반환값 이용 */
    ui_box(viewport, UI_PANEL);
    if (CheckCollisionPointRec(GetMousePosition(), viewport)) {
        a->inspector_scroll -= (int)(GetMouseWheelMove() * 50); /* a의 inspector 스크롤(inspector_scroll): (int)(GetMouseWheelMove() * 50) 뺌 */
        if (a->inspector_scroll < 0)
            a->inspector_scroll = 0;

    } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        u->input_blocked = 1;
    y -= a->inspector_scroll;
    /* 직원 조작은 긴 생산·상세 내용과 분리한 상단 고정 행에 표시함 */
    int staff_actions=b && s->building_defs[b->type].worker_slots && a->build_type<0;
    int forecast_action=b && b->type==CORE_BLD_OBSERVATORY && a->build_type<0;
    float action_height=viewport.height<100?28.0f:34.0f; /* 작은 화면·결전 HUD에서도 조작 행을 보임 */
    float stride=action_height+8;
    float controls=(staff_actions?stride:0)+(forecast_action?stride:0);
    y+=controls; /* 고정 조작 행 아래에서 상세 스크롤을 시작함 */
    ui_clip_begin((int)viewport.x,(int)(viewport.y+controls),(int)viewport.width,
                  (int)fmaxf(1,viewport.height-controls));

    if (a->build_type >= 0 && !a->demolish) { /* a->build_type >= 0 && !a->demolish 조건에 따라 분기함 */
        CoreExpansionBuildingInfo info; /* 정보(info) 저장 공간을 선언함 */
        core_expansion_building_info(a->build_type, &info);
        CoreBuildingView candidate = {0};
        candidate.type = a->build_type; /* candidate의 종류(type): a의 build 종류(build_type) 저장 */
        candidate.x = a->build_preview_x;
        candidate.y = a->build_preview_y;
        candidate.rotation = a->rotation; /* candidate의 회전방향(rotation): a의 회전방향(rotation) 저장 */
        candidate.w = (a->rotation & 1) ? info.h : info.w;
        candidate.h = (a->rotation & 1) ? info.w : info.h;
        candidate.state = CORE_BSTATE_ACTIVE; /* candidate의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
        candidate.worker_slots = info.workers;
        candidate.job_field = info.job_field;
        ui_text(u, x + 8, y, UI_GOLD, u8"%s · 건설 후보", info.name); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
        y += 40;
        y = game_facility_details(a, &candidate, x + 8, y, width - 24);
    } else if (game_ui_merchant_details(a, x + 8, &y, width - 24)) { /* 앞 조건이 아니면 game_ui_merchant_details(a, x + 8, &y, width - 24) 조건에 따라 분기함 */
    } else if (game_unit_details(a, x + 8, &y, width - 24)) {
    } else if (b) {
        ui_text(u, x + 8, y, UI_GOLD, "%s #%d", core_expansion_building_name(b->type), b->type_serial); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
        y += 40;
        ui_small(u, x + 8, y, UI_TEXT, u8"체력 %d/%d · 거주 %d/%d", b->hp, b->max_hp, b->residents,
                 b->resident_slots); /* ui_small 호출의 후속 인자를 지정함: b->resident_slots) */
        y += 30;
        const CoreBuildingDefView *def=&s->building_defs[b->type]; /* 실제 점유와 신규 규격을 구분함 */
        int expected_w=(b->rotation&1)?def->h:def->w,expected_h=(b->rotation&1)?def->w:def->h;
        if(b->w!=expected_w || b->h!=expected_h) {
            ui_wrap(u,rect(x+8,y,width-24,62),UI_MUTED, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                TextFormat(u8"기존 점유 %d×%d · 신규 %d×%d\n공간 확보 후 회전·재건설 시 적용",b->w,b->h,expected_w,expected_h));
            y+=68; /* 충돌 때문에 보존한 이전 광산의 크기를 안내함 */
        } else {
            ui_small(u,x+8,y,UI_MUTED,u8"점유 %d×%d칸",b->w,b->h);y+=26; /* 작은 글씨로 안내 문구를 표시함 */
        }
        y = game_production_details(a,b,x+8,y,width-24);
        y = game_ui_services_details(a, b, x + 8, y, width - 24); /* 세로좌표(y): game_ui_services_details 반환값 저장 */
        y = game_facility_details(a, b, x + 8, y, width - 24);
        {
            char description[512]; /* description[512] 저장 공간을 선언함 */
            fmt_building_description(s->world, b->type, description, sizeof(description));
            ui_wrap(u, rect(x + 8, y, width - 24, 115), UI_MUTED, description);
            y += 120; /* 세로좌표(y): 120 더함 */
            if (b->type == CORE_BLD_KEEP)
                ui_small(u, x + 8, y, UI_TEXT, u8"정면 고정 · 유지비 %d금/일", b->upkeep);
            else if (b->kind_flags & CORE_EXP_WALL) /* 앞 조건이 아니면 b->kind_flags & CORE_EXP_WALL 조건에 따라 분기함 */
                ui_small(u, x + 8, y, UI_TEXT, u8"주변 벽 자동 연결 · 유지비 %d금/일", b->upkeep);
            else
                ui_small(u, x + 8, y, UI_TEXT, u8"회전 %d° · 유지비 %d금/일", b->rotation * 90, b->upkeep); /* 작은 글씨로 안내 문구를 표시함 */
            y += 32;
            if (b->type == CORE_BLD_SMELTER) {
                int mode; /* 모드(mode) 저장 공간을 선언함 */
                for (mode = 0; mode < 2; mode++)
                    if (ui_button(u, rect(x + 8 + mode * 150, y, 145, 34),
                                  mode ? u8"금괴 모드" : u8"철괴 모드", 1, b->mode == mode, /* if의 조건식에 mode ? u8"금괴 모드" : u8"철괴 모드", 1, b->mode == mode 항목을 결합함 */
                                  u8"하루 한 번 변경합니다."))
                        command(a, core_expansion_set_smelter(s->world, b->id, mode), 0);
                y += 42; /* 세로좌표(y): 42 더함 */
            }
            if (core_expansion_livestock_capacity(b->type)) {
                static const int kinds[7] = {7, 9, 8, 10, 32, 33, 34}; /* kinds[7]: 배열·구조체 초기 항목을 지정함 */
                int counts[7] = {0}, total = 0;
                for (int n = 0; n < s->animal_count; n++)
                    if (s->animals[n].alive && s->animals[n].owner == b->id) /* s->animals[n].alive && s->animals[n].owner == b->id 조건에 따라 분기함 */
                        for (int k = 0; k < 7; k++)
                            if (s->animals[n].kind == kinds[k]) {
                                counts[k]++; /* counts[k]를 1 증가시킴 */
                                total++;
                            }
                ui_small(u, x + 8, y, UI_TEXT, u8"실제 가축 %d/%d", total, /* 작은 글씨로 안내 문구를 표시함 */
                         core_expansion_livestock_capacity(b->type));
                y += 28;
                for (int k = 0; k < 7; k++) { /* int k = 0부터 k < 7 동안 반복함 */
                    CoreLivestockInfo data;
                    CoreAnimalInfo species;
                    core_expansion_livestock_info(kinds[k], b->type, &data); /* 가축 정보 처리에 core_expansion_livestock_info 함수를 이용함 */
                    core_expansion_animal_info(kinds[k], &species);
                    if (counts[k]) {
                        int young = 0, age = 0; /* young: 초기값으로 0, age = 0 이용 */
                        for (int n = 0; n < s->animal_count; n++)
                            if (s->animals[n].alive && s->animals[n].owner == b->id &&
                                s->animals[n].kind == kinds[k]) { /* if의 조건식에 s->animals[n].kind == kinds[k]) { 항목을 결합함 */
                                young += s->animals[n].age < data.mature_days;
                                if (s->animals[n].age > age)
                                    age = s->animals[n].age; /* age: s->animals[n].age 저장 */
                            }
                        ui_small(u, x + 8, y, UI_MUTED, u8"%s 새끼%d/성체%d · %d/%d일", species.name, young,
                                 counts[k] - young, age, data.life_days); /* ui_small 호출의 후속 인자를 지정함: counts[k] - young, age, data.life_days) */
                        y += 23;
                        ui_small(u, x + 8, y, UI_MUTED, u8"번식 %.2f/%d일 · 다음%d마리%s",
                                 b->breeding_progress[data.slot] / 1000.0, data.period_days, data.babies, /* ui_small 호출의 후속 인자를 지정함: b->breeding_progress[data.slot] / 1000.0, data.period_days, data.babi… */
                                 data.allowed ? "" : u8" (기존 보유분만 유지)");
                        y += 23; /* 세로좌표(y): 23 더함 */
                    }
                }
                ui_small(u, x + 8, y, UI_MUTED, u8"지급 사료 %.3f · 실제 효율 %.2f", b->feed_milli / 1000.0, /* 작은 글씨로 안내 문구를 표시함 */
                         b->labor_milli / 1000.0);
                y += 28;
                int button = 0; /* 버튼 순서(button): 초기값으로 0 이용 */
                for (int k = 0; k < 7; k++) {
                    CoreLivestockInfo data;
                    CoreAnimalInfo species; /* 동물종 정보(species) 저장 공간을 선언함 */
                    core_expansion_livestock_info(kinds[k], b->type, &data);
                    if (!data.allowed)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    core_expansion_animal_info(kinds[k], &species);
                    char label[80];
                    snprintf(label, sizeof(label), u8"%s %d금", species.name, data.price); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                    if (ui_button(
                            u, rect(x + 8 + button % 2 * 150, y + button / 2 * 40, 145, 34), label,
                            s->summary.resources[CORE_RES_GOLD] >= data.price && /* if의 조건식에 s->summary.resources[CORE_RES_GOLD] >= data.price && 항목을 결합함 */
                                total < (core_expansion_livestock_capacity(b->type)),
                            0,
                            u8"새끼를 구매합니다. 사료를 먼저 지불하며 종별 성숙/번식/노화 규칙을 따릅니다.")) /* counts의 순서에 맞춰 u8"새끼를 구매합니다. 사료를 먼저 지불하며 종별 성숙/번식/노화 규칙을 따릅니다.")) 초기 데이터를 배치함 */
                        command(a, core_expansion_buy_animal(s->world, b->id, kinds[k]), 0);
                    button++; /* 버튼 순서(button)를 1 증가시킴 */
                }
                y += ((button + 1) / 2) * 40 + 8; /* 세로좌표(y): ((button + 1) / 2) * 40 + 8 더함 */
            }
        }
        if (b->state == CORE_BSTATE_CONSTRUCTING) { /* b->state == CORE_BSTATE_CONSTRUCTING 조건에 따라 분기함 */
            ui_bar(rect(x + 8, y, width - 24, 12), b->build_progress / (float)b->build_total, UI_GOLD);
            y += 30; /* 세로좌표(y): 30 더함 */
        }
        if (b->hp < b->max_hp) {
            int32_t reason = 0; /* 사유(reason): 초기값으로 0 이용 */
            int32_t costs[CORE_RES_COUNT] = {0};
            core_get_repair_cost(s->world, b->id, costs, CORE_RES_COUNT);
            float cx = x + 8; /* cx: 초기값으로 x + 8 이용 */
            for (int order = 0; order < CORE_RES_COUNT; order++) {
                int r = core_expansion_display_resource(order);
                if (!costs[r]) /* !costs[r] 조건에 따라 분기함 */
                    continue;
                if (cx + 135 > x + width - 12) {
                    cx = x + 8; /* cx: x + 8 저장 */
                    y += 25;
                }
                Texture2D icon = a->assets.resources[r]; /* 텍스처(icon): 초기값으로 a->assets.resources[r] 이용 */
                DrawTexturePro(icon, rect(0, 0, (float)icon.width, (float)icon.height), rect(cx, y, 18, 18),
                               (Vector2){0, 0}, 0, WHITE);
                ui_small(u, cx + 23, y, s->summary.resources[r] < costs[r] ? UI_BAD : UI_TEXT, "%d / %d", /* 작은 글씨로 안내 문구를 표시함 */
                         costs[r], s->summary.resources[r]);
                cx += 135; /* cx: 135 더함 */
            }
            y += 28;
            if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"수리", /* ui_button(u, rect(x + 8, y, width - 24, 36), u8"수리" 조건에 따라 분기함 */
                          !s->summary.raid_id && b->state != CORE_BSTATE_CONSTRUCTING, 0,
                          u8"수리 비용은 필요한 자재에 비례합니다.")) {
                int rc = core_repair(s->world, b->id, &reason); /* rc: 초기값으로 core_repair 반환값 이용 */
                command(a, rc, reason);
            }
            y += 44; /* 세로좌표(y): 44 더함 */
        }
        if (b->type != CORE_BLD_KEEP &&
            ui_button(u, rect(x + 8, y, width - 24, 36), u8"철거 (비용 절반 환불)", 1, 0, NULL)) /* 버튼을 그리고 클릭 여부를 읽음 */
            command(a, core_demolish(s->world, b->id), 0);
    } else if (v) {
        if (a->profile_home) { /* a->profile_home 조건에 따라 분기함 */
            if (ui_button(u, rect(x + 8, y, width - 24, 32), u8"거주 건물로 돌아가기", 1, 0, NULL)) {
                int home = a->profile_home;
                a->profile_home = 0; /* a의 기준점 집(profile_home): 0 저장 */
                game_select(a, 1, home);
            }
            y += 42; /* 세로좌표(y): 42 더함 */
        }
        y = game_person_details(a, v, x + 8, y, width - 24);
        if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"일터 직접 선택", 1, 0, NULL)) /* ui_button(u, rect(x + 8, y, width - 24, 36), u8"일터 직접 선택", 1, 0, NULL) 조건에 따라 분기함 */
            game_app_open(a, PANEL_ASSIGN);
        y += 44;
        if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"일터에서 빼기", v->workplace_id != 0, 0, NULL)) /* ui_button(u, rect(x + 8, y, width - 24, 36), u8"일터에서 빼기", v->workplace_id != 0, 0, NULL) 조건에 따라 분기함 */
            command(a, core_unassign_worker(s->world, v->id), 0);
        y += 44;
        if (ui_button(u, rect(x + 8, y, width - 24, 36), u8"자동 배치에 맡기기", 1, 0, NULL)) /* ui_button(u, rect(x + 8, y, width - 24, 36), u8"자동 배치에 맡기기", 1, 0, NULL) 조건에 따라 분기함 */
            command(a, core_release_worker(s->world, v->id), 0);
        y += 44;
        CoreExileView check; /* 검사(check) 저장 공간을 선언함 */
        core_expansion_can_expel(s->world, v->id, &check);
        const char *why = check.reason == CORE_EXILE_FLOOR8
                              ? u8"영구 주민은 떠날 예정인 인원을 제외해도 8명 이상이어야 합니다." /* core_expansion_can_expel 호출의 후속 인자를 지정함: ? u8"영구 주민은 떠날 예정인 인원을 제외해도 8명 이상이어야 합니다." */
                          : check.reason == CORE_EXILE_NO_PATH ? u8"지도 경계까지 걸어갈 경로가 없습니다."
                          : check.reason ? u8"이미 떠나는 주민이거나 추방할 수 없습니다."
                                         : u8"일터와 주거를 해제하고 실제로 영지를 떠납니다."; /* core_expansion_can_expel 호출의 후속 인자를 지정함: : u8"일터와 주거를 해제하고 실제로 영지를 떠납니다." */
        if (CheckCollisionPointRec(GetMousePosition(), rect(x + 8, y, width - 24, 36)))
            snprintf(u->tooltip, sizeof(u->tooltip), "%s", why);
        if (ui_color_button(u, rect(x + 8, y, width - 24, 36), u8"추방", !check.reason, 0, UI_BAD)) { /* ui_color_button(u, rect(x + 8, y, width - 24, 36), u8"추방", !check.reason, 0, UI_BAD) 조건에 따라 분기함 */
            a->confirm_action = 5;
            a->confirm_entity = v->id;
            snprintf( /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                a->confirm_text, sizeof(a->confirm_text),
                u8"%s 주민을 추방하시겠습니까? 승인 후 일터와 주거가 해제되며 영지 경계까지 걸어서 떠납니다.",
                v->name); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            game_app_open(a, PANEL_CONFIRM);
        }
        DrawRectangleLinesEx(rect(x + 8, y, width - 24, 36), 1, UI_BAD); /* 지정 두께로 사각형 테두리를 그림 */
    } else {
        ui_text(u, x + 8, y, UI_GOLD, u8"성채 안내");
        y += 40; /* 세로좌표(y): 40 더함 */
        if (a->tutorial.active && !a->tutorial.view.finished)
            ui_wrap(u, rect(x + 8, y, width - 24, 220), UI_TEXT,
                    u8"튜토리얼 중입니다. 왼쪽 아래 안내를 따라 하세요. 할 일이 있는 단추와 지도 자리는 " /* costs의 순서에 맞춰 u8"튜토리얼 중입니다. 왼쪽 아래 안내를 따라 하세요. 할 일이 있는 단추와 지도 자리는 " 초기 데이터를 배치함 */
                    u8"금색 테두리로 깜빡입니다.\n\n업적 창에서 영지 성장 목표도 확인할 수 있습니다.");
        else
            ui_wrap(u, rect(x + 8, y, width - 24, 220), UI_TEXT, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                    u8"벌목지·채집장·텃밭으로 시작하고 막사와 우물을 마련하세요. 원목과 가공 목재는 "
                    u8"다릅니다.\n\n촌락부터 제재소·경작지·저장고를 도로로 연결해 확장하세요. 주민이 일터에 "
                    u8"도착해야 생산합니다."); /* costs의 순서에 맞춰 u8"도착해야 생산합니다.") 초기 데이터를 배치함 */
        y += 230;
        if (ui_button(u, rect(x + 8, y, width - 24, 38), u8"업적과 성장 가이드 보기", 1, 0, NULL))
            game_app_open(a, PANEL_ACHIEVEMENTS); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
    }
    int max_scroll = (int)fmaxf(0, y + a->inspector_scroll - viewport.y - viewport.height + 24);
    if (a->inspector_scroll > max_scroll) /* a->inspector_scroll > max_scroll 조건에 따라 분기함 */
        a->inspector_scroll = max_scroll;
    ui_clip_end();
    u->input_blocked = blocked; /* 상세 내용의 임시 입력 차단을 조작 행에 넘기지 않음 */
    float action_y=viewport.y+4;
    float action_font=u->font_size;u->font_size=fminf(action_font,20); /* 버튼 문구의 잘림을 방지함 */
    if(staff_actions) {
        int ready=b->state==CORE_BSTATE_ACTIVE; /* 공사 중에도 조작 행을 표시하되 배치는 대기함 */
        DrawRectangleRec(rect(viewport.x,viewport.y,viewport.width,stride),UI_PANEL);
        if(ui_button(u,rect(x+8,action_y,108,action_height),b->auto_assign?u8"자동: 켜짐":u8"자동: 꺼짐",ready,0,NULL))
            command(a,core_set_auto_assign(s->world,b->id,!b->auto_assign),0); /* 자동 배정 상태를 변경함 */
        if(ui_button(u,rect(x+122,action_y,width-138,action_height),u8"일꾼 직접 배치",ready,0,
                     ready?u8"현재 일터·능률을 비교해 직원을 배치합니다.":u8"공사 완료 후 배치할 수 있습니다."))
            game_app_open(a,PANEL_ASSIGN); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
        action_y+=stride; /* 천문대 예보 버튼은 직원 행 바로 아래에 표시함 */
    }
    if(forecast_action && ui_button(u,rect(x+8,action_y,width-24,action_height),u8"사건 예보 목록",1,0,NULL)) {
        a->forecast_scroll=0; /* a의 예보 스크롤(forecast_scroll): 0 저장 */
        game_app_open(a,PANEL_FORECAST); /* 예보를 독립 스크롤 목록으로 엶 */
    }
    u->input_blocked = blocked; /* u의 입력 막힘(input_blocked): 막힘(blocked) 저장 */
    u->font_size=action_font; /* 나머지 UI의 글꼴 크기를 복구함 */
}
static void notices(GameApp *a) { /* 알림목록 관련 처리를 수행함 */
    float bottom = fminf(GetScreenHeight() - 104.0f, GetScreenHeight() - 248.0f - 12); /* 하단(bottom): 초기값으로 GetScreenHeight() - 104.0f·GetScreenHeight() - 248.0f - 12 중 작은 값 이용 */
    float y = bottom;
    int shown = 0;
    a->notice_top = a->notice_bottom = (int)bottom; /* a의 알림 상단(notice_top): a->notice_bottom = (int)bottom 저장 */
    for (int i = a->notice_count - 1; i >= 0 && shown < (a->message[0] ? 2 : 3); i--) {
        GameNotice *n = &a->notices[i];
        if (n->age > 16) /* n->age > 16 조건에 따라 분기함 */
            continue;
        float height = 44;
        y -= height; /* 세로좌표(y): 높이(height) 뺌 */
        if (y < 136 + a->status_height)
            break;
        Rectangle area = rect(12, y, 390, height); /* 사각형(area): 초기값으로 rect 반환값 이용 */
        if (a->toast_area_count < 8)
            a->toast_areas[a->toast_area_count++] = area;
        ui_box(area, Fade(UI_PANEL, n->age > 13 ? (16 - n->age) / 3 : .94f)); /* 패널의 바탕과 테두리를 그림 */
        ui_wrap(&a->ui, rect(22, y + 5, 370, 34), UI_TEXT, n->text);
        if (CheckCollisionPointRec(GetMousePosition(), area)) {
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", n->text); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            if (a->panel == PANEL_NONE && !a->raid_alert_id && n->has_position &&
                IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
                a->camera.target = (Vector2){(n->x + .5f) * 16, (n->y + .5f) * 16}; /* a->camera.target: (Vector2){(n->x + .5f) * 16, (n->y + .5f) * 16} 저장 */
        }
        y -= 6;
        shown++; /* shown를 1 증가시킴 */
        a->notice_top = (int)y; /* a의 알림 상단(notice_top): (int)y 저장 */
    }
}
static int row_button(GameApp *a, Rectangle box, float *y, const char *label, int enabled) { /* 행 버튼 관련 처리를 수행함 */
    int pressed = ui_button(&a->ui, rect(box.x + 32, *y, box.width - 64, 42), label, enabled, 0, NULL);
    *y += 52;
    return pressed; /* pressed 반환 */
}
static Rectangle modal(GameApp *a, const char *title, float wanted_width, float wanted_height) { /* modal 함수의 처리 범위를 정의함 */
    float w = fminf(wanted_width, GetScreenWidth() - 40.0f), /* 너비(w): 초기값으로 wanted_width·GetScreenWidth() - 40.0f 중 작은 값 이용 */
          h = fminf(wanted_height, GetScreenHeight() - 40.0f);
    Rectangle box = rect((GetScreenWidth() - w) / 2, (GetScreenHeight() - h) / 2, w, h);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){10, 9, 16, 185}); /* 단색 사각형을 그림 */
    ui_box(box, UI_PANEL);
    ui_text(&a->ui, box.x + 28, box.y + 20, UI_GOLD, "%s", title);
    if (a->panel != PANEL_TITLE && /* a->panel != PANEL_TITLE && 조건에 따라 분기함 */
        ui_button(&a->ui, rect(box.x + box.width - 68, box.y + 12, 48, 34), u8"닫기", 1, 0, NULL))
        game_app_close(a);
    return box; /* 사각형(box) 반환 */
}
static void leave(GameApp *a, int action) { /* leave 함수의 처리 범위를 정의함 */
    int rc = game_app_save(a, 0); /* rc: 초기값으로 game_app_save 반환값 이용 */
    if (rc < 0 && a->in_game && a->session.summary.outcome != CORE_OUTCOME_LOST && !a->automated) {
        a->confirm_action = action;
        (void)snprintf(a->confirm_text, sizeof(a->confirm_text), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                       u8"자동 저장을 할 수 없습니다. %s\n저장되지 않은 진행을 남기고 %s?",
                       fmt_result_message(rc), action == 1 ? u8"제목으로 돌아갈까요" : u8"종료할까요");
        game_app_open(a, PANEL_CONFIRM); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
        return;
    }
    if (action == 1) { /* action == 1 조건에 따라 분기함 */
        a->in_game = 0;
        a->panel = PANEL_TITLE;
        a->speed = 0; /* a의 속도(speed): 0 저장 */
    } else
        a->quit = 1; /* a의 quit: 1 저장 */
}
static void pause_menu(GameApp *a) { /* pause 메뉴 관련 처리를 수행함 */
    Rectangle b = modal(a, u8"일시정지", 620, 620); /* 사각형(b): 초기값으로 modal 반환값 이용 */
    float y = b.y + 82;
    if (row_button(a, b, &y, u8"계속하기", 1))
        game_app_close(a); /* 앱 닫기 처리에 game_app_close 함수를 이용함 */
    if (a->test_tools.active && row_button(a, b, &y, u8"창작 도구 (F10)", 1))
        game_test_tools_open(a);
    if (row_button(a, b, &y, u8"저장하기", !a->session.summary.raid_id)) /* row_button(a, b, &y, u8"저장하기", !a->session.summary.raid_id) 조건에 따라 분기함 */
        game_app_open(a, PANEL_SAVE);
    if (row_button(a, b, &y, u8"불러오기", 1))
        game_app_open(a, PANEL_LOAD); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
    if (row_button(a, b, &y, u8"설정", 1))
        game_app_open(a, PANEL_SETTINGS);
    if (row_button(a, b, &y, u8"도움말", 1)) /* row_button(a, b, &y, u8"도움말", 1) 조건에 따라 분기함 */
        game_app_open(a, PANEL_HELP);
    if (row_button(a, b, &y, u8"제목 화면", 1))
        leave(a, 1); /* leave 함수를 호출함 */
    if (row_button(a, b, &y, u8"게임 종료", 1))
        leave(a, 2); /* leave 함수를 호출함 */
}
static void slots(GameApp *a, int saving) { /* 슬롯들 관련 처리를 수행함 */
    Rectangle b = modal(a, saving ? u8"저장하기" : u8"불러오기", 1000, 610); /* 사각형(b): 초기값으로 modal 반환값 이용 */
    float y = b.y + 102;
    int slot;
    for (slot = saving ? 1 : 0; slot <= 3; slot++) { /* slot = saving ? 1 : 0부터 slot <= 3 동안 반복함 */
        char path[GAME_PATH_BYTES], summary[512], label[600];
        CoreSaveInfoView info;
        int ok, backup = 0; /* int ok, backup: 0 저장 */
        game_app_slot_path(a, slot, 0, path);
        ok = core_peek_save(path, a->session.defs, &info) == CORE_OK;
        if (ok) /* ok 조건에 따라 분기함 */
            (void)snprintf(summary, sizeof(summary), u8"%s · %d년 %s · %d일 %02d:%02d · %s · %d명",
                           info.castle_name, info.year, fmt_season_name(info.season), info.day,
                           info.minute_of_day / 60, info.minute_of_day % 60, /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                           core_expansion_rank_name(info.rank), info.population);
        else {
            (void)snprintf(summary, sizeof(summary), "%s", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                           info.result == CORE_ERR_FILE_OPEN ? u8"빈 슬롯" : fmt_result_message(info.result));
            game_app_slot_path(a, slot, 1, path);
            backup = core_peek_save(path, a->session.defs, &info) == CORE_OK; /* backup: core_peek_save(path, a->session.defs, &info) == CORE_OK 저장 */
        }
        (void)snprintf(label, sizeof(label), u8"%s%d · %s%s", slot ? u8"슬롯 " : u8"자동 저장 ", slot,
                       summary, backup ? u8" (예비 파일 있음)" : ""); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        if (ui_button(&a->ui, rect(b.x + 28, y, b.width - 56, 80), label, saving || ok || backup, 0, NULL)) {
            if (saving) {
                game_app_slot_path(a, slot, 0, path); /* 앱 슬롯 이동경로 처리에 game_app_slot_path 함수를 이용함 */
                if (platform_file_exists(path)) {
                    a->confirm_action = 4;
                    a->backup_slot = slot; /* a의 backup 슬롯(backup_slot): 슬롯(slot) 저장 */
                    (void)snprintf(a->confirm_text, sizeof(a->confirm_text),
                                   u8"슬롯 %d의 이전 저장을 덮어쓸까요? 이전 파일은 .bak으로 남습니다.",
                                   slot); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                    game_app_open(a, PANEL_CONFIRM);
                } else
                    (void)game_app_save(a, slot); /* 앱 처리를 저장함 (game_app_save) */
            } else
                (void)game_app_load(a, slot, !ok && backup); /* 앱 처리를 불러옴 (game_app_load) */
        }
        y += 96; /* 세로좌표(y): 96 더함 */
    }
    ui_small(&a->ui, b.x + 28, b.y + b.height - 50, UI_MUTED,
             u8"전투 중 상태도 저장합니다. 현재 저장 스키마 %d", CORE_SAVE_VERSION); /* costs의 순서에 맞춰 u8"전투 중 상태도 저장합니다. 현재 저장 스키마 %d", CORE_SAVE_VERSION) 초기 데이터를 배치함 */
}
static void settings(GameApp *a) { /* settings 함수의 처리 범위를 정의함 */
    Rectangle b = modal(a, u8"설정", 760, 610); /* 사각형(b): 초기값으로 modal 반환값 이용 */
    GameUi *u = &a->ui;
    float x = b.x + 32, y = b.y + 86;
    char label[120]; /* label[120] 저장 공간을 선언함 */
    ui_text(u, x, y, UI_TEXT, u8"전체 음량 %d%%", (int)(a->settings.master_volume * 100));
    y += 36;
    ui_slider(u, rect(x, y, b.width - 64, 34), &a->settings.master_volume); /* ui_slider 함수를 호출함 */
    y += 58;
    ui_text(u, x, y, UI_TEXT, u8"효과음 %d%%", (int)(a->settings.sfx_volume * 100));
    y += 36; /* 세로좌표(y): 36 더함 */
    ui_slider(u, rect(x, y, b.width - 64, 34), &a->settings.sfx_volume);
    y += 56;
    (void)snprintf(label, sizeof(label), u8"전체 화면: %s", a->settings.fullscreen ? u8"켜짐" : u8"꺼짐"); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    if (row_button(a, b, &y, label, 1)) {
        ToggleFullscreen();
        a->settings.fullscreen = IsWindowFullscreen(); /* a->settings.fullscreen: IsWindowFullscreen 반환값 저장 */
    }
    (void)snprintf(label, sizeof(label), u8"가장자리 스크롤: %s",
                   a->settings.edge_scroll ? u8"켜짐" : u8"꺼짐"); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    if (row_button(a, b, &y, label, 1))
        a->settings.edge_scroll = !a->settings.edge_scroll;
    (void)snprintf(label, sizeof(label), u8"글자 크기: %s", a->settings.ui_scale == 2 ? u8"크게" : u8"기본"); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    if (row_button(a, b, &y, label, 1))
        a->settings.ui_scale = a->settings.ui_scale == 2 ? 1 : 2;
    if (a->assets.audio_ready) /* a->assets.audio_ready 조건에 따라 분기함 */
        SetMasterVolume(a->settings.master_volume);
    static const char *const levels[] = {u8"클래식", u8"낮음", u8"보통", u8"높음"};
    int level = game_settings_graphics_level(&a->settings); /* level: 초기값으로 game_settings_graphics_level 반환값 이용 */
    (void)snprintf(label, sizeof(label), u8"그래픽 설정 (%s) ›",
                   level >= 0 ? levels[level] : u8"사용자 지정");
    if (row_button(a, b, &y, label, 1)) /* row_button(a, b, &y, label, 1) 조건에 따라 분기함 */
        game_app_open(a, PANEL_GRAPHICS);
}
/* 그래픽 설정: 사전 설정과 효과별 켜기·끄기. 바로 적용되고 창을 닫을 때 저장합니다. */
static void graphics(GameApp *a) { /* graphics 함수의 처리 범위를 정의함 */
    Rectangle b = modal(a, u8"그래픽 설정", 820, 590);
    GameSettings *g = &a->settings; /* g: 초기값으로 &a의 settings 이용 */
    float x = b.x + 32, y = b.y + 74, w = b.width - 64, gap = 12;
    static const char *const levels[] = {u8"클래식", u8"낮음", u8"보통", u8"높음"};
    int level = game_settings_graphics_level(g); /* level: 초기값으로 game_settings_graphics_level 반환값 이용 */
    ui_small(&a->ui, x, y, UI_MUTED, u8"사전 설정 · 지금: %s", level >= 0 ? levels[level] : u8"사용자 지정");
    y += 28;
    float cell = (w - 3 * gap) / 4; /* 칸(cell): 초기값으로 (w - 3 * gap) / 4 이용 */
    for (int i = 0; i < 4; i++)
        if (ui_button(&a->ui, rect(x + i * (cell + gap), y, cell, 40), levels[i], 1, level == i, NULL))
            game_settings_graphics_preset(g, i); /* game_settings_graphics_preset 함수를 호출함 */
    y += 58;
    struct {
        const char *name; /* 이름(name) 저장 공간을 선언함 */
        int *value;
    } items[] = {{u8"지역 불빛 (등불·창·불)", &g->gfx_lights},
                 {u8"그림자", &g->gfx_shadows}, /* items의 순서에 맞춰 {u8"그림자", &g->gfx_shadows} 초기 데이터를 배치함 */
                 {u8"물 효과 (물결·반짝임)", &g->gfx_water},
                 {u8"안개·구름 세부", &g->gfx_clouds},
                 {u8"비·눈", &g->gfx_weather}, /* items의 순서에 맞춰 {u8"비·눈", &g->gfx_weather} 초기 데이터를 배치함 */
                 {u8"굴뚝 연기", &g->gfx_smoke},
                 {u8"움직이는 풀", &g->gfx_grass},
                 {u8"나무 흔들림", &g->gfx_foliage}, /* items의 순서에 맞춰 {u8"나무 흔들림", &g->gfx_foliage} 초기 데이터를 배치함 */
                 {u8"커서 불빛", &g->gfx_cursor_light},
                 {u8"FPS 표시", &g->show_fps},
                 {u8"추가 그래픽 사용", &g->gfx_enhanced}}; /* items의 순서에 맞춰 {u8"추가 그래픽 사용", &g->gfx_enhanced}} 초기 데이터를 배치함 */
    float column = (w - gap) / 2;
    for (int i = 0; i < (int)(sizeof(items) / sizeof(items[0])); i++) {
        char label[96]; /* label[96] 저장 공간을 선언함 */
        int shadows = items[i].value == &g->gfx_shadows;
        int mode = items[i].value == &g->gfx_enhanced;
        int enabled = g->gfx_enhanced || mode || items[i].value == &g->show_fps || items[i].value == &g->gfx_weather; /* 사용여부(enabled): 초기값으로 g->gfx_enhanced || mode || items[i].value == &g->show_fps || items[i].val… 이용 */
        static const char *const shadow_levels[] = {u8"꺼짐", u8"간단", u8"자세히"};
        (void)snprintf(label, sizeof(label), u8"%s: %s", items[i].name,
                       shadows           ? shadow_levels[*items[i].value % 3] /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                       : *items[i].value ? u8"켜짐"
                                         : u8"꺼짐");
        if (ui_button(&a->ui, rect(x + (i % 2) * (column + gap), y + (i / 2) * 50.0f, column, 42), label, /* ui_button(&a->ui, rect(x + (i % 2) * (column + gap), y + (i / 2) * 50.0f, column, 42), label 조건에 따라 분기함 */
                      enabled, *items[i].value, NULL)) {
            if (mode)
                game_settings_graphics_preset(g, g->gfx_enhanced ? 0 : 3); /* game_settings_graphics_preset 함수를 호출함 */
            else
                *items[i].value = shadows ? (*items[i].value + 1) % 3 : !*items[i].value; /* *items[i].value: shadows ? (*items[i].value + 1) % 3 : !*items[i].value 저장 */
        }
    }
    y += 6 * 50.0f + 10; /* 세로좌표(y): 6 * 50.0f + 10 더함 */
    ui_wrap(&a->ui, rect(x, y, w, b.y + b.height - y - 16), UI_MUTED,
            u8"클래식에도 기본 밤·비·눈이 표시됩니다. 안개·고급 조명은 제한합니다.\n"
            u8"낮음·보통·높음 또는 추가 그래픽 사용으로 효과 설정을 켭니다."); /* 그림자 levels(shadow_levels)의 순서에 맞춰 u8"낮음·보통·높음 또는 추가 그래픽 사용으로 효과 설정을 켭니다.") 초기 데이터를 배치함 */
}
static float scroll_start(GameApp *a, Rectangle b, int rows, float height) { /* 스크롤 처리를 시작함 */
    int max = (int)fmaxf(0, rows * height - (b.height - 150)); /* 최댓값(max): 초기값으로 0·rows * height - (b.height - 150) 중 큰 값 이용 */
    a->scroll -= (int)(GetMouseWheelMove() * height);
    if (a->scroll < 0)
        a->scroll = 0; /* a의 스크롤(scroll): 0 저장 */
    if (a->scroll > max)
        a->scroll = max;
    if (max > 0) /* max > 0 조건에 따라 분기함 */
        ui_bar(rect(b.x + b.width - 16, b.y + 70, 5, b.height - 100), a->scroll / (float)max, UI_GOLD);
    return b.y + 76 - a->scroll; /* b.y + 76 - a->scroll 반환 */
}
static void research(GameApp *a) { /* 연구 관련 처리를 수행함 */
    Rectangle b = modal(a, u8"연구 · 경제 / 방어 / 마법", 1050, 760); /* 사각형(b): 초기값으로 modal 반환값 이용 */
    GameSession *s = &a->session;
    CoreResearchView r;
    int count = 0, i; /* 개수(count): 초기값으로 0, i 이용 */
    float y;
    while (count < CORE_MAX_RESEARCH && core_get_research(s->world, count, &r) == CORE_OK)
        count++; /* 개수(count)를 1 증가시킴 */
    y = scroll_start(a, b, count, 100);
    for (i = 0; i < count; i++, y += 100) {
        int32_t reason = 0; /* 사유(reason): 초기값으로 0 이용 */
        char effect[200], label[180];
        if (y < b.y + 70 || y + 96 > b.y + b.height - 48)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (core_get_research(s->world, i, &r) != CORE_OK)
            continue;
        (void)snprintf(effect, sizeof(effect), "%s", core_expansion_research_effect(i)); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        ui_text(&a->ui, b.x + 30, y, UI_GOLD, u8"%s · %s", fmt_branch_name(r.branch),
                core_expansion_research_name(i));
        ui_wrap(&a->ui, rect(b.x + 30, y + 28, b.width - 245, 38), UI_TEXT, effect); /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
        ui_small(&a->ui, b.x + 30, y + 70, UI_MUTED, u8"금화 %d · 마정석 %d / %s", r.cost_gold, r.cost_mana,
                 fmt_research_state(r.state));
        if (r.state == CORE_RSTATE_ACTIVE) /* r.state == CORE_RSTATE_ACTIVE 조건에 따라 분기함 */
            ui_bar(rect(b.x + 30, y + 92, b.width - 240, 4), r.progress / (float)r.points, UI_GOOD);
        if (r.state == CORE_RSTATE_ACTIVE)
            (void)snprintf(label, sizeof(label), "%d / %d", r.progress, r.points); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        else
            (void)snprintf(label, sizeof(label), "%s",
                           r.state == CORE_RSTATE_DONE ? u8"완료" : u8"연구 시작"); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        if (ui_button(&a->ui, rect(b.x + b.width - 190, y + 8, 155, 44), label,
                      r.state == CORE_RSTATE_AVAILABLE, 0, NULL)) {
            int rc = core_start_research(s->world, i, &reason); /* rc: 초기값으로 core_start_research 반환값 이용 */
            command(a, rc, reason); /* 명령 처리에 command 함수를 이용함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static void rank_panel(GameApp *a) { /* 등급 패널 관련 처리를 수행함 */
    Rectangle b = modal(a, u8"영지 승급 · 세금", 940, 740);
    CoreExpansionRankView r; /* 정수 변수(r) 저장 공간을 선언함 */
    CoreSummaryView *s = &a->session.summary;
    GameUi *u = &a->ui;
    float x = b.x + 32, y = b.y + 80; /* 가로좌표(x): 초기값으로 b.x + 32, y = b.y + 80 이용 */
    int32_t reason = 0;
    int i;
    if (core_expansion_rank(a->session.world, &r) != CORE_OK) /* core_expansion_rank(a->session.world, &r) != CORE_OK 조건에 따라 분기함 */
        return;
    DrawTexturePro(a->assets.territory_icon, (Rectangle){0, 0, 64, 64},
                   rect(b.x + b.width - 80, y - 6, 38, 38), (Vector2){0, 0}, 0, WHITE); /* 사각형 처리에 rect 함수를 이용함 */
    ui_text(u, x, y, UI_GOLD, u8"현재 %s · 다음 %s", core_expansion_rank_name(s->rank), r.name);
    y += 45;
    if (s->promotion_state) { /* s->promotion_state 조건에 따라 분기함 */
        ui_small(u, x, y, UI_GOLD, u8"영주관 승급 공사 %d%% · 남은 %.1f시간",
                 (144 - s->promotion_remaining) * 100 / 144, s->promotion_remaining / 6.0);
        y += 32; /* 세로좌표(y): 32 더함 */
    }
    if (s->rank < 5) {
        CoreRankRequirementView rows[24]; /* rows[24] 저장 공간을 선언함 */
        int count = core_expansion_rank_requirements(a->session.world, rows, 24);
        float row_width = (b.width - 76) / 2;
        for (int k = 0; k < count; k++) { /* int k = 0부터 k < count 동안 반복함 */
            CoreRankRequirementView *row = &rows[k];
            float xx = x + (k % 2) * (row_width + 12), yy = y + (k / 2) * 30;
            Color color = row->satisfied ? UI_GOOD : UI_BAD; /* 색상(color): 초기값으로 row->satisfied ? UI_GOOD : UI_BAD 이용 */
            ui_small(u, xx, yy, color, u8"%s %d / %d", row->label, row->current, row->required);
            Rectangle hit = rect(xx, yy - 3, row_width, 28);
            if (row->type_count && CheckCollisionPointRec(GetMousePosition(), hit)) { /* row->type_count && CheckCollisionPointRec(GetMousePosition(), hit) 조건에 따라 분기함 */
                snprintf(u->tooltip, sizeof(u->tooltip), u8"%s\n%s", row->label,
                         row->building_id ? u8"완공 시설로 이동" : u8"해당 건설 카드 열기");
                if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) { /* IsMouseButtonReleased(MOUSE_BUTTON_LEFT) 조건에 따라 분기함 */
                    if (row->building_id) {
                        CoreBuildingView *target = game_building(&a->session, row->building_id);
                        if (target) { /* target 조건에 따라 분기함 */
                            game_select(a, 1, target->id);
                            a->camera.target = (Vector2){(target->x + target->w * .5f) * 16,
                                                         (target->y + target->h * .5f) * 16}; /* a->camera.target의 초기값·계산식을 이어 구성함 */
                        }
                    } else {
                        a->build_type = row->types[0]; /* a의 build 종류(build_type): row->types[0] 저장 */
                        a->category = a->session.building_defs[a->build_type].category;
                        a->build_scroll = 0; /* a의 build 스크롤(build_scroll): 0 저장 */
                    }
                    game_app_close(a);
                    return; /* 현재 함수 처리를 끝냄 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        y += ((count + 1) / 2) * 30 + 12;
        if (row_button(a, b, &y, u8"승급하기", r.ready)) {
            int rc = core_rank_up(a->session.world, &reason); /* rc: 초기값으로 core_rank_up 반환값 이용 */
            command(a, rc, reason);
        }
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        ui_text(u, x, y, UI_GOOD, u8"왕성입니다. 모든 건물을 사용하며 계속 다스릴 수 있습니다.");
        y += 80; /* 세로좌표(y): 80 더함 */
    }
    ui_small(u, x, y, UI_MUTED, u8"세금: 거주 중인 영구 주민만 납부 · 하루 한 번 변경 · 다음 정산에 반영");
    y += 30; /* 세로좌표(y): 30 더함 */
    for (i = 1; i <= 4; i++) {
        char label[48];
        (void)snprintf(label, sizeof(label), u8"%d금 / 주민 / 일", i); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        if (ui_button(u, rect(x + (i - 1) * (b.width - 64) / 4, y, (b.width - 80) / 4, 36), label, 1,
                      s->tax == i, NULL))
            command(a, core_expansion_set_tax(a->session.world, i), 0); /* 명령 처리에 command 함수를 이용함 */
    }
}
static void market(GameApp *a, int contracts) { /* 거래소 관련 처리를 수행함 */
    Rectangle b = modal(a, contracts ? u8"계약 주민 · 12일 선불 고용" : u8"거래 · 개별 자원 거래", 1080, 760);
    GameSession *s = &a->session;
    float y; /* 세로좌표(y) 저장 공간을 선언함 */
    int i;
    if (contracts) {
        static const char *const fields[] = {u8"농업", u8"임업", u8"광업", u8"축산", u8"어업", u8"채렵", /* static const char *const fields[]: 배열·구조체 초기 항목을 지정함 */
                                             u8"가공", u8"경비", u8"의료", u8"교역", u8"학술", u8"마법"};
        CoreCandidateView candidates[15];
        int32_t count = 0; /* 개수(count): 초기값으로 0 이용 */
        (void)core_expansion_copy_candidates(s->world, candidates, 15, &count);
        ui_small(&a->ui, b.x + 30, b.y + 74, UI_MUTED,
                 u8"이동 시간 포함 12일 · 세금/추가 임금 없음 · 후보는 1·4·7…일 갱신"); /* fields의 순서에 맞춰 u8"이동 시간 포함 12일 · 세금/추가 임금 없음 · 후보는 1·4·7…일 갱신") 초기 데이터를 배치함 */
        if (!count) {
            ui_text(&a->ui, b.x + 30, b.y + 130, UI_BAD, u8"일꾼이 배치된 가판대·시장·교역소가 필요합니다.");
            return; /* 현재 함수 처리를 끝냄 */
        }
        y = scroll_start(a, b, count, 112) + 45;
        for (i = 0; i < count; i++, y += 112) { /* i = 0부터 i < count 동안 반복함 */
            CoreCandidateView *c = &candidates[i];
            char label[100];
            if (y < b.y + 120 || y + 100 > b.y + b.height - 45) /* y < b.y + 120 || y + 100 > b.y + b.height - 45 조건에 따라 분기함 */
                continue;
            game_portrait(a, c->appearance, rect(b.x + 30, y, 64, 64));
            ui_text(&a->ui, b.x + 108, y, UI_GOLD, u8"%s · %s · %d세", c->name, fields[c->field], c->age); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
            game_stat_numbers(a, c->stats, b.x + 108, y + 32, 48);
            ui_small(&a->ui, b.x + 108, y + 60, UI_MUTED, u8"주 분야 %.1f근무일 · 개인 번호 %d",
                     c->skills[c->field] / (double)CORE_EXP_WORKDAY_MINUTES, c->person_id); /* ui_small 호출의 후속 인자를 지정함: c->skills[c->field] / (double)CORE_EXP_WORKDAY_MINUTES, c->person_id) */
            (void)snprintf(label, sizeof(label), c->hired ? u8"고용 완료" : u8"고용 %d금", c->fee);
            if (ui_button(&a->ui, rect(b.x + b.width - 195, y + 10, 160, 44), label,
                          !c->hired && s->summary.resources[CORE_RES_GOLD] >= c->fee, 0, /* if의 조건식에 !c->hired && s->summary.resources[CORE_RES_GOLD] >= c->fee, 0 항목을 결합함 */
                          u8"가판대 1명 / 시장 3명 / 교역소 8명 상한, 합산하지 않습니다.")) {
                int32_t id = 0;
                command(a, core_expansion_hire(s->world, c->person_id, &id), 0); /* 명령 처리에 command 함수를 이용함 */
            }
        }
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        CoreMarketView m;
        (void)core_get_market(s->world, &m);
        if (!m.open) { /* m의 열기(open) 값이 비어 있는지 확인함 */
            ui_wrap(&a->ui, rect(b.x + 30, b.y + 85, b.width - 60, 100), UI_BAD,
                    u8"가판대·시장·교역소를 짓고 일꾼을 배치하면 거래할 수 있습니다.");
            return; /* 현재 함수 처리를 끝냄 */
        }
        CoreFacilityView trade = {0};
        for (int n = 0; n < s->building_count; n++) /* int n = 0부터 n < s->building_count 동안 반복함 */
            if (s->buildings[n].type == CORE_BLD_STALL || s->buildings[n].type == CORE_BLD_MARKET ||
                s->buildings[n].type == CORE_BLD_TRADING_POST) {
                CoreBuildingView *shop = &s->buildings[n]; /* 건물 조회값(shop): 초기값으로 &s->buildings[n] 이용 */
                core_expansion_facility(s->world, shop->id, shop->type, shop->x, shop->y, shop->rotation,
                                        &trade);
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        ui_small(&a->ui, b.x + 30, b.y + 74, UI_TEXT, u8"거래 %d / %d개 · 기준 %d · 직원 E %.2f · 보정 %+d개",
                 trade.trade_used, trade.trade_limit, trade.trade_base, trade.trade_efficiency / 100.0, /* ui_small 호출의 후속 인자를 지정함: trade.trade_used, trade.trade_limit, trade.trade_base, trade.trade_ef… */
                 trade.trade_limit - trade.trade_base);
        ui_small(&a->ui, b.x + 30, b.y + 101, trade.present ? UI_MUTED : UI_BAD,
                 u8"현장 %d명 · 다음 재입고 %d일 · %s", trade.present, trade.trade_next_day, /* fields의 순서에 맞춰 u8"현장 %d명 · 다음 재입고 %d일 · %s", trade.present, trade.trade_next_day 초기 데이터를 배치함 */
                 trade.present ? u8"직원 변경은 한도에 즉시 반영 · 사용량 유지"
                               : u8"현재 근무 직원 없음 · 08~17시 근무");
        int goods = 0; /* goods: 초기값으로 0 이용 */
        for (int resource = 1; resource < 15; resource++)
            goods += core_expansion_tradable(s->world, resource);
        y = scroll_start(a, b, goods, 64) + 72; /* 세로좌표(y): scroll_start(a, b, goods, 64) + 72 저장 */
        for (int display = 1; display < 15; display++) {
            i = core_expansion_display_resource(display);
            if (!core_expansion_tradable(s->world, i)) /* !core_expansion_tradable(s->world, i) 조건에 따라 분기함 */
                continue;
            float row = y;
            y += 64; /* 세로좌표(y): 64 더함 */
            CoreTradeQuote q1, q10, qs;
            core_expansion_quote(s->world, i, 1, &q1);
            core_expansion_quote(s->world, i, 10, &q10); /* 배치·건설에 필요한 실제 자원과 거부 원인을 조회함 */
            core_expansion_quote(s->world, i, -10, &qs);
            int32_t reason = 0, gold = 0;
            char label[96]; /* label[96] 저장 공간을 선언함 */
            int enabled = m.open && q1.reason != CORE_DENY_NOT_TRADABLE,
                stock = core_expansion_market_stock(s->world, i);
            if (row < b.y + 148 || row + 54 > b.y + b.height - 45) /* row < b.y + 148 || row + 54 > b.y + b.height - 45 조건에 따라 분기함 */
                continue;
            ui_small(&a->ui, b.x + 30, row + 8, UI_TEXT, u8"%s · 보유 %d", fmt_resource_name(i),
                     s->summary.resources[i]); /* ui_small 호출의 후속 인자를 지정함: s->summary.resources[i]) */
            ui_small(&a->ui, b.x + 210, row + 8, stock == 0 ? UI_BAD : UI_TEXT, u8"재고 %d", stock);
            ui_small(&a->ui, b.x + 30, row + 31, UI_MUTED, u8"매수 %.2f금/개 · %+.2f%%",
                     q1.unit_cents / 100.0, q1.rate_bp / 100.0); /* ui_small 호출의 후속 인자를 지정함: q1.unit_cents / 100.0, q1.rate_bp / 100.0) */
            char quote_tip[512];
            snprintf(quote_tip, sizeof(quote_tip),
                     u8"매수 %.2f금/개 · 시세 %+.2f%%\n계절 %+.2f%% / 사건 %+.2f%% / 거래 압력 %+.2f%%\n매도 " /* fields의 순서에 맞춰 u8"매수 %.2f금/개 · 시세 %+.2f%%\n계절 %+.2f%% / 사건 %+.2f%% / 거래 압력 %+.2f%%\n매도 " 초기 데이터를 배치함 */
                     u8"%.2f금/개 · 일일 잔여 %d개\n주문별 실제 총액은 반올림 잔액을 포함합니다.",
                     q1.unit_cents / 100.0, q1.rate_bp / 100.0, q1.season_bp / 100.0, q1.event_bp / 100.0,
                     q1.pressure_bp / 100.0, qs.unit_cents / 100.0, q1.remaining); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            if (CheckCollisionPointRec(GetMousePosition(), rect(b.x + 25, row, b.width - 50, 58)))
                snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", quote_tip);
            (void)snprintf(label, sizeof(label), u8"1개 구매 %d금", q1.total_gold); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            if (ui_button(&a->ui, rect(b.x + b.width - 610, row, 180, 38), label, enabled && !q1.reason, 0,
                          quote_tip)) {
                int rc = core_trade(s->world, i, 1, &gold, &reason); /* rc: 초기값으로 core_trade 반환값 이용 */
                command(a, rc, reason);
            }
            (void)snprintf(label, sizeof(label), u8"10개 구매 %d금", q10.total_gold); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            if (ui_button(&a->ui, rect(b.x + b.width - 420, row, 180, 38), label, enabled && !q10.reason, 0,
                          quote_tip)) {
                int rc = core_trade(s->world, i, 10, &gold, &reason); /* rc: 초기값으로 core_trade 반환값 이용 */
                command(a, rc, reason);
            }
            (void)snprintf(label, sizeof(label), u8"10개 판매 %d금", qs.total_gold); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            if (ui_button(&a->ui, rect(b.x + b.width - 230, row, 190, 38), label, enabled && !qs.reason, 0,
                          quote_tip)) {
                int rc = core_trade(s->world, i, -10, &gold, &reason); /* rc: 초기값으로 core_trade 반환값 이용 */
                command(a, rc, reason); /* 명령 처리에 command 함수를 이용함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
}
static int sort_column = 0, sort_reverse = 0;
static int villager_compare(const void *left, const void *right) { /* 주민 compare 관련 처리를 수행함 */
    const CoreVillagerView *a = (const CoreVillagerView *)left, *b = (const CoreVillagerView *)right;
    int result;
    if (sort_column == 0) /* sort_column == 0 조건에 따라 분기함 */
        result = (a->personal_id > b->personal_id) - (a->personal_id < b->personal_id);
    else if (sort_column == 1)
        result = strcmp(a->name, b->name); /* 결과(result): 문자열 비교 결과 저장 */
    else if (sort_column == 2)
        result = (a->job > b->job) - (a->job < b->job);
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        result = (a->happiness > b->happiness) - (a->happiness < b->happiness);
    if (!result)
        return (a->id > b->id) - (a->id < b->id); /* (a->id > b->id) - (a->id < b->id) 반환 */
    return sort_reverse ? -result : result;
}

static void villagers(GameApp *a) { /* 주민목록 관련 처리를 수행함 */
    Rectangle b = modal(a, u8"주민 목록 · 제목을 눌러 정렬", 1120, 760);
    if(ui_button(&a->ui,rect(b.x+b.width-210,b.y+17,140,34),u8"위생·방역",1,0,u8"쥐·순찰·방역 현황 열기"))game_app_open(a,PANEL_PESTS);
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    float y;
    int i;
    CoreImmigrationView imm; /* imm 저장 공간을 선언함 */
    core_expansion_immigration(s->world, &imm);
    const char *status = imm.status == CORE_IMM_ARRIVING  ? u8"이주단 이동 중"
                         : imm.status == CORE_IMM_WAIT    ? u8"재이주 대기" /* core_expansion_immigration 호출의 후속 인자를 지정함: : imm.status == CORE_IMM_WAIT ? u8"재이주 대기" */
                         : imm.status == CORE_IMM_BLOCKED ? u8"재심사 가능 · 조건 부족"
                         : imm.status == CORE_IMM_SPECIAL ? u8"특별 이주 예정"
                         : imm.status == CORE_IMM_REFILL  ? u8"개척지 보충" /* core_expansion_immigration 호출의 후속 인자를 지정함: : imm.status == CORE_IMM_REFILL ? u8"개척지 보충" */
                                                          : u8"조건 충족 · 다음 06시 심사";
    static const char *const causes[] = {u8"대기 기간", u8"집 부족",   u8"물 부족",    u8"도로 미연결",
                                         u8"식량 부족", u8"역병/재난", u8"행복도 부족"}; /* causes의 순서에 맞춰 u8"식량 부족", u8"역병/재난", u8"행복도 부족"} 초기 데이터를 배치함 */
    const char *cause = u8"충족";
    char details[512];
    snprintf(details, sizeof(details), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
             u8"전체 거절 사유: %s%s%s%s%s%s%s\n보충 이주는 일반 조건과 무관합니다.",
             imm.reasons & 1 ? u8"대기 기간 / " : "", imm.reasons & 2 ? u8"집 부족 / " : "",
             imm.reasons & 4 ? u8"물 부족 / " : "", imm.reasons & 8 ? u8"도로 미연결 / " : "", /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
             imm.reasons & 16 ? u8"식량 부족 / " : "", imm.reasons & 32 ? u8"역병·재난 / " : "",
             imm.reasons & 64 ? u8"행복도 부족" : "");
    for (i = 0; i < 7; i++) /* i = 0부터 i < 7 동안 반복함 */
        if (imm.reasons & (1 << i)) {
            cause = causes[i];
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    Rectangle summary = rect(b.x + 28, b.y + 63, b.width - 56, 106);
    ui_box(summary, UI_BG); /* 패널의 바탕과 테두리를 그림 */
    ui_small(&a->ui, b.x + 38, b.y + 71, UI_GOLD, u8"영구 이주 · %s · 영구 주민 %d명", status, imm.permanent);
    int check_day = s->summary.day + (s->summary.minute_of_day >= 360);
    if (check_day < imm.next_day) /* check_day < imm.next_day 조건에 따라 분기함 */
        check_day = imm.next_day;
    if (!s->summary.rank) {
        ui_small(&a->ui, b.x + 38, b.y + 95, UI_TEXT, /* 작은 글씨로 안내 문구를 표시함 */
                 u8"특별 이주 %d/2회 도착 · 인구 %d/8 · 다음 예정 %d일 · 마지막 합류 %d일", imm.special_waves,
                 imm.permanent, imm.next_day, imm.last_day);
        ui_small(&a->ui, b.x + 38, b.y + 120, UI_MUTED, /* 작은 글씨로 안내 문구를 표시함 */
                 u8"특별 이주는 2명씩 · 두 번째 합류 뒤 3일마다 1명 보충 · 일반 조건 제한 없음");
    } else {
        ui_small(&a->ui, b.x + 38, b.y + 95, UI_TEXT, /* 작은 글씨로 안내 문구를 표시함 */
                 u8"최근 합류 %d일 · 대기 해제 %d일 · 다음 심사 %d일 06:00 · 우선 사유: %s", imm.last_day,
                 imm.next_day, check_day, cause);
        ui_small(&a->ui, b.x + 38, b.y + 120, UI_TEXT, /* 작은 글씨로 안내 문구를 표시함 */
                 u8"행복 %d/%d · 빈집 %d · 우물 %d/%d · 식량 %.0f/%.0f · 예상 %d~%d명", imm.happiness,
                 imm.required_happiness, imm.vacant, imm.water_served, imm.permanent,
                 imm.food_available / 1000.0, imm.food_needed / 1000.0, imm.minimum, imm.maximum); /* ui_small 호출의 후속 인자를 지정함: imm.food_available / 1000.0, imm.food_needed / 1000.0, imm.minimum, i… */
    }
    ui_small(&a->ui, b.x + 38, b.y + 145, UI_MUTED,
             u8"조건·규모는 심사 때 다시 계산합니다. 전체 사유는 마우스를 올려 확인하세요."); /* causes의 순서에 맞춰 u8"조건·규모는 심사 때 다시 계산합니다. 전체 사유는 마우스를 올려 확인하세요.") 초기 데이터를 배치함 */
    if (CheckCollisionPointRec(GetMousePosition(), summary))
        snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", details);
    static const char *const labels[] = {u8"번호", u8"이름", u8"일터", u8"행복도"}; /* static const char *const labels[]: 배열·구조체 초기 항목을 지정함 */
    for (i = 0; i < 4; i++)
        if (ui_button(&a->ui, rect(b.x + 28 + i * (b.width - 56) / 4, b.y + 179, (b.width - 64) / 4, 36),
                      labels[i], 1, a->sort_column == i, NULL)) { /* if의 조건식에 labels[i], 1, a->sort_column == i, NULL)) { 항목을 결합함 */
            if (a->sort_column == i)
                a->sort_reverse = !a->sort_reverse;
            else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                a->sort_column = i;
                a->sort_reverse = 0; /* a의 sort_reverse: 0 저장 */
            }
        }
    sort_column = a->sort_column; /* sort 열(sort_column): a의 sort 열(sort_column) 저장 */
    sort_reverse = a->sort_reverse;
    qsort(s->villagers, (size_t)s->villager_count, sizeof(*s->villagers), villager_compare);
    Rectangle list = rect(b.x + 28, b.y + 230, b.width - 56, b.height - 263); /* 사각형(list): 초기값으로 rect 반환값 이용 */
    int maximum = (int)fmaxf(0, s->villager_count * 72.0f - list.height);
    if (CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * 72); /* a의 스크롤(scroll): (int)(GetMouseWheelMove() * 72) 뺌 */
    if (a->scroll < 0)
        a->scroll = 0;
    if (a->scroll > maximum) /* a->scroll > maximum 조건에 따라 분기함 */
        a->scroll = maximum;
    y = list.y - a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height); /* 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    for (i = 0; i < s->villager_count; i++, y += 72) {
        CoreVillagerView *v = &s->villagers[i];
        char label[300], workplace[120]; /* label[300]·workplace[120] 저장 공간을 선언함 */
        game_building_label(s, v->workplace_id, workplace, sizeof(workplace));
        if (y + 66 < list.y || y > list.y + list.height)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        (void)snprintf(label, sizeof(label), u8"#%d %s | %s | 행복 %d · 기분 %+d | 체력 %d | %s",
                       v->personal_id, v->name, workplace, v->happiness, v->mood, v->health,
                       fmt_villager_state(v->state)); /* fmt 주민 상태 처리에 fmt_villager_state 함수를 이용함 */
        if (ui_button(&a->ui, rect(list.x, y, list.width, 66), "", 1, a->selected_villager == v->id, label)) {
            GameActor *actor = game_actor(s, v->id);
            game_select(a, 2, v->id); /* 지도에서 대상 건물·주민을 선택함 */
            a->inspector_scroll = 0;
            if (actor)
                a->camera.target = (Vector2){actor->position.x * 16, actor->position.y * 16}; /* a->camera.target: (Vector2){actor->position.x * 16, actor->position.y * 16} 저장 */
            game_app_close(a);
        }
        game_portrait(a, v->appearance, rect(list.x + 6, y + 5, 56, 56)); /* game_portrait 함수를 호출함 */
        ui_small(&a->ui, list.x + 74, y + 7, UI_TEXT, u8"#%d %s · %s", v->personal_id, v->name, workplace);
        ui_small(&a->ui, list.x + 74, y + 34, UI_MUTED, u8"행복%d · 기분%+d · %s", v->happiness, v->mood,
                 fmt_villager_state(v->state)); /* fmt 주민 상태 처리에 fmt_villager_state 함수를 이용함 */
        int values[5] = {v->strength, v->agility, v->vitality, v->dexterity, v->intellect};
        game_stat_numbers(a, values, list.x + list.width - 196, y + 22, 37); /* 능력치 numbers 처리에 game_stat_numbers 함수를 이용함 */
    }
    ui_clip_end();
    if (maximum > 0) /* maximum > 0 조건에 따라 분기함 */
        ui_bar(rect(b.x + b.width - 18, list.y, 4, list.height), a->scroll / (float)maximum, UI_GOLD);
}
static int shift_occupied(GameApp *a, int building, int shift, int resident) { /* shift_occupied 함수의 처리 범위를 정의함 */
    for (int i = 0; i < a->session.villager_count; i++) {
        CoreVillagerView *v = &a->session.villagers[i];
        if (v->workplace_id != building || v->id == resident) /* v->workplace_id != building || v->id == resident 조건에 따라 분기함 */
            continue;
        CoreWorkSchedule schedule;
        core_expansion_schedule(a->session.world, v->id, &schedule); /* 일정 처리에 core_expansion_schedule 함수를 이용함 */
        if (schedule.shift == shift)
            return 1; /* 1 반환 */
    }
    return 0; /* 0 반환 */
}
static void assign(GameApp *a) { /* 배치 관련 처리를 수행함 */
    Rectangle b = modal(a, u8"일꾼 직접 배치", 1080, 760); /* 사각형(b): 초기값으로 modal 반환값 이용 */
    GameSession *s = &a->session;
    int building = a->selected_building, source_count = building ? s->villager_count : s->building_count,
        valid = 0; /* 유효여부(valid): 0 저장 */
    CoreBuildingView *fixed = game_building(s, building);
    CoreVillagerView *selected = game_villager(s, a->selected_villager);
    int tower = fixed && s->building_defs[fixed->type].category == CORE_CAT_TOWERS; /* 탑(tower): 초기값으로 fixed && s->building_defs[fixed->type].category == CORE_CAT_TOWERS 이용 */
    if (a->assign_shift < 0 || a->assign_shift > 1)
        a->assign_shift = 0;
    if (tower) /* tower 조건에 따라 분기함 */
        for (int shift = 0; shift < 2; shift++) {
            if (ui_button(&a->ui, rect(b.x + 28 + shift * 240, b.y + 66, 230, 34),
                          shift ? u8"야간 18:00~06:00" : u8"주간 06:00~18:00", 1, a->assign_shift == shift, /* if의 조건식에 shift ? u8"야간 18:00~06:00" : u8"주간 06:00~18:00", 1, a->assign_shift == shi… 항목을 결합함 */
                          u8"빈 근무조를 선택한 뒤 주민을 누르세요."))
                a->assign_shift = shift; /* a의 배치 shift(assign_shift): shift 저장 */
        }
    if (!building && selected) {
        game_portrait(a, selected->appearance, rect(b.x + 28, b.y + 62, 45, 45)); /* game_portrait 함수를 호출함 */
        ui_small(&a->ui, b.x + 86, b.y + 72, UI_GOLD, u8"%s · 방어탑은 주간/야간을 선택하세요",
                 selected->name); /* ui_small 호출의 후속 인자를 지정함: selected->name) */
    }
    for (int i = 0; i < source_count; i++) {
        if (building) { /* building 조건에 따라 분기함 */
            if (!s->villagers[i].incoming && s->villagers[i].state != CORE_VS_LEAVING)
                valid++;
        } else if (s->buildings[i].worker_slots && s->buildings[i].state == CORE_BSTATE_ACTIVE) /* 앞 조건이 아니면 s->buildings[i].worker_slots && s->buildings[i].state == CORE_BSTATE_ACTIVE 조건으로 완공·가동 상태를 구분함 */
            valid++;
    }
    Rectangle list = rect(b.x + 28, b.y + 119, b.width - 56, b.height - 151); /* 사각형(list): 초기값으로 rect 반환값 이용 */
    int maximum = (int)fmaxf(0, valid * 80.0f - list.height);
    if (CheckCollisionPointRec(GetMousePosition(), list))
        a->scroll -= (int)(GetMouseWheelMove() * 80); /* a의 스크롤(scroll): (int)(GetMouseWheelMove() * 80) 뺌 */
    if (a->scroll < 0)
        a->scroll = 0;
    if (a->scroll > maximum) /* a->scroll > maximum 조건에 따라 분기함 */
        a->scroll = maximum;
    float y = list.y - a->scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height); /* 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    for (int i = 0; i < source_count; i++) {
        CoreVillagerView *v = building ? &s->villagers[i] : selected;
        CoreBuildingView *job = building ? fixed : &s->buildings[i]; /* 건물 조회값(job): 초기값으로 building ? fixed : &s->buildings[i] 이용 */
        if (!v || !job || (!building && (!job->worker_slots || job->state != CORE_BSTATE_ACTIVE)) ||
            (building && (v->incoming || v->state == CORE_VS_LEAVING)))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        float row = y;
        y += 80;
        if (row + 72 < list.y || row > list.y + list.height) /* row + 72 < list.y || row > list.y + list.height 조건에 따라 분기함 */
            continue;
        char work[120], tip[400];
        game_building_label(s, building ? v->workplace_id : job->id, work, sizeof(work)); /* 건물 표시문구 처리에 game_building_label 함수를 이용함 */
        int32_t efficiency = 100;
        core_expansion_efficiency(s->world, v->id, job->type, &efficiency);
        int field = job->job_field, minutes = field >= 0 ? v->skill_minutes[field] : 0; /* 직종(field): 초기값으로 job->job_field, minutes = field >= 0 ? v->skill_minutes[field] : 0 이용 */
        snprintf(tip, sizeof(tip), u8"%s · 현재 일터 %s · 배치 대상 %s · E %.2f · 숙련 %.1f근무일 · %s",
                 v->name, work, core_expansion_building_name(job->type), efficiency / 100.0,
                 minutes / (double)CORE_EXP_WORKDAY_MINUTES, fmt_villager_state(v->state)); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        int is_tower = s->building_defs[job->type].category == CORE_CAT_TOWERS;
        if (is_tower && !building) {
            ui_box(rect(list.x, row, list.width, 72), UI_BG); /* 패널의 바탕과 테두리를 그림 */
            for (int shift = 0; shift < 2; shift++)
                if (ui_button(&a->ui, rect(list.x + list.width - 166 + shift * 80, row + 18, 74, 36),
                              shift ? u8"야간" : u8"주간", !shift_occupied(a, job->id, shift, v->id), 0, /* if의 조건식에 shift ? u8"야간" : u8"주간", !shift_occupied(a, job->id, shift, v->id), 0 항목을 결합함 */
                              NULL)) {
                    int rc = core_expansion_assign_shift(s->world, v->id, job->id, shift);
                    command(a, rc, 0); /* 명령 처리에 command 함수를 이용함 */
                    if (rc == CORE_OK)
                        game_app_close(a); /* 앱 닫기 처리에 game_app_close 함수를 이용함 */
                }
        } else if (ui_button(&a->ui, rect(list.x, row, list.width, 72), "", /* 앞 조건이 아니면 ui_button(&a->ui, rect(list.x, row, list.width, 72 조건에 따라 분기함 */
                             !is_tower || !shift_occupied(a, job->id, a->assign_shift, v->id), 0, tip)) {
            int rc = is_tower ? core_expansion_assign_shift(s->world, v->id, job->id, a->assign_shift)
                              : core_assign_worker(s->world, v->id, job->id); /* int rc의 초기값·계산식을 이어 구성함 */
            command(a, rc, 0);
            if (rc == CORE_OK)
                game_app_close(a); /* 앱 닫기 처리에 game_app_close 함수를 이용함 */
        }
        game_portrait(a, v->appearance, rect(list.x + 5, row + 5, 62, 62));
        ui_small(&a->ui, list.x + 79, row + 7, UI_TEXT, u8"%s · %s", v->name, work); /* 작은 글씨로 안내 문구를 표시함 */
        int values[5] = {v->strength, v->agility, v->vitality, v->dexterity, v->intellect};
        game_stat_numbers(a, values, list.x + 79, row + 40, 40);
        ui_small(&a->ui, list.x + 310, row + 40, UI_MUTED, u8"E %.2f · 숙련 %.1f근무일 · %s", /* 작은 글씨로 안내 문구를 표시함 */
                 efficiency / 100.0, minutes / (double)CORE_EXP_WORKDAY_MINUTES,
                 fmt_villager_state(v->state)); /* fmt 주민 상태 처리에 fmt_villager_state 함수를 이용함 */
    }
    ui_clip_end();
    if (maximum > 0) /* maximum > 0 조건에 따라 분기함 */
        ui_bar(rect(b.x + b.width - 18, list.y, 4, list.height), a->scroll / (float)maximum, UI_GOLD);
}

static void ledger(GameApp *a) { /* 장부 관련 처리를 수행함 */
    Rectangle b = modal(a, u8"자원 장부", 920, 710);
    CoreLedgerView l;
    int i, r = a->category % CORE_RES_COUNT; /* int i, r: a->category % CORE_RES_COUNT 저장 */
    float y = b.y + 84;
    GameUi *u = &a->ui;
    if (ui_button(u, rect(b.x + b.width - 270, b.y + 28, 170, 30), u8"습격·전리품 기록", 1, 0, NULL)) { /* ui_button(u, rect(b.x + b.width - 270, b.y + 28, 170, 30), u8"습격·전리품 기록", 1, 0, NULL) 조건에 따라 분기함 */
        a->battle.automatic = 0;
        a->battle.tab = 1;
        a->battle.report.raid_id = 0; /* a->battle.report.raid_id: 0 저장 */
        game_app_open(a, PANEL_BATTLE);
    }
    (void)core_get_ledger(a->session.world, &l); /* 장부 처리를 조회함 (core_get_ledger) */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        int resource = core_expansion_display_resource(i);
        if (ui_button(u, rect(b.x + 24 + i % 5 * (b.width - 48) / 5, y + i / 5 * 35, (b.width - 60) / 5, 31), /* ui_button(u, rect(b.x + 24 + i % 5 * (b.width - 48) / 5, y + i / 5 * 35, (b.width - 60) / 5, 31) 조건에 따라 분기함 */
                      fmt_resource_name(resource), 1, r == resource, NULL))
            a->category = resource; /* a의 분류(category): 자원(resource) 저장 */
    }
    y += 120;
    ui_text(u, b.x + 32, y, UI_GOLD, u8"항목                         오늘          어제"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    y += 42;
    for (i = 0; i < CORE_LEDGER_COUNT; i++, y += 28) {
        if (y + 30 > b.y + b.height - 35) /* y + 30 > b.y + b.height - 35 조건에 따라 분기함 */
            break;
        ui_text(u, b.x + 32, y, UI_TEXT, "%s", fmt_ledger_name(i));
        ui_text(u, b.x + b.width - 290, y, l.today[r][i] >= 0 ? UI_GOOD : UI_BAD, "%+d", l.today[r][i]); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
        ui_text(u, b.x + b.width - 140, y, UI_MUTED, "%+d", l.yesterday[r][i]); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    }
}
static void outcome(GameApp *a) { /* outcome 함수의 처리 범위를 정의함 */
    Rectangle b = modal(
        a, a->session.summary.outcome == CORE_OUTCOME_WON ? u8"왕성 달성!" : u8"성채의 마지막 날", 790, 650);
    CoreRunStatsView r; /* 정수 변수(r) 저장 공간을 선언함 */
    float y = b.y + 82;
    GameUi *u = &a->ui;
    (void)core_get_run_stats(a->session.world, &r); /* run 능력치목록 처리를 조회함 (core_get_run_stats) */
    if (r.outcome == CORE_OUTCOME_LOST) {
        ui_text(u, b.x + 32, y, UI_BAD, "%s", fmt_lose_reason(r.lose_reason));
        y += 50; /* 세로좌표(y): 50 더함 */
    }
    ui_text(u, b.x + 32, y, UI_TEXT, u8"다스린 날 %d일 / 최다 주민 %d명", r.days, r.peak_population);
    y += 42; /* 세로좌표(y): 42 더함 */
    ui_text(u, b.x + 32, y, UI_TEXT, u8"견딘 습격 %d회 / 쓰러뜨린 적 %d명", r.raids_survived,
            r.enemies_killed);
    y += 42; /* 세로좌표(y): 42 더함 */
    ui_text(u, b.x + 32, y, UI_TEXT, u8"지은 건물 %d채 / 끝낸 연구 %d개", r.buildings_built, r.research_done);
    y += 70;
    if (r.outcome == CORE_OUTCOME_WON && row_button(a, b, &y, u8"계속 다스리기", 1)) { /* r.outcome == CORE_OUTCOME_WON && row_button(a, b, &y, u8"계속 다스리기", 1) 조건에 따라 분기함 */
        a->panel = PANEL_NONE;
        a->speed = 1; /* a의 속도(speed): 1 저장 */
    }
    if (row_button(a, b, &y, u8"새 게임", 1))
        game_app_open(a, PANEL_NEW); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
    if (row_button(a, b, &y, u8"제목 화면", 1)) {
        a->in_game = 0;
        a->panel = PANEL_TITLE; /* a의 패널(panel): 패널 제목(PANEL_TITLE) 저장 */
    }
}
static void confirm(GameApp *a) { /* confirm 함수의 처리 범위를 정의함 */
    Rectangle b = modal(a, u8"확인", 760, 410);
    float y = b.y + 260;
    ui_wrap(&a->ui, rect(b.x + 32, b.y + 86, b.width - 64, 150), UI_TEXT, a->confirm_text); /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
    if (ui_button(&a->ui, rect(b.x + 32, y, (b.width - 80) / 2, 44), u8"예", 1, 0, NULL)) {
        int action = a->confirm_action;
        if (action == 1) { /* action == 1 조건에 따라 분기함 */
            a->in_game = 0;
            a->panel = PANEL_TITLE;
        } else if (action == 5) { /* 앞 조건이 아니면 action == 5 조건에 따라 분기함 */
            int rc = core_expansion_expel(a->session.world, a->confirm_entity);
            game_app_result(a, rc, 0, 0);
            game_app_close(a); /* 앱 닫기 처리에 game_app_close 함수를 이용함 */
            game_session_refresh(&a->session);
        } else if (action == 2)
            a->quit = 1; /* a의 quit: 1 저장 */
        else if (action == 3)
            (void)game_app_load(a, a->backup_slot, 1);
        else if (action == 4) { /* 앞 조건이 아니면 action == 4 조건에 따라 분기함 */
            (void)game_app_save(a, a->backup_slot);
            game_app_close(a); /* 앱 닫기 처리에 game_app_close 함수를 이용함 */
        }
    }
    if (ui_button(&a->ui, rect(b.x + b.width / 2 + 8, y, (b.width - 80) / 2, 44), u8"아니오", 1, 0, NULL)) /* ui_button(&a->ui, rect(b.x + b.width / 2 + 8, y, (b.width - 80) / 2, 44), u8"아니오", 1, 0, NULL) 조건에 따라 분기함 */
        game_app_close(a);
}
void game_render_interface(GameApp *a) { /* interface 처리를 그림 */
    a->toast_area_count = 0;
    if (a->in_game) {
        a->ui.input_blocked = a->panel != PANEL_NONE || a->raid_alert_id; /* a->ui.input_blocked: a->panel != PANEL_NONE || a->raid_alert_id 저장 */
        hud(a);
        game_battle_hud(a);
        a->ui.input_blocked = a->panel != PANEL_NONE || a->raid_alert_id; /* a->ui.input_blocked: a->panel != PANEL_NONE || a->raid_alert_id 저장 */
        build_bar(a);
        inspector(a);
        notices(a); /* 알림목록 처리에 notices 함수를 이용함 */
        game_tutorial_draw(a); /* 튜토리얼 안내: HUD 위, 창 아래 */
        game_test_tools_badge(a);
        a->ui.input_blocked = a->raid_alert_id != 0 && a->panel != PANEL_TEST_TOOLS; /* a->ui.input_blocked: a->raid_alert_id != 0 && a->panel != PANEL_TEST_TOOLS 저장 */
    }
    switch (a->panel) {
    case PANEL_TITLE: /* PANEL_TITLE인 경우를 처리함 */
        game_main_menu_title(a);
        break;
    case PANEL_NEW: /* PANEL_NEW인 경우를 처리함 */
        game_main_menu_new_game(a);
        break;
    case PANEL_TEST_TOOLS: /* PANEL_TEST_TOOLS인 경우를 처리함 */
        game_test_tools_draw(a);
        break;
    case PANEL_PAUSE: /* PANEL_PAUSE인 경우를 처리함 */
        pause_menu(a);
        break;
    case PANEL_SAVE: /* PANEL_SAVE인 경우를 처리함 */
        slots(a, 1);
        break;
    case PANEL_LOAD: /* PANEL_LOAD인 경우를 처리함 */
        slots(a, 0);
        break;
    case PANEL_SETTINGS: /* PANEL_SETTINGS인 경우를 처리함 */
        settings(a);
        break;
    case PANEL_GRAPHICS: /* PANEL_GRAPHICS인 경우를 처리함 */
        graphics(a);
        break;
    case PANEL_RESEARCH: /* PANEL_RESEARCH인 경우를 처리함 */
        research(a);
        break;
    case PANEL_ACHIEVEMENTS: /* PANEL_ACHIEVEMENTS인 경우를 처리함 */
        game_achievements_panel(a);
        break;
    case PANEL_FORECAST: { /* PANEL_FORECAST인 경우를 처리함 */
        Rectangle panel=modal(a,u8"천문대 · 사건 예보",980,760);
        game_forecast_panel(a,panel); /* 주민 목록과 같은 독립 창에 예보를 표시함 */
        break;
    }
    case PANEL_PESTS: { /* PANEL_PESTS인 경우를 처리함 */
        Rectangle b=modal(a,u8"위생·쥐·방역 현황",980,680);game_ui_pest_status(a,b);break;
    }
    case PANEL_BATTLE: /* PANEL_BATTLE인 경우를 처리함 */
        game_battle_panel(a);
        break;
    case PANEL_RANK: /* PANEL_RANK인 경우를 처리함 */
        rank_panel(a);
        break;
    case PANEL_MARKET: /* PANEL_MARKET인 경우를 처리함 */
        market(a, 0);
        break;
    case PANEL_MERCHANT: /* PANEL_MERCHANT인 경우를 처리함 */
        market(a, 1);
        break;
    case PANEL_VILLAGERS: /* PANEL_VILLAGERS인 경우를 처리함 */
        villagers(a);
        break;
    case PANEL_ASSIGN: /* PANEL_ASSIGN인 경우를 처리함 */
        assign(a);
        break;
    case PANEL_LEDGER: /* PANEL_LEDGER인 경우를 처리함 */
        ledger(a);
        break;
    case PANEL_OUTCOME: /* PANEL_OUTCOME인 경우를 처리함 */
        outcome(a);
        break;
    case PANEL_CONFIRM: /* PANEL_CONFIRM인 경우를 처리함 */
        confirm(a);
        break;
    case PANEL_HELP: { /* PANEL_HELP인 경우를 처리함 */
        Rectangle b = modal(a, u8"도움말", 1000, 730);
        ui_wrap(&a->ui, rect(b.x + 32, b.y + 80, b.width - 64, b.height - 120), UI_TEXT,
                u8"WASD / 화살표: 이동 · 가운데 버튼 끌기: 카메라 이동 · 휠: 확대\n스페이스: 일시정지 · " /* 값목록(values)의 순서에 맞춰 u8"WASD / 화살표: 이동 · 가운데 버튼 끌기: 카메라 이동 · 휠: 확대\n스페이스: 일시정지 · " 초기 데이터를 배치함 */
                u8"1/2/3/4/5: 배속 · V: 주민 · X: 철거 · R: 건물/미리보기 회전\n왼쪽: 건설/선택 · 도로·성벽: "
                u8"드래그 · 오른쪽: 취소 · Esc: 닫기/메뉴\n\n"
                u8"개척지에서는 벌목지·채집장·텃밭·막사와 우물로 시작합니다. 우물은 반경8칸, 최대18명을 " /* 값목록(values)의 순서에 맞춰 u8"개척지에서는 벌목지·채집장·텃밭·막사와 우물로 시작합니다. 우물은 반경8칸, 최대18명을 " 초기 데이터를 배치함 */
                u8"공급합니다. 4~6일·8~10일에 각각2명이 조건 없이 이주합니다.\n"
                u8"경작지·농장·관개농장은 봄·여름의 실제 노동을 모아 25~30일 매일 08시부터 나누어 "
                u8"수확합니다. 텃밭은 " /* 값목록(values)의 순서에 맞춰 u8"수확합니다. 텃밭은 " 초기 데이터를 배치함 */
                u8"매일 생산하며 겨울에는 절반입니다. 연료는 석탄→원목→목재 순입니다.\n"
                u8"촌락 이후 건물 입구를 성채 도로망에 연결하세요. 도로·성문을 지워 연결이 끊기면 철거가 "
                u8"거절됩니다. 무인 건물은 빨간 느낌표, 작업·주민 상태는 아이콘으로 표시합니다.\n" /* 값목록(values)의 순서에 맞춰 u8"거절됩니다. 무인 건물은 빨간 느낌표, 작업·주민 상태는 아이콘으로 표시합니다.\n" 초기 데이터를 배치함 */
                u8"적을 실제 발견한 순간 경보가 울리고 병영이 자동 출동합니다. 연구 24종과 여섯 등급을 "
                u8"진행합니다. 가까운 보호구역으로 피신하며 내부에서는 안전 욕구가 회복됩니다.\n"
                u8"고용 계약은 이동시간 포함 정확히12일 선불이며 승급 인구·세금에는 제외합니다. 매일 자동 " /* 값목록(values)의 순서에 맞춰 u8"고용 계약은 이동시간 포함 정확히12일 선불이며 승급 인구·세금에는 제외합니다. 매일 자동 " 초기 데이터를 배치함 */
                u8"저장하며 한글 이름은 Ctrl+V로 붙여넣을 수 있습니다.\n"
                u8"처음이라면 메인 화면의 '튜토리얼'로 기본 조작을 단계별로 배울 수 있습니다.");
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    case PANEL_NONE:
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    if (a->message[0] && a->panel != PANEL_TEST_TOOLS) {
        float toast_y = fminf(GetScreenHeight() - 104.0f, GetScreenHeight() - 248.0f - 12) - 44; /* toast 세로좌표(toast_y): 초기값으로 fminf(GetScreenHeight() - 104.0f, GetScreenHeight() - 248.0f - 12) - 44 이용 */
        if (a->notice_top < a->notice_bottom)
            toast_y = (float)a->notice_top - 44;
        ui_box(rect(12, toast_y, fminf(GetScreenWidth() - 370.0f, 1000), 38), (Color){23, 20, 30, 245}); /* 패널의 바탕과 테두리를 그림 */
        ui_small(&a->ui, 22, toast_y + 8, UI_GOLD, "%s", a->message);
        Rectangle feedback = rect(12, toast_y, fminf(GetScreenWidth() - 370.0f, 1000), 38);
        if (a->toast_area_count < 8) /* a->toast_area_count < 8 조건에 따라 분기함 */
            a->toast_areas[a->toast_area_count++] = feedback;
        if (CheckCollisionPointRec(GetMousePosition(), feedback))
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s", a->message); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    }
    if (a->stress)
        ui_small(&a->ui, GetScreenWidth() - 330.0f, GetScreenHeight() - 34.0f, UI_GOLD, /* 작은 글씨로 안내 문구를 표시함 */
                 u8"FPS %d · 주민 %d · 적 %d", GetFPS(), a->session.villager_count, a->session.enemy_count);
    game_ui_building_hover(a);
    if (a->in_game && a->panel == PANEL_NONE && !a->ui.tooltip[0]) { /* a->in_game && a->panel == PANEL_NONE && !a->ui.tooltip[0] 조건에 따라 분기함 */
        Vector2 screen = GetMousePosition(), point = GetScreenToWorld2D(screen, game_gpu_screen_camera(a));
        int x = (int)floorf(point.x / 16), y = (int)floorf(point.y / 16);
        GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
        static const char *const biomes[] = {u8"초원", u8"숲",   u8"타이가", u8"산악", u8"습지",
                                             u8"설원", u8"사막", u8"호수",   u8"늪",   u8"사바나"};
        if (screen.y > 132 && screen.y < GetScreenHeight() - 248 && screen.x < GetScreenWidth() - 350 && /* screen.y > 132 && screen.y < GetScreenHeight() - 248 && screen.x < GetScreenWidth() - 350 && 조건에 따라 분기함 */
            x >= 0 && y >= 0 && x < s->summary.map_width && y < s->summary.map_height && s->exp_tiles) {
            CoreExpansionTileView *tile = &s->exp_tiles[y * s->summary.map_width + x];
            if (tile->explored) { /* tile->explored 조건에 따라 분기함 */
                if (tile->water_id) {
                    CoreWaterView water;
                    if (core_expansion_water(s->world, tile->water_id, &water) == CORE_OK) /* core_expansion_water(s->world, tile->water_id, &water) == CORE_OK 조건에 따라 분기함 */
                        snprintf(a->ui.tooltip, sizeof(a->ui.tooltip),
                                 u8"%s 수역 #%d · 호수 판정\n면적 %d칸 · 공동 어획 한도 %.2f/일\n물가는 인접 "
                                 u8"생물군계에 따라 연결됩니다.", /* biomes의 순서에 맞춰 u8"생물군계에 따라 연결됩니다." 초기 데이터를 배치함 */
                                 water.cold ? u8"차가운" : u8"따뜻한", water.id, water.area,
                                 water.capacity_milli / 1000.0);
                } else if (tile->tree_kind && tile->tree_logs_milli) { /* 앞 조건이 아니면 tile->tree_kind && tile->tree_logs_milli 조건에 따라 분기함 */
                    static const char *const names[] = {u8"자작나무", u8"소나무", u8"참나무", u8"마력수"};
                    int mature = core_expansion_tree_mature_age(tile->tree_kind);
                    snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                             u8"%s · %s\n성장 %.1f/%d일 · 원목 잔량 %.1f\n생물군계: %s",
                             names[tile->tree_kind - 1],
                             tile->tree_age < mature * 3 / 10 ? u8"묘목" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                             : tile->tree_age < mature        ? u8"유목"
                                                              : u8"성목",
                             tile->tree_age / 1000.0, mature / 1000, tile->tree_logs_milli / 1000.0, /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                             biomes[tile->biome]);
                } else
                    snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), "%s (%d,%d)", biomes[tile->biome], x, y); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                if (!tile->water_id) {
                    size_t used = strlen(a->ui.tooltip);
                    snprintf(a->ui.tooltip + used, sizeof(a->ui.tooltip) - used, /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                             u8"\n토양 점토 %.1f / 최초 %.1f · 해안 보정 %d%%\n채토장에서만 채굴하며 자연 "
                             u8"재생하지 않습니다.",
                             tile->clay_milli / 1000.0, tile->clay_initial_milli / 1000.0, /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                             tile->clay_shore_percent); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
    if (a->panel != PANEL_TEST_TOOLS && a->panel != PANEL_BATTLE)
        game_raid_alert(a); /* 습격 alert 처리에 game_raid_alert 함수를 이용함 */
    game_placement_tooltip(a);
    /* 그래픽 설정의 FPS 표시: 화면 오른쪽 위, HUD 바로 아래. */
    if (a->settings.show_fps && !a->stress)
        ui_small(&a->ui, GetScreenWidth() - 110.0f, a->in_game ? 138.0f : 8.0f, UI_GOLD, u8"FPS %d",
                 GetFPS()); /* GetFPS 함수를 호출함 */
    ui_tooltip(&a->ui);
}
