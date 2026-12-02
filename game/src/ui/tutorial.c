/* tutorial.c — 튜토리얼 안내의 화면 (설명은 tutorial.h)
 *
 * 코어가 정한 지금 단계(core_guide_view)를 받아 왼쪽 아래 안내 창을 그리고, 할 일이 있는 단추·건설 카드·지도
 * 칸을 깜빡이는 테두리로 강조합니다. 정보 단계를 읽는 동안에는 시간을 멈추고, 행동 단계로 넘어가면 원래
 * 배속으로 돌려 놓습니다. 화면 이동 단계는 플레이어가 화면을 움직이면 코어에 "다음"을 요청합니다.
 */
#include "app.h"
#include "render/gpu_bridge.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h>

#define TUTORIAL_CASTLE_NAME u8"튜토리얼 영지" /* 튜토리얼 castle 이름(TUTORIAL_CASTLE_NAME) 상수를 u8"튜토리얼 영지"로 정의함 */
#define TUTORIAL_SEED "42"            /* tests/test_guide.c 가 이 지도로 끝까지 진행해 봅니다 */
#define TUTORIAL_ADVISOR_PORTRAIT 8   /* 은발의 늙은 조언자 (ui/portraits.png 의 8번 얼굴) */
#define TUTORIAL_BUILD_BAR_HEIGHT 248 /* ui/panels.c 의 건설 막대 높이 */
#define TUTORIAL_INSPECTOR_WIDTH 350

static Rectangle rect(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; } /* rect: (Rectangle){x, y, w, h} 반환 */

int game_tutorial_start(GameApp *a) { /* 튜토리얼 처리를 시작함 */
    char name[sizeof(a->castle_name)], seed[sizeof(a->seed_text)];
    int difficulty = a->difficulty, started;
    /* 새 게임 창에 적어 둔 값은 튜토리얼이 끝난 뒤에도 그대로 남도록 잠깐만 바꿉니다. */
    memcpy(name, a->castle_name, sizeof(name));
    memcpy(seed, a->seed_text, sizeof(seed));
    (void)snprintf(a->castle_name, sizeof(a->castle_name), "%s", TUTORIAL_CASTLE_NAME); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    (void)snprintf(a->seed_text, sizeof(a->seed_text), "%s", TUTORIAL_SEED);
    a->difficulty = CORE_DIFF_PEACEFUL;
    started = game_app_start(a); /* started: game_app_start 반환값 저장 */
    memcpy(a->castle_name, name, sizeof(name));
    memcpy(a->seed_text, seed, sizeof(seed));
    a->difficulty = difficulty; /* a의 난이도(difficulty): 난이도(difficulty) 저장 */
    memset(&a->tutorial, 0, sizeof(a->tutorial));
    a->tutorial.last_step = -1;
    if (!started) /* started 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    if (core_guide_start(a->session.world) != CORE_OK) {
        game_app_notice(a, u8"튜토리얼 안내를 시작하지 못했습니다. 일반 게임으로 계속합니다."); /* 화면에 표시할 알림 문구를 등록함 */
        return 1;
    }
    return 1; /* 1 반환 */
}

void game_tutorial_anchor(GameApp *a, int anchor, Rectangle area) { /* 튜토리얼 anchor 관련 처리를 수행함 */
    if (anchor < 0 || anchor >= GAME_ANCHOR_COUNT) /* anchor < 0 || anchor >= GAME_ANCHOR_COUNT 조건에 따라 분기함 */
        return;
    a->tutorial.anchors[anchor] = area;
    a->tutorial.anchor_set[anchor] = 1; /* a->tutorial.anchor_set[anchor]: 1 저장 */
}

int game_tutorial_covers(const GameApp *a, Vector2 point) { /* 튜토리얼 covers 관련 처리를 수행함 */
    return a->tutorial.active && a->tutorial.panel.width > 0 && /* a->tutorial.active && a->tutorial.panel.width > 0 && 반환 */
           CheckCollisionPointRec(point, a->tutorial.panel);
}

/* 정보 단계를 읽는 동안 시간을 멈추고, 행동 단계로 넘어가면 돌려 놓습니다 */
static void apply_pause(GameApp *a, const CoreGuideView *v) { /* pause 처리를 적용함 */
    GameTutorialState *t = &a->tutorial;
    if (v->active && !v->finished && v->pause) { /* v->active && !v->finished && v->pause 조건에 따라 분기함 */
        if (a->speed && !t->paused_by_guide) {
            t->resume_speed = a->speed;
            t->paused_by_guide = 1; /* t의 paused by 안내(paused_by_guide): 1 저장 */
        }
        a->speed = 0;
    } else if (t->paused_by_guide) { /* 앞 조건이 아니면 t->paused_by_guide 조건에 따라 분기함 */
        if (!a->speed)
            a->speed = t->resume_speed ? t->resume_speed : 1;
        t->paused_by_guide = 0; /* t의 paused by 안내(paused_by_guide): 0 저장 */
    }
}

