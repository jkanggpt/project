/* 게임 스냅숏을 공용 GPU 렌더러에 연결합니다. */
#ifndef CASTLE_GAME_GPU_BRIDGE_H
#define CASTLE_GAME_GPU_BRIDGE_H
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#include <stddef.h>
#include <stdint.h>
struct GameApp; /* GameApp 구조체의 멤버 구성을 정의함 */
struct CoreBuildingView;
typedef struct GameReviewStatus {
    const char *phase_name; /* 단계 이름(phase_name) 저장 공간을 선언함 */
    int view, lights, carried, casters;
    float azimuth, elevation;
    /* 날짜 시각 단계: 해(또는 달)의 나침반 방위(북 0°·동 90°)·고도는 위 azimuth/elevation 에 담깁니다. */
    int clock, day_of_year, moon;
    float minute, moon_illumination; /* 게임분(minute)·moon_illumination 저장 공간을 선언함 */
} GameReviewStatus;
void game_gpu_review_enable(int enabled); /* game_gpu_review_enable 함수의 인자·반환형을 선언함 */
/* phase: 0 밤, 1 새벽, 2 낮, 3 해질녘, 4 날짜 시각(계절·달을 화면용 시계로 넘겨 봄). view는 0~7 진단 보기입니다. */
void game_gpu_review_set(int phase, int view, float azimuth, float elevation); /* game_gpu_review_set 함수의 인자·반환형을 선언함 */
/* 날짜 시각 단계의 시계: 한 해 안의 날(0~47, 봄 첫날 0)과 분(0~1439). */
void game_gpu_review_clock(int day_of_year, float minute); /* game_gpu_review_clock 함수의 인자·반환형을 선언함 */
GameReviewStatus game_gpu_review_status(void); /* game_gpu_review_status 함수의 인자·반환형을 선언함 */
/* 성능 기록용 최신 GPU 단계 시간 합(비동기 질의 결과)과 자원 크기입니다. */
typedef struct GameGpuSample {
    double gpu_ms;
    unsigned long long timed_frame; /* game_gpu_review_status 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    size_t texture_bytes, buffer_bytes;
    int lights, casters, sprites, software;
    /* CPU 시간(ms): 세계 원화·광원 제출(begin~finish 직전), GPU 명령 기록(finish), 구름 계산 명령. */
    double submit_ms, render_ms, clouds_ms;
    char renderer[192];
} GameGpuSample; /* game_gpu_review_status 함수의 후속 인자·출력 버퍼 형식을 지정함 */
GameGpuSample game_gpu_sample(void); /* game_gpu_sample 함수의 인자·반환형을 선언함 */
void game_gpu_review_input(void); /* game_gpu_review_input 함수의 인자·반환형을 선언함 */
int game_gpu_review_view(void); /* game_gpu_review_view 함수의 인자·반환형을 선언함 */
int game_gpu_visual_minute(struct GameApp *app); /* game_gpu_visual_minute 함수의 인자·반환형을 선언함 */
/* 등불·창불을 켤 어둠 정도(0 낮 ~ 1 밤). 날짜에 따른 해 고도로 정하며 검수 장면은 고정 시각을 씁니다. */
float game_gpu_darkness(struct GameApp *app); /* game_gpu_darkness 함수의 인자·반환형을 선언함 */
int game_gpu_initialize(struct GameApp *app, const char *assets_directory); /* game_gpu_initialize 함수의 인자·반환형을 선언함 */
void game_gpu_shutdown(void); /* game_gpu_shutdown 함수의 인자·반환형을 선언함 */
void game_gpu_forget_dragon(void); /* game_gpu_forget_dragon 함수의 인자·반환형을 선언함 */
void game_gpu_new_world(void); /* game_gpu_new_world 함수의 인자·반환형을 선언함 */
/* 그림자·광원 제출 범위(세계 화소): 화면과 그림자 여유 256화소를 512화소 격자로 넓힌 사각형.
   이 밖의 나무·바위·건물은 차폐체·광원을 제출하지 않습니다. */
