/* main.c — 화면 계층와 .NET 없이 실행하는 C 게임의 진입점과 한 판의 흐름 */
#include "app.h"
#include "expansion.h"
#include "format.h" /* format.h의 선언을 이용함 */
#include "platform.h"
#include "sim.h"
#include "render/gpu_bridge.h" /* render/gpu_bridge.h의 선언을 이용함 */
#include "review.h"
#include "rlgl.h"
#include <errno.h> /* errno.h의 선언을 이용함 */
#include <limits.h>
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
#include <time.h> /* time.h의 선언을 이용함 */

typedef struct Options {
    const char *data, *assets, *save_dir, *screenshot, *screen, *render_audit;
    int seed, difficulty, days, smoke, stress, probe, frames, no_audio, width, height, autoplay, wildlife; /* 시드(seed)·난이도(difficulty)·일수(days)·연기(smoke)·stress·probe·frames·no_audio·너비(width)·높이(height)·autoplay·wildli… 저장 공간을 선언함 */
    int gpu_transitions, test_tools_checks, graphics, debug_dragon_visuals;
    int review, review_phase, review_view, review_azimuth, review_elevation, crowd, review_zoom, review_clean;
    int review_day, review_minute; /* 검토 일(review_day)·검토 분(review_minute) 저장 공간을 선언함 */
    int review_benchmark, zoom, review_weather;
} Options;
static int number(const char *text, int min, int max, int *out) { /* number: 텍스트 필드를 정수로 읽음 */
    char *end;
    long n;
    errno = 0; /* errno: 0 저장 */
    n = strtol(text, &end, 10);
    if (!*text || *end || errno || n < min || n > max)
        return 0; /* 0 반환 */
    *out = (int)n;
    return 1; /* 1 반환 */
}
static void help(void) { /* help 함수의 처리 범위를 정의함 */
    puts("Magic Castle - C / raylib\ncastle_game [--data dir] [--assets dir] [--save-dir dir]\n" /* 문자열과 줄바꿈을 콘솔에 출력함 */
         "  --graphics classic|low|medium|high\n"
         "  --render-audit directory              actual world 192-view audit\n"
         "  --smoke-test [--days 20] [--seed 42]  C runtime test without a window\n" /* 순서에 맞춰 " --smoke-test [--days 20] [--seed 42] C runtime test without a window\n" 초기 데이터를 배치함 */
         "  --stress | --stress-probe              150 villagers + 40 enemies\n"
         "  --lighting-review [--crowd n] [--review-phase 0-4] [--review-clock day minute]\n"
         "                    [--review-view 0-7] [--review-sun az el]\n" /* 순서에 맞춰 " [--review-view 0-7] [--review-sun az el]\n" 초기 데이터를 배치함 */
         "                    [--review-zoom 1-6] [--review-clean] [--review-benchmark frames]\n"
         "                                         조명 검수 장면 (저장하지 않음)\n"
         "  --screenshot file.png [--screen " /* 순서에 맞춰 " --screenshot file.png [--screen " 초기 데이터를 배치함 */
         "title|tutorial|tutorial_build|game|villagers|uniforms|farms|population|rotations|connections|"
        "research|research_defense|tower_stats|rank|market|load|graphics|achievements|production|context|placement|"
         "repair|wildlife]\n" /* 순서에 맞춰 "repair|wildlife]\n" 초기 데이터를 배치함 */
         "  --frames N --autoplay --no-audio --width 1440 --height 900\n"
         u8"  --gpu-transitions N                  GPU 화면·자원 반복 검사\n"
         u8"  --test-tools-check N                 창작 도구·저장 격리 반복 검사\n" /* 순서에 맞춰 u8" --test-tools-check N 창작 도구·저장 격리 반복 검사\n" 초기 데이터를 배치함 */
         "  --difficulty peaceful|normal|harsh (or 0|1|2)");
}
static int capture_scene_needs_town(const char *name) { /* capture 장면 욕구 town 관련 처리를 수행함 */
    static const char *const scenes[] = {"clinic",   "lighthouse",        "smallboat",
                                         "windmill", "irrigated",         "largeboat",
                                         "roads",    "rank_requirements", "alerts"}; /* scenes의 순서에 맞춰 "roads", "rank_requirements", "alerts"} 초기 데이터를 배치함 */
    for (size_t i = 0; i < sizeof(scenes) / sizeof(scenes[0]); i++)
        if (!strcmp(name, scenes[i]))
            return 1; /* 1 반환 */
    return 0;
}
static int capture_scene_known(const char *name) { /* capture 장면 known 관련 처리를 수행함 */
    static const char *const scenes[] = {
        "merchant",          "clinic",    "lighthouse", "smallboat", "windmill",   "irrigated",
        "fishing",           "largeboat", "household",  "forecast",  "roads",      "facilities", /* scenes의 순서에 맞춰 "fishing", "largeboat", "household", "forecast", "roads", "facilities" 초기 데이터를 배치함 */
        "rank_requirements", "alerts",    "cards_high", "gates",     "tower_stats"};
    for (size_t i = 0; i < sizeof(scenes) / sizeof(scenes[0]); i++)
        if (!strcmp(name, scenes[i])) /* !strcmp(name, scenes[i]) 조건에 따라 분기함 */
            return 1;
    return 0; /* 0 반환 */
}
static int options(int argc, char **argv, Options *o) { /* 옵션목록 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    memset(o, 0, sizeof(*o));
    o->seed = 42;
    o->difficulty = 1; /* o의 난이도(difficulty): 1 저장 */
    o->days = 20;
    o->width = 1440;
    o->height = 900; /* o의 높이(height): 900 저장 */
    o->screen = "title";
    o->graphics = -1;
    o->wildlife = 360; /* o의 wildlife: 360 저장 */
    o->crowd = 240;
    o->review_azimuth = 200;
    o->review_elevation = 42; /* o의 검토 elevation(review_elevation): 42 저장 */
    for (i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg,"--debug-dragon-visuals")) {o->debug_dragon_visuals=1;continue;} /* !strcmp(arg,"--debug-dragon-visuals") 조건에 따라 분기함 */
        if (!strcmp(arg, "--smoke-test") || !strcmp(arg, "--headless")) {
            o->smoke = 1;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!strcmp(arg, "--stress")) {
            o->stress = 1; /* o의 stress: 1 저장 */
            continue;
        }
        if (!strcmp(arg, "--stress-probe")) { /* !strcmp(arg, "--stress-probe") 조건에 따라 분기함 */
            o->stress = 1;
            o->probe = 1;
            o->frames = 720; /* o의 frames: 720 저장 */
            continue;
        }
        if (!strcmp(arg, "--no-audio")) { /* !strcmp(arg, "--no-audio") 조건에 따라 분기함 */
            o->no_audio = 1;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!strcmp(arg, "--autoplay")) {
            o->autoplay = 1; /* o의 autoplay: 1 저장 */
            continue;
        }
        if (!strcmp(arg, "--lighting-review")) { /* !strcmp(arg, "--lighting-review") 조건에 따라 분기함 */
            o->review = 1;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!strcmp(arg, "--review-clean")) {
            o->review_clean = 1; /* o의 검토 clean(review_clean): 1 저장 */
            continue;
        }
        if (!strcmp(arg, "--review-sun")) { /* !strcmp(arg, "--review-sun") 조건에 따라 분기함 */
            if (i + 2 >= argc || !number(argv[i + 1], 0, 359, &o->review_azimuth) ||
                !number(argv[i + 2], 8, 85, &o->review_elevation))
                return 0; /* 0 반환 */
            i += 2;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (i + 1 >= argc)
            return 0; /* 0 반환 */
        if (!strcmp(arg, "--data"))
            o->data = argv[++i];
        else if (!strcmp(arg, "--assets")) /* 앞 조건이 아니면 !strcmp(arg, "--assets") 조건에 따라 분기함 */
            o->assets = argv[++i];
        else if (!strcmp(arg, "--save-dir"))
            o->save_dir = argv[++i]; /* o의 저장 폴더(save_dir): argv[++i] 저장 */
        else if (!strcmp(arg, "--screenshot"))
            o->screenshot = argv[++i];
        else if (!strcmp(arg, "--render-audit")) /* 앞 조건이 아니면 !strcmp(arg, "--render-audit") 조건에 따라 분기함 */
            o->render_audit = argv[++i];
        else if (!strcmp(arg, "--screen"))
            o->screen = argv[++i]; /* o의 화면(screen): argv[++i] 저장 */
        else if (!strcmp(arg, "--graphics")) {
            static const char *const names[] = {"classic", "low", "medium", "high"};
            const char *value = argv[++i]; /* 값(value): 초기값으로 argv[++i] 이용 */
            int found = 0;
            for (int mode = 0; mode < 4; mode++)
                if (!strcmp(value, names[mode])) { /* !strcmp(value, names[mode]) 조건에 따라 분기함 */
                    o->graphics = mode;
                    found = 1; /* 발견여부(found): 1 저장 */
                }
            if (!found)
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--seed")) {
            if (!number(argv[++i], 0, INT_MAX, &o->seed))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--days")) {
            if (!number(argv[++i], 1, 10000, &o->days))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--frames")) {
            if (!number(argv[++i], 1, 1000000, &o->frames))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--gpu-transitions")) {
            if (!number(argv[++i], 1, 1000, &o->gpu_transitions))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--crowd")) {
            if (!number(argv[++i], 0, 300, &o->crowd))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--review-weather")) {
            if (!number(argv[++i], 0, 3, &o->review_weather))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--zoom")) {
            if (!number(argv[++i], 1, 6, &o->zoom))
                return 0; /* 0 반환 */
        } else if (!strcmp(arg, "--review-benchmark")) {
            if (!number(argv[++i], 60, 100000, &o->review_benchmark))
                return 0; /* 0 반환 */
            o->review = 1;
        } else if (!strcmp(arg, "--review-zoom")) {
            if (!number(argv[++i], 1, 6, &o->review_zoom)) /* !number(argv[++i], 1, 6, &o->review_zoom) 조건에 따라 분기함 */
                return 0;
        } else if (!strcmp(arg, "--review-phase")) {
            if (!number(argv[++i], 0, 4, &o->review_phase)) /* !number(argv[++i], 0, 4, &o->review_phase) 조건에 따라 분기함 */
                return 0;
        } else if (!strcmp(arg, "--review-clock")) {
            /* 날짜 시각 단계: 한 해 안의 날 0~47(봄 첫날 0)과 분 0~1439 */
            if (i + 2 >= argc || !number(argv[i + 1], 0, 47, &o->review_day) ||
                !number(argv[i + 2], 0, 1439, &o->review_minute))
                return 0; /* 0 반환 */
            i += 2;
            o->review_phase = 4;
        } else if (!strcmp(arg, "--review-view")) { /* 앞 조건이 아니면 !strcmp(arg, "--review-view") 조건에 따라 분기함 */
            if (!number(argv[++i], 0, 7, &o->review_view))
                return 0;
        } else if (!strcmp(arg, "--test-tools-check")) { /* 앞 조건이 아니면 !strcmp(arg, "--test-tools-check") 조건에 따라 분기함 */
            if (!number(argv[++i], 1, 1000, &o->test_tools_checks))
                return 0;
        } else if (!strcmp(arg, "--stress-animals")) { /* 앞 조건이 아니면 !strcmp(arg, "--stress-animals") 조건에 따라 분기함 */
            if (!number(argv[++i], 360, 420, &o->wildlife) || (o->wildlife != 360 && o->wildlife != 420))
                return 0;
        } else if (!strcmp(arg, "--width")) { /* 앞 조건이 아니면 !strcmp(arg, "--width") 조건에 따라 분기함 */
            if (!number(argv[++i], 800, 3840, &o->width))
                return 0;
        } else if (!strcmp(arg, "--height")) { /* 앞 조건이 아니면 !strcmp(arg, "--height") 조건에 따라 분기함 */
            if (!number(argv[++i], 576, 2160, &o->height))
                return 0;
        } else if (!strcmp(arg, "--difficulty")) { /* 앞 조건이 아니면 !strcmp(arg, "--difficulty") 조건에 따라 분기함 */
            const char *d = argv[++i];
            if (!strcmp(d, "peaceful"))
                o->difficulty = 0; /* o의 난이도(difficulty): 0 저장 */
            else if (!strcmp(d, "normal"))
                o->difficulty = 1;
            else if (!strcmp(d, "harsh")) /* 앞 조건이 아니면 !strcmp(d, "harsh") 조건에 따라 분기함 */
                o->difficulty = 2;
            else if (!number(d, 0, 2, &o->difficulty))
                return 0; /* 0 반환 */
        } else
            return 0; /* 0 반환 */
    }
    if (o->gpu_transitions || o->test_tools_checks) {
        if (o->smoke || o->stress || o->screenshot || o->frames) /* o->smoke || o->stress || o->screenshot || o->frames 조건에 따라 분기함 */
            return 0;
        if (o->gpu_transitions && o->test_tools_checks)
            return 0; /* 0 반환 */
        o->frames = (o->gpu_transitions + o->test_tools_checks) * 24;
    }
    if (strcmp(o->screen,"pests") && strncmp(o->screen,"dragon",6) && strcmp(o->screen,"raid_result") && strcmp(o->screen,"loot") && !capture_scene_known(o->screen) && strcmp(o->screen, "achievements") && /* strcmp(o->screen,"pests") && strncmp(o->screen,"dragon",6) && strcmp(o->screen,"raid_result") &… 조건에 따라 분기함 */
        strcmp(o->screen, "context") && strcmp(o->screen, "placement") && strcmp(o->screen, "repair") &&
        strcmp(o->screen, "wildlife") && strcmp(o->screen, "work") && strcmp(o->screen, "title") &&
        strcmp(o->screen, "tutorial") && strcmp(o->screen, "tutorial_build") && strcmp(o->screen, "game") && /* 두 문자열의 사전순을 비교함 */
        strcmp(o->screen, "villagers") && strcmp(o->screen, "population") && strcmp(o->screen, "rotations") &&
        strcmp(o->screen, "connections") && strcmp(o->screen, "research") &&
        strcmp(o->screen, "research_defense") && strcmp(o->screen, "rank") && strcmp(o->screen, "market") && /* 두 문자열의 사전순을 비교함 */
        strcmp(o->screen, "load") && strcmp(o->screen, "graphics") && strcmp(o->screen, "uniforms") &&
        strcmp(o->screen, "farms") && strcmp(o->screen, "raid") && strcmp(o->screen, "alerts") &&
        strcmp(o->screen, "tower") && strcmp(o->screen, "assign") && strcmp(o->screen, "effects") && /* 두 문자열의 사전순을 비교함 */
        strcmp(o->screen, "selection") && strcmp(o->screen, "demolition") && strcmp(o->screen, "workforce") &&
        strcmp(o->screen, "trade") && strcmp(o->screen, "skills") && strcmp(o->screen, "tools") &&
        strcmp(o->screen, "tools_time") && strcmp(o->screen, "tools_build") && /* 두 문자열의 사전순을 비교함 */
        strcmp(o->screen, "tools_people") && strcmp(o->screen, "tools_world") &&
        strcmp(o->screen, "tools_setup") && strcmp(o->screen,"production") && strcmp(o->screen,"placement_materials") &&
        strcmp(o->screen,"controls_check") && strcmp(o->screen,"staff_panel") && strcmp(o->screen,"forecast")) /* 직원·예보 화면의 검수 경로도 허용함 */
        return 0; /* 0 반환 */
    return 1;
}
void game_app_notice(GameApp *a, const char *text) { /* game_app_notice: 화면에 표시할 알림 문구를 등록함 */
    GameNotice *n;
    size_t length = strlen(text);
    if (a->notice_count == 8) { /* a->notice_count == 8 조건에 따라 분기함 */
        memmove(a->notices, a->notices + 1, 7 * sizeof(*a->notices));
        a->notice_count--; /* a->notice_count--를 1 감소시킴 */
    }
    n = &a->notices[a->notice_count++];
    memset(n, 0, sizeof(*n)); /* n 메모리를 0으로 채움 */
    if (length >= sizeof(n->text)) {
        length = sizeof(n->text) - 1;
        while (length > 0 && ((unsigned char)text[length] & 0xC0) == 0x80) /* length > 0 && ((unsigned char)text[length] & 0xC0) == 0x80인 동안 반복함 */
            length--;
    }
    memcpy(n->text, text, length); /* 문자열(text) 내용을 n의 문자열(text)로 복사함 */
}
void game_app_result(GameApp *a, int result, int reason, int placement) { /* game_app_result: 코어 명령의 성공·실패를 화면 알림으로 반영함 */
    /* 같은 틱의 구매·철거·설정도 일시정지 화면에 즉시 반영합니다. */
    if(result>=0)a->session.exp_tick=-1;
    const char *message = result == CORE_ERR_REJECTED
                              ? (placement ? fmt_place_result(reason) : fmt_deny_reason(reason)) /* if의 조건식에 ? (placement ? fmt_place_result(reason) : fmt_deny_reason(reason)) 항목을 결합함 */
                              : fmt_result_message(result);
    (void)snprintf(a->message, sizeof(a->message), "%s", message);
    if (result < 0) /* result < 0 조건에 따라 분기함 */
        game_sound(&a->assets, SND_DENIED, a->ui.volume);
}
void game_app_open(GameApp *a, GamePanel panel) { /* 앱 열기 관련 처리를 수행함 */
    if (a->panel == PANEL_NONE)
        a->saved_speed = a->speed;
    if (a->panel_depth < 8) /* a->panel_depth < 8 조건에 따라 분기함 */
        a->panel_stack[a->panel_depth++] = a->panel;
    a->return_panel = a->panel;
    a->panel = panel; /* a의 패널(panel): 패널(panel) 저장 */
    a->speed = 0;
    a->scroll = 0;
    a->ui.focus = 0; /* a->ui.focus: 0 저장 */
    a->dragging = 0;
}
void game_app_close(GameApp *a) { /* 앱 닫기 관련 처리를 수행함 */
    if (a->panel == PANEL_TITLE)
        return;
    if ((a->panel == PANEL_SETTINGS || a->panel == PANEL_GRAPHICS) && !a->automated && /* (a->panel == PANEL_SETTINGS || a->panel == PANEL_GRAPHICS) && !a->automated && 조건에 따라 분기함 */
        !game_settings_save(&a->settings, a->settings_path))
        game_app_notice(a, u8"설정 파일을 저장하지 못했습니다.");
    a->panel = /* game_app_notice 호출의 후속 인자를 지정함: a->panel = */
        a->panel_depth > 0 ? a->panel_stack[--a->panel_depth] : (a->in_game ? PANEL_NONE : PANEL_TITLE);
    a->return_panel = a->in_game ? PANEL_NONE : PANEL_TITLE;
    if (a->panel == PANEL_NONE) /* a->panel == PANEL_NONE 조건에 따라 분기함 */
        a->speed = a->saved_speed;
    a->scroll = 0;
    a->ui.focus = 0; /* a->ui.focus: 0 저장 */
}
static void enter_game(GameApp *a) { /* 진입시점 게임 관련 처리를 수행함 */
    game_battle_reset(a); /* 전투 처리를 초기화함 (game_battle_reset) */
    game_gpu_new_world();
    game_main_menu_enter(a);
    a->in_game = 1; /* a의 in 게임(in_game): 1 저장 */
    a->panel = PANEL_NONE;
    a->return_panel = PANEL_NONE;
    a->panel_depth = 0; /* a의 패널 깊이(panel_depth): 0 저장 */
    a->speed = 1;
    game_select(a, 0, 0);
    a->raid_alert_id = 0; /* a의 습격 alert 식별자(raid_alert_id): 0 저장 */
    a->build_type = -1;
    a->demolish = 0;
    a->dragging = 0; /* a의 dragging: 0 저장 */
    a->inspector_scroll = 0;
    a->shown_outcome = a->session.summary.outcome == CORE_OUTCOME_WON ? CORE_OUTCOME_WON : CORE_OUTCOME_NONE;
    a->camera.target = (Vector2){a->session.summary.keep_x * 16.0f, a->session.summary.keep_y * 16.0f}; /* a->camera.target: (Vector2){a->session.summary.keep_x * 16.0f, a->session.summary.keep_y * … 저장 */
    a->camera.zoom = 3;
    a->real_clock = (GameRealClock){0};
    a->simulation_debt=0; /* a의 시뮬레이션 debt(simulation_debt): 0 저장 */
    a->simulation_epoch++;
    a->autosave_day = a->session.summary.day;
    a->autosave_pending = 0; /* a의 autosave 대기항목(autosave_pending): 0 저장 */
    a->notice_count = 0;
    game_test_tools_enter(a, 0); /* 검사 도구 진입시점 처리에 game_test_tools_enter 함수를 이용함 */
}
/* 창과 같은 진입점을 반복해 통과하되 검사 저장은 별도 폴더에만 기록합니다. */
static int gpu_transition(GameApp *a, int stage) { /* GPU 전환 관련 처리를 수행함 */
    int okay = 1;
    /* 같은 세이브·제목 전환을 클래식 → 높음 → 보통 → 낮음으로 반복합니다. */
    if (stage % 2 == 0) {
        game_settings_graphics_preset(&a->settings, (int[]){0, 3, 2, 1}[stage / 2]); /* game_settings_graphics_preset 함수를 호출함 */
    }
    switch (stage) {
    case 0: /* 0인 경우를 처리함 */
        okay = game_app_start(a);
        if (okay)
            okay = game_app_save(a, 0) == CORE_OK && game_app_save(a, 1) == CORE_OK; /* okay: game_app_save(a, 0) == CORE_OK && game_app_save(a, 1) == CORE_OK 저장 */
        break;
    case 2:
        okay = game_tutorial_start(a); /* okay: game_tutorial_start 반환값 저장 */
        break;
    case 4: {
        int slot = game_app_latest(a); /* 슬롯(slot): 초기값으로 game_app_latest 반환값 이용 */
        okay = slot >= 0 && game_app_load(a, slot, 0);
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    case 6:
        okay = game_app_load(a, 1, 0); /* okay: game_app_load 반환값 저장 */
        break;
    default:
        a->in_game = 0; /* a의 in 게임(in_game): 0 저장 */
        a->panel = PANEL_TITLE;
        a->speed = 0;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    a->speed = 0;
    return okay; /* okay 반환 */
}
/* 실제 메뉴의 생성·저장·불러오기 길을 쓰며 일반 슬롯의 상태 해시도 대조합니다. */
static int test_tools_transition(GameApp *a, int stage) { /* test_tools_transition의 회귀 검증 절차를 정의함 */
    static uint64_t normal_hash;
    static char normal_path[GAME_PATH_BYTES]; /* normal_path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int32_t flags, weather;
    switch (stage) {
    case 0: /* 0인 경우를 처리함 */
        if (!game_app_start(a) || game_app_save(a, 1) != CORE_OK)
            return 0;
        game_app_slot_path(a, 1, 0, normal_path); /* 앱 슬롯 이동경로 처리에 game_app_slot_path 함수를 이용함 */
        if (core_state_hash(a->session.world, &normal_hash) != CORE_OK)
            return 0;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 1:
    case 7:
        a->in_game = 0; /* a의 in 게임(in_game): 0 저장 */
        a->panel = PANEL_TITLE;
        game_main_menu_enter(a);
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 2:
        if (!game_app_start_test(a))
            return 0; /* 0 반환 */
        game_app_close(a);
        if (a->panel != PANEL_NONE)
            return 0; /* 0 반환 */
        break;
    case 3: {
        int badge_blocks = 0; /* badge_blocks: 초기값으로 0 이용 */
        for (int i = 0; i < a->toast_area_count; i++)
            badge_blocks |=
                CheckCollisionPointRec((Vector2){20, a->status_height + 12.0f}, a->toast_areas[i]); /* 마우스 등의 점이 사각형 안에 있는지 검사함 */
        if (!badge_blocks)
            return 0;
        game_test_tools_open(a); /* 검사 도구 열기 처리에 game_test_tools_open 함수를 이용함 */
        char test_path[GAME_PATH_BYTES];
        int day = a->session.summary.day;
        if (core_test_resource(a->session.world, CORE_RES_GOLD, 12345) != CORE_OK || /* core_test_resource(a->session.world, CORE_RES_GOLD, 12345) != CORE_OK || 조건에 따라 분기함 */
            core_test_population(a->session.world, 20) != CORE_OK ||
            core_test_clock(a->session.world, day + 12, 1260) != CORE_OK ||
            core_test_configure(a->session.world, a->test_tools.flags, CORE_WEATHER_RAIN) != CORE_OK || /* 검사 configure 처리에 core_test_configure 함수를 이용함 */
            core_test_raid(a->session.world, CORE_THREAT_MONSTERS, CORE_DIR_EAST, 4) != CORE_OK ||
            core_test_raid(a->session.world, CORE_THREAT_MONSTERS, CORE_DIR_EAST, 0) != CORE_OK ||
            game_session_refresh(&a->session) != CORE_OK || /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
            game_session_checkpoint(&a->session, 0) != CORE_OK || game_app_save(a, 1) != CORE_OK)
            return 0;
        game_app_slot_path(a, 1, 0, test_path); /* 앱 슬롯 이동경로 처리에 game_app_slot_path 함수를 이용함 */
        if (!strcmp(normal_path, test_path) || core_validate(a->session.world))
            return 0;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    case 4:
        if (!game_app_load_test(a) || !a->test_tools.active || /* !game_app_load_test(a) || !a->test_tools.active || 조건에 따라 분기함 */
            a->session.summary.resources[CORE_RES_GOLD] != 12345)
            return 0;
        /* 제목에서 손상된 테스트 원본을 골라도 예비 파일의 폴더를 끝까지 유지합니다. */
        if (game_app_save(a, 1) != CORE_OK)
            return 0;
        { /* 이름목록(names)의 순서에 맞춰 { 초기 데이터를 배치함 */
            char path[GAME_PATH_BYTES];
            game_app_slot_path(a, 1, 0, path);
            static const char damaged[] = u8"손상된 검사 자료\n"; /* damaged[]: 초기값으로 u8"손상된 검사 자료\n" 이용 */
            if (!game_write_bytes(path, damaged, sizeof(damaged) - 1))
                return 0; /* 0 반환 */
        }
        a->in_game = 0;
        a->test_tools.active = 0; /* a->test_tools.active: 0 저장 */
        a->panel = PANEL_TEST_TOOLS;
        if (game_app_load_test(a) || a->panel != PANEL_CONFIRM || !a->test_tools.loading ||
            !game_app_load(a, a->backup_slot, 1) || !a->test_tools.active || /* if의 조건식에 !game_app_load(a, a->backup_slot, 1) || !a->test_tools.active || 항목을 결합함 */
            a->session.summary.resources[CORE_RES_GOLD] != 12345)
            return 0;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 5: {
        a->test_tools.active = 0;
        if (!game_app_load(a, 1, 0)) /* !game_app_load(a, 1, 0) 조건에 따라 분기함 */
            return 0;
        uint64_t actual;
        if (core_state_hash(a->session.world, &actual) != CORE_OK || actual != normal_hash || /* core_state_hash(a->session.world, &actual) != CORE_OK || actual != normal_hash || 조건에 따라 분기함 */
            core_test_read(a->session.world, &flags, &weather) != CORE_OK || flags || a->test_tools.active ||
            core_test_resource(a->session.world, CORE_RES_GOLD, 1) != CORE_ERR_REJECTED)
            return 0; /* 0 반환 */
        if (!game_app_copy_test(a) || !a->test_tools.active || game_app_save(a, 2) != CORE_OK)
            return 0;
        CoreWorld *original = NULL; /* 월드(original): 초기값으로 널 포인터 이용 */
        int rc = core_load(normal_path, a->session.defs, &original, NULL);
        if (rc != CORE_OK)
            return 0; /* 0 반환 */
        rc = core_state_hash(original, &actual);
        core_destroy(original);
        if (rc != CORE_OK || actual != normal_hash) /* rc != CORE_OK || actual != normal_hash 조건에 따라 분기함 */
            return 0;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    case 6:
        if (!game_tutorial_start(a) || a->test_tools.active) /* !game_tutorial_start(a) || a->test_tools.active 조건에 따라 분기함 */
            return 0;
        break;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return 0;
    }
    a->speed = 0; /* a의 속도(speed): 0 저장 */
    a->saved_speed = 0;
    return 1; /* 1 반환 */
}
static int start_game(GameApp *a, int testing) { /* 게임 처리를 시작함 */
    int seed = (int)((unsigned long)time(NULL) & 0x7FFFFFFFul), rc; /* 시드(seed): 초기값으로 (int)((unsigned long)time(NULL) & 0x7FFFFFFFul), rc 이용 */
    if (a->seed_text[0] && !number(a->seed_text, 0, INT_MAX, &seed)) {
        game_app_notice(a, u8"지도 시드는 0~2147483647의 정수여야 합니다.");
        return 0; /* 0 반환 */
    }
    rc = game_session_new(&a->session, a->castle_name, seed, a->difficulty);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        game_app_result(a, rc, 0, 0);
        return 0; /* 0 반환 */
    }
    enter_game(a);
    if (testing) { /* testing 조건에 따라 분기함 */
        game_test_tools_enter(a, 1);
        (void)core_test_resource(a->session.world, CORE_RES_GOLD, 10000);
        (void)core_test_resource(a->session.world, CORE_RES_MANA, 100); /* 검사 자원 처리에 core_test_resource 함수를 이용함 */
        (void)game_session_refresh(&a->session);
        game_test_tools_open(a); /* 검사 도구 열기 처리에 game_test_tools_open 함수를 이용함 */
    }
    game_session_events(&a->session);
    if (!a->automated && !a->stress) /* !a->automated && !a->stress 조건에 따라 분기함 */
        (void)game_app_save(a, 0);
    return 1; /* 1 반환 */
}
int game_app_start(GameApp *a) { return start_game(a, 0); } /* game_app_start: start_game 반환값 반환 */
int game_app_start_test(GameApp *a) { /* 앱 시작 검사 관련 처리를 수행함 */
    if (start_game(a, 1))
        return 1;
    (void)snprintf(a->test_tools.result, sizeof(a->test_tools.result), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                   u8"영지를 만들지 못했습니다. 이름과 지도 시드를 확인하세요.");
    return 0; /* 0 반환 */
}
void game_app_slot_path(GameApp *a, int slot, int backup, char path[GAME_PATH_BYTES]) { /* 앱 슬롯 이동경로 관련 처리를 수행함 */
    char name[48]; /* name[48] 저장 공간을 선언함 */
    char directory[GAME_PATH_BYTES];
    if (slot == 0)
        (void)snprintf(name, sizeof(name), "autosave.sav%s", backup ? ".bak" : ""); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    else
        (void)snprintf(name, sizeof(name), "slot%d.sav%s", slot, backup ? ".bak" : "");
    const char *base = a->save_dir; /* 기준값(base): 초기값으로 a의 저장 폴더(save_dir) 이용 */
    if (a->test_tools.active || a->test_tools.loading == GAME_TEST_LOAD_SAVED) {
        if (!game_join_path(directory, sizeof(directory), base, "test-tools")) {
            path[0] = '\0'; /* path[0]: '\0' 저장 */
            return;
        }
        base = directory; /* 기준값(base): 폴더(directory) 저장 */
    }
    if (!game_join_path(path, GAME_PATH_BYTES, base, name))
        path[0] = '\0'; /* path[0]: '\0' 저장 */
}
int game_app_save(GameApp *a, int slot) { /* 앱 처리를 저장함 */
    /* 조명 검수 장면은 사용자 저장 슬롯에 기록하지 않습니다. */
    if (a->review)
        return CORE_ERR_REJECTED;
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int rc;
    if (!a->in_game || a->stress || a->session.summary.outcome == CORE_OUTCOME_LOST)
        return CORE_IGNORED; /* 코어 ignored(CORE_IGNORED) 반환 */
    if (!game_make_dirs(a->save_dir)) {
        game_app_result(a, CORE_ERR_FILE_IO, 0, 0);
        return CORE_ERR_FILE_IO; /* CORE_ERR_FILE_IO 오류를 호출자에게 반환함 */
    }
    game_app_slot_path(a, slot, 0, path);
    if (a->test_tools.active) { /* a->test_tools.active 조건에 따라 분기함 */
        char directory[GAME_PATH_BYTES];
        if (!game_join_path(directory, sizeof(directory), a->save_dir, "test-tools") ||
            !game_make_dirs(directory)) { /* if의 조건식에 !game_make_dirs(directory)) { 항목을 결합함 */
            game_app_result(a, CORE_ERR_FILE_IO, 0, 0);
            return CORE_ERR_FILE_IO; /* CORE_ERR_FILE_IO 오류를 호출자에게 반환함 */
        }
    }
    rc = core_save(a->session.world, path); /* rc: 월드 저장 성공·실패 코드 저장 */
    if (slot == 0 && rc == CORE_ERR_REJECTED)
        a->autosave_pending = 1;
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        if (slot == 0)
            a->autosave_pending = 0;
        a->save_count++; /* a의 저장 개수(save_count)를 1 증가시킴 */
        (void)snprintf(a->message, sizeof(a->message), u8"%s 저장했습니다.",
                       slot ? u8"슬롯에" : u8"자동으로");
    } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        game_app_result(a, rc, 0, 0);
    return rc; /* rc 반환 */
}

int game_app_load(GameApp *a, int slot, int backup) { /* 앱 처리를 불러옴 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int rc, line = 0, testing = a->test_tools.active || a->test_tools.loading;
    game_app_slot_path(a, slot, backup, path);
    rc = game_session_load(&a->session, path, &line); /* rc: game_session_load 반환값 저장 */
    if (rc == CORE_OK) {
        enter_game(a);
        if (testing) { /* testing 조건에 따라 분기함 */
            game_test_tools_enter(a, 1);
            game_test_tools_open(a); /* 검사 도구 열기 처리에 game_test_tools_open 함수를 이용함 */
        }
        game_app_notice(a, u8"저장된 성채를 불러왔습니다.");
        return 1; /* 1 반환 */
    }
    if (!backup && (rc == CORE_ERR_FORMAT || rc == CORE_ERR_VERSION || rc == CORE_ERR_FILE_OPEN)) {
        CoreSaveInfoView info; /* 정보(info) 저장 공간을 선언함 */
        game_app_slot_path(a, slot, 1, path);
        if (core_peek_save(path, a->session.defs, &info) == CORE_OK) {
            a->backup_slot = slot; /* a의 backup 슬롯(backup_slot): 슬롯(slot) 저장 */
            a->confirm_action = 3;
            (void)snprintf(
                a->confirm_text, sizeof(a->confirm_text), /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                u8"저장 파일을 읽지 못했습니다 (%s, %d번째 줄).\n이전 저장인 예비 파일(.bak)로 불러올까요?",
                fmt_result_message(rc), line);
            game_app_open(a, PANEL_CONFIRM); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
            return 0; /* 0 반환 */
        }
    }
    (void)snprintf(a->message, sizeof(a->message), u8"불러오기 실패: %s (%d번째 줄)", fmt_result_message(rc), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                   line);
    return 0; /* 0 반환 */
}
static int load_test(GameApp *a, int copy) { /* 검사 처리를 불러옴 */
    a->test_tools.loading = copy ? GAME_TEST_COPY_NORMAL : GAME_TEST_LOAD_SAVED; /* a->test_tools.loading: copy ? GAME_TEST_COPY_NORMAL : GAME_TEST_LOAD_SAVED 저장 */
    int slot = game_app_latest(a);
    if (slot >= 0 && game_app_load(a, slot, 0))
        return 1; /* 1 반환 */
    if (a->panel == PANEL_CONFIRM)
        return 0;
    a->test_tools.loading = 0; /* a->test_tools.loading: 0 저장 */
    (void)snprintf(a->test_tools.result, sizeof(a->test_tools.result), "%s",
                   copy ? u8"복사할 일반 저장이 없습니다." : u8"불러올 테스트 저장이 없습니다.");
    return 0; /* 0 반환 */
}
int game_app_load_test(GameApp *a) { return load_test(a, 0); } /* game_app_load_test: load_test 반환값 반환 */
int game_app_copy_test(GameApp *a) { return load_test(a, 1); } /* game_app_copy_test: load_test 반환값 반환 */
int game_app_latest(GameApp *a) { /* 앱 latest 관련 처리를 수행함 */
    int slot, best = -1, best_tick = -1;
    unsigned long long newest = 0; /* unsigned long long newest: 0 저장 */
    for (slot = 0; slot <= 3; slot++) {
        char path[GAME_PATH_BYTES];
        CoreSaveInfoView info; /* 정보(info) 저장 공간을 선언함 */
        unsigned long long modified;
        game_app_slot_path(a, slot, 0, path);
        modified = game_file_modified(path); /* modified: game_file_modified 반환값 저장 */
        if (core_peek_save(path, a->session.defs, &info) != CORE_OK) {
            game_app_slot_path(a, slot, 1, path);
            if (core_peek_save(path, a->session.defs, &info) != CORE_OK) /* core_peek_save(path, a->session.defs, &info) != CORE_OK 조건에 따라 분기함 */
                continue;
            if (!modified)
                modified = game_file_modified(path); /* modified: game_file_modified 반환값 저장 */
        }
        if (best < 0 || modified > newest || (modified == newest && info.tick > best_tick)) {
            best = slot; /* 최선값(best): 슬롯(slot) 저장 */
            newest = modified;
            best_tick = info.tick; /* 최선값 틱(best_tick): info의 틱(tick) 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
static void event(void *context, const CoreEventView *e) { /* 사건 관련 처리를 수행함 */
    GameApp *a = (GameApp *)context; /* 게임 앱(a): 초기값으로 (GameApp *)context 이용 */
    char text[512];
    int sound = -1;
    if (!a->in_game) /* a의 in 게임(in_game) 값이 비어 있는지 확인함 */
        return;
    if (game_battle_event(a, e))
        return; /* 현재 함수 처리를 끝냄 */
    switch (e->type) {
    case CORE_EVT_PRODUCED:
    case CORE_EVT_DAY_STARTED: /* CORE_EVT_DAY_STARTED인 경우를 처리함 */
    case CORE_EVT_NIGHT_FELL:
    case CORE_EVT_DAWN:
        return; /* 현재 함수 처리를 끝냄 */
    case CORE_EVT_THREAT_NEAR:
    case CORE_EVT_RAID_STARTED:
        sound = SND_ALARM; /* sound: SND_ALARM 저장 */
        break;
    case CORE_EVT_RANK_READY:
    case CORE_EVT_BUILDING_COMPLETED: /* CORE_EVT_BUILDING_COMPLETED인 경우를 처리함 */
        sound = SND_DONE;
        break;
    case CORE_EVT_RESEARCH_DONE: /* CORE_EVT_RESEARCH_DONE인 경우를 처리함 */
    case CORE_EVT_RANK_UP:
    case CORE_EVT_VICTORY:
    case CORE_EVT_TUTORIAL_DONE: /* CORE_EVT_TUTORIAL_DONE인 경우를 처리함 */
        sound = SND_FANFARE;
        break;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        break;
    }
    if ((e->type == CORE_EVT_RANK_UP || e->type == CORE_EVT_RANK_READY || /* (e->type == CORE_EVT_RANK_UP || e->type == CORE_EVT_RANK_READY || 조건에 따라 분기함 */
         e->type == CORE_EVT_RESEARCH_STARTED || e->type == CORE_EVT_RESEARCH_DONE ||
         e->type == CORE_EVT_TUTORIAL_STEP || e->type == CORE_EVT_TUTORIAL_DONE))
        text[0] = '\0'; /* text[0]: '\0' 저장 */
    else
        fmt_event(e, text, sizeof(text));
    { /* 이름목록(names)의 순서에 맞춰 { 초기 데이터를 배치함 */
        if (e->type == CORE_EVT_RAID_STARTED) {
            if (!a->automated && !a->raid_alert_id) {
                a->raid_alert_id = e->a; /* a의 습격 alert 식별자(raid_alert_id): e의 게임 앱(a) 저장 */
                a->raid_alert_speed = a->speed;
                a->raid_scroll = 0;
                a->speed = 0; /* a의 속도(speed): 0 저장 */
            }
            static const char *const factions[] = {u8"도적", u8"마물", u8"언데드",
                                                   u8"숲",   u8"북방", u8"광신도"}; /* factions의 순서에 맞춰 u8"숲", u8"북방", u8"광신도"} 초기 데이터를 배치함 */
            (void)snprintf(text, sizeof(text),
                           u8"경보! %s %d명이 발견되었습니다. 가까운 보호구역으로 대피합니다.",
                           e->b >= 1 && e->b <= 6 ? factions[e->b - 1] : u8"습격군", e->c); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
        if (e->type == CORE_EVT_RANK_UP)
            (void)snprintf(text, sizeof(text), u8"영지가 %s(으)로 승급했습니다.", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                           core_expansion_rank_name(e->a));
        else if (e->type == CORE_EVT_RANK_READY)
            (void)snprintf(text, sizeof(text), u8"%s 승급 조건을 확인하세요.", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                           core_expansion_rank_name(e->a));
        else if (e->type == CORE_EVT_RESEARCH_STARTED || e->type == CORE_EVT_RESEARCH_DONE)
            (void)snprintf(text, sizeof(text), u8"%s 연구를 %s.", core_expansion_research_name(e->a), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                           e->type == CORE_EVT_RESEARCH_DONE ? u8"완료했습니다" : u8"시작했습니다");
        else if (e->type == CORE_EVT_TUTORIAL_STEP)
            (void)snprintf(text, sizeof(text), u8"기초 목표 완료: %s", core_expansion_goal_name(e->a)); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        else if (e->type == CORE_EVT_TUTORIAL_DONE)
            (void)snprintf(text, sizeof(text), u8"기초 목표를 모두 마쳤습니다. 다음 등급에 도전하세요."); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    }
    if (text[0]) {
        game_app_notice(a, text); /* 화면에 표시할 알림 문구를 등록함 */
        if (e->type == CORE_EVT_BUILDING_COMPLETED || e->type == CORE_EVT_BUILDING_PLACED ||
            e->type == CORE_EVT_BUILDING_RUINED) {
            GameNotice *n = &a->notices[a->notice_count - 1]; /* n: 초기값으로 &a->notices[a->notice_count - 1] 이용 */
            n->x = e->c;
            n->y = e->d;
            n->has_position = 1; /* n의 has 위치(has_position): 1 저장 */
        }
    }
    /* 야생 포식자는 같은 밭·일터로 돌아오는 주민을 계속 노립니다. 처음 쓰러졌을 때 막는 방법을 알려 줍니다.
     */
    if (e->type == CORE_EVT_VILLAGER_DIED && e->b == CORE_DEATH_WILDLIFE && e->cause_kind == 2 &&
        e->source_id != a->wildlife_hint_source) {
        a->wildlife_hint_source = e->source_id; /* a의 wildlife hint 원본(wildlife_hint_source): e의 원본 식별자(source_id) 저장 */
        game_app_notice(
            a, u8"포식자가 마을 근처에 머뭅니다. 사냥꾼 야영지·망루·병영을 일터 가까이 두어 막으세요."); /* game_app_notice 호출의 후속 인자를 지정함: a, u8"포식자가 마을 근처에 머뭅니다. 사냥꾼 야영지·망루·병영을 일터 가까이 두어 막으세요.") */
    }
    if (sound >= 0)
        game_sound(&a->assets, sound, a->settings.sfx_volume); /* game_sound 함수를 호출함 */
}
static int smoke(GameApp *a, const Options *o) { /* 연기 관련 처리를 수행함 */
    int day = 0, rc = CORE_OK, target = o->days * 144, i; /* 일자(day): 초기값으로 0, rc = CORE_OK, target = o->days * 144, i 이용 */
    uint64_t before = 0, after = 0;
    char path[GAME_PATH_BYTES];
    unsigned long arrivals, shots, kills; /* arrivals·발사체목록(shots)·kills 저장 공간을 선언함 */
    uint8_t cost_before[256 * 256], cost_after[256 * 256];
    a->in_game = 1;
    rc = game_session_new(&a->session, u8"자동 검사 성채", o->seed, o->difficulty); /* rc: 새 게임 세션 생성 결과 저장 */
    if (rc != CORE_OK)
        return 1;
    for (i = 0; i < target; i++) { /* i = 0부터 i < target 동안 반복함 */
        if (day != a->session.summary.day) {
            day = a->session.summary.day;
            (void)sim_bot_daily(a->session.world, "reasonable"); /* sim bot 처리를 하루 처리를 수행함 (sim_bot_daily) */
        }
        if (a->session.summary.minute_of_day == 720)
            sim_expansion_bot_trade(a->session.world); /* sim 확장규칙 bot 거래 처리에 sim_expansion_bot_trade 함수를 이용함 */
        rc = game_session_step(&a->session, 10);
        if (rc != CORE_OK || core_validate(a->session.world) != 0 ||
            a->session.summary.outcome == CORE_OUTCOME_LOST) { /* if의 조건식에 a->session.summary.outcome == CORE_OUTCOME_LOST) { 항목을 결합함 */
            fprintf(stderr, "SMOKE FAILED: day=%d result=%d population=%d\n", a->session.summary.day, rc,
                    a->session.summary.population);
            return 1; /* 1 반환 */
        }
        if (a->autosave_day != a->session.summary.day) {
            a->autosave_day = a->session.summary.day; /* a의 autosave 일(autosave_day): a->session.summary.day 저장 */
            (void)game_app_save(a, 0);
        }
        if (a->autosave_pending && !a->session.summary.raid_id) /* a->autosave_pending && !a->session.summary.raid_id 조건에 따라 분기함 */
            (void)game_app_save(a, 0);
    }
    for (i = 0; a->session.summary.raid_id && i < 150; i++) /* i = 0부터 a->session.summary.raid_id && i < 150 동안 반복함 */
        if (game_session_step(&a->session, 10) != CORE_OK)
            return 1;
    if (!game_make_dirs(a->save_dir) || !game_join_path(path, sizeof(path), a->save_dir, "roundtrip.sav")) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return 1;
    arrivals = a->session.arrivals;
    shots = a->session.shots; /* 발사체목록(shots): a->session.shots 저장 */
    kills = a->session.kills;
    (void)core_copy_cost_grid(a->session.world, cost_before, 256 * 256, NULL);
    rc = core_state_hash(a->session.world, &before); /* rc: core_state_hash 반환값 저장 */
    if (rc == CORE_OK)
        rc = core_save(a->session.world, path);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        fprintf(stderr, "SMOKE SAVE FAILED: result=%d validate=%d\n", rc, core_validate(a->session.world));
        return 1; /* 1 반환 */
    }
    int load_line = 0;
    rc = game_session_load(&a->session, path, &load_line); /* rc: game_session_load 반환값 저장 */
    if (rc != CORE_OK) {
        fprintf(stderr, "SMOKE LOAD FAILED: result=%d line=%d\n", rc, load_line);
        return 1; /* 1 반환 */
    }
    rc = core_state_hash(a->session.world, &after);
    if (rc != CORE_OK || before != after || core_validate(a->session.world) != 0) { /* rc != CORE_OK || before != after || core_validate(a->session.world) != 0 조건에 따라 분기함 */
        (void)core_copy_cost_grid(a->session.world, cost_after, 256 * 256, NULL);
        int mismatches = 0;
        for (int p = 0; p < a->session.cells; p++) /* int p = 0부터 p < a->session.cells 동안 반복함 */
            if (cost_before[p] != cost_after[p]) {
                if (mismatches < 8)
                    fprintf(stderr, "cost mismatch %d,%d: %d/%d\n", p % a->session.summary.map_width, /* 지정 스트림에 서식 문자열을 기록함 */
                            p / a->session.summary.map_width, cost_before[p], cost_after[p]);
                mismatches++; /* mismatches를 1 증가시킴 */
            }
        fprintf(stderr, "grid mismatches=%d\n", mismatches);
        fprintf(stderr, "SMOKE ROUNDTRIP FAILED: result=%d before=%llu after=%llu validate=%d\n", rc, /* 지정 스트림에 서식 문자열을 기록함 */
                (unsigned long long)before, (unsigned long long)after, core_validate(a->session.world));
        if (game_join_path(path, sizeof(path), a->save_dir, "roundtrip_loaded.sav"))
            (void)core_save(a->session.world, path); /* 현재 월드를 검사합과 함께 원자적으로 저장함 */
        return 1;
    }
    printf("SMOKE PASS: days=%d population=%d rank=%d research=%d arrivals=%lu shots=%lu kills=%lu saves=%d " /* 콘솔에 서식 문자열을 출력함 */
           "hash=%llu\n",
           o->days, a->session.summary.population, a->session.summary.rank, a->session.summary.research_done,
           arrivals, shots, kills, a->save_count, (unsigned long long)after); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    return 0;
}
static Building *screenshot_facility(World *w, int type, int x, int y) { /* screenshot_facility 함수의 처리 범위를 정의함 */
    const ExpansionBuildingSpec *spec = expansion_spec(type);
    Building *b = entity_add_building(w, type);
    if (!b) /* 건물(b) 중 0 또는 널인 값이 있는지 확인함 */
        return NULL;
    b->x = x;
    b->y = y; /* b의 세로좌표(y): 세로좌표(y) 저장 */
    b->w = spec->w;
    b->h = spec->h;
    b->hp = spec->hp; /* b의 체력(hp): spec의 체력(hp) 저장 */
    b->state = CORE_BSTATE_ACTIVE;
    b->door_x = x + spec->w / 2;
    b->door_y = y + spec->h; /* b의 door 세로좌표(door_y): y + spec->h 저장 */
    b->auto_assign = 0;
    for (int yy = y - 1; yy <= y + b->h; yy++)
        for (int xx = x - 1; xx <= x + b->w; xx++) { /* int xx = x - 1부터 xx <= x + b->w 동안 반복함 */
            int p = grid_index(&w->grid, xx, yy);
            w->grid.terrain[p] = CORE_TERRAIN_GRASS;
            w->expansion->tiles[p].tree_kind = 0; /* w->expansion->tiles[p].tree_kind: 0 저장 */
            w->expansion->tiles[p].tree_logs_milli = 0;
            w->expansion->tiles[p].rock_variant = 0;
            w->expansion->tiles[p].explored = 1; /* w->expansion->tiles[p].explored: 1 저장 */
        }
    return b; /* 건물(b) 반환 */
}
static void game_capture_scenario(GameApp *a, const Options *o) { /* game_capture_scenario 함수의 처리 범위를 정의함 */
    World *w = a->session.world; /* 월드(w): 초기값으로 a->session.world 이용 */
    w->clock.tick = 54;
    w->rank = 5;
    if (!strcmp(o->screen, "tower_stats")) { /* !strcmp(o->screen, "tower_stats") 조건에 따라 분기함 */
        w->research.done |= (1u << 8) | (1u << 9);
        expansion_apply_research(w);
        a->category = CORE_CAT_TOWERS; /* a의 분류(category): 코어 cat 방어탑(CORE_CAT_TOWERS) 저장 */
    }
    for (int r = 0; r < CORE_RES_COUNT; r++)
        w->bank.amount[r] = r == CORE_RES_GOLD ? 2000 : r == CORE_RES_MANA ? 40 : 80; /* w->bank.amount[r]: r == CORE_RES_GOLD ? 2000 : r == CORE_RES_MANA ? 40 : 80 저장 */
    if (!strcmp(o->screen, "merchant")) {
        w->rank = 2;
        w->expansion->wandering.next_target_tick = w->clock.tick + 1; /* w->expansion->wandering.next_target_tick: w->clock.tick + 1 저장 */
        for (int tick = 0; tick < 400; tick++) {
            expansion_merchant_tick(w);
            if (w->expansion->wandering.state == CORE_MERCHANT_TRADING) /* w->expansion->wandering.state == CORE_MERCHANT_TRADING 조건에 따라 분기함 */
                break;
            w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
        }
        game_session_refresh(&a->session);
        game_select(a, 5, w->expansion->wandering.visit_id); /* 지도에서 대상 건물·주민을 선택함 */
    } else {
        int type = !strcmp(o->screen, "tower_stats")  ? CORE_BLD_TOWER
                   : !strcmp(o->screen, "clinic")     ? CORE_BLD_CLINIC /* int type의 초기값·계산식을 이어 구성함 */
                   : !strcmp(o->screen, "lighthouse") ? CORE_BLD_LIGHTHOUSE
                   : !strcmp(o->screen, "smallboat")  ? CORE_BLD_FISHING_SPOT
                   : !strcmp(o->screen, "windmill")   ? CORE_BLD_WINDMILL /* int type의 초기값·계산식을 이어 구성함 */
                   : !strcmp(o->screen, "irrigated")  ? CORE_BLD_IRRIGATED_FARM
                   : (!strcmp(o->screen, "fishing") || !strcmp(o->screen, "largeboat")) ? CORE_BLD_PORT
                   : !strcmp(o->screen, "household")                                    ? CORE_BLD_HOUSE /* int type의 초기값·계산식을 이어 구성함 */
                   : !strcmp(o->screen, "forecast")                                     ? CORE_BLD_OBSERVATORY
                                                                                        : CORE_BLD_CLAY_PIT;
        Building *b = screenshot_facility(w, type, w->keep_x - 5, w->keep_y + 5); /* 건물(b): 초기값으로 screenshot_facility 반환값 이용 */
        if (!b)
            return;
        b->operating = 1; /* b의 가동여부(operating): 1 저장 */
        if (type == CORE_BLD_PORT || type == CORE_BLD_FISHING_SPOT || type == CORE_BLD_LIGHTHOUSE) {
            for (int y = b->y - 2; y < b->y + 12; y++)
                for (int x = b->x + b->w; x < b->x + b->w + 14; x++) { /* int x = b->x + b->w부터 x < b->x + b->w + 14 동안 반복함 */
                    int p = grid_index(&w->grid, x, y);
                    w->grid.terrain[p] = CORE_TERRAIN_WATER;
                    w->expansion->tiles[p].biome = CORE_BIOME_LAKE; /* w->expansion->tiles[p].biome: 코어 바이옴 호수(CORE_BIOME_LAKE) 저장 */
                    w->expansion->tiles[p].tree_kind = 0;
                    w->expansion->tiles[p].tree_logs_milli = 0;
                    w->expansion->tiles[p].rock_variant = 0; /* w->expansion->tiles[p].rock_variant: 0 저장 */
                    w->expansion->tiles[p].explored = 1;
                }
            expansion_water_bodies(w); /* 이어진 수역의 구역 번호를 재구축함 */
        }
        expansion_rebuild(w);
        for (int i = 0; i < 4; i++) { /* int i = 0부터 i < 4 동안 반복함 */
            Villager *v = w->villagers[i];
            v->needs.hunger = v->needs.rest = 100;
            v->health = 100; /* v의 건강도(health): 100 저장 */
            v->happiness = 95;
            v->meal_day = exp_day(w);
            v->current_x_milli = b->door_x * 1000 + 500; /* v의 현재 가로좌표 천분단위(current_x_milli): b->door_x * 1000 + 500 저장 */
            v->current_y_milli = b->door_y * 1000 + 500;
            if (type == CORE_BLD_HOUSE) {
                entity_unlink_resident(v); /* 주민과 주거 건물의 입주 연결을 해제함 */
                entity_link_resident(b, v, 4);
            } else if (i < expansion_spec(type)->workers) {
                entity_unlink_worker(v); /* 주민과 건물의 직원 연결을 해제함 */
                entity_link_worker(b, v, 4);
                v->target = b;
                v->at_target = 1; /* v의 at 목표(at_target): 1 저장 */
                v->state = CORE_VS_WORKING;
                v->inside_building = b->id;
                if (type == CORE_BLD_OBSERVATORY || type == CORE_BLD_CLINIC) /* type == CORE_BLD_OBSERVATORY || type == CORE_BLD_CLINIC 조건에 따라 분기함 */
                    v->stats.intellect = 8; /* v->stats.intellect: 8 저장 */
            }
        }
        if (type == CORE_BLD_PORT || type == CORE_BLD_FISHING_SPOT) { /* type == CORE_BLD_PORT || type == CORE_BLD_FISHING_SPOT 조건에 따라 분기함 */
            expansion_boats_tick(w);
            for (int t = 0; t < 8; t++) {
                w->clock.tick++; /* w->clock.tick를 1 증가시킴 */
                expansion_boats_tick(w); /* 배목록 처리를 틱 처리를 수행함 (expansion_boats_tick) */
            }
        }
        if (capture_scene_needs_town(o->screen)) { /* capture_scene_needs_town(o->screen) 조건에 따라 분기함 */
            if (type == CORE_BLD_LIGHTHOUSE)
                w->clock.tick = 120;
            for (int boat = 0; boat < w->expansion->boat_count; boat++) { /* int boat = 0부터 boat < w->expansion->boat_count 동안 반복함 */
                w->expansion->boats[boat].fishing_phase = 3;
                w->expansion->boats[boat].phase_milli = 1400; /* w->expansion->boats[boat].phase_milli: 1400 저장 */
            }
            a->session.visual_time = .2f;
            if (!strcmp(o->screen, "roads")) { /* !strcmp(o->screen, "roads") 조건에 따라 분기함 */
                for (int kind = 0; kind < 3; kind++)
                    for (int dy = -2; dy <= 2; dy++)
                        for (int dx = -2; dx <= 2; dx++) { /* int dx = -2부터 dx <= 2 동안 반복함 */
                            int x = w->keep_x + kind * 7 - 7 + dx, y = w->keep_y + 7 + dy,
                                p = grid_index(&w->grid, x, y);
                            w->grid.terrain[p] = CORE_TERRAIN_GRASS; /* w->grid.terrain[p]: 코어 지형 grass(CORE_TERRAIN_GRASS) 저장 */
                            w->expansion->tiles[p].tree_kind = 0;
                            w->expansion->tiles[p].tree_logs_milli = 0;
                            w->expansion->tiles[p].rock_variant = 0; /* w->expansion->tiles[p].rock_variant: 0 저장 */
                            w->expansion->tiles[p].explored = 1;
                            w->grid.road[p] = (dx == 0 || dy == 0 || (dx >= 0 && dy >= 0))
                                                  ? (uint8_t)(kind == 2 ? 4 : kind + 1) /* w->grid.road[p]의 초기값·계산식을 이어 구성함 */
                                                  : 0;
                        }
                expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
            }
        }
        if (type == CORE_BLD_OBSERVATORY) /* type == CORE_BLD_OBSERVATORY 조건에 따라 분기함 */
            expansion_forecast_refresh(w, b);
        expansion_ensure_building_serials(w);
        expansion_visibility(w); /* 현재 시야와 발견 기록을 갱신함 */
        game_session_refresh(&a->session);
        game_select(a, 1, b->id);
        if (!strcmp(o->screen, "facilities")) { /* !strcmp(o->screen, "facilities") 조건에 따라 분기함 */
            const int types[3] = {CORE_BLD_WATER_TOWER, CORE_BLD_OBSERVATORY, CORE_BLD_ART_MUSEUM};
            for (int i = 0; i < 3; i++)
                screenshot_facility(w, types[i], w->keep_x + (i % 2) * 7 - 6, w->keep_y - (i / 2) * 7 - 8); /* screenshot_facility 함수를 호출함 */
            expansion_rebuild(w);
            game_session_refresh(&a->session);
            a->category = CORE_CAT_MINING; /* a의 분류(category): 코어 cat mining(CORE_CAT_MINING) 저장 */
        }
        a->camera.target = (Vector2){(b->x + b->w / 2.0f) * 16, (b->y + b->h / 2.0f) * 16}; /* a->camera.target: (Vector2){(b->x + b->w / 2.0f) * 16, (b->y + b->h / 2.0f) * 16} 저장 */
    }
    if (!strcmp(o->screen, "facilities")) {
        a->camera.zoom = 1.25f; /* a->camera.zoom: 1.25f 저장 */
        a->camera.target = (Vector2){w->keep_x * 16.0f, (w->keep_y - 2) * 16.0f};
    }
    if (capture_scene_needs_town(o->screen)) { /* capture_scene_needs_town(o->screen) 조건에 따라 분기함 */
        a->camera.zoom = 3;
        if (!strcmp(o->screen, "rank_requirements")) {
            w->rank = 1; /* w의 등급(rank): 1 저장 */
            game_session_refresh(&a->session);
            a->panel = PANEL_RANK; /* a의 패널(panel): 패널 등급(PANEL_RANK) 저장 */
        }
        if (!strcmp(o->screen, "roads")) {
            a->selected_building = 0; /* a의 선택값 건물(selected_building): 0 저장 */
            a->selection_kind = 0;
            a->category = expansion_spec(CORE_BLD_PAVED_ROAD)->category;
            a->camera.target = (Vector2){w->keep_x * 16.0f, (w->keep_y + 6) * 16.0f}; /* a->camera.target: (Vector2){w->keep_x * 16.0f, (w->keep_y + 6) * 16.0f} 저장 */
        }
    }
    if (!strcmp(o->screen, "alerts")) { /* !strcmp(o->screen, "alerts") 조건에 따라 분기함 */
        game_app_notice(a, u8"겨울 대비 · 식량8일분을 비축하세요.");
        game_app_notice(a, u8"역병 발생 · 의원의 의료진과 약초를 확인하세요.");
        game_app_notice(a, u8"상인 도착 · 영주관 근처에서 거래할 수 있습니다."); /* 화면에 표시할 알림 문구를 등록함 */
    }
    a->speed = 0;
    if (!strcmp(o->screen, "cards_high")) /* !strcmp(o->screen, "cards_high") 조건에 따라 분기함 */
        a->build_scroll = 3;
    if (!strcmp(o->screen, "gates")) {
        a->category = CORE_CAT_DEFENSE; /* a의 분류(category): 코어 cat 방어(CORE_CAT_DEFENSE) 저장 */
        a->build_scroll = 4;
    }
    a->session.wandering_previous = a->session.wandering; /* a->session.wandering_previous: a->session.wandering 저장 */
    a->session.boat_previous_count = 0;
}
/* 실제 마우스 누름·해제로 고정 조작 행의 클릭을 검사함 */
static void inspector_click(GameApp *a,int x,int y) { /* inspector_click 함수의 처리 범위를 정의함 */
    for(int down=1;down>=0;down--) {
        PlayAutomationEvent((AutomationEvent){0,7,{x,y,0,0}}); /* raylib 5.5의 마우스 위치 이벤트 이용 */
        PlayAutomationEvent((AutomationEvent){0,down?6u:5u,{MOUSE_BUTTON_LEFT,0,0,0}});
        BeginDrawing();ClearBackground(UI_BG);
        ui_begin(&a->ui,&a->assets,22,0); /* 클릭마다 새로운 UI 프레임을 시작함 */
        game_render_interface(a);EndDrawing(); /* interface 처리를 그림 (game_render_interface) */
    }
}
static int controls_check_failed; /* controls 검사 failed(controls_check_failed) 저장 공간을 선언함 */
static int inspector_controls_check(GameApp *a) { /* 창 높이와 상세 스크롤에 무관한 배치를 검증함 */
    World *w=a->session.world;int count=0;
    for(int type=1;type<CORE_BLD_COUNT;type++) {
        if(!expansion_spec(type)->workers)continue; /* 직원이 필요한 모든 건물을 검사함 */
        Building *b=screenshot_facility(w,type,8+(type%10)*14,8+(type/10)*16);
        if(!b)return 0; /* 준비 실패는 검사 실패로 보고함 */
        if(type==CORE_BLD_OBSERVATORY) {
            b->forecast_count=7;b->forecast_day=1;b->forecast_horizon=8;
            for(int n=0;n<7;n++) { /* 실제 저장 배열 형태로 예보를 준비함 */
                b->forecast_entries[n][0]=n+1;b->forecast_entries[n][1]=n+2;
                b->forecast_entries[n][2]=n+3;b->forecast_entries[n][3]=80;b->forecast_meta[n][0]=n+1; /* b->forecast_entries[n][2]: n+3;b->forecast_entries[n][3]=80;b->forecast_meta[n][0]=n+1 저장 */
            }
        }
        expansion_rebuild(w);game_session_refresh(&a->session); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
        for(int alert=0;alert<2;alert++) {
            a->panel=PANEL_NONE;a->ui.transition_out=0;a->inspector_scroll=50000;
            a->session.dragon.warning_mask=alert; /* 결전 HUD가 차지하는 높이도 함께 검사함 */
            a->session.dragon.state=CORE_DRAGON_ACTIVE;a->session.dragon.hp=a->session.dragon.max_hp=5000;
            a->build_type=CORE_BLD_FARM;game_select(a,1,b->id);
            if(a->build_type!=-1)return 0; /* 선택 후 이전 건설 후보가 직원을 가리지 않아야 함 */
            float header=game_battle_header_height(a),height=GetScreenHeight()-388-header;
            float bh=height<100?28.0f:34.0f;
            inspector_click(a,GetScreenWidth()-150,(int)(135+header+4+bh*.5f)); /* inspector_click 함수를 호출함 */
            if(a->panel!=PANEL_ASSIGN){fprintf(stderr,"STAFF_FAIL type=%d alert=%d panel=%d\n",type,alert,a->panel);return 0;}
            count++; /* 모든 대상 건물의 실제 배치 창 열기를 확인함 */
            if(type==CORE_BLD_OBSERVATORY) {
                a->panel=PANEL_NONE;a->ui.transition_out=0;
                inspector_click(a,GetScreenWidth()-150,(int)(135+header+4+bh+8+bh*.5f)); /* inspector_click 함수를 호출함 */
                if(a->panel!=PANEL_FORECAST)return 0; /* 예보 버튼도 실제 목록 창을 열어야 함 */
                count++; /* 개수(count)를 1 증가시킴 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    a->panel=PANEL_NONE;a->session.dragon.warning_mask=0;a->session.dragon.state=0;
    a->inspector_scroll=a->forecast_scroll=0; /* 검수 화면의 초기 위치를 복구함 */
    int automated=a->automated,review=a->review; /* 알림의 실제 사용자 경로를 검사함 */
    a->automated=a->review=0;a->dragon_profile_loaded=1;a->dragon_profile_dirty=0;
    a->camera.target=(Vector2){42,84};a->camera.zoom=1.75f;
    battle_notify(w,CORE_BATTLE_NOTICE_SPAWN,0);game_battle_sync(a); /* battle_notify 함수를 호출함 */
    int stable=a->camera.target.x==42 && a->camera.target.y==84 && a->camera.zoom==1.75f;
    if(a->panel!=PANEL_BATTLE || !stable)return 0; /* 출현 알림은 카메라를 움직이지 않아야 함 */
    a->automated=automated;a->review=review;
    game_battle_dismiss(a);a->panel=PANEL_NONE;
    fprintf(stderr,"STAFF_CONTROLS: %d clicks and dragon camera passed\n",count); /* 지정 스트림에 서식 문자열을 기록함 */
    return 1;
}

static void screenshot_screen(GameApp *a, const Options *o) { /* screenshot 화면 관련 처리를 수행함 */
    if (strcmp(o->screen, "demolition"))
        SetMousePosition(GetScreenWidth() - 3, GetScreenHeight() - 3);
    if (!strcmp(o->screen, "title")) { /* !strcmp(o->screen, "title") 조건에 따라 분기함 */
        a->panel = PANEL_TITLE;
        a->in_game = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!strcmp(o->screen, "tutorial") || !strcmp(o->screen, "tutorial_build")) {
        /* 메인 화면의 "튜토리얼" 단추와 같은 길. tutorial_build 는 첫 건설 단계(텃밭)까지 넘김 */
        (void)game_tutorial_start(a);
        for (int step = 0; !strcmp(o->screen, "tutorial_build") && step < 3; step++)
            (void)core_guide_next(a->session.world); /* 현재 안내 단계의 조건을 확인하고 다음 단계로 진행함 */
        return;
    }
    if (!strncmp(o->screen, "tools", 5)) { /* !strncmp(o->screen, "tools", 5) 조건에 따라 분기함 */
        if (!strcmp(o->screen, "tools_setup")) {
            a->in_game = 0;
            a->panel = PANEL_TITLE; /* a의 패널(panel): 패널 제목(PANEL_TITLE) 저장 */
            game_test_tools_open(a);
        } else {
            (void)game_app_start_test(a); /* 앱 시작 검사 처리에 game_app_start_test 함수를 이용함 */
            a->test_tools.tab = !strcmp(o->screen, "tools_time")     ? 1
                                : !strcmp(o->screen, "tools_build")  ? 2
                                : !strcmp(o->screen, "tools_people") ? 3 /* a->test_tools.tab의 초기값·계산식을 이어 구성함 */
                                : !strcmp(o->screen, "tools_world")  ? 4
                                                                     : 0; /* a->test_tools.tab의 초기값·계산식을 이어 구성함 */
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    (void)game_session_new(&a->session, u8"바람언덕", o->seed, o->difficulty);
    enter_game(a); /* 진입시점 게임 처리에 enter_game 함수를 이용함 */
    if(!strcmp(o->screen,"controls_check")) { /* 실제 버튼을 누르는 GPU 회귀 검사를 실행함 */
        a->speed=0;controls_check_failed=!inspector_controls_check(a);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if(!strcmp(o->screen,"staff_panel") || !strcmp(o->screen,"forecast")) {
        static const int types[8]={CORE_BLD_FARM,CORE_BLD_MINE,CORE_BLD_MANA_MINE,CORE_BLD_ART_MUSEUM, /* types[8]: 배열·구조체 초기 항목을 지정함 */
            CORE_BLD_LOGGING_BASE,CORE_BLD_HERB_GARDEN,CORE_BLD_ULTRADEEP_MINE,CORE_BLD_WINDMILL};
        World *w=a->session.world;int type=!strcmp(o->screen,"forecast")?CORE_BLD_OBSERVATORY:types[o->review_view];
        if(type<=0 || type>=CORE_BLD_COUNT)type=CORE_BLD_ART_MUSEUM; /* 검수 인자의 종류 범위 검사 */
        Building *b=screenshot_facility(w,type,w->keep_x-8,w->keep_y-3);
        if(!b)return;
        b->rotation=o->review_phase&3;const ExpansionBuildingSpec *sp=expansion_spec(type); /* b의 회전방향(rotation): o->review_phase&3;const ExpansionBuildingSpec *sp=expansion_spec(type) 저장 */
        b->w=(b->rotation&1)?sp->h:sp->w;b->h=(b->rotation&1)?sp->w:sp->h;
        if(type==CORE_BLD_OBSERVATORY) {
            b->forecast_count=7;b->forecast_day=1;b->forecast_horizon=8; /* 일곱 사건의 목록·아이콘을 검수함 */
            for(int i=0;i<7;i++) { /* 예보 결과·수정 상태도 함께 검수함 */
                b->forecast_entries[i][0]=i+1;b->forecast_entries[i][1]=2+i;
                b->forecast_entries[i][2]=3+i;b->forecast_entries[i][3]=80;
                b->forecast_meta[i][0]=i+1;b->forecast_meta[i][3]=i%4; /* b->forecast_meta[i][0]: i+1;b->forecast_meta[i][3]=i%4 저장 */
            }
        }
        expansion_ensure_building_serials(w);expansion_rebuild(w); /* 건물 종류별 표시 일련번호를 보장함 */
        a->session.exp_tick=-1;game_session_refresh(&a->session); /* 같은 틱에 만든 검수 건물의 타일도 갱신함 */
        for(int yy=b->y-8;yy<b->y+b->h+4;yy++)for(int xx=b->x-4;xx<b->x+b->w+4;xx++) {
            int cell=grid_index(&w->grid,xx,yy); /* 검수 건물 주변의 미발견 가림만 해제함 */
            a->session.visibility[cell]=2;a->session.exp_tiles[cell].explored=1;
        }
        game_select(a,1,b->id);a->speed=0; /* 선택과 논리 점유를 실제 화면에 반영함 */
        a->camera.target=(Vector2){(b->x+b->w*.5f)*16,(b->y+b->h*.5f-1)*16};a->camera.zoom=2;
        if(!strcmp(o->screen,"forecast"))a->panel=PANEL_FORECAST;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if(!strcmp(o->screen,"placement_materials")) { /* 완공·건설 후보의 재질 일치를 검수함 */
        World *w=a->session.world;int ox=w->keep_x-25,oy=w->keep_y-20;
        const int kinds[8]={CORE_BLD_STONE_ROAD,CORE_BLD_PAVED_ROAD,CORE_BLD_BRIDGE,CORE_BLD_WINDMILL,CORE_BLD_IRRIGATED_FARM,CORE_BLD_ORCHARD,CORE_BLD_MANSION,CORE_BLD_GREAT_MANOR}; /* kinds[8]: 배열·구조체 초기 항목을 지정함 */
        int type=kinds[o->review_view%8],rot=o->review_view>=5?o->review_phase%4:0;
        const ExpansionBuildingSpec *spec=expansion_spec(type);
        int bw=rot&1?spec->h:spec->w,bh=rot&1?spec->w:spec->h; /* bw: 초기값으로 rot&1?spec->h:spec->w,bh=rot&1?spec->w:spec->h 이용 */
        w->rank=5;world_refresh_keep_definitions(w);
        for(int y=oy-8;y<oy+14;y++)for(int x=ox-4;x<ox+24;x++) {
            int p=grid_index(&w->grid,x,y);w->grid.terrain[p]=CORE_TERRAIN_GRASS;w->grid.road[p]=0; /* p: 초기값으로 grid_index(&w->grid,x,y);w->grid.terrain[p]=CORE_TERRAIN_GRASS;w->grid.ro… 이용 */
            w->expansion->tiles[p].biome=CORE_BIOME_GRASS;w->expansion->tiles[p].tree_kind=w->expansion->tiles[p].rock_variant=0;
        }
        if(spec->flags&CORE_EXP_ROAD) { /* spec->flags&CORE_EXP_ROAD 조건에 따라 분기함 */
            int quality=type==CORE_BLD_BRIDGE?3:type==CORE_BLD_PAVED_ROAD?4:2;
            for(int i=0;i<2;i++) {
                int x=ox+i*12,p=grid_index(&w->grid,x,oy);w->grid.road[p]=i?0:(uint8_t)quality; /* 가로좌표(x): 초기값으로 ox+i*12,p=grid_index(&w->grid,x,oy);w->grid.road[p]=i?0:(uint8_t)quality 이용 */
                w->grid.road[grid_index(&w->grid,x,oy-1)]=(uint8_t)quality;
                w->grid.road[grid_index(&w->grid,x-1,oy)]=(uint8_t)quality;
                if(quality==3){w->grid.terrain[p]=CORE_TERRAIN_WATER;w->grid.terrain[grid_index(&w->grid,x+1,oy)]=CORE_TERRAIN_WATER;} /* quality==3 조건에 따라 분기함 */
            }
        } else {
            Building *b=screenshot_facility(w,type,ox,oy); /* 건물(b): 초기값으로 screenshot_facility 반환값 이용 */
            if(b){b->rotation=rot;b->w=bw;b->h=bh;b->completed_day=1;
                b->door_x=rot==1?b->x+bw:rot==3?b->x-1:b->x+bw/2;
                b->door_y=rot==0?b->y+bh:rot==2?b->y-1:b->y+bh/2;} /* b의 door 세로좌표(door_y): rot==0?b->y+bh:rot==2?b->y-1:b->y+bh/2;} 저장 */
        }
        expansion_ensure_building_serials(w);expansion_rebuild(w);
        (void)core_test_configure(w,CORE_TEST_ENABLED|CORE_TEST_FREE_BUILD|CORE_TEST_UNLOCK_BUILD|CORE_TEST_REVEAL,-1); /* 검사 configure 처리에 core_test_configure 함수를 이용함 */
        a->session.exp_tick=a->session.grid_revision=-1;game_session_refresh(&a->session);
        memset(a->session.visibility,2,(size_t)a->session.cells);
        a->build_type=type;a->category=spec->category;a->rotation=rot; /* a의 build 종류(build_type): type;a->category=spec->category;a->rotation=rot 저장 */
        a->speed=o->frames>4 && (type==CORE_BLD_WINDMILL || type==CORE_BLD_IRRIGATED_FARM)?1:0;a->panel=PANEL_NONE;
        a->camera=(Camera2D){{(GetScreenWidth()-350)*.5f,GetScreenHeight()*.5f},{(ox+8)*16.0f,(oy+1)*16.0f},0,2.5f};
        a->battle.anim_clock=(float)(o->review_phase*(type==CORE_BLD_IRRIGATED_FARM?2.6:1.8)); /* a->battle.anim_clock: (float)(o->review_phase*(type==CORE_BLD_IRRIGATED_FARM?2.6:1.8)) 저장 */
        Vector2 at=GetWorldToScreen2D((Vector2){(ox+12+(bw-1)/2+.5f)*16,(oy+(bh-1)/2+.5f)*16},a->camera);
        SetMousePosition((int)at.x,(int)at.y);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if(!strcmp(o->screen,"production")) {
        World *w=a->session.world;int ox=w->keep_x-32,oy=w->keep_y-25,chosen=0; /* 월드(w): 초기값으로 a->session.world;int ox=w->keep_x-32,oy=w->keep_y-25,chosen=0 이용 */
        const int kinds[6]={CORE_BLD_HERB_GARDEN,CORE_BLD_BLAST_FURNACE,CORE_BLD_BREEDING_CENTER,CORE_BLD_ULTRADEEP_MINE,CORE_BLD_HUNTING_LODGE,CORE_BLD_ARCANE_TOWER};
        w->rank=5;world_refresh_keep_definitions(w);world_keep(w)->hp=6000;
        for(int yy=oy-8;yy<oy+20;yy++)for(int xx=ox-5;xx<ox+26;xx++) { /* int yy=oy-8부터 yy<oy+20 동안 반복함 */
            int p=grid_index(&w->grid,xx,yy);w->grid.terrain[p]=CORE_TERRAIN_GRASS;
            w->expansion->tiles[p].tree_kind=w->expansion->tiles[p].rock_variant=0;w->expansion->tiles[p].biome=CORE_BIOME_GRASS;
            w->expansion->tiles[p].explored=1; /* w->expansion->tiles[p].explored: 1 저장 */
        }
        for(int i=0;i<6;i++) {
            Building *b=entity_add_building(w,kinds[i]);const ExpansionBuildingSpec *s=expansion_spec(kinds[i]); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
            if(!b)continue;b->x=ox+i%3*8;b->y=oy+i/3*9;b->rotation=o->review_view%4;
            b->w=b->rotation&1?s->h:s->w;b->h=b->rotation&1?s->w:s->h;
            b->door_x=b->x+b->w/2;b->door_y=b->y+b->h;b->hp=s->hp;b->state=CORE_BSTATE_ACTIVE;b->auto_assign=0; /* b의 door 가로좌표(door_x): b->x+b->w/2;b->door_y=b->y+b->h;b->hp=s->hp;b->state=CORE_BSTATE_ACTIVE;b… 저장 */
            if(o->review_phase==i+1)chosen=b->id;
            if(b->type==CORE_BLD_BREEDING_CENTER) {
                w->bank.amount[CORE_RES_GOLD]=10000; /* w->bank.amount[CORE_RES_GOLD]: 10000 저장 */
                const int species[7]={7,8,9,10,32,33,34};
                for(int k=0;k<7;k++)(void)core_expansion_buy_animal(w,b->id,species[k]); /* int k=0부터 k<7 동안 반복함 */
            }
        }
        expansion_ensure_building_serials(w);expansion_rebuild(w);a->session.exp_tick=-1;a->session.grid_revision=-1;game_session_refresh(&a->session); /* 건물 종류별 표시 일련번호를 보장함 */
        memset(a->session.visibility,2,(size_t)a->session.cells);a->in_game=1;a->panel=PANEL_NONE;a->speed=0;
        a->camera=(Camera2D){{(GetScreenWidth()-350)/2.0f,(GetScreenHeight()-116)/2.0f},{(ox+10)*16.0f,(oy+7)*16.0f},0,2};
        if(chosen)game_select(a,1,chosen); /* chosen 조건에 따라 분기함 */
        return;
    }
    if(!strcmp(o->screen,"pests")){ /* !strcmp(o->screen,"pests") 조건에 따라 분기함 */
        World *w=a->session.world;w->rank=3;world_refresh_keep_definitions(w);
        w->clock.tick=3*144+60;
        Building *b=entity_add_building(w,CORE_BLD_PEST_CONTROL); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
        if(b){
            b->x=w->keep_x+6;b->y=w->keep_y;b->w=b->h=2;b->door_x=b->x+1;b->door_y=b->y+2;b->hp=340;b->state=CORE_BSTATE_ACTIVE;b->operating=1;
            for(int i=0;i<2 && i<w->villager_count;i++){ /* int i=0부터 i<2 && i<w->villager_count 동안 반복함 */
                Villager *v=w->villagers[i];entity_unlink_worker(v);entity_link_worker(b,v,2);
                v->incoming=0;v->inside_building=0;v->mission_target=b->id;v->state=CORE_VS_WORKING;
                v->current_x_milli=(b->x+1+i)*1000+500;v->current_y_milli=(b->y+3)*1000+500; /* v의 현재 가로좌표 천분단위(current_x_milli): (b->x+1+i)*1000+500;v->current_y_milli=(b->y+3)*1000+500 저장 */
                (void)pests_duty(w,v,b); /* pests_duty 함수를 호출함 */
            }
        }
        for(int i=0;i<12;i++){PestRat *r=&w->pests.saved.rats[i]; /* int i=0부터 i<12 동안 반복함 */
            r->view=(CorePestView){sizeof(CorePestView),i+1,CORE_PEST_RAT,1,(w->keep_x+5+i%4)*1000+500,(w->keep_y+4+i/4)*1000+500,4,25,0,0,0,1,0};
        }
        w->pests.saved.next_id=13;expansion_rebuild(w);pests_daily(w);game_session_refresh(&a->session); /* w->pests.saved.next_id: 13;expansion_rebuild(w);pests_daily(w);game_session_refresh(&a->session) 저장 */
        memset(a->session.visibility,2,(size_t)a->session.cells);a->panel=PANEL_PESTS;a->speed=0;return;
    }
    if (!strncmp(o->screen,"dragon",6) || !strcmp(o->screen,"raid_result") || !strcmp(o->screen,"loot")) { /* !strncmp(o->screen,"dragon",6) || !strcmp(o->screen,"raid_result") || !strcmp(o->screen,"loot") 조건에 따라 분기함 */
        World *w=a->session.world;
        w->rank=4;world_refresh_keep_definitions(w);world_keep(w)->hp=4600;
        w->clock.tick=228*144+72;battle_tick(w); /* w->clock.tick: 228*144+72;battle_tick(w) 저장 */
        CoreDragonRaidView *d=&w->battle.saved.dragon;
        CoreDragonAttackGeometry geometry;core_dragon_attack_geometry(w,&geometry,sizeof(geometry));
        int radius=geometry.hover_radius_milli-1; /* 반경(radius): 초기값으로 geometry.hover_radius_milli-1 이용 */
        static const int vx[4]={1,-1,0,0},vy[4]={0,0,-1,1};int direction=o->review_view%4;
        d->x_milli=geometry.keep_x_milli+vx[direction]*radius;d->y_milli=geometry.keep_y_milli+vy[direction]*radius;d->arrived=1;
        if(!strcmp(o->screen,"dragon_phase"))battle_damage_dragon(w,d->max_hp*7/10); /* !strcmp(o->screen,"dragon_phase") 조건에 따라 분기함 */
        if(!strcmp(o->screen,"dragon_win"))battle_damage_dragon(w,d->max_hp);
        if(!strcmp(o->screen,"dragon_attack")){d->action=CORE_DRAGON_BREATH;d->action_stage=1;d->windup_remaining_milli=18000;}
        if(!strcmp(o->screen,"dragon_ground")){d->air_state=CORE_DRAGON_GROUNDED;d->animation_progress_milli=1000;d->x_milli=(w->keep_x+8)*1000+500;} /* !strcmp(o->screen,"dragon_ground") 조건에 따라 분기함 */
        if(!strcmp(o->screen,"dragon_takeoff")){d->air_state=CORE_DRAGON_ASCENDING;d->animation_progress_milli=500;}
        if(!strcmp(o->screen,"raid_result")) {
            d->state=CORE_DRAGON_NOT_YET;w->clock.tick=144; /* d의 상태(state): CORE_DRAGON_NOT_YET;w->clock.tick=144 저장 */
            (void)threat_debug_raid(w,1,0,8);battle_raid_started(w);
            int id=w->threat.raid.id;for(int n=1;n<=8;n++)(void)core_report_enemy_killed(w,id,n);
            core_get_raid_result(w,0,&a->battle.report,sizeof(a->battle.report));a->battle.tab=1; /* 습격 결과 처리를 조회함 (core_get_raid_result) */
        }
        game_session_refresh(&a->session);
        a->camera.target=(Vector2){(w->keep_x+2)*16.0f,(w->keep_y-1)*16.0f};a->camera.zoom=1.5f; /* a->camera.target: (Vector2){(w->keep_x+2)*16.0f,(w->keep_y-1)*16.0f};a->camera.zoom=1.5f 저장 */
        if(!strncmp(o->screen,"dragon",6)) {
            a->camera.target=(Vector2){(geometry.keep_x_milli+d->x_milli)*.008f,(geometry.keep_y_milli+d->y_milli)*.008f-72};
            a->camera.zoom=1.1f; /* a->camera.zoom: 1.1f 저장 */
        }
        a->speed=0;
        memset(a->session.visibility,2,(size_t)a->session.cells); /* a->session.visibility 메모리를 2으로 채움 */
        if(!strcmp(o->screen,"dragon_notice")||!strcmp(o->screen,"dragon_win")) {
            a->battle.automatic=1;a->battle.mode=1;
            a->battle.notice=(CoreBattleNoticeView){sizeof(CoreBattleNoticeView),1,!strcmp(o->screen,"dragon_win")?CORE_BATTLE_NOTICE_DEFEATED:CORE_BATTLE_NOTICE_SPAWN,0}; /* a->battle.notice: (CoreBattleNoticeView){sizeof(CoreBattleNoticeView),1,!strcmp(o->screen,"… 저장 */
            a->panel=PANEL_BATTLE;
        } else if(!strcmp(o->screen,"raid_result"))a->panel=PANEL_BATTLE;
        else if(!strcmp(o->screen,"loot")) { /* 앞 조건이 아니면 !strcmp(o->screen,"loot") 조건에 따라 분기함 */
            int amounts[CORE_RES_COUNT]={0};amounts[CORE_RES_GOLD]=37;amounts[CORE_RES_MANA]=3;
            battle_loot(w,CORE_LOOT_WYVERN,1,0,(w->keep_x+3)*1000,(w->keep_y+4)*1000,amounts,CORE_LEDGER_RAID,0);
            game_session_events(&a->session);a->battle.anim_clock=.5f; /* 게임세션 사건목록 처리에 game_session_events 함수를 이용함 */
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!strcmp(o->screen, "achievements")) {
        /* 명시적 화면 검사에서만 세 가지 상태를 한 화면에 준비합니다. */
        World *w = a->session.world;
        int reason = 0;
        w->rank = w->achievements.unlocked_rank = 1; /* w의 등급(rank): w->achievements.unlocked_rank = 1 저장 */
        achievement_mark_completed(w, 0);
        (void)core_achievement_claim(w, 1, &reason);
        achievement_mark_completed(w, 1); /* 업적 방문표식 completed 처리에 achievement_mark_completed 함수를 이용함 */
        (void)game_session_refresh(&a->session);
        a->panel = PANEL_ACHIEVEMENTS;
        a->speed = 0; /* a의 속도(speed): 0 저장 */
        return;
    }
    if (!strcmp(o->screen, "context") || !strcmp(o->screen, "placement") || !strcmp(o->screen, "repair") || /* !strcmp(o->screen, "context") || !strcmp(o->screen, "placement") || !strcmp(o->screen, "repair"… 조건에 따라 분기함 */
        !strcmp(o->screen, "wildlife")) {
        World *w = a->session.world;
        if (!strcmp(o->screen, "context")) { /* !strcmp(o->screen, "context") 조건에 따라 분기함 */
            w->expansion->plague_days = 2;
            w->bank.amount[CORE_RES_FOOD] = 0;
            achievement_mark_completed(w, 0); /* 업적 방문표식 completed 처리에 achievement_mark_completed 함수를 이용함 */
        } else if (!strcmp(o->screen, "placement")) {
            w->rank = 2;
            for (int r = 0; r < CORE_RES_COUNT; r++) /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
                w->bank.amount[r] = 0;
            a->build_type = CORE_BLD_FARM;
            a->category = a->session.building_defs[CORE_BLD_FARM].category; /* a의 분류(category): a->session.building_defs[CORE_BLD_FARM].category 저장 */
            SetMousePosition((int)(GetScreenWidth() * .4f), (int)(GetScreenHeight() * .45f));
        } else if (!strcmp(o->screen, "repair")) {
            Building *keep = world_keep(w); /* 건물(keep): 초기값으로 영주관 참조 이용 */
            keep->hp -= 100;
            a->selected_building = keep->id;
            /* 작은 화면도 비용·수리 단추가 보이는 스크롤 위치에서 검사합니다. */
            a->inspector_scroll = 10000;
            w->bank.amount[CORE_RES_STONE] = 0; /* w->bank.amount[CORE_RES_STONE]: 0 저장 */
        }
        (void)game_session_refresh(&a->session);
        a->speed = 0; /* a의 속도(speed): 0 저장 */
        return;
    }
    if (capture_scene_known(o->screen)) { /* capture_scene_known(o->screen) 조건에 따라 분기함 */
        game_capture_scenario(a, o);
        return; /* 현재 함수 처리를 끝냄 */
    }
    /* 명시적인 촬영 모드의 재현 자료이며 정상 자동플레이 평가에는 사용하지 않습니다. */
    if (!strcmp(o->screen, "effects")) {
        a->speed = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!strcmp(o->screen, "selection") || !strcmp(o->screen, "demolition") ||
        !strcmp(o->screen, "workforce") || !strcmp(o->screen, "trade") || !strcmp(o->screen, "skills")) { /* if의 조건식에 !strcmp(o->screen, "workforce") || !strcmp(o->screen, "trade") || !strcmp(… 항목을 결합함 */
        World *w = a->session.world;
        int trade = !strcmp(o->screen, "trade") || !strcmp(o->screen, "skills");
        int type = trade ? CORE_BLD_MARKET : CORE_BLD_FARM; /* 종류(type): 초기값으로 trade ? CORE_BLD_MARKET : CORE_BLD_FARM 이용 */
        Building *b = entity_add_building(w, type);
        if (b) {
            const ExpansionBuildingSpec *spec = expansion_spec(type); /* 건물 명세(spec): 초기값으로 건물 종류의 기본 명세 이용 */
            b->x = w->keep_x - 6;
            b->y = w->keep_y + 2;
            b->w = spec->w; /* b의 월드(w): spec의 월드(w) 저장 */
            b->h = spec->h;
            b->door_x = b->x + b->w / 2;
            b->door_y = b->y + b->h; /* b의 door 세로좌표(door_y): b->y + b->h 저장 */
            b->state = CORE_BSTATE_ACTIVE;
            b->hp = w->defs.buildings[type].max_hp;
            expansion_ensure_building_serials(w); /* 건물 종류별 표시 일련번호를 보장함 */
            expansion_rebuild(w);
            Villager *v = w->villagers[0];
            (void)core_assign_worker(w, v->id, b->id); /* 주민을 지정 건물의 직원으로 배치함 */
            v->at_target = 1;
            v->target = b;
            v->target_x = b->door_x; /* v의 목표가로좌표(target_x): b의 door 가로좌표(door_x) 저장 */
            v->target_y = b->door_y;
            v->state = CORE_VS_WORKING;
            v->meal_day = 1; /* v의 meal 일(meal_day): 1 저장 */
            v->current_x_milli = b->door_x * 1000 + 500;
            v->current_y_milli = b->door_y * 1000 + 500;
            v->skill_minutes[spec->field] = 40 * 540; /* v->skill_minutes[spec->field]: 40 * 540 저장 */
            w->clock.tick = 60;
            w->bank.amount[CORE_RES_FOOD] = 1;
            w->bank.amount[CORE_RES_GOLD] = 0; /* w->bank.amount[CORE_RES_GOLD]: 0 저장 */
            w->expansion->trade_stock[CORE_RES_FOOD] = 0;
            expansion_visibility(w);
            (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
            game_select(a, 1, b->id);
            if (!strcmp(o->screen, "workforce"))
                a->panel = PANEL_ASSIGN; /* a의 패널(panel): 패널 배치(PANEL_ASSIGN) 저장 */
            if (trade)
                a->panel = PANEL_MARKET;
            if (!strcmp(o->screen, "skills")) { /* !strcmp(o->screen, "skills") 조건에 따라 분기함 */
                a->panel = PANEL_NONE;
                game_select(a, 2, v->id);
                a->skill_tab = 9; /* a의 숙련도 탭(skill_tab): 9 저장 */
                a->inspector_scroll = 350;
            }
            if (!strcmp(o->screen, "demolition")) { /* !strcmp(o->screen, "demolition") 조건에 따라 분기함 */
                a->demolish = 1;
                SetMousePosition(260, 340); /* SetMousePosition 함수를 호출함 */
            }
        }
        a->speed = 0; /* a의 속도(speed): 0 저장 */
        return;
    }
    if (!strcmp(o->screen, "raid")) { /* !strcmp(o->screen, "raid") 조건에 따라 분기함 */
        World *w = a->session.world;
        (void)threat_debug_raid(w, CORE_THREAT_BANDITS, CORE_DIR_EAST, 5);
        Raid *r = &w->threat.raid; /* r: 초기값으로 &w->threat.raid 이용 */
        r->type = 6;
        memset(r->initial_types, 0, sizeof(r->initial_types));
        for (int n = 0; n < 5; n++) { /* int n = 0부터 n < 5 동안 반복함 */
            r->enemies[n].type = 23 + n;
            r->initial_types[23 + n] = 1; /* r->initial_types[23 + n]: 1 저장 */
        }
        expansion_raid_discover(w);
        (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
        if (a->session.enemy_count)
            a->session.enemies[0].actor.position = (GamePoint){w->keep_x + 1.5f, w->keep_y + 4.5f};
        a->raid_alert_id = r->id; /* a의 습격 alert 식별자(raid_alert_id): r의 식별자(id) 저장 */
        a->raid_alert_speed = 0;
        a->speed = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!strcmp(o->screen, "alerts")) {
        World *w = a->session.world; /* 월드(w): 초기값으로 a->session.world 이용 */
        w->clock.tick = 36 * 144 + 66;
        w->nature.event = CORE_NATURE_COLD_SNAP;
        w->nature.event_days = 3; /* w->nature.event_days: 3 저장 */
        w->expansion->plague_days = 4;
        w->expansion->economic_event = CORE_NATURE_TRADE_BOOM;
        w->expansion->economic_days = 2; /* w->expansion->economic_days: 2 저장 */
        (void)game_session_refresh(&a->session);
        game_app_notice(a, u8"식량 비축량이 부족합니다. 겨울을 대비해 거래와 식량 생산을 확인하세요.");
        game_app_notice(a, u8"주민이 새로운 일터에 배치되었습니다."); /* 화면에 표시할 알림 문구를 등록함 */
        a->speed = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!strcmp(o->screen, "tower") || !strcmp(o->screen, "assign")) {
        World *w = a->session.world; /* 월드(w): 초기값으로 a->session.world 이용 */
        Building *b = entity_add_building(w, CORE_BLD_OUTPOST);
        if (b) {
            b->x = w->keep_x + 6; /* b의 가로좌표(x): w->keep_x + 6 저장 */
            b->y = w->keep_y + 2;
            b->w = b->h = 1;
            b->door_x = b->x; /* b의 door 가로좌표(door_x): b의 가로좌표(x) 저장 */
            b->door_y = b->y + 1;
            b->hp = 110;
            b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
            expansion_ensure_building_serials(w);
            expansion_rebuild(w);
            (void)core_expansion_assign_shift(w, w->villagers[0]->id, b->id, 1); /* shift 처리를 배정함 (core_expansion_assign_shift) */
            if (!strcmp(o->screen, "tower"))
                (void)core_expansion_assign_shift(w, w->villagers[1]->id, b->id, 0);
            (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
            game_select(a, 1, b->id);
            a->assign_shift = 0;
            if (!strcmp(o->screen, "assign")) /* !strcmp(o->screen, "assign") 조건에 따라 분기함 */
                a->panel = PANEL_ASSIGN;
        }
        a->speed = 0; /* a의 속도(speed): 0 저장 */
        return;
    }
    if (!strcmp(o->screen, "uniforms") || !strcmp(o->screen, "farms") || !strcmp(o->screen, "villagers") || /* !strcmp(o->screen, "uniforms") || !strcmp(o->screen, "farms") || !strcmp(o->screen, "villagers"… 조건에 따라 분기함 */
        !strcmp(o->screen, "rotations") || !strcmp(o->screen, "connections")) {
        a->speed = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    {
        int day; /* 일자(day) 저장 공간을 선언함 */
        int preview_days = !strcmp(o->screen, "market") ? 40 : 16;
        for (day = 0; day < preview_days; day++) {
            (void)sim_expansion_bot_daily(a->session.world); /* sim 확장규칙 bot 처리를 하루 처리를 수행함 (sim_expansion_bot_daily) */
            (void)game_session_step(&a->session, 720);
            sim_expansion_bot_trade(a->session.world);
            (void)game_session_step(&a->session, 720); /* 입력 경과 시간만큼 고정 틱과 이동·전투를 진행함 */
        }
        {
            int x, y, placed = 0; /* int x, y, placed: 0 저장 */
            int32_t id = 0, reason = 0;
            for (y = a->session.summary.keep_y - 7; y <= a->session.summary.keep_y + 7 && !placed; y++)
                for (x = a->session.summary.keep_x - 7; x <= a->session.summary.keep_x + 7 && !placed; x++) { /* x = a->session.summary.keep_x - 7부터 x <= a->session.summary.keep_x + 7 && !placed 동안 반복함 */
                    CorePlacementView p;
                    (void)core_can_place_rotated(a->session.world, CORE_BLD_GARDEN, x, y, 0, &p);
                    if (p.result == CORE_PLACE_OK && core_place_rotated(a->session.world, CORE_BLD_GARDEN, x, /* p.result == CORE_PLACE_OK && core_place_rotated(a->session.world, CORE_BLD_GARDEN, x 조건에 따라 분기함 */
                                                                        y, 0, &id, &reason) == CORE_OK) {
                        (void)core_set_auto_assign(a->session.world, id, 0);
                        placed = 1; /* placed: 1 저장 */
                    }
                }
            (void)game_session_step(&a->session, 360); /* 입력 경과 시간만큼 고정 틱과 이동·전투를 진행함 */
            (void)game_session_step(&a->session,
                                    (float)((660 - a->session.summary.minute_of_day + 1440) % 1440)); /* game_session_step 호출의 후속 인자를 지정함: (float)((660 - a->session.summary.minute_of_day + 1440) % 1440)) */
        }
        (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
    }
    game_session_events(&a->session);
    a->notice_count = 0; /* a의 알림 개수(notice_count): 0 저장 */
    a->message[0] = '\0';
    if (!strcmp(o->screen, "game")) {
        int b, v; /* 건물·주민 조회에 사용할 정수 b·v를 선언함 */
        for (b = 0; b < a->session.building_count; b++)
            if (a->session.buildings[b].type == CORE_BLD_GARDEN) {
                int id = a->session.buildings[b].id; /* 식별자(id): 초기값으로 a->session.buildings[b].id 이용 */
                (void)core_set_auto_assign(a->session.world, id, 0);
                for (v = 0; v < a->session.villager_count; v++)
                    if (a->session.villagers[v].workplace_id == id) /* a->session.villagers[v].workplace_id == id 조건에 따라 분기함 */
                        (void)core_unassign_worker(a->session.world, a->session.villagers[v].id);
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
    }
    a->speed = 0;
    if (!strcmp(o->screen, "research_defense")) { /* !strcmp(o->screen, "research_defense") 조건에 따라 분기함 */
        a->panel = PANEL_RESEARCH;
        a->scroll = 1000;
    } else if (!strcmp(o->screen, "research")) /* 앞 조건이 아니면 !strcmp(o->screen, "research") 조건에 따라 분기함 */
        a->panel = PANEL_RESEARCH;
    else if (!strcmp(o->screen, "population"))
        a->panel = PANEL_VILLAGERS; /* a의 패널(panel): 패널 주민목록(PANEL_VILLAGERS) 저장 */
    else if (!strcmp(o->screen, "rank"))
        a->panel = PANEL_RANK;
    else if (!strcmp(o->screen, "market")) /* 앞 조건이 아니면 !strcmp(o->screen, "market") 조건에 따라 분기함 */
        a->panel = PANEL_MARKET;
    else if (!strcmp(o->screen, "load"))
        a->panel = PANEL_LOAD; /* a의 패널(panel): 패널 불러오기(PANEL_LOAD) 저장 */
    else if (!strcmp(o->screen, "graphics"))
        a->panel = PANEL_GRAPHICS; /* a의 패널(panel): 패널 graphics(PANEL_GRAPHICS) 저장 */
}
static int compare_double(const void *left, const void *right) { /* compare_double 함수의 처리 범위를 정의함 */
    double a = *(const double *)left, b = *(const double *)right; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    return (a > b) - (a < b);
}
static int run(int argc, char **argv) { /* run 함수의 처리 범위를 정의함 */
    Options o;
    GameApp *a;
    char exe[GAME_PATH_BYTES], data[GAME_PATH_BYTES], assets[GAME_PATH_BYTES]; /* exe[GAME_PATH_BYTES]·data[GAME_PATH_BYTES]·assets[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int status = 0, frame = 0, last_bot_day = -1, last_trade_day = -1;
    double frame_total = 0, frame_max = 0;
    double samples[600], sim_total = 0, render_total = 0; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    int measured = 0, min_villagers = 100000, min_enemies = 100000, min_wild = 100000;
    int min_livestock = 100000, max_enemies = 0;
    RenderTexture2D recovery_target = {0}; /* recovery 목표(recovery_target): 모든 필드를 0으로 초기화함 */
    int recovery_frames = 0;
    if (argc > 1 && (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h"))) {
        help(); /* help 함수를 호출함 */
        return 0;
    }
    if (!options(argc, argv, &o)) { /* !options(argc, argv, &o) 조건에 따라 분기함 */
        help();
        return 2; /* 2 반환 */
    }
    if (!game_executable_directory(exe, sizeof(exe), argv[0]) ||
        !game_join_path(data, sizeof(data), exe, "data") || /* if의 조건식에 !game_join_path(data, sizeof(data), exe, "data") || 항목을 결합함 */
        !game_join_path(assets, sizeof(assets), exe, "assets"))
        return 1;
    a = (GameApp *)calloc(1, sizeof(*a)); /* 게임 앱(a): 0으로 채워 할당한 메모리 포인터 저장 */
    if (!a)
        return 1;
    a->automated = o.render_audit || o.smoke || o.screenshot || o.frames || o.probe || o.review_benchmark; /* a의 automated: o.render_audit || o.smoke || o.screenshot || o.frames || o.probe || o.rev… 저장 */
    a->stress = o.stress;
    a->review = o.review;
    a->debug_dragon_visuals=o.debug_dragon_visuals; /* a의 디버그 드래곤 visuals(debug_dragon_visuals): o의 디버그 드래곤 visuals(debug_dragon_visuals) 저장 */
    a->build_type = -1;
    a->category = CORE_CAT_AGRICULTURE;
    a->difficulty = o.difficulty; /* a의 난이도(difficulty): o의 난이도(difficulty) 저장 */
    strcpy(a->castle_name, u8"바람언덕");
    if (a->automated || o.stress)
        (void)snprintf(a->seed_text, sizeof(a->seed_text), "%d", o.seed); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    if (!game_user_directory(a->user_dir, sizeof(a->user_dir))) {
        free(a);
        return 1; /* 1 반환 */
    }
    if (o.save_dir) {
        if (strlen(o.save_dir) >= sizeof(a->save_dir)) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
            free(a);
            return 2; /* 2 반환 */
        }
        strcpy(a->save_dir, o.save_dir);
        if (o.test_tools_checks) { /* o.test_tools_checks 조건에 따라 분기함 */
            char directory[GAME_PATH_BYTES];
            if (!game_join_path(directory, sizeof(directory), a->save_dir, "tools-check")) {
                free(a); /* 게임 앱(a)의 동적 메모리를 해제함 */
                return 2;
            }
            strcpy(a->save_dir, directory); /* 널 문자를 포함해 문자열을 복사함 */
        }
    } else if (!game_join_path(a->save_dir, sizeof(a->save_dir), a->automated ? exe : a->user_dir, /* 앞 조건이 아니면 버퍼·자료 크기를 sizeof 기준과 비교함 */
                               o.review              ? "lighting_review_saves"
                               : o.test_tools_checks ? "test_tools_check_saves"
                               : o.gpu_transitions   ? "gpu_transition_saves" /* : o.gpu_transitions ? "gpu_transition_saves" 식의 인자·연산을 이어 구성함 */
                               : a->automated        ? "saves_automated"
                                                     : "saves")) {
        free(a); /* 게임 앱(a)의 동적 메모리를 해제함 */
        return 1;
    }
    if (!game_join_path(a->settings_path, sizeof(a->settings_path), a->user_dir, "settings.cfg")) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        free(a);
        return 1; /* 1 반환 */
    }
    status = game_session_init(&a->session, o.data ? o.data : data);
    a->session.ruleset = CORE_RULES_EXPANSION; /* a->session.ruleset: 코어 규칙 확장규칙(CORE_RULES_EXPANSION) 저장 */
    if (status != CORE_OK) {
        fprintf(stderr, "C core initialization failed: %d\n", status);
        free(a); /* 게임 앱(a)의 동적 메모리를 해제함 */
        return 1;
    }
    a->session.on_event = event; /* a->session.on_event: 사건(event) 저장 */
    a->session.event_context = a;
    game_settings_default(&a->settings);
    if (o.smoke) { /* o.smoke 조건에 따라 분기함 */
        status = smoke(a, &o);
        game_session_free(&a->session);
        free(a); /* 게임 앱(a)의 동적 메모리를 해제함 */
        return status;
    }
    if (!a->automated) /* a의 automated 값이 비어 있는지 확인함 */
        (void)game_settings_load(&a->settings, a->settings_path);
    if (o.graphics >= 0) {
        game_settings_graphics_preset(&a->settings, o.graphics); /* game_settings_graphics_preset 함수를 호출함 */
    }
    if ((o.test_tools_checks || o.review) && o.graphics < 0)
        game_settings_graphics_preset(&a->settings, 3); /* game_settings_graphics_preset 함수를 호출함 */
    SetTraceLogLevel(LOG_WARNING);
    int unlocked = o.probe || o.review_benchmark;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (unlocked ? 0 : FLAG_VSYNC_HINT)); /* SetConfigFlags 함수를 호출함 */
    InitWindow(o.width, o.height, u8"마법성채 키우기 — C");
    SetWindowMinSize(800, 576);
    SetExitKey(KEY_NULL); /* SetExitKey 함수를 호출함 */
    SetTargetFPS(unlocked ? 0 : 60);
    /* 실제 게임 조명 검수 장면의 반복 가능한 성능 기록: 준비 120프레임 뒤 CPU 프레임·GPU 단계 시간. */
    double *bench_frames = o.review_benchmark ? calloc((size_t)o.review_benchmark, sizeof(double)) : NULL;
    double *bench_gpu = o.review_benchmark ? calloc((size_t)o.review_benchmark, sizeof(double)) : NULL;
    double bench_submit = 0, bench_render = 0, bench_world = 0; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    int bench_count = 0, bench_gpu_count = 0;
    unsigned long long bench_timed = 0;
    if (o.review_benchmark && (!bench_frames || !bench_gpu)) { /* o.review_benchmark && (!bench_frames || !bench_gpu) 조건에 따라 분기함 */
        free(bench_frames);
        free(bench_gpu);
        bench_frames = bench_gpu = NULL; /* bench_frames: bench_gpu = NULL 저장 */
        o.review_benchmark = 0;
        status = 1; /* 처리상태(status): 1 저장 */
    }
    int window_ready = IsWindowReady();
    int assets_ready = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        window_ready && game_assets_load(&a->assets, o.assets ? o.assets : assets, !o.no_audio);
    int graphics_ready = assets_ready && game_gpu_initialize(a, o.assets ? o.assets : assets);
    if (!graphics_ready && window_ready && assets_ready) { /* !graphics_ready && window_ready && assets_ready 조건에 따라 분기함 */
        game_gpu_shutdown();
        a->settings.gfx_enhanced=0;
        graphics_ready=1; /* graphics_ready: 1 저장 */
        fprintf(stderr,u8"GPU 초기화 오류: 기본 밤·날씨가 있는 클래식 표시로 계속합니다.\n");
    }
    if (!graphics_ready) { /* graphics_ready 중 0 또는 널인 값이 있는지 확인함 */
        if (!window_ready)
            fprintf(stderr, u8"게임 창을 열지 못했습니다. OpenGL 4.3 이상 그래픽 드라이버를 확인하세요.\n");
        else if (!assets_ready) /* 앞 조건이 아니면 에셋목록 ready(assets_ready) 중 0 또는 널인 값이 있는지 확인함 */
            fprintf(stderr, u8"게임 리소스를 읽지 못했습니다. --assets로 assets 폴더를 지정하세요.\n");
        else
            fprintf( /* 지정 스트림에 서식 문자열을 기록함 */
                stderr,
                u8"GPU 풍경을 초기화하지 못했습니다. OpenGL 4.3 이상 드라이버와 조명 자료를 확인하세요.\n");
        game_gpu_shutdown(); /* game_gpu_shutdown 함수를 호출함 */
        game_assets_free(&a->assets);
        if (IsWindowReady())
            CloseWindow(); /* CloseWindow 함수를 호출함 */
        game_session_free(&a->session);
        free(a);
        return 1; /* 1 반환 */
    }
    if (a->settings.fullscreen)
        ToggleFullscreen(); /* ToggleFullscreen 함수를 호출함 */
    if (a->assets.audio_ready)
        SetMasterVolume(a->settings.master_volume);
    a->camera = (Camera2D){{o.width * 0.5f - 160, o.height * 0.5f}, {48 * 16, 48 * 16}, 0, 3}; /* a의 카메라(camera): (Camera2D){{o.width * 0.5f - 160, o.height * 0.5f}, {48 * 16, 48 * 16}, 0… 저장 */
    a->panel = PANEL_TITLE;
    game_main_menu_update(a, 0);
    if (o.stress || (o.frames && !o.screenshot && !o.gpu_transitions && !o.test_tools_checks)) { /* o.stress || (o.frames && !o.screenshot && !o.gpu_transitions && !o.test_tools_checks) 조건에 따라 분기함 */
        (void)game_app_start(a);
        if (o.stress) {
            (void)core_debug_stress(a->session.world, 150, 40); /* 디버그 stress 처리에 core_debug_stress 함수를 이용함 */
            if (o.wildlife == 420)
                (void)core_expansion_debug_wildlife(a->session.world, 420);
            (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
            a->camera.zoom = o.zoom ? (float)o.zoom : 2;
            for (int i = 0; i < a->session.enemy_count; i++) {
                int x = a->session.summary.keep_x - 14 + (i % 20), /* 가로좌표(x): 초기값으로 a->session.summary.keep_x - 14 + (i % 20) 이용 */
                    y = a->session.summary.keep_y - 12 + (i / 20) * 2;
                while (x < a->session.summary.map_width - 1 &&
                       !a->session.cost[y * a->session.summary.map_width + x]) /* while의 조건식에 !a->session.cost[y * a->session.summary.map_width + x]) 항목을 결합함 */
                    x++;
                a->session.enemies[i].actor.position = (GamePoint){x + .5f, y + .5f}; /* a->session.enemies[i].actor.position: (GamePoint){x + .5f, y + .5f} 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (o.review) {
        if (!game_review_start(a, o.seed, o.crowd)) {
            fprintf(stderr, u8"조명 검수 장면을 만들지 못했습니다.\n"); /* 지정 스트림에 서식 문자열을 기록함 */
            status = 1;
            a->quit = 1; /* a의 quit: 1 저장 */
        }
        a->in_game = 1;
        a->panel = PANEL_NONE; /* a의 패널(panel): 패널 none(PANEL_NONE) 저장 */
        game_gpu_review_set(o.review_phase, o.review_view, (float)o.review_azimuth,
                            (float)o.review_elevation);
        if (o.review_phase == 4) /* o.review_phase == 4 조건에 따라 분기함 */
            game_gpu_review_clock(o.review_day, (float)o.review_minute);
        game_review_set_clean(o.review_clean);
        if (o.review_weather) { /* o.review_weather 조건에 따라 분기함 */
            a->session.world->nature.weather = o.review_weather;
            (void)game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
        }
        if (o.review_zoom)
            a->camera.zoom = (float)o.review_zoom; /* a->camera.zoom: (float)o.review_zoom 저장 */
        if (o.screenshot)
            SetMousePosition(GetScreenWidth() - 3, GetScreenHeight() - 3);
    } else if (o.screenshot) /* 앞 조건이 아니면 o.screenshot 조건에 따라 분기함 */
        screenshot_screen(a, &o);
    if(controls_check_failed){status=1;a->quit=1;} /* 자동 클릭 검사의 실패를 종료 코드로 전달함 */
    if(o.render_audit) { (void)game_app_start(a); if(!game_render_audit_start(a,o.render_audit)){game_app_notice(a,u8"세계 표시 검사 시작 실패");status=1;} }
    if (o.gpu_transitions) /* o.gpu_transitions 조건에 따라 분기함 */
        recovery_target = LoadRenderTexture(16, 16);
    int prior_clock_running=0;
    unsigned prior_epoch=a->simulation_epoch; /* prior_epoch: 초기값으로 a의 시뮬레이션 epoch(simulation_epoch) 이용 */
    while (!a->quit) {
        unsigned frame_epoch=a->simulation_epoch;
        double frame_started = GetTime(), sim_ms = 0, render_started = 0, render_ms = 0; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
        float elapsed = o.probe ? 1.0f / 60 : GetFrameTime();
        float delta = fminf(elapsed, 0.1f);
        int i; /* i 저장 공간을 선언함 */
        unsigned long shots = a->session.shots;
        if (WindowShouldClose()) {
            if (!a->automated && !a->review) /* !a->automated && !a->review 조건에 따라 분기함 */
                (void)game_app_save(a, 0);
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        frame++;
        if (o.gpu_transitions && (frame - 1) % 3 == 0 && !gpu_transition(a, ((frame - 1) / 3) % 8)) { /* o.gpu_transitions && (frame - 1) % 3 == 0 && !gpu_transition(a, ((frame - 1) / 3) % 8) 조건에 따라 분기함 */
            status = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        if (o.test_tools_checks && (frame - 1) % 3 == 0 && !test_tools_transition(a, ((frame - 1) / 3) % 8)) {
            fprintf(stderr, u8"창작 도구 반복 검사 실패: %d단계\n", ((frame - 1) / 3) % 8); /* 지정 스트림에 서식 문자열을 기록함 */
            status = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        a->camera.offset = (Vector2){(GetScreenWidth() - 350) * 0.5f, GetScreenHeight() * 0.5f};
        for (i = 0; i < a->notice_count; i++) /* i = 0부터 i < a->notice_count 동안 반복함 */
            a->notices[i].age += delta;
        if (a->test_tools.active && IsKeyPressed(KEY_F10) &&
            (a->panel == PANEL_NONE || a->panel == PANEL_TEST_TOOLS)) { /* if의 조건식에 (a->panel == PANEL_NONE || a->panel == PANEL_TEST_TOOLS)) { 항목을 결합함 */
            if (a->panel == PANEL_TEST_TOOLS)
                game_app_close(a);
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                game_test_tools_open(a);
        } else if (a->panel != PANEL_NONE && a->panel != PANEL_TITLE && IsKeyPressed(KEY_ESCAPE)) {
            if (a->panel == PANEL_BATTLE) game_battle_dismiss(a); /* a->panel == PANEL_BATTLE 조건에 따라 분기함 */
            else game_app_close(a);
        }
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            game_world_input(a, delta);
        if (o.autoplay && a->in_game && a->session.summary.day != last_bot_day) {
            last_bot_day = a->session.summary.day; /* 마지막값 bot 일(last_bot_day): a->session.summary.day 저장 */
            (void)sim_bot_daily(a->session.world, "reasonable");
        }
        if (o.autoplay && a->in_game && a->session.summary.minute_of_day >= 720 && /* o.autoplay && a->in_game && a->session.summary.minute_of_day >= 720 && 조건에 따라 분기함 */
            last_trade_day != a->session.summary.day) {
            last_trade_day = a->session.summary.day;
            sim_expansion_bot_trade(a->session.world); /* sim 확장규칙 bot 거래 처리에 sim_expansion_bot_trade 함수를 이용함 */
        }
        if (o.autoplay && a->in_game && a->session.summary.rank_ready) {
            int32_t why = 0; /* why: 초기값으로 0 이용 */
            (void)core_rank_up(a->session.world, &why);
        }
        if (a->review) /* a->review 조건에 따라 분기함 */
            game_review_update(a);
        /* 기능별 매 프레임 연결점: 입력 뒤, 시간 진행 전 */
        if (a->in_game)
            game_tutorial_update(a, delta);
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            game_main_menu_update(a, delta);
        game_battle_sync(a);
        game_loot_update(a, delta); /* 전리품 처리를 갱신함 (game_loot_update) */
        game_battle_update_visual(a, delta);
        if (a->in_game && a->panel == PANEL_NONE && a->speed > 0 &&
            a->session.summary.outcome != CORE_OUTCOME_LOST) { /* if의 조건식에 a->session.summary.outcome != CORE_OUTCOME_LOST) { 항목을 결합함 */
            /* 정지·월드 로딩 프레임은 다음 재생 프레임에 시간을 넘기지 않습니다. */
            float clock_elapsed=prior_clock_running && prior_epoch==a->simulation_epoch?elapsed:0;
            float minutes = game_real_clock_minutes(&a->real_clock, clock_elapsed, a->speed,
                                                     a->test_tools.active ? a->test_tools.multiplier : 1); /* float minutes의 초기값·계산식을 이어 구성함 */
            a->simulation_debt+=minutes;
            float batch=(float)fmin(a->simulation_debt,120.0);
            a->simulation_debt-=batch; /* a의 시뮬레이션 debt(simulation_debt): batch 뺌 */
            double sim_started = GetTime();
            status = game_session_step(&a->session, batch);
            sim_ms = (GetTime() - sim_started) * 1000; /* sim_ms: (GetTime() - sim_started) * 1000 저장 */
            if (status != CORE_OK && status != CORE_ERR_REJECTED) {
                game_app_result(a, status, 0, 0);
                a->speed = 0; /* a의 속도(speed): 0 저장 */
            }
            if (!a->automated && !a->stress && !a->review && a->session.summary.day != a->autosave_day) {
                a->autosave_day = a->session.summary.day; /* a의 autosave 일(autosave_day): a->session.summary.day 저장 */
                (void)game_app_save(a, 0);
            }
            if (a->autosave_pending && !a->review && !a->session.summary.raid_id) /* a->autosave_pending && !a->review && !a->session.summary.raid_id 조건에 따라 분기함 */
                (void)game_app_save(a, 0);
        }
        if (a->session.shots != shots) /* a->session.shots != shots 조건에 따라 분기함 */
            game_sound(&a->assets, SND_ARROW, a->settings.sfx_volume * 0.25f);
        if (a->in_game && a->session.summary.outcome && a->session.summary.outcome != a->shown_outcome &&
            !a->automated) { /* if의 조건식에 !a->automated) { 항목을 결합함 */
            a->shown_outcome = a->session.summary.outcome;
            game_app_open(a, PANEL_OUTCOME); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
        }
        if (o.gpu_transitions) {
            /* 입력이 살아 있는데 화면만 멎는 상태를 고의로 만들고 실제 창의 화소로 복구를 확인합니다. */
            if (frame % 3 == 0)
                ui_clip_begin(0, 0, 0, 0);
            else if (frame % 3 == 1) /* 앞 조건이 아니면 frame % 3 == 1 조건에 따라 분기함 */
                BeginTextureMode(recovery_target);
            else {
                rlViewport(0, 0, 1, 1); /* rlViewport 함수를 호출함 */
                rlColorMask(false, false, false, false); /* rlColorMask 함수를 호출함 */
            }
        }
        ui_begin(&a->ui, &a->assets, a->settings.ui_scale == 2 ? 24.0f : 20.0f, a->settings.sfx_volume); /* 시작 처리에 ui_begin 함수를 이용함 */
        if(o.render_audit)game_render_audit_prepare(a);
        render_started = GetTime();
        game_render_frame_begin(); /* 프레임 시작 처리를 그림 (game_render_frame_begin) */
        ClearBackground(UI_BG);
        if (o.screenshot && !strcmp(o.screen, "villagers"))
            game_render_villager_preview(a); /* 주민 미리보기 처리를 그림 (game_render_villager_preview) */
        else if (o.screenshot && !strcmp(o.screen, "uniforms"))
            game_render_uniform_preview(a);
        else if (o.screenshot && !strcmp(o.screen, "farms")) /* 앞 조건이 아니면 o.screenshot && !strcmp(o.screen, "farms") 조건에 따라 분기함 */
            game_render_farm_preview(a);
        else if (o.screenshot && !strcmp(o.screen, "effects"))
            game_render_effect_preview(a); /* 효과 미리보기 처리를 그림 (game_render_effect_preview) */
        else if (o.screenshot && !strcmp(o.screen, "rotations"))
            game_render_rotation_preview(a);
        else if (o.screenshot && !strcmp(o.screen, "connections")) /* 앞 조건이 아니면 o.screenshot && !strcmp(o.screen, "connections") 조건에 따라 분기함 */
            game_render_connection_preview(a);
        else if (o.screenshot && !strcmp(o.screen, "wildlife"))
            game_render_wildlife_preview(a); /* wildlife 미리보기 처리를 그림 (game_render_wildlife_preview) */
        else if (o.screenshot && !strcmp(o.screen, "work"))
            game_render_work_preview(a);
        else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            game_render_world(a);
            if (!o.render_audit && (!a->review || game_review_interface_visible()))
                game_render_interface(a); /* interface 처리를 그림 (game_render_interface) */
            if (a->review)
                game_review_draw_help(a); /* 검토 그리기 help 처리에 game_review_draw_help 함수를 이용함 */
        }
        if (o.gpu_transitions) {
            Color marker = {(unsigned char)(32 + frame % 180), 193, 71, 255}; /* 색상(marker): 배열·구조체 초기 항목을 지정함 */
            DrawRectangle(2, 2, 5, 5, marker);
            rlDrawRenderBatchActive();
            /* 고배율 Windows의 논리 창에 DPI를 한 번 더 곱하면 버퍼 밖을 읽습니다. */
            Image screen = {rlReadScreenPixels(GetRenderWidth(), GetRenderHeight()),
                            GetRenderWidth(), GetRenderHeight(), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            Color pixel = screen.data ? GetImageColor(screen, 3, 3) : BLANK; /* 색상(pixel): 초기값으로 screen.data ? GetImageColor(screen, 3, 3) : BLANK 이용 */
            if (pixel.r != marker.r && screen.data)
                ExportImage(screen, "frame-recovery-failed.png");
            if (screen.data) /* screen.data 조건에 따라 분기함 */
                UnloadImage(screen);
            if (pixel.r != marker.r || pixel.g != marker.g || pixel.b != marker.b) {
                fprintf(stderr, u8"화면 갱신 복구 실패: %d프레임 (%u,%u,%u)\n", frame, /* 지정 스트림에 서식 문자열을 기록함 */
                        pixel.r, pixel.g, pixel.b);
                status = 1;
                a->quit = 1; /* a의 quit: 1 저장 */
            } else
                recovery_frames++; /* recovery_frames를 1 증가시킴 */
        }
        EndDrawing();
        if(o.render_audit) {int done=game_render_audit_finish_frame(a);if(done){status=done<0;break;}} /* o.render_audit 조건에 따라 분기함 */
        if (game_gpu_failed()) {
            a->settings.gfx_enhanced = 0;
            game_gpu_shutdown(); /* game_gpu_shutdown 함수를 호출함 */
            game_app_notice(a, u8"그래픽 장치 오류: 기본 밤·날씨를 유지하는 클래식 표시로 전환했습니다.");
        }
        render_ms = (GetTime() - render_started) * 1000; /* 렌더링 ms(render_ms): (GetTime() - render_started) * 1000 저장 */
        /* 일시정지 중의 명령도 다음 프레임 전에 스냅숏에 반영합니다. */
        if (game_session_refresh(&a->session) != CORE_OK) {
            status = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        game_session_events(&a->session);
        if (o.probe && frame > 120 && measured < 600) { /* o.probe && frame > 120 && measured < 600 조건에 따라 분기함 */
            double ms = (GetTime() - frame_started) * 1000;
            samples[measured++] = ms;
            frame_total += ms; /* 프레임 전체(frame_total): ms 더함 */
            sim_total += sim_ms;
            render_total += render_ms;
            if (ms > frame_max) /* ms > frame_max 조건에 따라 분기함 */
                frame_max = ms;
            if (a->session.villager_count < min_villagers)
                min_villagers = a->session.villager_count; /* 최솟값 주민목록(min_villagers): a->session.villager_count 저장 */
            int active_enemies = 0;
            for (int n = 0; n < a->session.enemy_count; n++)
                active_enemies += a->session.enemies[n].hp > 0; /* 활성여부 적목록(active_enemies): a->session.enemies[n].hp > 0 더함 */
            if (active_enemies < min_enemies)
                min_enemies = active_enemies;
            if (active_enemies > max_enemies) /* active_enemies > max_enemies 조건에 따라 분기함 */
                max_enemies = active_enemies;
            if (a->session.summary.wild_count < min_wild)
                min_wild = a->session.summary.wild_count; /* 최솟값 wild(min_wild): a->session.summary.wild_count 저장 */
            int livestock = a->session.summary.animal_count - a->session.summary.wild_count;
            if (livestock < min_livestock)
                min_livestock = livestock; /* 최솟값 가축(min_livestock): 가축(livestock) 저장 */
        }
        if (o.review_benchmark && frame > 120) {
            GameGpuSample g = game_gpu_sample(); /* g: 초기값으로 game_gpu_sample 반환값 이용 */
            bench_frames[bench_count++] = (GetTime() - frame_started) * 1000;
            bench_submit += g.submit_ms;
            bench_render += g.render_ms; /* bench 렌더링(bench_render): g의 렌더링 ms(render_ms) 더함 */
            bench_world += render_ms;
            if (g.timed_frame != bench_timed && g.gpu_ms > 0) {
                bench_timed = g.timed_frame; /* bench_timed: g의 timed 프레임(timed_frame) 저장 */
                bench_gpu[bench_gpu_count++] = g.gpu_ms;
            }
            if (bench_count >= o.review_benchmark) /* bench_count >= o.review_benchmark 조건에 따라 분기함 */
                break;
        }
        if (o.screenshot && frame == ((o.review || !strcmp(o.screen,"placement_materials")) && o.frames ? o.frames : 4)) { /* o.screenshot && frame == ((o.review || !strcmp(o.screen,"placement_materials")) && o.frames ? o… 조건에 따라 분기함 */
            status = game_screenshot(o.screenshot) ? 0 : 1;
            if(!strcmp(o.screen,"placement_materials"))for(int n=0;n<a->session.building_count;n++) {
                const CoreBuildingView *b=&a->session.buildings[n];int phase=game_building_rotor_frame(b,a->battle.anim_clock); /* 건물 조회값(b): 초기값으로 &a->session.buildings[n];int phase=game_building_rotor_frame(b,a->battle.… 이용 */
                if(phase>=0)printf("ROTOR: type=%d time=%.3f phase=%d workers=%d operating=%d\n",b->type,a->battle.anim_clock,phase,b->workers,b->operating);
            }
            printf("WORK SPRITES: drawn=%d graphics=%s\n", a->work_effect_count, /* 콘솔에 서식 문자열을 출력함 */
                   a->settings.gfx_enhanced ? "enhanced" : "classic");
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        if ((o.gpu_transitions || o.test_tools_checks) && frame % 24 == 0 &&
            game_gpu_transition_checkpoint(frame == 24)) { /* GPU 전환 checkpoint 처리에 game_gpu_transition_checkpoint 함수를 이용함 */
            status = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        prior_clock_running=a->in_game && a->panel==PANEL_NONE && a->speed>0 && /* prior 시계 running(prior_clock_running): a->in_game && a->panel==PANEL_NONE && a->speed>0 && 저장 */
                            a->session.summary.outcome!=CORE_OUTCOME_LOST && frame_epoch==a->simulation_epoch;
        prior_epoch=a->simulation_epoch;
        if (o.frames && frame >= o.frames) /* o.frames && frame >= o.frames 조건에 따라 분기함 */
            break;
    }
    if (bench_frames) { /* bench_frames 조건에 따라 분기함 */
        GameGpuSample g = game_gpu_sample();
        qsort(bench_frames, (size_t)bench_count, sizeof(double), compare_double);
        qsort(bench_gpu, (size_t)bench_gpu_count, sizeof(double), compare_double); /* 비교 함수가 정한 순서로 배열을 정렬함 */
        double sum = 0, gpu_sum = 0;
        for (int n = 0; n < bench_count; n++)
            sum += bench_frames[n]; /* 합계(sum): bench_frames[n] 더함 */
        for (int n = 0; n < bench_gpu_count; n++)
            gpu_sum += bench_gpu[n];
        GameReviewStatus st = game_gpu_review_status(); /* st: 초기값으로 game_gpu_review_status 반환값 이용 */
        printf("REVIEW BENCHMARK: {\"renderer\":\"%s\",\"software\":%d,\"width\":%d,\"height\":%d,"
               "\"phase\":%d,\"frames\":%d,\"frame_avg_ms\":%.3f,\"frame_p95_ms\":%.3f,"
               "\"frame_p99_ms\":%.3f,\"gpu_samples\":%d,\"gpu_avg_ms\":%.3f,\"gpu_p95_ms\":%.3f," /* amounts의 순서에 맞춰 "\"frame_p99_ms\":%.3f,\"gpu_samples\":%d,\"gpu_avg_ms\":%.3f,\"gpu_p95_ms\":%.3f," 초기 데이터를 배치함 */
               "\"lights\":%d,\"carried\":%d,\"casters\":%d,\"villagers\":%d,\"texture_bytes\":%zu,"
               "\"buffer_bytes\":%zu,\"sprites\":%d,\"cpu_submit_ms\":%.3f,\"cpu_gpu_record_ms\":%.3f,"
               "\"cpu_draw_ms\":%.3f}\n", /* amounts의 순서에 맞춰 "\"cpu_draw_ms\":%.3f}\n" 초기 데이터를 배치함 */
               g.renderer, g.software, GetScreenWidth(), GetScreenHeight(), o.review_phase, bench_count,
               bench_count ? sum / bench_count : 0,
               bench_count ? bench_frames[(bench_count - 1) * 95 / 100] : 0, /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
               bench_count ? bench_frames[(bench_count - 1) * 99 / 100] : 0, bench_gpu_count,
               bench_gpu_count ? gpu_sum / bench_gpu_count : 0,
               bench_gpu_count ? bench_gpu[(bench_gpu_count - 1) * 95 / 100] : 0, st.lights, st.carried, /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
               st.casters, a->session.villager_count, g.texture_bytes, g.buffer_bytes, g.sprites,
               bench_count ? bench_submit / bench_count : 0, bench_count ? bench_render / bench_count : 0,
               bench_count ? bench_world / bench_count : 0); /* bench_count ? bench_world / bench_count : 0) 식의 인자·연산을 이어 구성함 */
        if (bench_count < o.review_benchmark || bench_gpu_count == 0)
            status = 1;
        free(bench_frames); /* bench_frames의 동적 메모리를 해제함 */
        free(bench_gpu);
    }
    if (o.probe) { /* o.probe 조건에 따라 분기함 */
        qsort(samples, (size_t)measured, sizeof(double), compare_double);
        double avg = measured ? frame_total / measured : 0,
               p95 = measured ? samples[(measured - 1) * 95 / 100] : 0, /* p95: measured ? samples[(measured - 1) * 95 / 100] : 0 저장 */
               p99 = measured ? samples[(measured - 1) * 99 / 100] : 0;
        int conditions = measured == 600 && min_villagers >= 150 && min_enemies >= 40 &&
                         min_wild >= o.wildlife && min_livestock >= 60; /* int conditions의 초기값·계산식을 이어 구성함 */
        int passed = conditions && (o.wildlife == 420 || (avg <= 16.67 && p95 <= 20 && p99 <= 33.3));
        (void)game_gpu_validate();
        GameGpuSample g = game_gpu_sample(); /* g: 초기값으로 game_gpu_sample 반환값 이용 */
        printf("STRESS GPU: renderer=%s gpu_ms=%.3f sprites=%d casters=%d lights=%d cpu_submit_ms=%.3f "
               "cpu_gpu_record_ms=%.3f cpu_clouds_ms=%.3f\n",
               g.renderer, g.gpu_ms, g.sprites, g.casters, g.lights, g.submit_ms, g.render_ms, g.clouds_ms); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        printf("STRESS: warmup=120 frames=%d avg_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f sim_ms=%.3f "
               "render_ms=%.3f min_villagers=%d min_enemies=%d min_wild=%d min_livestock=%d max_enemies=%d "
               "mode=%s " /* "mode: %s " 저장 */
               "conditions=%d passed=%d\n",
               measured, avg, p95, p99, frame_max, measured ? sim_total / measured : 0,
               measured ? render_total / measured : 0, min_villagers, min_enemies, min_wild, min_livestock, /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
               max_enemies, o.wildlife == 420 ? "debug420" : "normal360", conditions, passed);
        if (!passed)
            status = 1; /* 처리상태(status): 1 저장 */
    }
    if (!a->automated) {
        (void)game_make_dirs(a->user_dir); /* 저장·출력 경로에 필요한 폴더를 생성함 */
        (void)game_settings_save(&a->settings, a->settings_path);
    }
    if (o.gpu_transitions || o.test_tools_checks) /* o.gpu_transitions || o.test_tools_checks 조건에 따라 분기함 */
        status |= game_gpu_validate();
    if (recovery_target.id) {
        UnloadRenderTexture(recovery_target); /* UnloadRenderTexture 함수를 호출함 */
        printf("FRAME RECOVERY: checked=%d frames=%d errors=%d\n", recovery_frames, frame,
               recovery_frames != frame); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    game_render_free(a);
    if (o.gpu_transitions || o.test_tools_checks) { /* o.gpu_transitions || o.test_tools_checks 조건에 따라 분기함 */
        unsigned int remaining = game_gpu_live_resources();
        printf("GPU TRANSITIONS: cycles=%d frames=%d remaining=%u errors=%d\n",
               o.gpu_transitions + o.test_tools_checks, frame, remaining, status != 0); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
        if (remaining)
            status = 1; /* 처리상태(status): 1 저장 */
    }
    game_battle_reset(a);
    game_assets_free(&a->assets); /* 불러온 텍스처와 음원을 해제함 */
    CloseWindow();
    game_session_free(&a->session);
    free(a); /* 게임 앱(a)의 동적 메모리를 해제함 */
    return status < 0 ? 1 : status;
}

int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args;
    int result;
    if (!game_arguments(&args, argc, argv)) /* !game_arguments(&args, argc, argv) 조건에 따라 분기함 */
        return 1;
    result = run(args.count, args.values);
    game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
    return result;
}
