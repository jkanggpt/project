/* sprite_layout.h — 점유 격자와 분리된 그림 영역·발밑 정렬 */
#ifndef CASTLE_SPRITE_LAYOUT_H
#define CASTLE_SPRITE_LAYOUT_H
#include <castle_core.h> /* castle_core.h의 선언을 이용함 */
#include <castle_expansion.h>

#define GAME_TILE_SIZE 16.0f
#define GAME_ACTOR_HEIGHT 24.0f /* 게임 actor 높이(GAME_ACTOR_HEIGHT) 상수를 24.0f로 정의함 */
#define GAME_VILLAGER_DESIGNS 48
#define GAME_VILLAGER_DIRECTIONS 3
#define GAME_ROTOR_FRAMES 3 /* 게임 rotor frames(GAME_ROTOR_FRAMES) 상수를 3로 정의함 */
typedef enum GameFacing { FACE_DOWN, FACE_RIGHT, FACE_UP, FACE_LEFT } GameFacing;
typedef struct GameSpriteFrame {
    int column, row, flip; /* 열(column)·행(row)·flip 저장 공간을 선언함 */
} GameSpriteFrame;
typedef struct GameSpriteBox {
    float x, y, w, h; /* 가로좌표(x)·세로좌표(y)·너비(w)·높이(h) 저장 공간을 선언함 */
} GameSpriteBox;
typedef enum GameDrawKind {
    DRAW_PROP, /* DRAW_PROP 열거 항목을 정의함 */
    DRAW_BUILDING,
    DRAW_VILLAGER,
    DRAW_ENEMY, /* DRAW_ENEMY 열거 항목을 정의함 */
    DRAW_ANIMAL,
    DRAW_HIT_FX,
    DRAW_BOAT, /* DRAW_BOAT 열거 항목을 정의함 */
    DRAW_MERCHANT,
    DRAW_BRIDGE_RAIL,
    DRAW_WYVERN, /* DRAW_WYVERN 열거 항목을 정의함 */
    DRAW_PEST,
    DRAW_DRAGON /* DRAW_DRAGON 열거 항목을 정의함 */
} GameDrawKind;
typedef struct GameDrawItem {
    float depth; /* 깊이(depth) 저장 공간을 선언함 */
    int kind, index, key;
} GameDrawItem;

GameSpriteBox game_building_sprite(int type, int x, int y, int w, int h, int image_w, int image_h); /* game_building_sprite: 건물 방향·계절에 맞는 그림과 배치 영역을 구함 */
GameSpriteBox game_actor_sprite(float feet_x, float feet_y, float height); /* game_actor_sprite 함수의 인자·반환형을 선언함 */
GameSpriteBox game_expansion_building_sprite(const CoreBuildingView *building, int image_w, int image_h); /* game_expansion_building_sprite 함수의 인자·반환형을 선언함 */
int game_rock_marker(const CoreExpansionTileView *tiles, const uint8_t *roads, const uint8_t *blocked, /* 광상 전체를 덮지 않도록 지상 바위 표시 여부를 정함 */
                     int width, int height, int x, int y);
/* 부품·광원에 사용할 원본 시트의 표시 영역을 복원함 */
GameSpriteBox game_building_canvas(GameSpriteBox destination,GameSpriteBox crop,int width,int height); /* game_building_canvas 함수의 인자·반환형을 선언함 */
int game_wall_mask(const uint8_t *cost, int width, int height, int x, int y); /* game_wall_mask: 이웃 성벽·성문의 연결 비트를 계산함 */
int game_road_mask(const uint8_t *roads, const uint8_t *cost, int width, int height, int x, int y); /* game_road_mask: 상하좌우와 대각선의 도로 연결 비트를 계산함 */
int game_draw_compare(const void *left, const void *right); /* game_draw_compare 함수의 인자·반환형을 선언함 */
int game_villager_art(int id); /* game_villager_art 함수의 인자·반환형을 선언함 */
int game_walk_facing(float dx, float dy, int previous); /* game_walk_facing 함수의 인자·반환형을 선언함 */
int game_rotor_frame(double seconds, int type, int running); /* game_rotor_frame: 실시간 시계에서 회전 부품의 3프레임 위상을 구함 */
int game_building_rotor_frame(const CoreBuildingView *building, double seconds); /* game_building_rotor_frame: 완공 건물의 느린 회전 프레임을 고름 */
int game_walk_frame(float distance, int moving); /* game_walk_frame 함수의 인자·반환형을 선언함 */
GameSpriteFrame game_villager_frame(int id, int facing, float distance, int moving); /* game_villager_frame 함수의 인자·반환형을 선언함 */
GameSpriteBox game_building_attachment(int type, int rotation); /* game_building_attachment 함수의 인자·반환형을 선언함 */
int game_animal_variant(int kind, int biome); /* game_animal_variant 함수의 인자·반환형을 선언함 */
int game_animal_variant_kind(int row); /* game_animal_variant_kind 함수의 인자·반환형을 선언함 */
int game_work_effect_kind(int type); /* game_work_effect_kind 함수의 인자·반환형을 선언함 */
GameSpriteBox game_boat_seat(int boat_kind, int direction, int seat); /* game_boat_seat 함수의 인자·반환형을 선언함 */
GameSpriteBox game_boat_net(GameSpriteBox hull, int facing, float width, float height); /* game_boat_net 함수의 인자·반환형을 선언함 */
int game_boat_net_on_water(GameSpriteBox net, const unsigned char *terrain, /* 그물 그림의 전체 영역이 수면 위인지 검사함 */
                           const unsigned char *roads, int width, int height); /* 도로목록(roads)·int width·int height) 저장 공간을 선언함 */
#endif