Rectangle game_gpu_cull_rect(void); /* game_gpu_cull_rect 함수의 인자·반환형을 선언함 */
int game_gpu_failed(void); /* game_gpu_failed 함수의 인자·반환형을 선언함 */
/* 매 프레임 창의 기본 대상·행렬·색 쓰기를 복원합니다. 클래식에도 적용합니다. */
void game_render_frame_begin(void); /* game_render_frame_begin 함수의 인자·반환형을 선언함 */
int game_gpu_begin(struct GameApp *app); /* game_gpu_begin 함수의 인자·반환형을 선언함 */
int game_gpu_finish(void); /* game_gpu_finish 함수의 인자·반환형을 선언함 */
int game_gpu_active(void); /* game_gpu_active 함수의 인자·반환형을 선언함 */
Camera2D game_gpu_camera(struct GameApp *app); /* game_gpu_camera 함수의 인자·반환형을 선언함 */
Camera2D game_gpu_screen_camera(struct GameApp *app); /* game_gpu_screen_camera 함수의 인자·반환형을 선언함 */
void game_gpu_overlay_begin(void); /* game_gpu_overlay_begin 함수의 인자·반환형을 선언함 */
void game_gpu_overlay_end(void); /* game_gpu_overlay_end 함수의 인자·반환형을 선언함 */
Vector2 game_gpu_canvas_size(void); /* game_gpu_canvas_size 함수의 인자·반환형을 선언함 */
void game_gpu_object(int material, uint32_t owner, float foot); /* game_gpu_object 함수의 인자·반환형을 선언함 */
/* 다음 원화의 구운 발광 배율(0~1). game_gpu_object가 1로 되돌립니다. */
void game_gpu_emission(float gate); /* game_gpu_emission 함수의 인자·반환형을 선언함 */
int game_gpu_decal(Texture2D texture, Rectangle source, Rectangle destination, Color tint, float angle); /* game_gpu_decal 함수의 인자·반환형을 선언함 */
int game_gpu_sprite(Texture2D texture, Rectangle source, Rectangle destination, Color tint); /* game_gpu_sprite 함수의 인자·반환형을 선언함 */
int game_gpu_floor_sprite(Texture2D texture, Rectangle source, Rectangle destination, Color tint, /* GPU 내림 스프라이트 관련 처리를 수행함 */
                          float angle);
Texture2D game_gpu_clouds(struct GameApp *app); /* game_gpu_clouds 함수의 인자·반환형을 선언함 */
int game_gpu_lamp(Texture2D atlas, Rectangle source, Rectangle destination, Color tint, float foot, /* game_gpu_lamp 함수의 처리 범위를 정의함 */
                  float height, uint32_t owner);
void game_gpu_local_light(uint32_t owner, uint32_t identity, float x, float y, float z, float radius, /* GPU local 광원 관련 처리를 수행함 */
                          Color color, float strength);
/* 등대 줄기처럼 움직이는 광원입니다. 손에 든 등불 수(검수 표시)에는 세지 않습니다. */
void game_gpu_moving_light(uint32_t owner, uint32_t identity, float x, float y, float z, float radius, /* GPU moving 광원 관련 처리를 수행함 */
                          Color color, float strength);
void game_gpu_building(struct GameApp *app, const struct CoreBuildingView *building, Rectangle picture); /* game_gpu_building 함수의 인자·반환형을 선언함 */
void game_gpu_prop(struct GameApp *app, int cell, int type); /* game_gpu_prop 함수의 인자·반환형을 선언함 */
void game_gpu_actor(uint32_t owner, float x, float foot, float width, float height); /* game_gpu_actor 함수의 인자·반환형을 선언함 */
void game_gpu_report(void); /* game_gpu_report 함수의 인자·반환형을 선언함 */
int game_gpu_transition_checkpoint(int first); /* game_gpu_transition_checkpoint 함수의 인자·반환형을 선언함 */
int game_gpu_validate(void); /* game_gpu_validate 함수의 인자·반환형을 선언함 */
unsigned int game_gpu_live_resources(void); /* game_gpu_validate 함수의 후속 인자·출력 버퍼 형식을 지정함 */
#endif
