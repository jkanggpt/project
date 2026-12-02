/* 등불과 횃불은 인계 원화를 굽은 아틀라스(fire_atlas.h)를 세계 화소 1:1로 그립니다.
   손잡이(grip)는 손 위치에, 광원은 같은 프레임의 불꽃 중심에 둡니다. */
#include "carried_lights.h"
#include "app.h"
#include "fire_atlas.h" /* fire_atlas.h의 선언을 이용함 */
#include "gpu_bridge.h"
#include "sprite_layout.h"
#include <math.h> /* math.h의 선언을 이용함 */

static float clamp_unit(float n) { return fminf(1, fmaxf(0, n)); } /* clamp_unit: 1·fmaxf(0, n) 중 작은 값 반환 */
static float smooth(float n) { /* smooth 함수의 처리 범위를 정의함 */
    n = clamp_unit(n); /* n: clamp_unit 반환값 저장 */
    return n * n * (3 - 2 * n);
}
float game_carried_strength(int minute) { /* carried 힘 관련 처리를 수행함 */
    minute %= 1440;
    if (minute < 0)
        minute += 1440; /* 게임분(minute): 1440 더함 */
    if (minute >= 1080)
        return smooth((float)(minute - 1080) / 120.0f);
    if (minute <= 420) /* minute <= 420 조건에 따라 분기함 */
        return smooth((float)(420 - minute) / 120.0f);
    return 0; /* 0 반환 */
}
GameCarriedPose game_carried_pose(uint32_t identity, int torch, int facing, int pose, Rectangle actor, /* game_carried_pose 함수의 처리 범위를 정의함 */
                                  float foot, float indoor, float night, float time) { /* game_carried_pose 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    GameCarriedPose result = {0};
    if (facing < FACE_DOWN || facing > FACE_LEFT)
        facing = FACE_DOWN; /* facing: FACE_DOWN 저장 */
    int row = torch                 ? GAME_CARRIED_ROW_TORCH
              : facing == FACE_UP   ? GAME_CARRIED_ROW_BACK
              : facing == FACE_DOWN ? GAME_CARRIED_ROW_FRONT /* int row의 초기값·계산식을 이어 구성함 */
                                    : GAME_CARRIED_ROW_SIDE;
    const GameFireRow *spec = &GAME_CARRIED_ROWS[row];
    /* 아래·왼쪽을 볼 때는 화면 왼쪽 손, 위·오른쪽은 오른쪽 손입니다. 걸음마다 한 화소 흔들립니다. */
    static const int bob[4] = {0, 1, 0, -1};
    float side = facing == FACE_LEFT || facing == FACE_DOWN ? -1.0f : 1.0f;
    float scale = actor.height >= 20 ? 1.0f : .75f; /* 배율(scale): 초기값으로 actor.height >= 20 ? 1.0f : .75f 이용 */
    float hand_x = floorf(actor.x + actor.width * (.5f + side * .22f) + .5f);
    float hand_y = floorf(actor.y + actor.height * .62f + (float)bob[pose & 3] * (torch ? 1.0f : .5f) + .5f);
    int mirror = facing == FACE_LEFT; /* mirror: 초기값으로 facing == FACE_LEFT 이용 */
    float cell = GAME_CARRIED_CELL * scale;
    float anchor_x = (mirror ? GAME_CARRIED_CELL - spec->base_x : spec->base_x) * scale;
    result.destination = (Rectangle){hand_x - anchor_x, hand_y - spec->grip_y * scale, cell, cell}; /* result의 대상(destination): (Rectangle){hand_x - anchor_x, hand_y - spec->grip_y * scale, cell, cell} 저장 */
    int frame = ((int)floorf(fmaxf(0, time) * 9) + (int)(identity % 8u)) % GAME_FIRE_FRAMES;
    result.source =
        (Rectangle){(float)(frame * GAME_CARRIED_CELL), (float)(row * GAME_CARRIED_CELL), /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                    (float)(mirror ? -GAME_CARRIED_CELL : GAME_CARRIED_CELL), (float)GAME_CARRIED_CELL};
    float flame_x = mirror ? GAME_CARRIED_CELL - spec->flame_x : spec->flame_x;
    result.flame = /* float flame_x의 초기값·계산식을 이어 구성함 */
        (Vector2){result.destination.x + flame_x * scale, result.destination.y + spec->flame_y * scale};
    result.z = fmaxf(1, (foot - result.flame.y) / .9f);
    result.foot = foot; /* result의 foot: foot 저장 */
    result.row = row;
    result.behind = facing == FACE_UP;
    result.strength = clamp_unit(night) * (1 - smooth(indoor)); /* result의 힘(strength): clamp_unit 반환값 저장 */
    return result;
}
int game_carried_light(GameApp *app, uint32_t owner, uint32_t identity, int torch, int facing, int pose, /* carried 광원 관련 처리를 수행함 */
                       Rectangle actor, float foot, float indoor, int behind) {
    if (!app || !app->settings.gfx_enhanced || !app->assets.carried_lights.id)
        return 0; /* 0 반환 */
    GameCarriedPose p = game_carried_pose(identity, torch, facing, pose, actor, foot, indoor,
                                          game_gpu_darkness(app), app->session.visual_time);
    if (p.strength <= .001f || p.behind != behind) /* p.strength <= .001f || p.behind != behind 조건에 따라 분기함 */
        return 0;
    /* 해질녘에는 손에 든 등불이 함께 나타나고, 실내에 들어가면 인물과 같이 사라집니다. */
    Color tint = Fade(WHITE, p.strength);
    if (!game_gpu_lamp(app->assets.carried_lights, p.source, p.destination, tint, p.foot, p.z, owner))
        DrawTexturePro(app->assets.carried_lights, p.source, p.destination, (Vector2){0, 0}, 0, tint); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
    float phase = app->session.visual_time * 4.1f + (float)(identity % 251u) * .73f;
    float flicker = .96f + .025f * sinf(phase) + .015f * sinf(phase * 1.71f);
    game_gpu_local_light(owner, identity, p.flame.x, p.flame.y, p.z, torch ? 34.0f : 28.0f, /* GPU local 광원 처리에 game_gpu_local_light 함수를 이용함 */
                         torch ? (Color){255, 163, 68, 255} : (Color){255, 196, 116, 255},
                         p.strength * flicker * (torch ? .70f : .58f));
    return 1; /* 1 반환 */
}
void game_stationary_fire(GameApp *app, uint32_t owner, int row, Vector2 flame, float foot, float strength, /* stationary 불꽃 관련 처리를 수행함 */
                          int mirror) { /* game_stationary_fire 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!app || !app->settings.gfx_enhanced || !app->assets.stationary_fires.id || strength <= .001f ||
        row < 0 || row > 3)
        return; /* 현재 함수 처리를 끝냄 */
    const GameFireRow *spec = &GAME_STATIONARY_ROWS[row];
    int frame = ((int)floorf(fmaxf(0, app->session.visual_time) * 9) + (int)(owner % 8u)) % GAME_FIRE_FRAMES;
    float flame_x = mirror ? GAME_STATIONARY_CELL - spec->flame_x : spec->flame_x; /* 화염 가로좌표(flame_x): 초기값으로 mirror ? GAME_STATIONARY_CELL - spec->flame_x : spec->flame_x 이용 */
    Rectangle source = {(float)(frame * GAME_STATIONARY_CELL), (float)(row * GAME_STATIONARY_CELL),
                        (float)(mirror ? -GAME_STATIONARY_CELL : GAME_STATIONARY_CELL),
                        (float)GAME_STATIONARY_CELL}; /* Rectangle source의 초기값·계산식을 이어 구성함 */
    Rectangle destination = {floorf(flame.x - flame_x + .5f), floorf(flame.y - spec->flame_y + .5f),
                             (float)GAME_STATIONARY_CELL, (float)GAME_STATIONARY_CELL};
    float height = fmaxf(1, (foot - flame.y) / .9f); /* 높이(height): 초기값으로 1·(foot - flame.y) / .9f 중 큰 값 이용 */
    Color tint = Fade(WHITE, clamp_unit(strength));
    if (!game_gpu_lamp(app->assets.stationary_fires, source, destination, tint, foot, height, owner))
        DrawTexturePro(app->assets.stationary_fires, source, destination, (Vector2){0, 0}, 0, tint); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
}
