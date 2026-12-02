/* ui.c — 버튼·입력·스크롤 화면은 C 함수로 구성합니다. */
#include "ui.h"
#include <math.h>
#include <stdarg.h> /* stdarg.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h>
const Color UI_BG = {40, 42, 51, 255}, UI_PANEL = {56, 61, 67, 250}, UI_EDGE = {119, 120, 107, 255}; /* 색상(UI_BG): 배열·구조체 초기 항목을 지정함 */
const Color UI_TEXT = {232, 223, 204, 255}, UI_MUTED = {168, 176, 157, 255}, UI_GOLD = {226, 186, 114, 255},
            UI_GOOD = {133, 209, 151, 255}, UI_BAD = {239, 127, 124, 255};
/* raylib의 scissor는 중첩 스택이 아니므로 부모 영역을 복원합니다. */
static Rectangle clip_stack[16];
static int clip_depth;
void ui_clip_begin(int x, int y, int width, int height) { /* ui_clip_begin: 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    Rectangle area = {(float)x, (float)y, (float)width, (float)height};
    if (clip_depth >= 16) {
        clip_depth++; /* clip 깊이(clip_depth)를 1 증가시킴 */
        return;
    }
    if (clip_depth) /* clip_depth 조건에 따라 분기함 */
        area = GetCollisionRec(area, clip_stack[clip_depth - 1]);
    clip_stack[clip_depth++] = area;
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height); /* BeginScissorMode 함수를 호출함 */
}
void ui_clip_end(void) { /* ui_clip_end: 패널의 그리기 자르기를 해제함 */
    Rectangle area; /* 사각형(area) 저장 공간을 선언함 */
    if (clip_depth > 16) {
        clip_depth--;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!clip_depth)
        return; /* 현재 함수 처리를 끝냄 */
    if (--clip_depth) {
        area = clip_stack[clip_depth - 1];
        BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height); /* BeginScissorMode 함수를 호출함 */
    } else
        EndScissorMode(); /* EndScissorMode 함수를 호출함 */
}
void ui_begin(GameUi *ui, GameAssets *assets, float size, float volume) { /* 시작 관련 처리를 수행함 */
    /* 잘린 패널의 조기 종료가 다음 프레임의 세계와 버튼까지 가리지 않게 합니다. */
    clip_depth = 0;
    EndScissorMode();
    ui->assets = assets; /* ui의 에셋목록(assets): 에셋목록(assets) 저장 */
    ui->font_size = size;
    ui->volume = volume;
    ui->tooltip_bad = 0; /* ui의 tooltip_bad: 0 저장 */
    ui->tooltip[0] = '\0';
    ui->input_blocked = ui->transition_out;
    ui->consumed = 0; /* ui의 consumed: 0 저장 */
    float step = fminf(GetFrameTime(), .1f);
    ui->transition =
        ui->transition_out ? fminf(1, ui->transition + step / .16f) : fmaxf(0, ui->transition - step / .28f); /* ui->transition의 초기값·계산식을 이어 구성함 */
}
void ui_transition(GameUi *ui) { /* 전환 관련 처리를 수행함 */
    ui->transition = 1; /* ui의 전환(transition): 1 저장 */
    ui->transition_out = 0;
}
void ui_transition_out(GameUi *ui) { /* 전환 출력값 관련 처리를 수행함 */
    ui->transition = 0;
    ui->transition_out = 1; /* ui의 전환 출력값(transition_out): 1 저장 */
}
static void textv(GameUi *ui, float x, float y, float size, Color color, const char *format, va_list args) { /* textv 함수의 처리 범위를 정의함 */
    char text[2048]; /* text[2048] 저장 공간을 선언함 */
    (void)vsnprintf(text, sizeof(text), format, args);
    DrawTextEx(ui->assets->font, text, (Vector2){x, y}, size, 0, color); /* DrawTextEx 함수를 호출함 */
}
void ui_text(GameUi *ui, float x, float y, Color color, const char *format, ...) { /* ui_text: 서식에 맞춘 본문 문구를 화면에 표시함 */
    va_list args; /* 실행인자(args) 저장 공간을 선언함 */
    va_start(args, format);
    textv(ui, x, y, ui->font_size, color, format, args);
    va_end(args); /* va 처리를 종료함 (va_end) */
}
void ui_small(GameUi *ui, float x, float y, Color color, const char *format, ...) { /* ui_small: 작은 글씨로 안내 문구를 표시함 */
    va_list args; /* 실행인자(args) 저장 공간을 선언함 */
    va_start(args, format);
    textv(ui, x, y, ui->font_size - 3, color, format, args);
    va_end(args); /* va 처리를 종료함 (va_end) */
}
void ui_wrap(GameUi *ui, Rectangle area, Color color, const char *text) { /* ui_wrap: 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
    float x = area.x, y = area.y; /* 가로좌표(x): 초기값으로 area.x, y = area.y 이용 */
    int offset = 0;
    ui_clip_begin((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    while (text[offset] && y + ui->font_size <= area.y + area.height) { /* text[offset] && y + ui->font_size <= area.y + area.height인 동안 반복함 */
        int bytes = 0, code = GetCodepointNext(text + offset, &bytes);
        char glyph[5] = {0};
        float width; /* 너비(width) 저장 공간을 선언함 */
        if (bytes < 1)
            break;
        if (code == '\n') { /* code == '\n' 조건에 따라 분기함 */
            x = area.x;
            y += ui->font_size + 8;
            offset += bytes; /* 오프셋(offset): 바이트수(bytes) 더함 */
            continue;
        }
        if (bytes > 4) /* bytes > 4 조건에 따라 분기함 */
            break;
        memcpy(glyph, text + offset, (size_t)bytes);
        width = MeasureTextEx(ui->assets->font, glyph, ui->font_size, 0).x; /* 너비(width): MeasureTextEx(ui->assets->font, glyph, ui->font_size, 0).x 저장 */
        if (x + width > area.x + area.width) {
            x = area.x;
            y += ui->font_size + 8; /* 세로좌표(y): ui->font_size + 8 더함 */
        }
        DrawTextEx(ui->assets->font, glyph, (Vector2){x, y}, ui->font_size, 0, color);
        x += width; /* 가로좌표(x): 너비(width) 더함 */
        offset += bytes;
    }
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
}
float ui_wrap_height(GameUi *ui, float width, const char *text) { /* wrap 높이 관련 처리를 수행함 */
    float x = 0; /* 가로좌표(x): 초기값으로 0 이용 */
    int lines = 1, offset = 0;
    while (text[offset]) {
        int bytes = 0, code = GetCodepointNext(text + offset, &bytes); /* 바이트수(bytes): 초기값으로 0, code = GetCodepointNext(text + offset, &bytes) 이용 */
        char glyph[5] = {0};
        if (bytes < 1 || bytes > 4)
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        offset += bytes;
        if (code == '\n') {
            lines++; /* 줄목록(lines)를 1 증가시킴 */
            x = 0;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        memcpy(glyph, text + offset - bytes, (size_t)bytes);
        float w = MeasureTextEx(ui->assets->font, glyph, ui->font_size, 0).x; /* 너비(w): 초기값으로 MeasureTextEx(ui->assets->font, glyph, ui->font_size, 0).x 이용 */
        if (x + w > width) {
            lines++;
            x = 0; /* 가로좌표(x): 0 저장 */
        }
        x += w; /* 가로좌표(x): 너비(w) 더함 */
    }
    return lines * (ui->font_size + 8) - 8; /* lines * (ui->font_size + 8) - 8 반환 */
}
void ui_box(Rectangle area, Color color) { /* ui_box: 패널의 바탕과 테두리를 그림 */
    DrawRectangleRec(area, color); /* 지정 사각형 영역을 채움 */
    DrawRectangleLinesEx(area, 1, UI_EDGE);
}
static int button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, /* 버튼 관련 처리를 수행함 */
                  const char *tooltip, const Color *custom) {
    int hover = CheckCollisionPointRec(GetMousePosition(), area), pressed = 0;
    Color fill = custom ? *custom : selected ? (Color){96, 73, 63, 255} : UI_PANEL; /* 색상(fill): 초기값으로 custom ? *custom : selected ? (Color){96, 73, 63, 255} : UI_PANEL 이용 */
    Vector2 measure = MeasureTextEx(ui->assets->font, text, ui->font_size, 0);
    if (hover && enabled)
        fill = custom ? ColorBrightness(*custom, .08f) : (Color){80, 66, 86, 255}; /* 색상(fill): custom ? ColorBrightness(*custom, .08f) : (Color){80, 66, 86, 255} 저장 */
    if (!enabled)
        fill = (Color){31, 30, 39, 245};
    ui_box(area, fill); /* 패널의 바탕과 테두리를 그림 */
    if (selected)
        DrawRectangleLinesEx(area, 2, custom ? UI_BG : UI_GOLD);
    ui_clip_begin((int)area.x + 2, (int)area.y, (int)area.width - 4, (int)area.height); /* 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    DrawTextEx(ui->assets->font, text,
               (Vector2){area.x + fmaxf(6, (area.width - measure.x) * 0.5f),
                         area.y + (area.height - ui->font_size) * 0.5f}, /* DrawTextEx 호출의 후속 인자를 지정함: area.y + (area.height - ui->font_size) * 0.5f} */
               ui->font_size, 0, enabled ? (custom ? UI_BG : UI_TEXT) : UI_MUTED);
    ui_clip_end();
    if (hover && tooltip) /* hover && tooltip 조건에 따라 분기함 */
        (void)snprintf(ui->tooltip, sizeof(ui->tooltip), "%s", tooltip);
    if (hover && enabled && !ui->input_blocked && !ui->consumed && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        pressed = 1; /* pressed: 1 저장 */
        ui->consumed = 1;
        game_sound(ui->assets, SND_CLICK, ui->volume); /* game_sound 함수를 호출함 */
    }
    return pressed; /* pressed 반환 */
}
int ui_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, const char *tip) { /* ui_button: 버튼을 그리고 클릭 여부를 읽음 */
    return button(ui, area, text, enabled, selected, tip, NULL); /* button 반환값 반환 */
}
int ui_color_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, Color color) { /* 색상 버튼 관련 처리를 수행함 */
    return button(ui, area, text, enabled, selected, NULL, &color); /* button 반환값 반환 */
}
void ui_bar(Rectangle area, float fraction, Color color) { /* ui_bar: 현재량과 한도로 상태 막대를 그림 */
    DrawRectangleRec(area, (Color){25, 22, 31, 255}); /* 지정 사각형 영역을 채움 */
    fraction = fmaxf(0, fminf(1, fraction));
    DrawRectangleRec((Rectangle){area.x, area.y, area.width * fraction, area.height}, color);
    DrawRectangleLinesEx(area, 1, UI_EDGE); /* 지정 두께로 사각형 테두리를 그림 */
}
static void append_utf8(char *text, size_t size, const char *add, int digits_only) { /* UTF8 처리를 추가함 */
    size_t length = strlen(text), i = 0; /* 길이(length): 초기값으로 strlen(text), i = 0 이용 */
    while (add[i]) {
        int bytes = 0, code = GetCodepointNext(add + i, &bytes);
        if (bytes < 1) /* bytes < 1 조건에 따라 분기함 */
            break;
        if (code >= 32 && code != 127 && (!digits_only || (code >= '0' && code <= '9')) &&
            length + (size_t)bytes < size) { /* if의 조건식에 length + (size_t)bytes < size) { 항목을 결합함 */
            memcpy(text + length, add + i, (size_t)bytes);
            length += (size_t)bytes;
            text[length] = '\0'; /* text[length]: '\0' 저장 */
        }
        i += (size_t)bytes; /* i: (size_t)bytes 더함 */
    }
}
void ui_textbox(GameUi *ui, Rectangle area, int id, char *text, size_t size, int digits_only) { /* ui_textbox 함수의 처리 범위를 정의함 */
    int active, code;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !ui->input_blocked &&
        CheckCollisionPointRec(GetMousePosition(), area)) /* 마우스 등의 점이 사각형 안에 있는지 검사함 */
        ui->focus = id;
    active = ui->focus == id;
    ui_box(area, (Color){24, 23, 32, 255}); /* 패널의 바탕과 테두리를 그림 */
    if (active)
        DrawRectangleLinesEx(area, 2, UI_GOLD);
    if (active && !ui->input_blocked) { /* active && !ui->input_blocked 조건에 따라 분기함 */
        if ((IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL)) && IsKeyPressed(KEY_V))
            append_utf8(text, size, GetClipboardText(), digits_only);
        while ((code = GetCharPressed()) > 0) { /* (code = GetCharPressed()) > 0인 동안 반복함 */
            int length = 0;
            const char *encoded = CodepointToUTF8(code, &length);
            char copy[5] = {0}; /* copy[5]: 모든 필드를 0으로 초기화함 */
            if (length > 0 && length <= 4) {
                memcpy(copy, encoded, (size_t)length);
                append_utf8(text, size, copy, digits_only); /* UTF8 처리를 추가함 (append_utf8) */
            }
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && text[0]) { /* (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && text[0] 조건에 따라 분기함 */
            size_t n = strlen(text);
            do {
                n--; /* n--를 1 감소시킴 */
            } while (n > 0 && ((unsigned char)text[n] & 0xC0) == 0x80);
            text[n] = '\0'; /* text[n]: '\0' 저장 */
        }
    }
    ui_clip_begin((int)area.x + 5, (int)area.y, (int)area.width - 10, (int)area.height); /* 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
    ui_text(ui, area.x + 10, area.y + 9, UI_TEXT, "%s%s", text,
            active && ((int)(GetTime() * 2) % 2) == 0 ? "|" : "");
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
}
void ui_slider(GameUi *ui, Rectangle area, float *value) { /* ui_slider 함수의 처리 범위를 정의함 */
    if (!ui->input_blocked && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && /* !ui->input_blocked && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && 조건에 따라 분기함 */
        CheckCollisionPointRec(GetMousePosition(), area))
        *value = fmaxf(0, fminf(1, (GetMouseX() - area.x) / area.width));
    ui_bar((Rectangle){area.x, area.y + area.height * 0.3f, area.width, area.height * 0.4f}, *value, UI_GOLD); /* 현재량과 한도로 상태 막대를 그림 */
    DrawCircleV((Vector2){area.x + area.width * (*value), area.y + area.height * 0.5f}, 8, UI_TEXT);
}
void ui_tooltip(GameUi *ui) { /* ui_tooltip 함수의 처리 범위를 정의함 */
    if (ui->transition > 0) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, ui->transition));
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!ui->tooltip[0])
        return; /* 현재 함수 처리를 끝냄 */
    unsigned hash = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)ui->tooltip; *p; p++)
        hash = (hash ^ *p) * 16777619u; /* 해시(hash): (hash ^ *p) * 16777619u 저장 */
    if (hash != ui->tooltip_hash) {
        ui->tooltip_hash = hash;
        ui->tooltip_scroll = 0; /* ui의 tooltip 스크롤(tooltip_scroll): 0 저장 */
    }
    float width = fminf(520, GetScreenWidth() - 24.0f), content = ui_wrap_height(ui, width - 24, ui->tooltip),
          height = fminf(content + 24, GetScreenHeight() - 24.0f); /* 높이(height): content + 24·GetScreenHeight() - 24.0f 중 작은 값 저장 */
    Rectangle area = {fmaxf(8, fminf(GetMouseX() + 12.0f, GetScreenWidth() - width - 8)), GetMouseY() + 22.0f,
                      width, height};
    if (area.y + height > GetScreenHeight() - 8) /* area.y + height > GetScreenHeight() - 8 조건에 따라 분기함 */
        area.y = GetMouseY() - height - 12;
    if (area.y < 8)
        area.y = 8; /* area의 세로좌표(y): 8 저장 */
    float max = fmaxf(0, content + 24 - height);
    if (max > 0) {
        ui->tooltip_scroll -= GetMouseWheelMove() * 40; /* ui의 tooltip 스크롤(tooltip_scroll): GetMouseWheelMove() * 40 뺌 */
        ui->tooltip_scroll = fmaxf(0, fminf(max, ui->tooltip_scroll));
    }
    ui_box(area, (Color){20, 18, 27, 250}); /* 패널의 바탕과 테두리를 그림 */
    ui_clip_begin((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    ui_wrap(
        ui, /* ui_wrap 호출의 후속 인자를 지정함: ui */
        (Rectangle){area.x + 12, area.y + 10 - ui->tooltip_scroll, width - 24, content + ui->font_size + 8},
        UI_TEXT, ui->tooltip);
    if (ui->tooltip_bad) { /* ui->tooltip_bad 조건에 따라 분기함 */
        char first[2200];
        const char *split = ui->tooltip_bad == 2 ? strstr(ui->tooltip, "\n\n") : NULL;
        size_t n = split ? (size_t)(split - ui->tooltip) : strcspn(ui->tooltip, "\n"); /* n: 초기값으로 split ? (size_t)(split - ui->tooltip) : strcspn(ui->tooltip, "\n") 이용 */
        if (n >= sizeof(first))
            n = sizeof(first) - 1;
        memcpy(first, ui->tooltip, n); /* ui의 tooltip 내용을 첫값(first)로 복사함 */
        first[n] = 0;
        float bad_height = ui_wrap_height(ui, width - 24, first);
        DrawRectangle((int)area.x + 10, (int)(area.y + 8 - ui->tooltip_scroll), (int)width - 20, /* 단색 사각형을 그림 */
                      (int)bad_height + 2, (Color){20, 18, 27, 255});
        ui_wrap(ui, (Rectangle){area.x + 12, area.y + 10 - ui->tooltip_scroll, width - 24, bad_height + 2},
                UI_BAD, first); /* UI_BAD, first) 열거 항목을 정의함 */
    }
    if (max > 0) {
        DrawRectangle((int)(area.x + area.width - 5), /* 단색 사각형을 그림 */
                      (int)(area.y + height * ui->tooltip_scroll / (max + height)), 3,
                      (int)(height * height / (max + height)), UI_GOLD); /* DrawRectangle 호출의 후속 인자를 지정함: (int)(height * height / (max + height)), UI_GOLD) */
    }
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
}
