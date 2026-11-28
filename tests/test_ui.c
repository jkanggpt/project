/* test_ui.c — 한글 편집과 가려진 조작의 입력을 실제 raylib 프레임에서 확인합니다. */
#include "ui.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int failures;
static GameUi ui;
static GameAssets assets;
#define CHECK(condition)                                                                                     \
    do {                                                                                                     \
        if (!(condition)) {                                                                                  \
            fprintf(stderr, "UI check failed: %s:%d: %s\n", __FILE__, __LINE__, #condition);                 \
            failures++;                                                                                      \
        }                                                                                                    \
    } while (0)

/* 이 검사는 음향 장치를 열지 않습니다. */
void game_sound(GameAssets *unused, int sound, float volume) {
    (void)unused;
    (void)sound;
    (void)volume;
}

/* 고정한 raylib 5.5의 자동화 입력 종류입니다. 운영체제 입력을 건드리지 않습니다. */
static void event(unsigned int type, int value) {
    AutomationEvent input = {0};
    input.type = type;
    input.params[0] = value;
    PlayAutomationEvent(input);
}
static void key(int code, int down) {
    if (code)
        event(down ? 2u : 1u, code);
}
static void edit(char *text, size_t size, int digits, int code, int modifier) {
    key(modifier, 1);
    key(code, 1);
    BeginDrawing();
    ui_begin(&ui, &assets, 28, 0);
    ui.focus = digits ? 2 : 1;
    ui_textbox(&ui, (Rectangle){20, 20, 500, 48}, ui.focus, text, size, digits);
    key(code, 0);
    key(modifier, 0);
    EndDrawing();
}
static void editing(void) {
    char text[64] = u8"바람언덕";
    edit(text, sizeof(text), 0, 0, 0);
    edit(text, sizeof(text), 0, KEY_HOME, 0);
    edit(text, sizeof(text), 0, KEY_RIGHT, KEY_LEFT_SHIFT);
    CHECK(ui.cursor == 3 && ui.anchor == 0);
    edit(text, sizeof(text), 0, KEY_DELETE, 0);
    CHECK(strcmp(text, u8"람언덕") == 0);
    edit(text, sizeof(text), 0, KEY_END, 0);
    edit(text, sizeof(text), 0, KEY_BACKSPACE, 0);
    CHECK(strcmp(text, u8"람언") == 0);
    edit(text, sizeof(text), 0, KEY_A, KEY_LEFT_CONTROL);
    edit(text, sizeof(text), 0, KEY_C, KEY_LEFT_CONTROL);
    edit(text, sizeof(text), 0, KEY_END, 0);
    edit(text, sizeof(text), 0, KEY_V, KEY_LEFT_CONTROL);
    CHECK(strcmp(text, u8"람언람언") == 0);
    edit(text, sizeof(text), 0, KEY_HOME, 0);
    edit(text, sizeof(text), 0, KEY_DELETE, 0);
    CHECK(strcmp(text, u8"언람언") == 0);
    char digits[8] = "12";
    edit(digits, sizeof(digits), 1, 0, 0);
    edit(digits, sizeof(digits), 1, KEY_A, KEY_LEFT_CONTROL);
    SetClipboardText(u8"9x한\n70");
    edit(digits, sizeof(digits), 1, KEY_V, KEY_LEFT_CONTROL);
    CHECK(strcmp(digits, "970") == 0);
    edit(digits, sizeof(digits), 1, KEY_A, KEY_LEFT_CONTROL);
    SetClipboardText("12345678901234567890");
    edit(digits, sizeof(digits), 1, KEY_V, KEY_LEFT_CONTROL);
    CHECK(strcmp(digits, "1234567") == 0);
}
static void controls(void) {
    memset(&ui, 0, sizeof(ui));
    BeginDrawing();
    ui_begin(&ui, &assets, 28, 0);
    ui.nav_keyboard = 1;
    ui.nav_focus = 1;
    key(KEY_ENTER, 1);
    ui_clip_begin(200, 200, 100, 100);
    CHECK(!ui_button(&ui, (Rectangle){10, 10, 100, 40}, "hidden", 1, 0, NULL));
    ui_clip_end();
    CHECK(!ui.nav_enabled[0]);
    ui.nav_focus = 2;
    CHECK(ui_button(&ui, (Rectangle){200, 200, 100, 40}, "visible", 1, 0, NULL));
    ui.nav_focus = 3;
    CHECK(!ui_button(&ui, (Rectangle){320, 200, 100, 40}, "second", 1, 0, NULL));
    key(KEY_ENTER, 0);
    EndDrawing();
    BeginDrawing();
    ui_begin(&ui, &assets, 28, 0);
    ui.nav_focus = 1;
    key(KEY_ENTER, 1);
    CHECK(!ui_button(&ui, (Rectangle){10, 10, 100, 40}, "disabled", 0, 0, NULL));
    key(KEY_ENTER, 0);
    EndDrawing();
    char number[64];
    ui_number(number, sizeof(number), INT_MIN);
    CHECK(strcmp(number, "-2,147,483,648") == 0);
    ui_number(number, sizeof(number), INT_MAX);
    CHECK(strcmp(number, "2,147,483,647") == 0);
}
static void signed_meter(void) {
    BeginDrawing();
    ClearBackground(WHITE);
    ui_signed_meter(&ui, (Rectangle){20, 20, 200, 12}, -100, 200);
    EndDrawing();
    Image frame = LoadImageFromScreen();
    Color negative = GetImageColor(frame, 80, 24), empty = GetImageColor(frame, 160, 24);
    CHECK(negative.r == UI_BAD.r && negative.g == UI_BAD.g && negative.b == UI_BAD.b);
    CHECK(empty.r != UI_GOOD.r || empty.g != UI_GOOD.g || empty.b != UI_GOOD.b);
    UnloadImage(frame);
}
int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 600, "UI checks");
    SetExitKey(KEY_NULL);
    if (!IsWindowReady())
        return 2;
    assets.font = GetFontDefault();
    editing();
    controls();
    signed_meter();
    CloseWindow();
    printf("UI CHECKS: errors=%d\n", failures);
    return failures ? 1 : 0;
}
