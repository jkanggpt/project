/* GPU 자원과 장면 제출은 화면·게임 규칙에서 분리합니다. */
#ifndef CASTLE_GPU_H
#define CASTLE_GPU_H
#include "raylib.h"
#include <stddef.h>
#include <stdint.h>

typedef struct CastleGpu CastleGpu;
enum CastleGpuMaterial {
    GPU_MATERIAL_UNLIT,
    GPU_MATERIAL_BUILDING,
    GPU_MATERIAL_TREE,
    GPU_MATERIAL_ACTOR,
    GPU_MATERIAL_GRASS,
    GPU_MATERIAL_ROAD,
    GPU_MATERIAL_ROCK,
    GPU_MATERIAL_WATER,
    GPU_MATERIAL_TUFT
};
typedef struct CastleGpuSprite {
    float destination[4];
    float source[4];
    float tint[4];
    float normal_source[4];
    float shape[4];
    uint32_t tags[4];
    float contact_profile[4];
} CastleGpuSprite;
typedef struct CastleGpuCaster {
    float center[4];
    float extent[4];
    float contact[4];
    uint32_t tags[4];
    float contact_profile[4];
} CastleGpuCaster;
/* 광원 tags[2]의 하위 비트는 간략 차폐, tags[3]은 안정된 발광체 번호입니다. */
typedef struct CastleGpuLight {
    float position[4];
    float color[4];
    uint32_t tags[4];
} CastleGpuLight;
/* 건물 받침의 닳은 흙. rect는 세계 좌표 x,y,w,h, settings는 세기·문 x·문 y·종류(0 건물, 1 밭)입니다.
   점유 칸이 아니라 실제 받침 모양을 따르며 지형·길·물·눈 자료를 바꾸지 않습니다. */
typedef struct CastleGpuFootprint {
    float rect[4];
    float settings[4];
} CastleGpuFootprint;
typedef struct CastleGpuEmitter {
    float position[4];
    float settings[4];
} CastleGpuEmitter;
typedef struct CastleGpuFrame {
    int width, height, map_width, map_height;
    uint32_t world_seed;
    /* 0은 이전 비교 장면, 1~6은 세계 1단위를 한 논리 화소로 표시합니다. */
    int pixel_scale, natural;
    float origin[2], scale, time, delta;
    float sun[4], ambient, detail, grass_density;
    float smoke_scale;
    int sun_enabled, shadows, foliage, grass, water, smoke, view;
    int smoke_probe;
    int grass_limit;
    int reset_motion;
    /* 0은 맑음, 1은 짙은 구름·비입니다. 물의 햇빛 반짝임을 줄입니다. */
    float overcast;
    /* 1이면 움직이는 풀 묶음 대신 지면에 정지한 풀을 그립니다(멀리 본 상세 단계). */
    int static_grass;
    /* 1이면 가장 멀리 본 상세 단계: 그림자 캐시만 쓰고 구름은 2×2 화소로 계산합니다. */
    int low_detail;
    /* 비·눈 세기(0~1). 구름 단계가 화면 위에 빗줄기·눈송이를 그립니다. */
    float rain, snow;
    /* 방향광(해 또는 달)의 색과 세기. 세기가 0이면 예전 규칙(고도에 따른 해 색, 세기 1)을 씁니다. */
    float sun_color[3], sun_intensity;
    /* 해가 움직일 때 한 프레임에 다시 계산할 정적 그림자 청크의 최소 수(보이는 청크의 1/8보다 작으면 늘림).
       0이면 제한 없음(검사·실험실). */
    int cache_budget;
    /* 1이면 구름을 2×2 화소 묶음으로 계산하고 맨 위층을 생략합니다(그래픽 설정의 구름 세부 끔). */
    int simple_clouds;
    /* 1이면 그림자를 캐시(고정 차폐체의 해·가까운 고정 불빛)로만 계산합니다(그래픽 설정의 그림자 "간단"). */
    int simple_shadows;
} CastleGpuFrame;
typedef struct CastleGpuViewport {
    int width, height, scale;
    Rectangle destination;
    Vector2 origin;
} CastleGpuViewport;
CastleGpuViewport castle_gpu_viewport(const CastleGpuFrame *frame);
Vector2 castle_gpu_screen_to_world(const CastleGpuFrame *frame, Vector2 point);
Vector2 castle_gpu_world_to_screen(const CastleGpuFrame *frame, Vector2 point);
typedef struct CastleGpuStats {
    double fields_ms, geometry_ms, shadows_ms, lighting_ms, smoke_ms;
    size_t texture_bytes, buffer_bytes;
    unsigned int live_objects;
    int software, sprites, casters, lights, emitters, grass_instances, smoke_particles, tile_overflows;
    /* 검사 전용: 광원 목록 한도를 넘어 전체 순회로 처리한 칸 수입니다. */
    int light_overflows;
    int logical_width, logical_height, pixel_scale;
    uint64_t frames, timed_frames, timed_frame_id, static_updates;
} CastleGpuStats;
typedef struct CastleGpuDevice {
    char vendor[96], renderer[192], version[128];
    int software;
} CastleGpuDevice;

