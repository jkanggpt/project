/* lighting_lab.h — 실험 스프라이트와 그림자가 공유하는 월드 모양 */
#ifndef CASTLE_LIGHTING_LAB_H
#define CASTLE_LIGHTING_LAB_H
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#define LAB_CELL 384
#define LAB_SCALE 3.0f
#define LAB_ATLAS 1536 /* lab 아틀라스(LAB_ATLAS) 상수를 1536로 정의함 */
#define LAB_ANCHOR_X 64.0f
#define LAB_ANCHOR_Y 96.0f
#define LAB_MAX_MODEL 24 /* lab 최댓값 model(LAB_MAX_MODEL) 상수를 24로 정의함 */
#define LAB_MAX_OCCLUDERS 64
#define LAB_KIND_COUNT 16
/* RGB 법선은 월드 +X(오른쪽), +Y(지면 남쪽), +Z(높이)입니다. */
typedef enum LabKind {
    LAB_GRASS,
    LAB_STONE, /* LAB_STONE 열거 항목을 정의함 */
    LAB_DIRT,
    LAB_WATER,
    LAB_HOUSE, /* LAB_HOUSE 열거 항목을 정의함 */
    LAB_OPEN_HOUSE,
    LAB_NPC,
    LAB_TREE, /* LAB_TREE 열거 항목을 정의함 */
    LAB_ROCK,
    LAB_CRATE,
    LAB_TORCH, /* LAB_TORCH 열거 항목을 정의함 */
    LAB_WALL,
    LAB_NPC_STEP_A,
    LAB_NPC_STEP_B, /* LAB_NPC_STEP_B 열거 항목을 정의함 */
    LAB_NPC_STEP_C,
    LAB_BALL /* LAB_BALL 열거 항목을 정의함 */
} LabKind;
typedef struct LabPrimitive {
    Vector3 center, extent; /* 3차원 벡터(center)·범위(extent) 저장 공간을 선언함 */
    int shape, material, occluder; /* 0 상자, 1 타원체, 2 박공지붕 */
} LabPrimitive;
typedef struct LabHit {
    Vector3 position, normal; /* 3차원 벡터(position)·법선(normal) 저장 공간을 선언함 */
    float distance;
    int material; /* 재질(material) 저장 공간을 선언함 */
} LabHit;
int lab_model(int kind, LabPrimitive out[LAB_MAX_MODEL]); /* lab_model 함수의 인자·반환형을 선언함 */
int lab_intersect(const LabPrimitive *shape, Vector3 origin, Vector3 direction, float maximum, LabHit *hit); /* lab_intersect 함수의 인자·반환형을 선언함 */
int art_lighting_bake(const char *materials, const char *output); /* art_lighting_bake 함수의 인자·반환형을 선언함 */
int lab_geometry_check(void); /* lab_geometry_check 함수의 인자·반환형을 선언함 */
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