void game_tutorial_update(GameApp *a, float delta) { /* 튜토리얼 처리를 갱신함 */
    GameTutorialState *t = &a->tutorial;
    CoreGuideView *v = &t->view;
    memset(t->anchor_set, 0, sizeof(t->anchor_set)); /* t의 anchor 설정(anchor_set) 메모리를 0으로 채움 */
    t->pulse += delta;
    if (!a->session.world || core_guide_view(a->session.world, v) != CORE_OK || !v->active) {
        if (t->active) /* t->active 조건에 따라 분기함 */
            apply_pause(a, v); /* 건너뛰었으면 멈춰 둔 시간을 돌려 놓음 */
        t->active = 0;
        t->panel = rect(0, 0, 0, 0);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!t->active) { /* 튜토리얼 게임을 시작했거나 튜토리얼 세이브를 불러옴 */
        t->active = 1;
        t->last_step = -1; /* t의 마지막값 단계(last_step): -1 저장 */
    }
    if (v->step != t->last_step) {
        if (t->last_step >= 0 && v->step > t->last_step) { /* t->last_step >= 0 && v->step > t->last_step 조건에 따라 분기함 */
            game_sound(&a->assets, SND_DONE, a->settings.sfx_volume * 0.6f);
            if (v->finished && !t->done_notice) {
                t->done_notice = 1; /* t의 완료여부 알림(done_notice): 1 저장 */
                game_app_notice(a, u8"튜토리얼을 마쳤습니다. 이제 자유롭게 영지를 키우세요."); /* 화면에 표시할 알림 문구를 등록함 */
            }
        }
        t->last_step = v->step; /* t의 마지막값 단계(last_step): v의 단계(step) 저장 */
        t->confirm_skip = 0;
        t->camera_start = a->camera.target;
        t->zoom_start = a->camera.zoom; /* t의 확대율 시작(zoom_start): a->camera.zoom 저장 */
    }
    apply_pause(a, v);
    /* 화면 이동 단계: 실제로 화면을 움직이거나 확대하면 넘어갑니다 */
    if (!v->finished && v->target == CORE_GUIDE_TARGET_UI && v->target_id == CORE_GUIDE_UI_MAP &&
        a->panel == PANEL_NONE) {
        float dx = a->camera.target.x - t->camera_start.x, dy = a->camera.target.y - t->camera_start.y; /* 가로차이(dx): 초기값으로 a->camera.target.x - t->camera_start.x, dy = a->camera.target.y - t->came… 이용 */
        if (dx * dx + dy * dy > 48.0f * 48.0f || fabsf(a->camera.zoom - t->zoom_start) > 0.4f)
            (void)core_guide_next(a->session.world); /* 현재 안내 단계의 조건을 확인하고 다음 단계로 진행함 */
    }
}

/* ---- 그리기 -------------------------------------------------------------- */

static float glow(const GameTutorialState *t) { return 0.55f + 0.45f * sinf(t->pulse * 5.0f); } /* glow: 0.55f + 0.45f * sinf(t->pulse * 5.0f) 반환 */

static void outline(const GameTutorialState *t, Rectangle r) { /* outline 함수의 처리 범위를 정의함 */
    Color gold = Fade(UI_GOLD, glow(t)); /* 색상(gold): 초기값으로 알파를 적용한 색상 이용 */
    DrawRectangleLinesEx(rect(r.x - 4, r.y - 4, r.width + 8, r.height + 8), 3, gold);
}

static int outline_anchor(const GameTutorialState *t, int anchor) { /* outline_anchor 함수의 처리 범위를 정의함 */
    if (anchor < 0 || anchor >= GAME_ANCHOR_COUNT || !t->anchor_set[anchor])
        return 0;
    outline(t, t->anchors[anchor]); /* outline 함수를 호출함 */
    return 1;
}