int castle_gpu_check_compute(void);
int castle_gpu_available(char *message, size_t bytes);
CastleGpuDevice castle_gpu_device(void);
CastleGpu *castle_gpu_create(void);
void castle_gpu_terrain_art(CastleGpu *gpu,Texture2D albedo,Texture2D normal,Texture2D surface);
void castle_gpu_scenery(CastleGpu *gpu, Texture2D atlas);
void castle_gpu_contact_policy(CastleGpu *gpu, Texture2D policy);
void castle_gpu_destroy(CastleGpu *gpu);
int castle_gpu_begin(CastleGpu *gpu, const CastleGpuFrame *frame);
int castle_gpu_sprite(CastleGpu *gpu, Texture2D texture, Texture2D normals, Texture2D surface,
                      const CastleGpuSprite *sprite);
int castle_gpu_caster(CastleGpu *gpu, const CastleGpuCaster *caster);
int castle_gpu_light(CastleGpu *gpu, const CastleGpuLight *light);
int castle_gpu_emitter(CastleGpu *gpu, const CastleGpuEmitter *emitter);
int castle_gpu_footprint(CastleGpu *gpu, const CastleGpuFootprint *footprint);
void castle_gpu_terrain(CastleGpu *gpu, const unsigned char *cells, int width, int height);
void castle_gpu_terrain_layers(CastleGpu *gpu, const unsigned char *cells, const unsigned char *extra, int width,
                               int height);
int castle_gpu_render(CastleGpu *gpu);
/* 창 출력 복구와 진단. 게임 상태나 GPU 세계 캐시는 바꾸지 않습니다. */
void castle_gpu_screen_reset(void);
void castle_gpu_screen_report(void);
Texture2D castle_gpu_clouds(CastleGpu *gpu, const unsigned char *visibility, int width, int height);
void castle_gpu_present(CastleGpu *gpu, Rectangle destination);
CastleGpuStats castle_gpu_stats(const CastleGpu *gpu);
Texture2D castle_gpu_output(const CastleGpu *gpu);
unsigned int castle_gpu_live_objects(void);
int castle_gpu_validate(CastleGpu *gpu);
int castle_gpu_validate_buffers(CastleGpu *gpu);
/* 아래 읽기 기능은 검사·진단 전용이며 일반 프레임에서 호출하지 않습니다. */
Texture2D castle_gpu_data_texture(const CastleGpu *gpu, int index);
int castle_gpu_validate_scenery(CastleGpu *gpu);
size_t castle_gpu_grass_snapshot(CastleGpu *gpu, uint32_t *seeds, size_t capacity);
#endif
