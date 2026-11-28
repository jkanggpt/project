/* ui.c — 버튼·입력·스크롤 화면은 C 함수로 구성합니다. */
#include "ui.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
const Color UI_BG = {219, 190, 139, 255}, UI_PANEL = {242, 218, 170, 255}, UI_EDGE = {91, 53, 30, 255};
const Color UI_TEXT = {49, 34, 23, 255}, UI_MUTED = {105, 85, 60, 255}, UI_GOLD = {151, 100, 28, 255},
            UI_GOOD = {42, 94, 51, 255}, UI_BAD = {151, 48, 35, 255};
/* raylib의 scissor는 중첩 스택이 아니므로 부모 영역을 복원합니다. */
static Rectangle clip_stack[16];
static int clip_depth;
static int visible(Rectangle r) {
    return !clip_depth || (clip_depth <= 16 && CheckCollisionRecs(r, clip_stack[clip_depth - 1]));
}
static int pointed(Rectangle r) {
    Vector2 mouse = GetMousePosition();
    return CheckCollisionPointRec(mouse, r) &&
           (!clip_depth || (clip_depth <= 16 && CheckCollisionPointRec(mouse, clip_stack[clip_depth - 1])));
}
void ui_clip_begin(int x, int y, int width, int height) {
    Rectangle area = {(float)x, (float)y, (float)width, (float)height};
    if (clip_depth >= 16) {
        clip_depth++;
        return;
    }
    if (clip_depth)
        area = GetCollisionRec(area, clip_stack[clip_depth - 1]);
    clip_stack[clip_depth++] = area;
    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
}
void ui_clip_end(void) {
    Rectangle area;
    if (clip_depth > 16) {
        clip_depth--;
        return;
    }
    if (!clip_depth)
        return;
    if (--clip_depth) {
        area = clip_stack[clip_depth - 1];
        BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    } else
        EndScissorMode();
}
void ui_begin(GameUi *ui, GameAssets *assets, float size, float volume) {
    ui->assets = assets;
    ui->pixel_size = size >= 30 ? 3 : 2;
    ui->font_size = (float)(ui->pixel_size * 14);
    ui_paper_bind(assets->ui_paper, ui->pixel_size, ui->quiet_paper, ui->high_contrast);
    ui->nav_previous = ui->nav_count < 512 ? ui->nav_count : 512;
    ui->nav_count = 0;
    if (IsKeyPressed(KEY_TAB) && ui->nav_previous) {
        ui->nav_keyboard = 1;
        int direction = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) ? -1 : 1;
        for (int n = 0; n < ui->nav_previous; n++) {
            ui->nav_focus = (ui->nav_focus - 1 + direction + ui->nav_previous) % ui->nav_previous + 1;
            if (ui->nav_enabled[ui->nav_focus - 1])
                break;
        }
        ui->focus = 0;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ui->nav_keyboard = 0;
        ui->focus = 0;
    }
    ui->volume = volume;
    ui->tooltip_bad = 0;
    ui->tooltip[0] = '\0';
    ui->input_blocked = ui->transition_out;
    ui->consumed = 0;
    float step = ui->reduced_motion ? 1 : fminf(GetFrameTime(), .1f);
    ui->transition =
        ui->transition_out ? fminf(1, ui->transition + step / .16f) : fmaxf(0, ui->transition - step / .28f);
}
float ui_font_size(const GameUi *ui) {
    float base = (float)((ui->pixel_size > 0 ? ui->pixel_size : 2) * 14);
    return fmaxf(base, floorf(ui->font_size / base + .5f) * base);
}
static int control(GameUi *ui, int enabled) {
    int id = ++ui->nav_count;
    if (id <= 512)
        ui->nav_enabled[id - 1] = enabled && !ui->input_blocked;
    return id;
}
void ui_transition(GameUi *ui) {
    ui->transition = 1;
    ui->transition_out = 0;
}
void ui_transition_out(GameUi *ui) {
    ui->transition = 0;
    ui->transition_out = 1;
}
static void textv(GameUi *ui, float x, float y, float size, Color color, const char *format, va_list args) {
    char text[2048];
    (void)vsnprintf(text, sizeof(text), format, args);
    float p = (float)(ui->pixel_size > 0 ? ui->pixel_size : 2);
    size = fmaxf(p * 14, floorf(size / (p * 14) + .5f) * p * 14);
    DrawTextEx(ui->assets->font, text, (Vector2){floorf(x / p) * p, floorf(y / p) * p}, size, 0, color);
}
void ui_text(GameUi *ui, float x, float y, Color color, const char *format, ...) {
    va_list args;
    va_start(args, format);
    textv(ui, x, y, ui->font_size, color, format, args);
    va_end(args);
}
void ui_small(GameUi *ui, float x, float y, Color color, const char *format, ...) {
    va_list args;
    va_start(args, format);
    textv(ui, x, y, ui->font_size - 3, color, format, args);
    va_end(args);
}
void ui_wrap(GameUi *ui, Rectangle area, Color color, const char *text) {
    float x = area.x, y = area.y;
    float size = ui_font_size(ui);
    int offset = 0;
    ui_clip_begin((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    while (text[offset] && y + size <= area.y + area.height) {
        int bytes = 0, code = GetCodepointNext(text + offset, &bytes);
        char glyph[5] = {0};
        float width;
        if (bytes < 1)
            break;
        if (code == '\n') {
            x = area.x;
            y += size + 6;
            offset += bytes;
            continue;
        }
        if (bytes > 4)
            break;
        memcpy(glyph, text + offset, (size_t)bytes);
        width = MeasureTextEx(ui->assets->font, glyph, size, 0).x;
        if (x + width > area.x + area.width) {
            x = area.x;
            y += size + 6;
        }
        if (y + size > area.y + area.height)
            break;
        float pixels = (float)(ui->pixel_size > 0 ? ui->pixel_size : 2);
        DrawTextEx(ui->assets->font, glyph,
                   (Vector2){floorf(x / pixels) * pixels, floorf(y / pixels) * pixels}, size, 0, color);
        x += width;
        offset += bytes;
    }
    ui_clip_end();
}
float ui_wrap_height(GameUi *ui, float width, const char *text) {
    float size = ui_font_size(ui);
    float x = 0;
    int lines = 1, offset = 0;
    while (text[offset]) {
        int bytes = 0, code = GetCodepointNext(text + offset, &bytes);
        char glyph[5] = {0};
        if (bytes < 1 || bytes > 4)
            break;
        offset += bytes;
        if (code == '\n') {
            lines++;
            x = 0;
            continue;
        }
        memcpy(glyph, text + offset - bytes, (size_t)bytes);
        float w = MeasureTextEx(ui->assets->font, glyph, size, 0).x;
        if (x + w > width) {
            lines++;
            x = 0;
        }
        x += w;
    }
    return lines * (size + 6) - 6;
}
float ui_paragraph(GameUi *ui, float x, float y, float width, Color color, const char *format, ...) {
    char text[2048];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    float height = ui_wrap_height(ui, width, text);
    ui_wrap(ui, (Rectangle){x, y, width, height + 4}, color, text);
    return y + height + 8;
}
static int button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected,
                  const char *tooltip, const Color *custom) {
    int id = control(ui, enabled && visible(area)), pressed = 0;
    int hover = !ui->input_blocked && pointed(area);
    int focused = ui->nav_keyboard && ui->nav_focus == id && !ui->input_blocked && visible(area);
    float p = (float)ui->pixel_size, size = ui_font_size(ui);
    int held = hover && enabled && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    Color fill = !enabled ? (Color){184, 172, 145, 255} : selected ? (Color){198, 210, 167, 255} : UI_PANEL;
    Rectangle face = area;
    if (held)
        face.y += p;
    ui_box(face, fill);
    Color edge = custom ? *custom : selected ? UI_GOOD : hover ? UI_GOLD : UI_EDGE;
    if (selected || hover || custom)
        DrawRectangleLinesEx((Rectangle){face.x + p, face.y + p, face.width - 2 * p, face.height - 2 * p}, p,
                             edge);
    if (focused)
        DrawRectangleLinesEx(
            (Rectangle){area.x - 2 * p, area.y - 2 * p, area.width + 4 * p, area.height + 4 * p}, p, UI_GOLD);
    char visible[512];
    (void)snprintf(visible, sizeof(visible), "%s", text);
    int shortened = 0;
    while (visible[0] && MeasureTextEx(ui->assets->font, visible, size, 0).x > area.width - 2 * p) {
        size_t n = strlen(visible);
        do {
            n--;
        } while (n > 0 && ((unsigned char)visible[n] & 0xc0) == 0x80);
        visible[n] = 0;
        shortened = 1;
    }
    Vector2 measure = MeasureTextEx(ui->assets->font, visible, size, 0);
    ui_clip_begin((int)area.x + 2, (int)area.y, (int)area.width - 4, (int)area.height);
    DrawTextEx(ui->assets->font, visible,
               (Vector2){floorf((area.x + fmaxf(p, (area.width - measure.x) * .5f)) / p) * p,
                         floorf((face.y + (area.height - size) * .5f) / p) * p},
               size, 0, enabled ? UI_TEXT : UI_MUTED);
    if (shortened && area.width > 24)
        DrawRectangle((int)(area.x + area.width - 10), (int)(area.y + area.height / 2), 4, 4, UI_MUTED);
    ui_clip_end();
    if ((hover || focused) && (tooltip || shortened))
        (void)snprintf(ui->tooltip, sizeof(ui->tooltip), "%s", tooltip ? tooltip : text);
    if (enabled && !ui->input_blocked && !ui->consumed &&
        ((hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) ||
         (focused && (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE))))) {
        pressed = 1;
        ui->consumed = 1;
        ui->nav_focus = id;
        game_sound(ui->assets, SND_CLICK, ui->volume);
    }
    return pressed;
}
int ui_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, const char *tip) {
    return button(ui, area, text, enabled, selected, tip, NULL);
}
int ui_color_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, Color color) {
    return button(ui, area, text, enabled, selected, NULL, &color);
}
void ui_bar(Rectangle area, float fraction, Color color) {
    DrawRectangleRec(area, (Color){179, 153, 108, 255});
    fraction = fmaxf(0, fminf(1, isfinite(fraction) ? fraction : 0));
    DrawRectangleRec((Rectangle){area.x, area.y, floorf(area.width * fraction), area.height}, color);
}
void ui_number(char *text, size_t size, int value) {
    char raw[32], grouped[48];
    snprintf(raw, sizeof(raw), "%d", value);
    size_t length = strlen(raw), at = 0;
    for (size_t i = 0; i < length; i++) {
        grouped[at++] = raw[i];
        if (raw[i] != '-' && i + 1 < length && (length - i - 1) % 3 == 0)
            grouped[at++] = ',';
    }
    grouped[at] = 0;
    snprintf(text, size, "%s", grouped);
}
void ui_checkbox(GameUi *ui, Rectangle area, const char *text, int *value, const char *tip) {
    float side = fminf(area.height, 34);
    if (ui_button(ui, area, "", 1, *value, tip))
        *value = !*value;
    Rectangle check = {area.x + 8, area.y + (area.height - side + 10) / 2, side - 10, side - 10};
    DrawRectangleLinesEx(check, 2, UI_EDGE);
    if (*value) {
        DrawRectangle((int)check.x + 4, (int)check.y + 8, 6, 6, UI_GOOD);
        DrawRectangle((int)check.x + 8, (int)check.y + 4, 6, 10, UI_GOOD);
    }
    ui_clip_begin((int)(area.x + side + 8), (int)area.y, (int)(area.width - side - 12), (int)area.height);
    ui_text(ui, area.x + side + 8, area.y + (area.height - ui_font_size(ui)) / 2, UI_TEXT, "%s", text);
    ui_clip_end();
}
void ui_meter(GameUi *ui, Rectangle area, const char *label, int value, int maximum, Color color) {
    char number[48], limit[48], pair[104];
    ui_number(number, sizeof(number), value);
    ui_number(limit, sizeof(limit), maximum);
    snprintf(pair, sizeof(pair), "%s / %s", number, limit);
    float size = ui_font_size(ui), measured = MeasureTextEx(ui->assets->font, pair, size, 0).x;
    ui_text(ui, area.x, area.y, UI_TEXT, "%s", label);
    ui_text(ui, area.x + area.width - measured, area.y, UI_TEXT, "%s", pair);
    ui_bar((Rectangle){area.x, area.y + area.height - 8, area.width, 8},
           maximum > 0 ? value / (float)maximum : 0, color);
}
void ui_signed_meter(GameUi *ui, Rectangle r, int value, int maximum) {
    (void)ui;
    DrawRectangleRec(r, (Color){179, 153, 108, 255});
    float half = r.width / 2;
    float width = maximum > 0 ? floorf(half * fminf(1, fabsf((float)value) / maximum)) : 0;
    DrawRectangleRec((Rectangle){value < 0 ? r.x + half - width : r.x + half, r.y, width, r.height},
                     value < 0 ? UI_BAD : UI_GOOD);
    DrawRectangle((int)(r.x + half - 1), (int)r.y - 2, 2, (int)r.height + 4, UI_EDGE);
}
void ui_pips(GameUi *ui, Rectangle r, int value, int maximum, Color color) {
    (void)ui;
    if (maximum < 1 || maximum > 20)
        return;
    float width = r.width / maximum;
    for (int i = 0; i < maximum; i++) {
        Rectangle pip = {r.x + i * width, r.y, width - 4, r.height};
        DrawRectangleRec(pip, i < value ? color : (Color){179, 153, 108, 255});
        DrawRectangleLinesEx(pip, 2, UI_EDGE);
    }
}
void ui_item(GameUi *ui, Texture2D icon, Rectangle r, const char *label, int amount, Color color) {
    if (icon.id)
        DrawTexturePro(icon, (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                       (Rectangle){r.x, r.y, 32, 32}, (Vector2){0, 0}, 0, WHITE);
    char number[48];
    ui_number(number, sizeof(number), amount);
    float measured = MeasureTextEx(ui->assets->font, number, ui_font_size(ui), 0).x;
    ui_text(ui, r.x + 38, r.y + 4, color, "%s", label);
    ui_text(ui, r.x + r.width - measured, r.y + 4, color, "%s", number);
}
static int previous(const char *text, int at) {
    if (at > 0) {
        at--;
        while (at > 0 && ((unsigned char)text[at] & 0xc0) == 0x80)
            at--;
    }
    return at;
}
static int following(const char *text, int at) {
    int bytes = 0;
    if (text[at])
        (void)GetCodepointNext(text + at, &bytes);
    return at + (bytes > 0 ? bytes : 0);
}
static void erase_selection(GameUi *ui, char *text) {
    int first = ui->cursor < ui->anchor ? ui->cursor : ui->anchor;
    int last = ui->cursor > ui->anchor ? ui->cursor : ui->anchor;
    memmove(text + first, text + last, strlen(text + last) + 1);
    ui->cursor = ui->anchor = first;
}
static void insert_utf8(GameUi *ui, char *text, size_t size, const char *add, int digits_only) {
    if (!add)
        return;
    for (int at = 0; add[at];) {
        int bytes = 0, code = GetCodepointNext(add + at, &bytes);
        if (bytes < 1)
            break;
        if (code >= 32 && code != 127 && (!digits_only || (code >= '0' && code <= '9'))) {
            size_t selection = (size_t)abs(ui->cursor - ui->anchor);
            if (strlen(text) - selection + (size_t)bytes < size) {
                erase_selection(ui, text);
                memmove(text + ui->cursor + bytes, text + ui->cursor, strlen(text + ui->cursor) + 1);
                memcpy(text + ui->cursor, add + at, (size_t)bytes);
                ui->cursor += bytes;
                ui->anchor = ui->cursor;
            }
        }
        at += bytes;
    }
}
static float prefix_width(GameUi *ui, const char *text, int bytes) {
    char prefix[2048];
    if (bytes > (int)sizeof(prefix) - 1)
        bytes = (int)sizeof(prefix) - 1;
    memcpy(prefix, text, (size_t)bytes);
    prefix[bytes] = 0;
    return MeasureTextEx(ui->assets->font, prefix, ui_font_size(ui), 0).x;
}
void ui_textbox(GameUi *ui, Rectangle area, int id, char *text, size_t size, int digits_only) {
    int navigation = control(ui, visible(area));
    int clicked = !ui->input_blocked && pointed(area) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (ui->nav_keyboard && ui->nav_focus == navigation && !ui->input_blocked)
        ui->focus = id;
    if (clicked) {
        ui->focus = id;
        ui->nav_focus = navigation;
    }
    int active = ui->focus == id && !ui->input_blocked;
    if (active && ui->edit_id != id) {
        ui->edit_id = id;
        ui->cursor = ui->anchor = (int)strlen(text);
    }
    int length = (int)strlen(text);
    if (ui->cursor > length)
        ui->cursor = length;
    if (ui->anchor > length)
        ui->anchor = length;
    float cursor_x = prefix_width(ui, text, active ? ui->cursor : 0);
    float offset = active ? fmaxf(0, cursor_x - area.width + 26) : 0;
    if (clicked) {
        float where = GetMouseX() - area.x - 10 + offset;
        int at = 0;
        while (text[at]) {
            int next = following(text, at);
            if (where < (prefix_width(ui, text, at) + prefix_width(ui, text, next)) / 2)
                break;
            at = next;
        }
        ui->cursor = ui->anchor = at;
    }
    ui_box(area, (Color){248, 230, 191, 255});
    if (active) {
        DrawRectangleLinesEx(area, 2, UI_GOLD);
        int shift = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        int ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (ctrl && IsKeyPressed(KEY_A)) {
            ui->anchor = 0;
            ui->cursor = (int)strlen(text);
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) {
            ui->cursor = previous(text, ui->cursor);
            if (!shift)
                ui->anchor = ui->cursor;
        }
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) {
            ui->cursor = following(text, ui->cursor);
            if (!shift)
                ui->anchor = ui->cursor;
        }
        if (IsKeyPressed(KEY_HOME) || IsKeyPressed(KEY_END)) {
            ui->cursor = IsKeyPressed(KEY_HOME) ? 0 : (int)strlen(text);
            if (!shift)
                ui->anchor = ui->cursor;
        }
        if (ctrl && (IsKeyPressed(KEY_C) || IsKeyPressed(KEY_X)) && ui->cursor != ui->anchor) {
            int first = ui->cursor < ui->anchor ? ui->cursor : ui->anchor;
            int bytes = abs(ui->cursor - ui->anchor);
            char selected[2048];
            if (bytes < (int)sizeof(selected)) {
                memcpy(selected, text + first, (size_t)bytes);
                selected[bytes] = 0;
                SetClipboardText(selected);
                if (IsKeyPressed(KEY_X))
                    erase_selection(ui, text);
            }
        }
        if (ctrl && IsKeyPressed(KEY_V))
            insert_utf8(ui, text, size, GetClipboardText(), digits_only);
        int code;
        while ((code = GetCharPressed()) > 0) {
            int bytes = 0;
            const char *encoded = CodepointToUTF8(code, &bytes);
            char copy[5] = {0};
            if (!ctrl && bytes > 0 && bytes <= 4) {
                memcpy(copy, encoded, (size_t)bytes);
                insert_utf8(ui, text, size, copy, digits_only);
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
            if (ui->anchor == ui->cursor)
                ui->anchor = previous(text, ui->cursor);
            erase_selection(ui, text);
        }
        if (IsKeyPressed(KEY_DELETE) || IsKeyPressedRepeat(KEY_DELETE)) {
            if (ui->anchor == ui->cursor)
                ui->anchor = following(text, ui->cursor);
            erase_selection(ui, text);
        }
    }
    cursor_x = prefix_width(ui, text, active ? ui->cursor : 0);
    offset = active ? fmaxf(0, cursor_x - area.width + 26) : 0;
    ui_clip_begin((int)area.x + 6, (int)area.y, (int)area.width - 12, (int)area.height);
    float y = area.y + (area.height - ui_font_size(ui)) / 2;
    if (active && ui->anchor != ui->cursor) {
        float anchor_x = prefix_width(ui, text, ui->anchor);
        DrawRectangleRec((Rectangle){area.x + 10 + fminf(cursor_x, anchor_x) - offset, y,
                                     fabsf(cursor_x - anchor_x), ui_font_size(ui)},
                         (Color){192, 190, 141, 255});
    }
    ui_text(ui, area.x + 10 - offset, y, UI_TEXT, "%s", text);
    if (active && (ui->reduced_motion || ((int)(GetTime() * 2) % 2) == 0))
        DrawRectangle((int)(area.x + 10 + cursor_x - offset), (int)y, 2, (int)ui_font_size(ui), UI_EDGE);
    ui_clip_end();
}
void ui_slider(GameUi *ui, Rectangle area, float *value) {
    int id = control(ui, visible(area));
    if (!ui->input_blocked && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && pointed(area))
        *value = fmaxf(0, fminf(1, (GetMouseX() - area.x) / area.width));
    if (ui->nav_keyboard && ui->nav_focus == id && !ui->input_blocked) {
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT))
            *value = fmaxf(0, *value - .05f);
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT))
            *value = fminf(1, *value + .05f);
        DrawRectangleLinesEx(area, 2, UI_GOLD);
    }
    ui_bar((Rectangle){area.x, area.y + area.height * 0.3f, area.width, area.height * 0.4f}, *value, UI_GOLD);
    ui_box((Rectangle){area.x + area.width * (*value) - 6, area.y + 2, 12, area.height - 4}, UI_PANEL);
}
void ui_scrollbar(GameUi *ui, Rectangle view, int *offset, int maximum) {
    if (maximum < 1 || view.height < 20)
        return;
    int id = control(ui, visible(view));
    float thumb = fmaxf(20, view.height * view.height / (view.height + maximum));
    Rectangle track = {view.x + view.width - 8, view.y, 8, view.height};
    int focus = ui->nav_keyboard && ui->nav_focus == id && !ui->input_blocked;
    if (!ui->input_blocked && pointed(track) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        *offset = (int)((GetMouseY() - view.y - thumb / 2) / (view.height - thumb) * maximum);
        ui->nav_focus = id;
    }
    if (focus) {
        if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressedRepeat(KEY_PAGE_DOWN))
            *offset += (int)(view.height * .8f);
        if (IsKeyPressed(KEY_PAGE_UP) || IsKeyPressedRepeat(KEY_PAGE_UP))
            *offset -= (int)(view.height * .8f);
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN))
            *offset += 40;
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP))
            *offset -= 40;
        if (IsKeyPressed(KEY_HOME))
            *offset = 0;
        if (IsKeyPressed(KEY_END))
            *offset = maximum;
    }
    *offset = *offset < 0 ? 0 : *offset > maximum ? maximum : *offset;
    DrawRectangleRec(track, Fade(UI_EDGE, .16f));
    DrawRectangleRec((Rectangle){track.x, track.y + (view.height - thumb) * *offset / maximum, 8, thumb},
                     focus ? UI_TEXT : UI_GOLD);
}
void ui_tooltip(GameUi *ui) {
    if (ui->transition > 0) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, ui->transition));
        return;
    }
    if (!ui->tooltip[0]) {
        ui->tooltip_hash = 0;
        ui->tooltip_age = 0;
        return;
    }
    unsigned hash = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)ui->tooltip; *p; p++)
        hash = (hash ^ *p) * 16777619u;
    if (hash != ui->tooltip_hash) {
        ui->tooltip_hash = hash;
        ui->tooltip_scroll = 0;
        ui->tooltip_age = 0;
    }
    ui->tooltip_age += GetFrameTime();
    if (ui->tooltip_age < .45f && !ui->tooltip_bad)
        return;
    float width = fminf(520, GetScreenWidth() - 24.0f), content = ui_wrap_height(ui, width - 24, ui->tooltip),
          height = fminf(content + 24, GetScreenHeight() - 24.0f);
    Rectangle area = {fmaxf(8, fminf(GetMouseX() + 12.0f, GetScreenWidth() - width - 8)), GetMouseY() + 22.0f,
                      width, height};
    if (area.y + height > GetScreenHeight() - 8)
        area.y = GetMouseY() - height - 12;
    if (area.y < 8)
        area.y = 8;
    float max = fmaxf(0, content + 24 - height);
    if (max > 0) {
        ui->tooltip_scroll -= GetMouseWheelMove() * 40;
        ui->tooltip_scroll = fmaxf(0, fminf(max, ui->tooltip_scroll));
    }
    ui_box(area, UI_PANEL);
    ui_clip_begin((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    ui_wrap(
        ui,
        (Rectangle){area.x + 12, area.y + 10 - ui->tooltip_scroll, width - 24, content + ui->font_size + 8},
        UI_TEXT, ui->tooltip);
    if (ui->tooltip_bad) {
        char first[128];
        size_t n = strcspn(ui->tooltip, "\n");
        if (n >= sizeof(first))
            n = sizeof(first) - 1;
        memcpy(first, ui->tooltip, n);
        first[n] = 0;
        DrawRectangle((int)area.x + 10, (int)(area.y + 8 - ui->tooltip_scroll), (int)width - 20,
                      (int)ui_font_size(ui) + 4, UI_PANEL);
        ui_text(ui, area.x + 12, area.y + 10 - ui->tooltip_scroll, UI_BAD, "%s", first);
    }
    if (max > 0) {
        DrawRectangle((int)(area.x + area.width - 5),
                      (int)(area.y + height * ui->tooltip_scroll / (max + height)), 3,
                      (int)(height * height / (max + height)), UI_GOLD);
    }
    ui_clip_end();
}
