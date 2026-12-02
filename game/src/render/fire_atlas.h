/* 휴대 등불·고정 불 아틀라스의 칸 배치 규약입니다. 아트 도구가 이 기준점에 맞춰 굽고 검사하며
   게임은 같은 값으로 손·받침 위치와 광원 위치를 맞춥니다. 좌표는 칸 왼쪽 위 기준 세계 화소입니다. */
#ifndef CASTLE_GAME_FIRE_ATLAS_H
#define CASTLE_GAME_FIRE_ATLAS_H

typedef struct GameFireRow { /* GameFireRow 구조체의 멤버 구성을 정의함 */
    /* height: 굽기 후 내용 높이(화소). base: 받침·손잡이 끝의 칸 좌표. grip: 손이 잡는 높이.
       flame: 여덟 프레임 평균 불꽃 중심(광원 위치). */
    int height, base_x, base_y, grip_y;
    float flame_x, flame_y; /* 화염 가로좌표(flame_x)·화염 세로좌표(flame_y) 저장 공간을 선언함 */
} GameFireRow;

#define GAME_FIRE_FRAMES 8
#define GAME_CARRIED_CELL 16 /* 게임 carried 칸(GAME_CARRIED_CELL) 상수를 16로 정의함 */
enum GameCarriedRow { GAME_CARRIED_ROW_TORCH, GAME_CARRIED_ROW_FRONT, GAME_CARRIED_ROW_SIDE, GAME_CARRIED_ROW_BACK };
static const GameFireRow GAME_CARRIED_ROWS[4] = {
    {12, 8, 15, 12, 8.7f, 8.2f}, /* 게임 carried 행수(GAME_CARRIED_ROWS)의 순서에 맞춰 {12, 8, 15, 12, 8.7f, 8.2f} 초기 데이터를 배치함 */
    {9, 8, 15, 7, 8.5f, 12.9f},
    {9, 8, 15, 7, 7.5f, 13.0f},
    {9, 8, 15, 7, 7.9f, 12.5f}, /* 게임 carried 행수(GAME_CARRIED_ROWS)의 순서에 맞춰 {9, 8, 15, 7, 7.9f, 12.5f} 초기 데이터를 배치함 */
};

#define GAME_STATIONARY_CELL 24
enum GameStationaryRow { /* GameStationaryRow 열거형의 멤버 구성을 정의함 */
    GAME_STATIONARY_WALL_TORCH,
    GAME_STATIONARY_BRAZIER,
    GAME_STATIONARY_CAMPFIRE, /* GAME_STATIONARY_CAMPFIRE 열거 항목을 정의함 */
    GAME_STATIONARY_FURNACE
};
static const GameFireRow GAME_STATIONARY_ROWS[4] = { /* GAME_STATIONARY_ROWS[4]: 배열·구조체 초기 항목을 지정함 */
    {14, 12, 23, 23, 16.1f, 15.0f},
    {13, 12, 23, 23, 13.0f, 16.1f},
    {13, 12, 23, 23, 12.7f, 18.6f}, /* 게임 stationary 행수(GAME_STATIONARY_ROWS)의 순서에 맞춰 {13, 12, 23, 23, 12.7f, 18.6f} 초기 데이터를 배치함 */
    {8, 12, 23, 23, 12.6f, 21.1f},
};
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