/* 지도 칸 (x, y)부터 w×h 칸을 화면에 표시합니다 (지도 영역 밖은 그리지 않음) */
static void map_mark(GameApp *a, int x, int y, int w, int h, Color color) { /* 지도 방문표식 관련 처리를 수행함 */
    const GameTutorialState *t = &a->tutorial;
    int width = GetScreenWidth() - TUTORIAL_INSPECTOR_WIDTH, height = GetScreenHeight(); /* 너비(width): 초기값으로 창 너비 이용 */
    Camera2D camera = game_gpu_screen_camera(a);
    Vector2 p = GetWorldToScreen2D((Vector2){x * GAME_TILE_SIZE, y * GAME_TILE_SIZE}, camera);
    float size = GAME_TILE_SIZE * camera.zoom; /* 크기(size): 초기값으로 GAME_TILE_SIZE * camera.zoom 이용 */
    Rectangle r = rect(p.x, p.y, w * size, h * size);
    ui_clip_begin(0, 132, width, height - 132 - TUTORIAL_BUILD_BAR_HEIGHT);
    DrawRectangleRec(r, Fade(color, 0.22f * glow(t))); /* 지정 사각형 영역을 채움 */
    DrawRectangleLinesEx(r, 2, Fade(color, glow(t)));
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
}

/* 지을 건물: 분류 탭 → 카드 → (도구를 들었으면) 지도 자리 순서로 강조 */
static void highlight_build(GameApp *a, int type) { /* highlight_build 함수의 처리 범위를 정의함 */
    const GameTutorialState *t = &a->tutorial;
    int category; /* 분류(category) 저장 공간을 선언함 */
    if (type < 0 || type >= CORE_BLD_COUNT)
        return;
    category = a->session.building_defs[type].category; /* 분류(category): a->session.building_defs[type].category 저장 */
    if (a->build_type == type)
        return;
    if (a->category != category) /* a->category != category 조건에 따라 분기함 */
        (void)outline_anchor(t, GAME_ANCHOR_TAB + category);
    else
        (void)outline_anchor(t, GAME_ANCHOR_CARD + type); /* outline_anchor 함수를 호출함 */
}

