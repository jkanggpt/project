/* 원화에 맞춘 건물의 차폐 체적·개구부·굴뚝 기준점입니다. */
#ifndef CASTLE_SCENE_PROFILES_H
#define CASTLE_SCENE_PROFILES_H
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#include <castle_core.h>
enum GameSceneLightKind {
    GAME_SCENE_WINDOW, /* GAME_SCENE_WINDOW 열거 항목을 정의함 */
    GAME_SCENE_DOOR,
    GAME_SCENE_TORCH,
    GAME_SCENE_FURNACE, /* GAME_SCENE_FURNACE 열거 항목을 정의함 */
    GAME_SCENE_MAGIC,
    GAME_SCENE_BEACON,
    /* 인계 고정 불 원화를 땅 위에 세우는 드문 야영·검문·모임 자리입니다. */
    GAME_SCENE_BRAZIER,
    GAME_SCENE_CAMPFIRE /* GAME_SCENE_CAMPFIRE 열거 항목을 정의함 */
};
typedef struct GameSceneVolume {
    Vector3 center, extent; /* 3차원 벡터(center)·범위(extent) 저장 공간을 선언함 */
    int kind, contact;
} GameSceneVolume;
typedef struct GameSceneLight { /* GameSceneLight 구조체의 멤버 구성을 정의함 */
    Vector3 position;
    Vector2 screen;
    Color color; /* 색상(color) 저장 공간을 선언함 */
    float radius, strength, direction, cone;
    int kind; /* 종류(kind) 저장 공간을 선언함 */
} GameSceneLight;
typedef struct GameSceneChimney {
    Vector3 position, extent; /* 3차원 벡터(position)·범위(extent) 저장 공간을 선언함 */
    int smoke;
} GameSceneChimney;
typedef struct GameSceneProfile { /* GameSceneProfile 구조체의 멤버 구성을 정의함 */
    GameSceneVolume volumes[8];
    GameSceneLight lights[8];
    GameSceneChimney chimneys[3]; /* chimneys[3] 저장 공간을 선언함 */
    int volume_count, light_count, chimney_count;
    Rectangle ground;
    float front, wall_height, roof_height; /* front·성벽 높이(wall_height)·roof 높이(roof_height) 저장 공간을 선언함 */
} GameSceneProfile;
/* time은 등대 방향과 서로 다른 불빛 위상을 위한 시각 시간입니다. */
int game_scene_profile(const CoreBuildingView *building, Rectangle picture, float time, /* 장면 기준점 관련 처리를 수행함 */
                       GameSceneProfile *profile);
/* 원화에 그려진 창·불의 발광을 켤지 정합니다. 광원과 같은 점등 조건을 사용합니다. */
int game_scene_lit(const CoreBuildingView *building); /* game_scene_lit 함수의 인자·반환형을 선언함 */
int game_scene_profile_validate(void); /* game_scene_profile_validate 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
