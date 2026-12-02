/* ui.h — 한국어 글꼴을 쓰는 작은 즉시 모드 UI */
#ifndef CASTLE_GAME_UI_H
#define CASTLE_GAME_UI_H
#include "assets.h" /* assets.h의 선언을 이용함 */
typedef struct GameUi {
    GameAssets *assets;
    float font_size, volume; /* 글꼴 크기(font_size)·volume 저장 공간을 선언함 */
    int focus, input_blocked, consumed;
    char tooltip[4096];
    unsigned tooltip_hash; /* tooltip 해시(tooltip_hash) 저장 공간을 선언함 */
    float tooltip_scroll;
    int tooltip_bad;
    float transition; /* 전환(transition) 저장 공간을 선언함 */
    int transition_out;
} GameUi;
extern const Color UI_BG, UI_PANEL, UI_EDGE, UI_TEXT, UI_MUTED, UI_GOLD, UI_GOOD, UI_BAD; /* 색상(UI_BG)·화면UI 패널(UI_PANEL)·화면UI edge(UI_EDGE)·화면UI 문자열(UI_TEXT)·화면UI muted(UI_MUTED)·화면UI 금화(UI_GOLD)·화면UI g… 저장 공간을 선언함 */
void ui_begin(GameUi *ui, GameAssets *assets, float size, float volume); /* ui_begin 함수의 인자·반환형을 선언함 */
void ui_clip_begin(int x, int y, int width, int height); /* ui_clip_begin: 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
void ui_clip_end(void); /* ui_clip_end: 패널의 그리기 자르기를 해제함 */
void ui_clip_begin(int x, int y, int width, int height); /* ui_clip_begin: 패널 밖으로 그려지지 않도록 잘라낼 영역을 설정함 */
void ui_clip_end(void); /* ui_clip_end: 패널의 그리기 자르기를 해제함 */
void ui_text(GameUi *ui, float x, float y, Color color, const char *format, ...); /* ui_text: 서식에 맞춘 본문 문구를 화면에 표시함 */
void ui_small(GameUi *ui, float x, float y, Color color, const char *format, ...); /* ui_small: 작은 글씨로 안내 문구를 표시함 */
void ui_wrap(GameUi *ui, Rectangle area, Color color, const char *text); /* ui_wrap: 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
float ui_wrap_height(GameUi *ui, float width, const char *text); /* ui_wrap_height 함수의 인자·반환형을 선언함 */
void ui_box(Rectangle area, Color color); /* ui_box: 패널의 바탕과 테두리를 그림 */
int ui_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, const char *tooltip); /* ui_button: 버튼을 그리고 클릭 여부를 읽음 */
int ui_color_button(GameUi *ui, Rectangle area, const char *text, int enabled, int selected, Color color); /* ui_color_button 함수의 인자·반환형을 선언함 */
void ui_bar(Rectangle area, float fraction, Color color); /* ui_bar: 현재량과 한도로 상태 막대를 그림 */
void ui_textbox(GameUi *ui, Rectangle area, int id, char *text, size_t size, int digits_only); /* ui_textbox 함수의 인자·반환형을 선언함 */
void ui_slider(GameUi *ui, Rectangle area, float *value); /* ui_slider 함수의 인자·반환형을 선언함 */
void ui_tooltip(GameUi *ui); /* ui_tooltip 함수의 인자·반환형을 선언함 */
void ui_transition(GameUi *ui); /* ui_transition 함수의 인자·반환형을 선언함 */
void ui_transition_out(GameUi *ui); /* ui_transition_out 함수의 인자·반환형을 선언함 */
#endif
