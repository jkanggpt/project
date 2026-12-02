/* path.h — 화면 라이브러리에 의존하지 않는 가중치 격자 A* */
#ifndef CASTLE_GAME_PATH_H
#define CASTLE_GAME_PATH_H
#include <stdint.h> /* stdint.h의 선언을 이용함 */
typedef struct GamePath {
    int *cells;
    int count; /* 개수(count) 저장 공간을 선언함 */
    int capacity;
} GamePath;
typedef struct GamePathfinder { /* GamePathfinder 구조체의 멤버 구성을 정의함 */
    int *distance, *parent, *heap, *heap_index;
    unsigned char *closed;
    int capacity, heap_count, goal, width, normal_cost; /* 용량(capacity)·힙 개수(heap_count)·goal·너비(width)·법선 비용(normal_cost) 저장 공간을 선언함 */
} GamePathfinder;
void game_path_free(GamePath *path); /* game_path_free 함수의 인자·반환형을 선언함 */
void game_pathfinder_free(GamePathfinder *finder); /* game_pathfinder_free 함수의 인자·반환형을 선언함 */
/* 1 성공, 0 경로 없음, -1 메모리 부족. 성벽은 적에게만 비싼 통행 칸입니다. */
/* 적의 목표 (-1,-1)은 도달 가능한 가장 가까운 지도 외곽을 찾습니다. */
int game_path_find(GamePathfinder *finder, const uint8_t *cost, int width, int height, int sx, int sy, int tx, /* 이동경로 처리를 찾음 */
                   int ty, int enemy, GamePath *out);
int game_path_cost(uint8_t cost, int enemy); /* game_path_cost 함수의 인자·반환형을 선언함 */
#endif
