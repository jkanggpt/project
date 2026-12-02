/* lifecycle_ui.c — 코어와 같은 수치를 보여 주는 주민·시설·전투 검사창 */
#include "app.h"
#include "format.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h>
static float clamp01(float n) { return fminf(1, fmaxf(0, n)); } /* clamp01: 1·fmaxf(0, n) 중 작은 값 반환 */
static Rectangle area(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; } /* area: (Rectangle){x, y, w, h} 반환 */
const char *game_faction_name(int faction) { /* 세력 이름 관련 처리를 수행함 */
    static const char *const names[] = {u8"도적", u8"마물", u8"언데드", u8"숲", u8"북방", u8"광신도"}; /* static const char *const names[]: 배열·구조체 초기 항목을 지정함 */
    return names[faction >= 0 && faction < 6 ? faction : 0];
}
void game_portrait(GameApp *a, int appearance, Rectangle box) { /* game_portrait 함수의 처리 범위를 정의함 */
    if (appearance < 0 || appearance >= 48)
        appearance = 0;
    DrawRectangleRec(box, UI_BG); /* 지정 사각형 영역을 채움 */
    DrawTexturePro(a->assets.portraits, (Rectangle){appearance % 8 * 64.0f, appearance / 8 * 64.0f, 64, 64},
                   box, (Vector2){0, 0}, 0, WHITE);
    DrawRectangleLinesEx(box, 1, UI_EDGE); /* 지정 두께로 사각형 테두리를 그림 */
}
void game_stat_numbers(GameApp *a, const int *values, float x, float y, float gap) { /* 능력치 numbers 관련 처리를 수행함 */
    static const char *const names[] = {u8"힘", u8"민첩", u8"체력", u8"손재주", u8"지능"}; /* static const char *const names[]: 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < 5; i++) {
        ui_small(&a->ui, x + i * gap, y, game_stat_color(values[i]), "%d", values[i]);
        if (CheckCollisionPointRec(GetMousePosition(), area(x + i * gap - 2, y - 2, gap, 26))) /* CheckCollisionPointRec(GetMousePosition(), area(x + i * gap - 2, y - 2, gap, 26)) 조건에 따라 분기함 */
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip),
                     u8"%s %d · 왼쪽부터 힘 / 민첩 / 체력 / 손재주 / 지능", names[i], values[i]); /* 이름목록(names)의 순서에 맞춰 u8"%s %d · 왼쪽부터 힘 / 민첩 / 체력 / 손재주 / 지능", names[i], values[i]) 초기 데이터를 배치함 */
    }
}
Color game_stat_color(int value) { /* 능력치 색상 관련 처리를 수행함 */
    static const unsigned colors[10] = {0xF5F5F5FF, 0xFFF59DFF, 0xFDE047FF, 0xA3E635FF, 0x22C55EFF,
                                        0x38BDF8FF, 0x3B82F6FF, 0x9B5DE5FF, 0xF032B0FF, 0xEF4444FF};
    return GetColor(colors[value < 1 ? 0 : value > 10 ? 9 : value - 1]); /* GetColor 반환값 반환 */
}
void game_select(GameApp *a, int kind, int id) { /* game_select: 지도에서 대상 건물·주민을 선택함 */
    a->selection_kind = id ? kind : 0; /* a의 선택 종류(selection_kind): id ? kind : 0 저장 */
    a->selection_id = id;
    if (id) { /* 목록에서 대상을 선택하면 이전 건설·철거 모드를 끝냄 */
        a->build_type = -1;
        a->demolish = 0; /* a의 철거(demolish): 0 저장 */
    }
    a->selected_building = kind == 1 ? id : 0;
    a->selected_villager = kind == 2 ? id : 0; /* a의 선택값 주민(selected_villager): kind == 2 ? id : 0 저장 */
    a->inspector_scroll = 0;
}
void game_building_label(const GameSession *s, int id, char *out, size_t capacity) { /* 건물 표시문구 관련 처리를 수행함 */
    const CoreBuildingView *b = NULL;
    for (int i = 0; i < s->building_count; i++)
        if (s->buildings[i].id == id) { /* s->buildings[i].id == id 조건에 따라 분기함 */
            b = &s->buildings[i];
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
    if (!b) {
        snprintf(out, capacity, u8"없음"); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        return;
    }
    if (b->type == CORE_BLD_KEEP) /* b->type == CORE_BLD_KEEP 조건에 따라 분기함 */
        snprintf(out, capacity, u8"영주관");
    else
        snprintf(out, capacity, "%s#%d", core_expansion_building_name(b->type), b->type_serial); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
}
static void life_icons(GameApp *a, float x, float y, int icon, int count, float proportion) { /* life_icons 함수의 처리 범위를 정의함 */
    Texture2D t = a->assets.life_icons; /* 텍스처(t): 초기값으로 a->assets.life_icons 이용 */
    int quarters = (int)roundf(clamp01(proportion) * count * 4);
    for (int i = 0; i < count; i++) {
        Rectangle dest = {x + i * 27, y, 23, 23}, source = {icon * 64.0f, 0, 64, 64}; /* 사각형(dest): 배열·구조체 초기 항목을 지정함 */
        if (t.id) {
            DrawTexturePro(t, source, dest, (Vector2){0, 0}, 0, (Color){80, 80, 85, 255});
            int q = quarters - i * 4; /* q: 초기값으로 quarters - i * 4 이용 */
            if (q < 0)
                q = 0;
            if (q > 4) /* q > 4 조건에 따라 분기함 */
                q = 4;
            if (q) {
                source.width *= q / 4.0f; /* source의 너비(width): q / 4.0f 곱함 */
                dest.width *= q / 4.0f;
                DrawTexturePro(t, source, dest, (Vector2){0, 0}, 0, WHITE); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
            }
        } else {
            DrawRectangleLinesEx(dest, 1, UI_MUTED); /* 지정 두께로 사각형 테두리를 그림 */
            DrawRectangleRec(
                area(dest.x, dest.y, dest.width * clamp01((quarters - i * 4) / 4.0f), dest.height), UI_GOLD); /* area 함수를 호출함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static const char *const fields[12] = {u8"농업", u8"임업", u8"광업", u8"축산", u8"어업", u8"채렵",
                                       u8"가공", u8"경비", u8"의료", u8"교역", u8"학술", u8"마법"};
static const char *const skill_names[4] = {u8"초보", u8"도제", u8"직인", u8"장인"}; /* static const char *const skill_names[4]: 배열·구조체 초기 항목을 지정함 */
static Color skill_color(int level) { /* 숙련도 색상 관련 처리를 수행함 */
    return GetColor((unsigned[]){0x9CA3AFFF, 0x6366F1FF, 0xE11D48FF, 0xFACC15FF}[level]); /* GetColor 반환값 반환 */
}
static int skill_level(int minutes) { /* 숙련도 level 관련 처리를 수행함 */
    return minutes >= core_expansion_skill_threshold(3)   ? 3 /* minutes >= core_expansion_skill_threshold(3) ? 3 반환 */
           : minutes >= core_expansion_skill_threshold(2) ? 2
           : minutes >= core_expansion_skill_threshold(1) ? 1
                                                          : 0; /* skill_level 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
float game_person_details(GameApp *a, const CoreVillagerView *v, float x, float y, float width) { /* 주민 details 관련 처리를 수행함 */
    GameUi *u = &a->ui; /* UI 상태(u): 초기값으로 &a의 화면UI(ui) 이용 */
    char label[180], job[120];
    game_building_label(&a->session, v->workplace_id, job, sizeof(job));
    game_portrait(a, v->appearance, area(x, y, 64, 64)); /* game_portrait 함수를 호출함 */
    ui_small(u, x + 74, y + 2, UI_GOLD, u8"%s #%d", v->name, v->personal_id);
    ui_small(u, x + 74, y + 31, UI_MUTED, "%s", fmt_villager_state(v->state));
    y += 74; /* 세로좌표(y): 74 더함 */
    ui_small(u, x, y, UI_TEXT, u8"일터: %s", job);
    y += 27;
    CoreWorkSchedule schedule; /* 일정(schedule) 저장 공간을 선언함 */
    core_expansion_schedule(a->session.world, v->id, &schedule);
    ui_small(u, x, y, UI_MUTED, u8"근무 %02d:%02d~%02d:%02d %s", schedule.start / 60, schedule.start % 60,
             schedule.end / 60, schedule.end % 60, schedule.on_duty ? u8"근무조" : u8"비번"); /* ui_small 호출의 후속 인자를 지정함: schedule.end / 60, schedule.end % 60, schedule.on_duty ? u8"근무조" : u8… */
    y += 26;
    if (schedule.second_end) {
        ui_small(u, x, y, UI_MUTED, u8"후반 %02d:%02d~%02d:%02d", schedule.second_start / 60, /* 작은 글씨로 안내 문구를 표시함 */
                 schedule.second_start % 60, schedule.second_end / 60, schedule.second_end % 60);
        y += 25; /* 세로좌표(y): 25 더함 */
    }
    if (v->workplace_id && a->session.building_defs[v->job].category == CORE_CAT_TOWERS) {
        for (int shift = 0; shift < 2; shift++) /* int shift = 0부터 shift < 2 동안 반복함 */
            if (ui_button(u, area(x + shift * width / 2, y, width / 2 - 3, 28),
                          shift ? u8"야간조" : u8"주간조", 1, schedule.shift == shift,
                          u8"동료와 교대 · 하루 1회 변경")) { /* 숙련도 이름목록(skill_names)의 순서에 맞춰 u8"동료와 교대 · 하루 1회 변경")) { 초기 데이터를 배치함 */
                int rc = core_expansion_set_shift(a->session.world, v->id, shift);
                if (rc != CORE_OK)
                    snprintf(a->message, sizeof(a->message), u8"오늘 이미 변경했거나 전투 중입니다."); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                (void)game_session_refresh(&a->session);
            }
        y += 35; /* 세로좌표(y): 35 더함 */
    }
    if (v->workplace_id && ui_button(u, area(x, y, width, 30), u8"일터 선택·범위 보기", 1, 0, job))
        game_select(a, 1, v->workplace_id); /* 지도에서 대상 건물·주민을 선택함 */
    if (v->workplace_id)
        y += 38;
    const int values[5] = {v->strength, v->agility, v->vitality, v->dexterity, v->intellect}; /* values[5]: 배열·구조체 초기 항목을 지정함 */
    static const char *const names[5] = {u8"힘", u8"민첩", u8"체력", u8"손재주", u8"지능"};
    for (int i = 0; i < 5; i++) {
        int value = values[i], limit = v->initial_stats[i] + CORE_EXP_STAT_GAIN_LIMIT; /* 값(value): 초기값으로 values[i], limit = v->initial_stats[i] + CORE_EXP_STAT_GAIN_LIMIT 이용 */
        if (limit > CORE_EXP_STAT_LIMIT)
            limit = CORE_EXP_STAT_LIMIT;
        int maximum = value >= limit, threshold = core_expansion_stat_xp_threshold(value); /* 최댓값(maximum): 초기값으로 value >= limit, threshold = core_expansion_stat_xp_threshold(value) 이용 */
        Color color = game_stat_color(value);
        ui_small(u, x, y, color, u8"%s %d", names[i], value);
        if(CheckCollisionPointRec(GetMousePosition(),area(x,y,width,24))) /* CheckCollisionPointRec(GetMousePosition(),area(x,y,width,24)) 조건에 따라 분기함 */
            snprintf(u->tooltip,sizeof(u->tooltip),u8"%s 개인 성장 한도 %d · 최초 능력치 +3, 최대10",names[i],limit);
        if (maximum)
            ui_small(u, x + 150, y, UI_MUTED, "MAX"); /* 작은 글씨로 안내 문구를 표시함 */
        else
            ui_small(u, x + 116, y, UI_MUTED, "%.1f/%.0f XP", v->stat_xp[i] / 1000.0, threshold / 1000.0);
        y += 24; /* 세로좌표(y): 24 더함 */
        for (int n = 0; n < 10; n++)
            DrawRectangleRec(area(x + n * width / 10, y, width / 10 - 2, 7), n < value ? color : UI_BG);
        y += 10; /* 세로좌표(y): 10 더함 */
        ui_bar(area(x, y, width, 3), maximum || !threshold ? 1 : v->stat_xp[i] / (float)threshold,
               maximum ? UI_MUTED : color);
        y += 14; /* 세로좌표(y): 14 더함 */
    }
    int skill = a->skill_tab;
    if (skill < 0 || skill >= 12) /* skill < 0 || skill >= 12 조건에 따라 분기함 */
        skill = 0;
    for (int i = 0; i < 12; i++) {
        int level = skill_level(v->skill_minutes[i]); /* level: 초기값으로 skill_level 반환값 이용 */
        if (ui_button(u, area(x + i % 3 * width / 3, y + i / 3 * 30, width / 3 - 3, 27), fields[i], 1,
                      skill == i, skill_names[level]))
            a->skill_tab = i; /* a의 숙련도 탭(skill_tab): i 저장 */
        DrawRectangleLinesEx(area(x + i % 3 * width / 3, y + i / 3 * 30, width / 3 - 3, 27), 1,
                             skill_color(level)); /* 숙련도 색상 처리에 skill_color 함수를 이용함 */
    }
    y += 127;
    int level = skill_level(v->skill_minutes[skill]); /* level: 초기값으로 skill_level 반환값 이용 */
    float days = v->skill_minutes[skill] / (float)CORE_EXP_WORKDAY_MINUTES;
    float max_days = core_expansion_skill_threshold(3) / (float)CORE_EXP_WORKDAY_MINUTES;
    ui_small(u, x, y, skill_color(level), u8"%s · %s · %.1f/%.0f근무일", fields[skill], skill_names[level], /* 작은 글씨로 안내 문구를 표시함 */
             days, max_days);
    y += 26;
    ui_bar(area(x, y, width, 9), days / max_days, skill_color(level)); /* 현재량과 한도로 상태 막대를 그림 */
    y += 17;
    if (level == 3)
        ui_small(u, x, y, skill_color(level), u8"MAX · 장인"); /* 작은 글씨로 안내 문구를 표시함 */
    else
        ui_small(u, x, y, UI_MUTED, u8"다음 단계 %.1f근무일 · 1일 %d시간",
                 core_expansion_skill_threshold(level + 1) / (double)CORE_EXP_WORKDAY_MINUTES - days, /* 숙련도 문턱 처리에 core_expansion_skill_threshold 함수를 이용함 */
                 CORE_EXP_WORKDAY_MINUTES / 60);
    y += 30;
    int32_t efficiency = 100; /* 능률(efficiency): 초기값으로 100 이용 */
    core_expansion_profession_efficiency(a->session.world, v->id, skill, &efficiency);
    ui_small(u, x, y, UI_GOLD, u8"%s 능률 E %.2f", fields[skill], efficiency / 100.0);
    y += 28; /* 세로좌표(y): 28 더함 */
    if (skill == 7) {
        int32_t ranged = 100;
        core_expansion_efficiency(a->session.world, v->id, CORE_BLD_TOWER, &ranged); /* 능률 처리에 core_expansion_efficiency 함수를 이용함 */
        ui_small(u, x, y, UI_MUTED, u8"방어탑 능률 E %.2f", ranged / 100.0);
        y += 26; /* 세로좌표(y): 26 더함 */
    }
    const char *const life_names[] = {u8"행복도", u8"기분", u8"포만", u8"휴식", u8"안전"};
    float proportions[] = {v->happiness / 100.0f, (v->mood + 200) / 400.0f, v->hunger / 100.0f, /* proportions[]: 배열·구조체 초기 항목을 지정함 */
                           v->rest / 100.0f, v->safety / 100.0f};
    for (int i = 0; i < 5; i++) {
        int value = (int[]){v->happiness, v->mood, v->hunger, v->rest, v->safety}[i]; /* 값(value): 초기값으로 (int[]){v->happiness, v->mood, v->hunger, v->rest, v->safety}[i] 이용 */
        snprintf(label, sizeof(label), i == 1 ? u8"%s %+d/200" : u8"%s %d/100", life_names[i], value);
        ui_small(u, x, y, UI_TEXT, "%s", label);
        life_icons(a, x + 122, y, i, i == 0 ? 5 : 4, proportions[i]); /* life_icons 함수를 호출함 */
        y += 31;
    }
    ui_small(u, x, y, UI_TEXT, "HP %d/%d", v->health * v->combat_max_hp / 100, v->combat_max_hp); /* 작은 글씨로 안내 문구를 표시함 */
    y += 25;
    ui_bar(area(x, y, width, 12), v->health / 100.0f, UI_GOOD);
    y += 25; /* 세로좌표(y): 25 더함 */
    GamePersonCombat combat = game_person_combat(v, v->job);
    if (combat.damage) {
        ui_small(u, x, y, UI_TEXT, u8"공격 %d · 사거리 %d · 주기 %d분", combat.damage, combat.range, /* 작은 글씨로 안내 문구를 표시함 */
                 combat.cooldown);
        y += 27; /* 세로좌표(y): 27 더함 */
    }
    static const char *const causes[29] = {
        u8"식사",        u8"물 마시기", u8"갈증 발생",   u8"식수 부족", /* causes의 순서에 맞춰 u8"식사", u8"물 마시기", u8"갈증 발생", u8"식수 부족" 초기 데이터를 배치함 */
        u8"배고픔 시작", u8"허기 지속", u8"충분한 수면", u8"근무 성취",
        u8"장시간 근무", u8"안전 산책", u8"교육 방문",   u8"보호구역 안전",
        u8"일상 피로",   u8"위험 목격", u8"근무조 적응", u8"습격 불안", /* causes의 순서에 맞춰 u8"일상 피로", u8"위험 목격", u8"근무조 적응", u8"습격 불안" 초기 데이터를 배치함 */
        u8"근접 위협",   u8"피격",      u8"중상",        u8"사망 목격",
        u8"습격 종료",   u8"문화 방문", u8"식수 중단",   u8"통근 피로",
        u8"습격 목격",   u8"대피",      u8"수면 방해",   u8"공동체 사망 충격", /* causes의 순서에 맞춰 u8"습격 목격", u8"대피", u8"수면 방해", u8"공동체 사망 충격" 초기 데이터를 배치함 */
        u8"미술관 관람"};
    if (v->mood_cause >= 32 && v->mood_cause < 61)
        ui_small(u, x, y, UI_MUTED, u8"%s %+d · %d일 %02d:%02d", causes[v->mood_cause - 32], /* 작은 글씨로 안내 문구를 표시함 */
                 v->mood_event_amount, v->mood_event_tick / 144 + 1, (v->mood_event_tick % 144) * 10 / 60,
                 (v->mood_event_tick % 6) * 10);
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        ui_small(u, x, y, UI_MUTED, u8"기분 변화: 생활·문화·부상 사건");
    y += 30;
    if (v->mood_event_source) { /* v->mood_event_source 조건에 따라 분기함 */
        const char *source = NULL;
        CoreRaiderInfo enemy;
        CoreAnimalInfo animal; /* 동물종 정보(animal) 저장 공간을 선언함 */
        if (v->mood_source_kind == 1 && v->mood_source_type > 0 &&
            core_expansion_raider_info(v->mood_source_type - 1, &enemy) == CORE_OK)
            source = enemy.name; /* 원본(source): enemy의 이름(name) 저장 */
        if (v->mood_source_kind == 2 && v->mood_source_type > 0 &&
            core_expansion_animal_info(v->mood_source_type - 1, &animal) == CORE_OK)
            source = animal.name; /* 원본(source): animal의 이름(name) 저장 */
        if (v->mood_source_kind == 3) {
            game_building_label(&a->session, v->mood_event_source, label, sizeof(label));
            source = label; /* 원본(source): 표시문구(label) 저장 */
        }
        if (source) {
            ui_small(u, x, y, UI_MUTED, u8"원인: %s #%d", source, v->mood_event_source); /* 작은 글씨로 안내 문구를 표시함 */
            y += 27; /* 세로좌표(y): 27 더함 */
        }
    }
    return y; /* 세로좌표(y) 반환 */
}
float game_facility_details(GameApp *a, const CoreBuildingView *b, float x, float y, float width) { /* game_facility_details 함수의 처리 범위를 정의함 */
    CoreFacilityView f; /* 시설 정보(f) 저장 공간을 선언함 */
    GameUi *u = &a->ui;
    if (core_expansion_facility(a->session.world, b->id, b->type, b->x, b->y, b->rotation, &f) != CORE_OK)
        return y; /* 세로좌표(y) 반환 */
    if (b->id)
        ui_small(u, x, y, UI_TEXT, u8"배치 %d/%d · 현장 %d · 오늘 노동 F %.2f", f.assigned, b->worker_slots,
                 f.present, f.labor_milli / 1000.0); /* ui_small 호출의 후속 인자를 지정함: f.present, f.labor_milli / 1000.0) */
    else
        ui_small(u, x, y, UI_MUTED, u8"건설 후보 · 기준 F=1 · 근무 전");
    y += 28; /* 세로좌표(y): 28 더함 */
    int32_t weights[5];
    if (core_expansion_weights(b->type, weights) == CORE_OK) {
        ui_small(u, x, y, UI_MUTED, u8"힘%d%% · 민첩%d%% · 체력%d%%", weights[0], weights[1], weights[2]); /* 작은 글씨로 안내 문구를 표시함 */
        y += 24;
        ui_small(u, x, y, UI_MUTED, u8"손재주%d%% · 지능%d%%", weights[3], weights[4]);
        y += 26; /* 세로좌표(y): 26 더함 */
        int sum = 0;
        for (int i = 0; i < a->session.villager_count; i++) {
            const CoreVillagerView *worker = &a->session.villagers[i]; /* 주민 조회값(worker): 초기값으로 &a->session.villagers[i] 이용 */
            if (!b->id || worker->workplace_id != b->id)
                continue;
            int32_t efficiency = 0; /* 능률(efficiency): 초기값으로 0 이용 */
            core_expansion_efficiency(a->session.world, worker->id, b->type, &efficiency);
            sum += efficiency; /* 합계(sum): 능률(efficiency) 더함 */
        }
        ui_small(u, x, y, UI_GOLD, u8"배치 능률 합계 (E) %.2f", sum / 100.0);
        y += 29; /* 세로좌표(y): 29 더함 */
    }
    if (b->state == CORE_BSTATE_CONSTRUCTING) {
        ui_wrap(u, area(x, y, width, 55), UI_GOLD, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                core_expansion_build_locked(a->session.world) ? u8"습격 중 공사 중단 · 적 철수 완료 후 재개"
                                                              : u8"공사 중 · 생산 시작 전");
        y += 58; /* 세로좌표(y): 58 더함 */
    }
    if (f.radius) {
        ui_small(u, x, y, UI_MUTED, u8"작업 반경 %d · 명목 %.1f/일", f.radius, f.nominal_milli / 1000.0); /* 작은 글씨로 안내 문구를 표시함 */
        y += 27;
    }
    if (f.range) { /* f.range 조건에 따라 분기함 */
        ui_small(u, x, y, SKYBLUE, u8"공격 %d · 사거리 %d · 주기 %d분", f.attack, f.range, f.cooldown);
        y += 27; /* 세로좌표(y): 27 더함 */
    }
    if (b->job_field == 1) {
        ui_wrap(u, area(x, y, width, 66), UI_TEXT, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                TextFormat(u8"성목 %d그루\n일반 원목 %.1f · 마력수 원목 %.1f", f.mature_trees,
                           f.logs_milli / 1000.0, f.magic_logs_milli / 1000.0));
        y += 70; /* 세로좌표(y): 70 더함 */
    }
    if (b->job_field == 2)
        for (int i = 0; i < CORE_RES_COUNT; i++) { /* int i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
            int resource = core_expansion_display_resource(i);
            if (!f.deposits[resource] || (b->type == CORE_BLD_CLAY_PIT && resource != CORE_RES_CLAY))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            ui_small(u, x, y, UI_TEXT, u8"%s 재고 %.1f", fmt_resource_name(resource),
                     f.deposits[resource] / 1000.0);
            y += 25; /* 세로좌표(y): 25 더함 */
        }
    if (f.annual_yield) {
        ui_small(u, x, y, UI_TEXT, u8"연간 기준 수확 %d · 실제 작기 노동 반영", f.annual_yield); /* 작은 글씨로 안내 문구를 표시함 */
        y += 28;
    }
    for (int i = 0; i < CORE_RES_COUNT; i++) { /* int i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
        int r = core_expansion_display_resource(i);
        if (f.nominal_input[r]) {
            ui_small(u, x, y, UI_MUTED, u8"소비 %s · 기준 %.1f / 계산 %.1f", fmt_resource_name(r), /* 작은 글씨로 안내 문구를 표시함 */
                     f.nominal_input[r] / 1000.0, f.actual_input[r] / 1000.0);
            y += 25; /* 세로좌표(y): 25 더함 */
        }
        if (f.nominal_output[r]) {
            ui_small(u, x, y, UI_TEXT, u8"생산 %s · 기준 %.1f / 계산 %.1f", fmt_resource_name(r), /* 작은 글씨로 안내 문구를 표시함 */
                     f.nominal_output[r] / 1000.0, f.actual_output[r] / 1000.0);
            y += 25; /* 세로좌표(y): 25 더함 */
        }
    }
    if (f.fuel_milli) { /* f.fuel_milli 조건에 따라 분기함 */
        ui_small(u, x, y, UI_MUTED, u8"계산 연료 %.2f/일", f.fuel_milli / 1000.0);
        y += 25; /* 세로좌표(y): 25 더함 */
    }
    if (f.stopped_reason) {
        ui_small(u, x, y, UI_BAD, "%s", fmt_deny_reason(f.stopped_reason)); /* 작은 글씨로 안내 문구를 표시함 */
        y += 27;
    }
    if (f.trade_base) { /* f.trade_base 조건에 따라 분기함 */
        ui_small(u, x, y, UI_TEXT, u8"거래 %d/%d · 기준 %d", f.trade_used, f.trade_limit, f.trade_base);
        y += 25;
        ui_small(u, x, y, UI_MUTED, u8"직원 E %.2f · 다음 재입고 %d일", f.trade_efficiency / 100.0, /* 작은 글씨로 안내 문구를 표시함 */
                 f.trade_next_day);
        y += 27; /* 세로좌표(y): 27 더함 */
    }
    if (!b->id)
        return y; /* 세로좌표(y) 반환 */
    if (b->worker_slots && !f.present) {
        ui_small(u, x, y, UI_BAD, u8"현장 직원 없음 · 근무·이동 상태 확인");
        y += 28; /* 세로좌표(y): 28 더함 */
    }
    int tower = a->session.building_defs[b->type].category == CORE_CAT_TOWERS;
    for (int group = 0; group < (tower ? 2 : 1); group++) { /* int group = 0부터 group < (tower ? 2 : 1) 동안 반복함 */
        int members = 0;
        if (tower) {
            ui_small(u, x, y, UI_GOLD, "%s", group ? u8"야간 · 18:00~06:00" : u8"주간 · 06:00~18:00"); /* 작은 글씨로 안내 문구를 표시함 */
            y += 30;
        }
        for (int i = 0; i < a->session.villager_count; i++) { /* int i = 0부터 i < a->session.villager_count 동안 반복함 */
            const CoreVillagerView *v = &a->session.villagers[i];
            if (v->workplace_id != b->id)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            CoreWorkSchedule schedule;
            core_expansion_schedule(a->session.world, v->id, &schedule);
            if (tower && schedule.shift != group) /* tower && schedule.shift != group 조건에 따라 분기함 */
                continue;
            members++;
            char label[180]; /* label[180] 저장 공간을 선언함 */
            snprintf(label, sizeof(label), u8"%s · %s%s", v->name,
                     v->mission == CORE_MISSION_SCOUT    ? u8"정찰"
                     : v->mission == CORE_MISSION_PATROL ? u8"순찰" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                                                         : fmt_villager_state(v->state),
                     v->id == b->combat_guard_id ? u8" · 전투 담당" : "");
            if (ui_button(u, area(x, y, width, 92), "", 1, 0, label)) /* ui_button(u, area(x, y, width, 92), "", 1, 0, label) 조건에 따라 분기함 */
                game_select(a, 2, v->id);
            game_portrait(a, v->appearance, area(x + 3, y + 3, 42, 42));
            ui_small(u, x + 52, y + 3, UI_TEXT, "%s", v->name); /* 작은 글씨로 안내 문구를 표시함 */
            ui_small(u, x + 52, y + 25, UI_MUTED, "%s%s", v->id == b->combat_guard_id ? u8"전투 담당 · " : "",
                     fmt_villager_state(v->state));
            int values[5] = {v->strength, v->agility, v->vitality, v->dexterity, v->intellect}; /* values[5]: 배열·구조체 초기 항목을 지정함 */
            game_stat_numbers(a, values, x + 7, y + 59, 36);
            int32_t efficiency = 0;
            core_expansion_efficiency(a->session.world, v->id, b->type, &efficiency); /* 능률 처리에 core_expansion_efficiency 함수를 이용함 */
            ui_small(u, x + width - 96, y + 59, UI_GOLD, "E %.2f", efficiency / 100.0);
            y += 99; /* 세로좌표(y): 99 더함 */
        }
        if (tower && !members) {
            ui_small(u, x, y, UI_BAD, u8"미배치"); /* 작은 글씨로 안내 문구를 표시함 */
            y += 29;
        }
        if (tower && !members && /* tower && !members && 조건에 따라 분기함 */
            ui_button(u, area(x, y, width, 30), group ? u8"야간 일꾼 선택" : u8"주간 일꾼 선택", 1, 0,
                      NULL)) {
            a->assign_shift = group; /* a의 배치 shift(assign_shift): 묶음(group) 저장 */
            game_app_open(a, PANEL_ASSIGN);
        }
        if (tower && !members) /* tower && !members 조건에 따라 분기함 */
            y += 39;
    }
    return y; /* 세로좌표(y) 반환 */
}
int game_unit_details(GameApp *a, float x, float *yp, float width) { /* game_unit_details 함수의 처리 범위를 정의함 */
    if (a->selection_kind != 3 && a->selection_kind != 4) /* a->selection_kind != 3 && a->selection_kind != 4 조건에 따라 분기함 */
        return 0;
    GameSession *s = &a->session;
    float y = *yp; /* 세로좌표(y): 초기값으로 yp 이용 */
    char text[700];
    int hp = 0, maximum = 1, px = 0, py = 0;
    if (a->selection_kind == 3) { /* a->selection_kind == 3 조건에 따라 분기함 */
        CoreAnimalView *animal = NULL;
        CoreAnimalInfo info;
        for (int i = 0; i < s->animal_count; i++) /* int i = 0부터 i < s->animal_count 동안 반복함 */
            if (s->animals[i].id == a->selection_id) {
                animal = &s->animals[i];
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        if (!animal) {
            ui_text(&a->ui, x, y, UI_MUTED, u8"처치됨 / 사라짐"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
            *yp = y + 40;
            return 1; /* 1 반환 */
        }
        px = animal->x_milli / 1000;
        py = animal->y_milli / 1000; /* py: animal->y_milli / 1000 저장 */
        core_expansion_animal_info(animal->kind, &info);
        if (s->visibility[py * s->summary.map_width + px] < 2) {
            ui_text(&a->ui, x, y, UI_MUTED, u8"현재 시야 밖"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
            *yp = y + 40;
            return 1; /* 1 반환 */
        }
        hp = animal->hp;
        maximum = info.hp; /* 최댓값(maximum): info의 체력(hp) 저장 */
        snprintf(text, sizeof(text),
                 u8"%s #%d · %s\n성향 %s · 생물량 %d\n공격 %d · 주기 %d분 · 사거리 %d\n속도 %.2f · 수영 "
                 u8"%.2f\n행동: %s\n전리품 식량%d / 가죽%d / 마정석%d\n지역 %d · 나이 %d일", /* 값목록(values)의 순서에 맞춰 u8"%.2f\n행동: %s\n전리품 식량%d / 가죽%d / 마정석%d\n지역 %d · 나이 %d일" 초기 데이터를 배치함 */
                 info.name, animal->id,
                 animal->owner                                    ? u8"가축"
                 : core_expansion_animal_class(animal->kind) == 1 ? u8"환상종" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                                                                  : u8"야생",
                 info.behavior == 2   ? u8"공격적"
                 : info.behavior == 1 ? u8"중립" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                                      : u8"온순",
                 info.biomass, info.attack, info.attack_minutes, info.attack_range, info.speed_milli / 1000.0,
                 info.swim_milli / 1000.0, /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                 animal->attack_remaining_milli                ? u8"공격"
                 : animal->retaliation_until > s->summary.tick ? u8"반격"
                                                               : u8"이동", /* : u8"이동" 식의 인자·연산을 이어 구성함 */
                 info.food, info.leather, info.mana_drop, animal->region, animal->age);
        if (animal->owner) {
            char home[120]; /* home[120] 저장 공간을 선언함 */
            game_building_label(s, animal->owner, home, sizeof(home));
            CoreBuildingView *owner = game_building(s, animal->owner);
            CoreLivestockInfo husbandry = {0}; /* husbandry: 모든 필드를 0으로 초기화함 */
            core_expansion_livestock_info(animal->kind, owner ? owner->type : CORE_BLD_RANCH, &husbandry);
            int mature = husbandry.mature_days;
            int resource=0,output=0,feed=0; /* 자원(resource): 초기값으로 0,output=0,feed=0 이용 */
            core_expansion_livestock_prediction(s->world,animal->id,&resource,&output,&feed);
            int portrait=animal->kind==8?1:animal->kind==9?2:husbandry.slot;
            DrawTexturePro(a->assets.livestock_portraits,area(portrait*64.0f,animal->age<mature?64.0f:0,64,64),area(x,y,52,52),(Vector2){0,0},0,WHITE); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
            ui_small(&a->ui,x+60,y,UI_TEXT,u8"예상 %s %.2f/일",fmt_resource_name(resource),output/1000.0);
            ui_small(&a->ui,x+60,y+21,UI_MUTED,u8"사료 %.2f/일",feed/1000.0);
            if(animal->production.valid_yesterday)ui_small(&a->ui,x+60,y+42,UI_MUTED,u8"전일 실제 %.2f",animal->production.output_yesterday[resource]/1000.0); /* animal->production.valid_yesterday 조건에 따라 분기함 */
            else ui_small(&a->ui,x+60,y+42,UI_MUTED,u8"전일 기록 없음");
            y+=66;
            size_t n = strlen(text); /* n: 초기값으로 문자열 바이트 길이 이용 */
            snprintf(text + n, sizeof(text) - n, u8"\n소속 %s · 사료: 식량\n굶은 날 %d · %s · 성숙까지 %d일",
                     home, animal->starve_days, animal->age >= mature ? u8"성체" : u8"유년",
                     animal->age >= mature ? 0 : mature - animal->age); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
    } else {
        GameEnemy *enemy = game_enemy(s, a->selection_id); /* 적(enemy): 초기값으로 game_enemy 반환값 이용 */
        if (!enemy || enemy->hp <= 0) {
            ui_text(&a->ui, x, y, UI_MUTED, u8"처치됨 / 사라짐");
            *yp = y + 40; /* yp: y + 40 저장 */
            return 1;
        }
        px = (int)enemy->actor.position.x; /* px: (int)enemy->actor.position.x 저장 */
        py = (int)enemy->actor.position.y;
        if (s->visibility[py * s->summary.map_width + px] < 2) {
            ui_text(&a->ui, x, y, UI_MUTED, u8"현재 시야 밖"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
            *yp = y + 40;
            return 1; /* 1 반환 */
        }
        hp = enemy->hp;
        maximum = enemy->def.hp; /* 최댓값(maximum): enemy->def.hp 저장 */
        static const char *const factions[] = {u8"도적", u8"마물", u8"언데드", u8"숲", u8"북방", u8"광신도"};
        static const char *const abilities[] = {
            u8"없음",           u8"아군 공격 +10%",    u8"성벽 피해 2배", /* abilities의 순서에 맞춰 u8"없음", u8"아군 공격 +10%", u8"성벽 피해 2배" 초기 데이터를 배치함 */
            u8"성벽 통과",      u8"해골 소환 · 2시간", u8"아군 치유 · 2시간",
            u8"성벽 피해 +50%", u8"냉기 둔화 25%",     u8"범위 충격",
            u8"사망 폭발",      u8"범위 심판"}; /* abilities의 순서에 맞춰 u8"사망 폭발", u8"범위 심판"} 초기 데이터를 배치함 */
        snprintf(text, sizeof(text),
                 u8"%s #%d · %s\n현재 공격 %d · 주기 %d분 · 사거리 %d\n이동속도 %.2f · %s\n현재: %s\n소환자 "
                 u8"#%d\n공격기간 남음 %.1f시간", /* abilities의 순서에 맞춰 u8"#%d\n공격기간 남음 %.1f시간" 초기 데이터를 배치함 */
                 enemy->info.name, enemy->actor.id, factions[enemy->info.faction],
                 game_enemy_damage(s, enemy,
                                   enemy->attack_kind == 2 ? game_building(s, enemy->attack_target) : NULL), /* game_enemy_damage 호출의 후속 인자를 지정함: enemy->attack_kind == 2 ? game_building(s, enemy->attack_target) : NU… */
                 enemy->def.cooldown, enemy->def.range, enemy->def.speed / 1000.0,
                 abilities[enemy->info.ability >= 0 && enemy->info.ability < 11 ? enemy->info.ability : 0],
                 enemy->fleeing                                         ? u8"철수" /* game_enemy_damage 호출의 후속 인자를 지정함: enemy->fleeing ? u8"철수" */
                 : enemy->attack_serial && enemy->attack_elapsed < 4.8f ? u8"공격"
                                                                        : u8"접근",
                 enemy->summoner_id, fmaxf(0, (s->raid.assault_end_tick - s->summary.tick) / 6.0f)); /* game_enemy_damage 호출의 후속 인자를 지정함: enemy->summoner_id, fmaxf(0, (s->raid.assault_end_tick - s->summary.t… */
    }
    ui_wrap(&a->ui, area(x, y, width, 350), UI_TEXT, text);
    y += 355; /* 세로좌표(y): 355 더함 */
    ui_small(&a->ui, x, y, UI_GOOD, "HP %d/%d", hp, maximum);
    y += 28;
    ui_bar(area(x, y, width, 14), hp / (float)maximum, UI_GOOD); /* 현재량과 한도로 상태 막대를 그림 */
    y += 32;
    *yp = y;
    return 1; /* 1 반환 */
}
void game_raid_alert(GameApp *a) { /* 습격 alert 관련 처리를 수행함 */
    if (!a->raid_alert_id) /* a의 습격 alert 식별자(raid_alert_id) 값이 비어 있는지 확인함 */
        return;
    a->ui.input_blocked = 0;
    a->ui.tooltip[0] = '\0'; /* a->ui.tooltip[0]: '\0' 저장 */
    GameSession *s = &a->session;
    float width = fminf(960, GetScreenWidth() - 40.0f), height = fminf(760, GetScreenHeight() - 40.0f);
    Rectangle box = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height}; /* 사각형(box): 배열·구조체 초기 항목을 지정함 */
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){0, 0, 0, 185});
    ui_box(box, UI_PANEL);
    int faction = s->raid.type - 1; /* 세력(faction): 초기값으로 s->raid.type - 1 이용 */
    if (faction < 0 || faction > 5)
        faction = 0;
    DrawTexturePro(a->assets.factions, area(faction % 3 * 128.0f, faction / 3 * 128.0f, 128, 128), /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                   area(box.x + 24, box.y + 16, 84, 84), (Vector2){0, 0}, 0, WHITE);
    DrawTextEx(a->assets.font, game_faction_name(faction), (Vector2){box.x + 124, box.y + 21}, 34, 0,
               UI_GOLD); /* DrawTextEx 호출의 후속 인자를 지정함: UI_GOLD) */
    ui_small(&a->ui, box.x + 124, box.y + 66, UI_BAD, u8"습격 발견 · 최초 발견/공격부터 48시간 · 일시정지");
    int found = 0;
    for (int n = 0; n < s->enemy_count; n++) { /* int n = 0부터 n < s->enemy_count 동안 반복함 */
        GameEnemy *e = &s->enemies[n];
        int p = (int)e->actor.position.y * s->summary.map_width + (int)e->actor.position.x;
        found += e->hp > 0 && p >= 0 && p < s->cells && s->visibility[p] >= 2; /* 발견여부(found): e->hp > 0 && p >= 0 && p < s->cells && s->visibility[p] >= 2 더함 */
    }
    ui_small(&a->ui, box.x + 28, box.y + 114, UI_TEXT,
             u8"발견 %d명 · 최초 편성 %d명 · 생존 %d명 · 공격기간 남음 %.1f시간", found, /* abilities의 순서에 맞춰 u8"발견 %d명 · 최초 편성 %d명 · 생존 %d명 · 공격기간 남음 %.1f시간", found 초기 데이터를 배치함 */
             s->raid.initial_count, s->raid.alive,
             fmaxf(0, (s->raid.assault_end_tick - s->summary.tick) / 6.0f));
    int kinds = 0; /* kinds: 초기값으로 0 이용 */
    for (int n = 0; n < 28; n++)
        kinds += s->raid.initial_types[n] > 0;
    int columns = width >= 860 ? 2 : 1, rows = (kinds + columns - 1) / columns; /* 열수(columns): 초기값으로 width >= 860 ? 2 : 1, rows = (kinds + columns - 1) / columns 이용 */
    Rectangle list = area(box.x + 24, box.y + 153, width - 48, height - 234);
    int maximum = (int)fmaxf(0, rows * 148.0f - list.height);
    if (CheckCollisionPointRec(GetMousePosition(), list)) /* CheckCollisionPointRec(GetMousePosition(), list) 조건에 따라 분기함 */
        a->raid_scroll -= (int)(GetMouseWheelMove() * 70);
    if (a->raid_scroll < 0)
        a->raid_scroll = 0; /* a의 습격 스크롤(raid_scroll): 0 저장 */
    if (a->raid_scroll > maximum)
        a->raid_scroll = maximum;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)list.height); /* 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    int slot = 0;
    for (int type = 0; type < 28; type++)
        if (s->raid.initial_types[type]) { /* s->raid.initial_types[type] 조건에 따라 분기함 */
            float cw = (list.width - 10) / columns;
            Rectangle card = area(list.x + (slot % columns) * cw,
                                  list.y + (slot / columns) * 148 - a->raid_scroll, cw - 8, 139); /* Rectangle card의 초기값·계산식을 이어 구성함 */
            slot++;
            if (card.y + card.height < list.y || card.y > list.y + list.height)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            ui_box(card, UI_BG);
            CoreEnemyDefView def;
            CoreRaiderInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
            core_get_enemy_def(s->world, type, &def);
            core_expansion_raider_info(type, &info);
            Rectangle src = {(type % 4 * 4 + 1) * 96.0f, (type / 4 * 3) * 96.0f, 96, 96}; /* 사각형(src): 배열·구조체 초기 항목을 지정함 */
            DrawTexturePro(a->assets.enemies, src, area(card.x + 5, card.y + 17, 96, 108), (Vector2){0, 0}, 0,
                           WHITE);
            float tx = card.x + 107; /* tx: 초기값으로 card.x + 107 이용 */
            ui_small(&a->ui, tx, card.y + 10, UI_GOLD, u8"%s ×%d", info.name, s->raid.initial_types[type]);
            ui_small(&a->ui, tx, card.y + 40, UI_TEXT, u8"기본 HP %d · 공격 %d", def.hp, def.damage);
            ui_small(&a->ui, tx, card.y + 67, UI_TEXT, u8"사거리 %d · 주기 %d분", def.range, def.cooldown); /* 작은 글씨로 안내 문구를 표시함 */
            ui_small(&a->ui, tx, card.y + 94, UI_MUTED, u8"속도 %.2f · %s", def.speed / 1000.0,
                     def.range > 1 ? u8"원거리" : u8"근접"); /* ui_small 호출의 후속 인자를 지정함: def.range > 1 ? u8"원거리" : u8"근접") */
        }
    ui_clip_end();
    if (maximum > 0) /* maximum > 0 조건에 따라 분기함 */
        ui_bar(area(box.x + width - 19, list.y, 4, list.height), a->raid_scroll / (float)maximum, UI_GOLD);
    if (ui_button(&a->ui, area(box.x + 24, box.y + height - 61, width - 48, 38), u8"확인하고 계속", 1, 0,
                  u8"경보가 만든 정지만 해제합니다.")) { /* abilities의 순서에 맞춰 u8"경보가 만든 정지만 해제합니다.")) { 초기 데이터를 배치함 */
        a->raid_alert_id = 0;
        a->speed = a->raid_alert_speed;
        a->raid_scroll = 0; /* a의 습격 스크롤(raid_scroll): 0 저장 */
    }
}