static void highlight_target(GameApp *a) { /* highlight 목표 관련 처리를 수행함 */
    const CoreGuideView *v = &a->tutorial.view; /* v: 초기값으로 &a->tutorial.view 이용 */
    switch (v->target) {
    case CORE_GUIDE_TARGET_UI:
        if (v->target_id != CORE_GUIDE_UI_MAP) /* v->target_id != CORE_GUIDE_UI_MAP 조건에 따라 분기함 */
            (void)outline_anchor(&a->tutorial, GAME_ANCHOR_UI + v->target_id);
        break;
    case CORE_GUIDE_TARGET_BUILD: /* CORE_GUIDE_TARGET_BUILD인 경우를 처리함 */
        highlight_build(a, v->target_id);
        if (v->hint_x >= 0)
            map_mark(a, v->hint_x, v->hint_y, v->hint_w, v->hint_h, UI_GOOD); /* 지도 방문표식 처리에 map_mark 함수를 이용함 */
        break;
    case CORE_GUIDE_TARGET_BUILDING:
        if (v->hint_x >= 0) /* v->hint_x >= 0 조건에 따라 분기함 */
            map_mark(a, v->hint_x, v->hint_y, v->hint_w, v->hint_h, UI_GOLD);
        break;
    case CORE_GUIDE_TARGET_LINE: /* CORE_GUIDE_TARGET_LINE인 경우를 처리함 */
        highlight_build(a, v->target_id);
        if (v->hint_x >= 0)
            map_mark(a, v->hint_x, v->hint_y, 1, 1, UI_GOOD); /* 지도 방문표식 처리에 map_mark 함수를 이용함 */
        if (v->goal_x >= 0)
            map_mark(a, v->goal_x, v->goal_y, 1, 1, UI_GOLD);
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    default:
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
}

static void guide_panel(GameApp *a) { /* 안내 패널 관련 처리를 수행함 */
    GameTutorialState *t = &a->tutorial;
    const CoreGuideView *v = &t->view;
    GameUi *u = &a->ui; /* UI 상태(u): 초기값으로 &a의 화면UI(ui) 이용 */
    float old_font = u->font_size, width = fminf(480, GetScreenWidth() * 0.42f), x = 12;
    float text_x = x + 86, text_w = width - 98, body_h, height, y;
    char progress[96] = ""; /* progress[96]: 초기값으로 "" 이용 */
    u->font_size = old_font > 20 ? 20.0f : 17.0f;
    body_h = ui_wrap_height(u, text_w, v->body);
    if (v->progress_need > 0) /* v->progress_need > 0 조건에 따라 분기함 */
        (void)snprintf(progress, sizeof(progress), u8"%s %d / %d", v->progress_label, (int)v->progress,
                       (int)v->progress_need);
    height = 12 + 34 + body_h + 8 + (progress[0] ? 26.0f : 0) + 48; /* 높이(height): 12 + 34 + body_h + 8 + (progress[0] ? 26.0f : 0) + 48 저장 */
    if (height < 140)
        height = 140;
    y = GetScreenHeight() - TUTORIAL_BUILD_BAR_HEIGHT - height - 10; /* 세로좌표(y): GetScreenHeight() - TUTORIAL_BUILD_BAR_HEIGHT - height - 10 저장 */
    if (y < 140)
        y = 140;
    t->panel = rect(x, y, width, height); /* t의 패널(panel): rect 반환값 저장 */
    ui_box(t->panel, UI_PANEL);
    DrawRectangleLinesEx(t->panel, 2, Fade(UI_GOLD, 0.8f));
    if (a->assets.portraits.id) { /* a->assets.portraits.id 조건에 따라 분기함 */
        int face = TUTORIAL_ADVISOR_PORTRAIT;
        DrawTexturePro(a->assets.portraits, rect(face % 8 * 64.0f, face / 8 * 64.0f, 64, 64),
                       rect(x + 12, y + 14, 64, 64), (Vector2){0, 0}, 0, WHITE); /* 사각형 처리에 rect 함수를 이용함 */
        DrawRectangleLinesEx(rect(x + 12, y + 14, 64, 64), 1, UI_EDGE);
    }
    ui_small(u, x + 12, y + 84, UI_MUTED, u8"튜토리얼"); /* 작은 글씨로 안내 문구를 표시함 */
    ui_small(u, x + 12, y + 104, UI_MUTED, "%d / %d", (int)v->step + 1, (int)v->count);
    ui_text(u, text_x, y + 12, UI_GOLD, "%s", v->title);
    ui_wrap(u, rect(text_x, y + 46, text_w, body_h + 4), UI_TEXT, v->body); /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
    float row = y + 46 + body_h + 8;
    if (progress[0]) {
        ui_small(u, text_x, row, v->progress >= v->progress_need ? UI_GOOD : UI_GOLD, "%s", progress); /* 작은 글씨로 안내 문구를 표시함 */
        row += 26;
    }
    float buttons = y + height - 44; /* 버튼목록(buttons): 초기값으로 y + height - 44 이용 */
    if (t->confirm_skip) {
        ui_small(u, text_x, buttons + 8, UI_TEXT, u8"안내를 끄고 자유롭게 할까요?");
        if (ui_button(u, rect(x + width - 196, buttons, 88, 34), u8"끄기", 1, 0, NULL)) /* ui_button(u, rect(x + width - 196, buttons, 88, 34), u8"끄기", 1, 0, NULL) 조건에 따라 분기함 */
            (void)core_guide_skip(a->session.world);
        if (ui_button(u, rect(x + width - 100, buttons, 88, 34), u8"계속", 1, 0, NULL))
            t->confirm_skip = 0; /* t의 confirm_skip: 0 저장 */
    } else {
        if (ui_button(u, rect(text_x, buttons, 104, 34), u8"건너뛰기", 1, 0, u8"튜토리얼 안내를 끕니다"))
            t->confirm_skip = 1; /* t의 confirm_skip: 1 저장 */
        if (v->kind == CORE_GUIDE_INFO) {
            if (ui_button(u, rect(x + width - 112, buttons, 100, 34), u8"다음", 1, 1, NULL))
                (void)core_guide_next(a->session.world); /* 현재 안내 단계의 조건을 확인하고 다음 단계로 진행함 */
        } else {
            ui_small(u, text_x + 116, buttons + 8, UI_MUTED, u8"해내면 저절로 넘어갑니다"); /* 작은 글씨로 안내 문구를 표시함 */
        }
    }
    u->font_size = old_font; /* u의 글꼴 크기(font_size): 이전값 글꼴(old_font) 저장 */
}

void game_tutorial_draw(GameApp *a) { /* 튜토리얼 처리를 그림 */
    GameTutorialState *t = &a->tutorial; /* t: 초기값으로 &a의 튜토리얼(tutorial) 이용 */
    if (!t->active || t->view.finished) {
        t->panel = rect(0, 0, 0, 0);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (a->panel == PANEL_NONE)
        highlight_target(a); /* highlight 목표 처리에 highlight_target 함수를 이용함 */
    guide_panel(a);
}
