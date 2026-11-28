/* ui.h — 한국어 글꼴을 쓰는 작은 즉시 모드 UI */
#ifndef CASTLE_GAME_UI_H
#define CASTLE_GAME_UI_H
#include "assets.h"
typedef struct GameUi {
    GameAssets *assets;
    float font_size, volume;
    int focus, input_blocked, consumed;
    char tooltip[4096];
    unsigned tooltip_hash;
    float tooltip_scroll, tooltip_age;
    int tooltip_bad;
    float transition;
    int transition_out;
    int nav_focus, nav_count, nav_previous, nav_enabled[512], nav_keyboard;
    int pixel_size, high_contrast, quiet_paper, reduced_motion;
    int edit_id, cursor, anchor;
} GameUi;
extern const Color UI_BG, UI_PANEL, UI_EDGE, UI_TEXT, UI_MUTED, UI_GOLD, UI_GOOD, UI_BAD;
void ui_begin(GameUi *ui, GameAssets *assets, float size, float volume);
void ui_clip_begin(int x, int y, int width, int height);
void ui_clip_end(void);
void ui_text(GameUi *ui, float x, float y, Color color, const char *format, ...);
void ui_small(GameUi *ui, float x, float y, Color color, const char *format, ...);
void ui_wrap(GameUi *ui, Rectangle area, Color color, const char *text);
float ui_wrap_height(GameUi *ui, float width, const char *text);
float ui_paragraph(GameUi *ui, float x, float y, float width, Color color, const char *format, ...);
void ui_box(Rectangle area, Color color);
int ui_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, const char *tooltip);
int ui_color_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, Color color);
void ui_bar(Rectangle area, float fraction, Color color);
void ui_textbox(GameUi *ui, Rectangle area, int id, char *text, size_t size, int digits_only);
void ui_slider(GameUi *ui, Rectangle area, float *value);
void ui_tooltip(GameUi *ui);
void ui_transition(GameUi *ui);
void ui_transition_out(GameUi *ui);
float ui_font_size(const GameUi *ui);
void ui_checkbox(GameUi *ui, Rectangle area, const char *text, int *value, const char *tooltip);
void ui_meter(GameUi *ui, Rectangle area, const char *label, int value, int maximum, Color color);
void ui_signed_meter(GameUi *ui, Rectangle area, int value, int maximum);
void ui_pips(GameUi *ui, Rectangle area, int value, int maximum, Color color);
void ui_item(GameUi *ui, Texture2D icon, Rectangle area, const char *label, int amount, Color color);
void ui_number(char *text, size_t size, int value);
void ui_paper_bind(Texture2D paper, int pixels, int quiet, int contrast);
void ui_scrollbar(GameUi *ui, Rectangle viewport, int *offset, int maximum);
#endif
