/* 실제 게임과 같은 GPU 경로로 원화·움직임·수명·성능을 검사합니다. */
#include "gpu.h"
#include "storage.h"
#include "platform.h" /* platform.h의 선언을 이용함 */
#include "raymath.h"
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
#ifndef CASTLE_GPU_ROOT /* CASTLE_GPU_ROOT 정의 여부로 중복 포함·환경 분기를 제어함 */
#define CASTLE_GPU_ROOT "."
#endif

typedef struct Lab { /* Lab 구조체의 멤버 구성을 정의함 */
    CastleGpu *gpu;
    Texture2D albedo, normal, surface, water, scenery, contact_policy, animal, bridge;
    CastleGpuFrame frame; /* 프레임(frame) 저장 공간을 선언함 */
    unsigned char terrain[64 * 64];
    int frames, benchmark, hidden, dense, lights, warmup, hud, overflow;
    int natural_scene; /* natural 장면(natural_scene) 저장 공간을 선언함 */
    int shadow_scene, probe_kind, flip_probe;
    int hidden_case;
    Vector2 center; /* 2차원 벡터(center) 저장 공간을 선언함 */
    unsigned int owner_prefix;
    const char *capture, *report;
    int capture_logical; /* capture_logical 저장 공간을 선언함 */
    char assets[GAME_PATH_BYTES];
    float azimuth, elevation, start_time, seconds;
    double elapsed_seconds; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    Font font;
} Lab;
typedef struct Sample { /* Sample 구조체의 멤버 구성을 정의함 */
    double wall, phase[5];
    int timed;
    uint64_t frame_id; /* 프레임 식별자(frame_id) 저장 공간을 선언함 */
} Sample;
static Texture2D texture(const Lab *lab, const char *relative) { /* texture: 정규화 좌표로 텍스처를 표본 추출함 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    if (!game_join_path(path, sizeof(path), lab->assets, relative))
        return (Texture2D){0};
    int count = 0; /* 개수(count): 초기값으로 0 이용 */
    unsigned char *bytes = game_read_bytes(path, &count);
    Image image = bytes ? LoadImageFromMemory(".png", bytes, count) : (Image){0};
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    Texture2D result = image.data ? LoadTextureFromImage(image) : (Texture2D){0};
    if (image.data)
        UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
    if (result.id)
        SetTextureFilter(result, TEXTURE_FILTER_POINT);
    return result; /* 텍스처(result) 반환 */
}
static float random_value(unsigned int seed) { /* 난수 값 관련 처리를 수행함 */
    seed ^= seed >> 16; /* 시드(seed): seed >> 16 비트를 반전함 */
    seed *= 0x7feb352du;
    seed ^= seed >> 15;
    return (seed & 0xffffu) / 65535.0f; /* (seed & 0xffffu) / 65535.0f 반환 */
}
static void sprite(Lab *lab, int kind, unsigned int owner, Rectangle source, Rectangle dest, float scale) { /* 스프라이트 관련 처리를 수행함 */
    if (owner) /* owner 조건에 따라 분기함 */
        owner |= lab->owner_prefix;
    CastleGpuSprite s = {0};
    s.destination[0] = dest.x; /* s.destination[0]: dest의 가로좌표(x) 저장 */
    s.destination[1] = dest.y;
    s.destination[2] = dest.width;
    s.destination[3] = dest.height; /* s.destination[3]: dest의 높이(height) 저장 */
    s.source[0] = source.x / lab->albedo.width;
    s.source[1] = source.y / lab->albedo.height;
    s.source[2] = source.width / lab->albedo.width; /* s.source[2]: source.width / lab->albedo.width 저장 */
    s.source[3] = source.height / lab->albedo.height;
    memcpy(s.normal_source, s.source, sizeof(s.source));
    for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
        s.tint[i] = 1;
    s.shape[0] = dest.y + dest.height;
    s.shape[1] = scale; /* s.shape[1]: 배율(scale) 저장 */
    s.shape[2] = 1.25f;
    s.tags[0] = owner;
    s.tags[1] = (unsigned int)kind; /* s.tags[1]: (unsigned int)kind 저장 */
    s.tags[2] = 1;
    s.tags[3] = owner * 7919;
    (void)castle_gpu_sprite(lab->gpu, lab->albedo, lab->normal, lab->surface, &s); /* castle GPU 스프라이트 처리에 castle_gpu_sprite 함수를 이용함 */
}
static void original_sprite(Lab *lab, Texture2D texture, int kind, unsigned int owner, Rectangle source, /* original 스프라이트 관련 처리를 수행함 */
                            Rectangle destination, int ground) { /* original_sprite 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    CastleGpuSprite s = {0};
    s.destination[0] = destination.x;
    s.destination[1] = destination.y; /* s.destination[1]: destination의 세로좌표(y) 저장 */
    s.destination[2] = destination.width;
    s.destination[3] = destination.height;
    s.source[0] = source.x / texture.width; /* s.source[0]: source.x / texture.width 저장 */
    s.source[1] = source.y / texture.height;
    s.source[2] = source.width / texture.width;
    s.source[3] = source.height / texture.height; /* s.source[3]: source.height / texture.height 저장 */
    for (int i = 0; i < 4; i++)
        s.tint[i] = 1;
    s.shape[0] = destination.y + destination.height; /* s.shape[0]: destination.y + destination.height 저장 */
    s.shape[1] = destination.height * .72f;
    s.tags[0] = owner;
    s.tags[1] = (uint32_t)kind; /* s.tags[1]: (uint32_t)kind 저장 */
    s.tags[2] = ground ? 2u : 0u;
    s.tags[3] = owner * 7919u;
    (void)castle_gpu_sprite(lab->gpu, texture, (Texture2D){0}, (Texture2D){0}, &s); /* castle GPU 스프라이트 처리에 castle_gpu_sprite 함수를 이용함 */
}
static void caster(Lab *lab, unsigned int owner, int dynamic, int kind, float x, float y, float z, float rx, /* 차폐체 관련 처리를 수행함 */
                   float ry, float rz, float opacity, int contact) { /* caster 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    owner |= lab->owner_prefix;
    CastleGpuCaster c = {{x, y, z, 0},
                         {rx, ry, rz, opacity}, /* 순서에 맞춰 {rx, ry, rz, opacity} 초기 데이터를 배치함 */
                         {x, y, rx, ry},
                         {owner, (unsigned int)dynamic, (unsigned int)kind, (unsigned int)contact},
                         {0}}; /* 순서에 맞춰 {0}} 초기 데이터를 배치함 */
    if (kind == 1) {
        c.contact[2] = rx;
        c.contact[3] = fmaxf(2, ry * .5f); /* c.contact[3]: 2·ry * .5f 중 큰 값 저장 */
    }
    (void)castle_gpu_caster(lab->gpu, &c); /* castle GPU 차폐체 처리에 castle_gpu_caster 함수를 이용함 */
}
static void dense_scene(Lab *lab) { /* dense 장면 관련 처리를 수행함 */
    memset(lab->terrain, 1, sizeof(lab->terrain)); /* lab의 지형(terrain) 메모리를 1으로 채움 */
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++)
            sprite(lab, GPU_MATERIAL_GRASS, 0, (Rectangle){32, 376, 256, 256}, /* 스프라이트 처리에 sprite 함수를 이용함 */
                   (Rectangle){x * 32.0f, y * 32.0f, 32, 32}, 0);
    for (int i = 0; i < 100; i++) {
        float x = 45 + (i % 10) * 96.0f, foot = 90 + (i / 10) * 88.0f; /* 가로좌표(x): 초기값으로 45 + (i % 10) * 96.0f, foot = 90 + (i / 10) * 88.0f 이용 */
        unsigned int owner = (unsigned int)i + 1;
        sprite(lab, 1, owner, (Rectangle){32, 30, 256, 282}, (Rectangle){x - 25, foot - 55, 50, 55},
               50.0f / 256); /* sprite 호출의 후속 인자를 지정함: 50.0f / 256) */
        caster(lab, owner, 0, 0, x, foot - 7, 15, 19, 7, 15, .94f, 1);
        caster(lab, owner, 0, 2, x, foot - 7, 30, 22, 9, 18, .94f, 0);
        if (i < 64) { /* i < 64 조건에 따라 분기함 */
            CastleGpuEmitter emitter = {{x + 14, foot - 8, 51, 0}, {(float)owner, 0, 0, 0}};
            (void)castle_gpu_emitter(lab->gpu, &emitter); /* castle_gpu_emitter 함수를 호출함 */
        }
        int cell_x = (int)(x / 16), cell_y = (int)(foot / 16);
        for (int yy = cell_y - 1; yy <= cell_y; yy++) /* int yy = cell_y - 1부터 yy <= cell_y 동안 반복함 */
            for (int xx = cell_x - 1; xx <= cell_x + 1; xx++)
                lab->terrain[yy * 64 + xx] = 0; /* lab->terrain[yy * 64 + xx]: 0 저장 */
    }
    for (int i = 0; i < 200; i++) {
        float x = 16 + random_value((unsigned int)i * 31 + 9) * 990, /* 가로좌표(x): 초기값으로 16 + random_value((unsigned int)i * 31 + 9) * 990 이용 */
              foot = 30 + random_value((unsigned int)i * 77 + 31) * 980;
        unsigned int owner = (unsigned int)i + 1000;
        sprite(lab, 2, owner, (Rectangle){352, 56, 256, 256}, (Rectangle){x - 19, foot - 38, 38, 38}, /* 스프라이트 처리에 sprite 함수를 이용함 */
               38.0f / 256);
        caster(lab, owner, 1, 1, x, foot, 22, 12, 7, 11, .78f, 3);
        caster(lab, owner, 0, 1, x, foot, 9, 2, 2, 9, .86f, 0); /* 차폐체 처리에 caster 함수를 이용함 */
    }
    for (int i = 0; i < 500; i++) {
        float x = 16 + random_value((unsigned int)i * 69 + 17) * 990, /* 가로좌표(x): 초기값으로 16 + random_value((unsigned int)i * 69 + 17) * 990 이용 */
              foot = 30 + random_value((unsigned int)i * 41 + 51) * 980;
        x += floorf(sinf(lab->frame.time * .7f + i) * 5);
        unsigned int owner = (unsigned int)i + 2000; /* owner: 초기값으로 (unsigned int)i + 2000 이용 */
        sprite(lab, 3, owner, (Rectangle){656, 24, 288, 288}, (Rectangle){x - 9, foot - 18, 18, 18},
               18.0f / 288);
        caster(lab, owner, 1, 1, x, foot, 8, 3, 2, 8, .84f, 1); /* 차폐체 처리에 caster 함수를 이용함 */
    }
    for (int i = 0; i < lab->lights; i++) {
        CastleGpuLight light = { /* 광원(light): 배열·구조체 초기 항목을 지정함 */
            {128 + (i % 4) * 256.0f, 128 + (i / 4) * 256.0f, 38, 130}, {1.12f, .67f, .28f, .8f}, {0}};
        (void)castle_gpu_light(lab->gpu, &light); /* castle GPU 광원 처리에 castle_gpu_light 함수를 이용함 */
    }
    castle_gpu_terrain(lab->gpu, lab->terrain, 64, 64); /* castle GPU 지형 처리에 castle_gpu_terrain 함수를 이용함 */
}
static void shadow_scene(Lab *lab) { /* 그림자 장면 관련 처리를 수행함 */
    memset(lab->terrain, 1, sizeof(lab->terrain)); /* lab의 지형(terrain) 메모리를 1으로 채움 */
    Rectangle source = lab->probe_kind == GPU_MATERIAL_TREE    ? (Rectangle){352, 56, 256, 256}
                       : lab->probe_kind == GPU_MATERIAL_ACTOR ? (Rectangle){656, 24, 288, 288}
                                                               : (Rectangle){672, 376, 256, 256}; /* memset 호출의 후속 인자를 지정함: : (Rectangle){672, 376, 256, 256} */
    float size = lab->probe_kind == GPU_MATERIAL_TREE    ? 96.0f
                 : lab->probe_kind == GPU_MATERIAL_ACTOR ? 48.0f
                                                         : 80.0f; /* memset 호출의 후속 인자를 지정함: : 80.0f */
    float normal_scale = size / source.width;
    if (lab->flip_probe) {
        source.x += source.width; /* source의 가로좌표(x): source의 너비(width) 더함 */
        source.width = -source.width;
    }
    sprite(lab, lab->probe_kind, 1, source, (Rectangle){256 - size * .5f, 224 - size, size, size}, /* 스프라이트 처리에 sprite 함수를 이용함 */
           normal_scale);
    if (lab->probe_kind == GPU_MATERIAL_TREE) {
        caster(lab, 1, 1, 1, 256, 224, 45, 31, 18, 22, .78f, 3); /* 차폐체 처리에 caster 함수를 이용함 */
        caster(lab, 1, 0, 1, 256, 224, 18, 4, 4, 18, .86f, 0);
    } else if (lab->probe_kind == GPU_MATERIAL_ACTOR)
        caster(lab, 1, 1, 1, 256, 224, 18, 7.6f, 5, 18, .84f, 1); /* 차폐체 처리에 caster 함수를 이용함 */
    else
        caster(lab, 1, 0, 1, 256, 224, 17, 26, 14, 17, .92f, 1);
    if (!lab->frame.sun_enabled) { /* !lab->frame.sun_enabled 조건에 따라 분기함 */
        CastleGpuLight light = {{256, 304, 80, 220}, {1.12f, .73f, .36f, 1}, {0}};
        (void)castle_gpu_light(lab->gpu, &light); /* castle GPU 광원 처리에 castle_gpu_light 함수를 이용함 */
    }
    castle_gpu_terrain(lab->gpu, lab->terrain, lab->frame.map_width, lab->frame.map_height); /* castle GPU 지형 처리에 castle_gpu_terrain 함수를 이용함 */
}
static void natural_scene(Lab *lab) { /* natural 장면 관련 처리를 수행함 */
    memset(lab->terrain, 1, sizeof(lab->terrain)); /* lab의 지형(terrain) 메모리를 1으로 채움 */
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < 64; x++) {
            float px = x * 16.0f + 8, py = y * 16.0f + 8; /* px: 초기값으로 x * 16.0f + 8, py = y * 16.0f + 8 이용 */
            if ((px - 584) * (px - 584) + (py - 320) * (py - 320) < 88 * 88 ||
                (px - 648) * (px - 648) + (py - 280) * (py - 280) < 52 * 52)
                lab->terrain[y * 64 + x] = 2; /* lab->terrain[y * 64 + x]: 2 저장 */
            if ((y == 22 && x >= 24 && x <= 30) || (x == 30 && y >= 19 && y <= 24))
                lab->terrain[y * 64 + x] = 4;
            if (x >= 26 && x <= 29 && y >= 18 && y <= 19) /* x >= 26 && x <= 29 && y >= 18 && y <= 19 조건에 따라 분기함 */
                lab->terrain[y * 64 + x] = 16;
            if (y == 20 && x >= 30 && x <= 42)
                lab->terrain[y * 64 + x] |= 64u; /* lab->terrain[y * 64 + x]: 64u 비트 표식을 합침 */
        }
    for (int x = 31; x <= 41; x++)
        original_sprite(lab, lab->bridge, 5, 0, (Rectangle){(float)(x % 4) * 128, 0, 128, 128}, /* original 스프라이트 처리에 original_sprite 함수를 이용함 */
                        (Rectangle){x * 16.0f, 320, 16, 16}, 1);
    sprite(lab, 1, 1, (Rectangle){32, 30, 256, 282}, (Rectangle){416, 249.5f, 64, 70.5f}, .25f);
    caster(lab, 1, 0, 0, 448, 315, 18, 24, 7, 18, .94f, 1); /* 차폐체 처리에 caster 함수를 이용함 */
    caster(lab, 1, 0, 2, 448, 315, 36, 28, 10, 20, .94f, 0);
    caster(lab, 1, 0, 0, 466, 309, 58, 3, 3, 9, .94f, 0);
    CastleGpuEmitter emitter = {{466, 309, 67, 0}, {1, 0, 0, 0}}; /* emitter: 배열·구조체 초기 항목을 지정함 */
    (void)castle_gpu_emitter(lab->gpu, &emitter);
    sprite(lab, 2, 2, (Rectangle){352, 56, 256, 256}, (Rectangle){490.5f, 213, 43, 43}, 43.0f / 256);
    caster(lab, 2, 1, 1, 512, 256, 23, 14, 8, 12, .78f, 3); /* 차폐체 처리에 caster 함수를 이용함 */
    caster(lab, 2, 0, 1, 512, 256, 10, 2, 2, 10, .86f, 0);
    sprite(lab, 6, 3, (Rectangle){672, 376, 256, 256}, (Rectangle){490, 340, 28, 28}, 28.0f / 256);
    caster(lab, 3, 0, 1, 504, 368, 6, 9, 5, 6, .92f, 1); /* 차폐체 처리에 caster 함수를 이용함 */
    sprite(lab, 6, 4, (Rectangle){672, 376, 256, 256}, (Rectangle){579, 294, 26, 26}, 26.0f / 256);
    caster(lab, 4, 0, 1, 592, 320, 6, 8, 5, 6, .92f, 1);
    float walker = 464 + floorf(sinf(lab->frame.time * .55f) * 16); /* walker: 초기값으로 464 + floorf(sinf(lab->frame.time * .55f) * 16) 이용 */
    sprite(lab, 3, 5, (Rectangle){656, 24, 288, 288}, (Rectangle){walker - 12, 320, 24, 24}, 24.0f / 288);
    caster(lab, 5, 1, 1, walker, 344, 9, 3.8f, 2.5f, 9, .84f, 1);
    original_sprite(lab, lab->animal, 3, 6, (Rectangle){96, 192, 96, 96}, (Rectangle){423, 366, 18, 18}, 0); /* original 스프라이트 처리에 original_sprite 함수를 이용함 */
    caster(lab, 6, 1, 1, 432, 384, 6, 4, 2.5f, 6, .84f, 1);
    /* 작은 나무 군락도 같은 원화와 월드 씨앗을 씁니다. */
    for (int i = 0; i < 12; i++) {
        float x = 338 + random_value((unsigned int)i * 73 + 9) * 104;
        float y = 210 + random_value((unsigned int)i * 37 + 5) * 45; /* 세로좌표(y): 초기값으로 210 + random_value((unsigned int)i * 37 + 5) * 45 이용 */
        unsigned int id = (unsigned int)i + 20;
        sprite(lab, 2, id, (Rectangle){352, 56, 256, 256}, (Rectangle){x - 21, y - 43, 43, 43}, 43.0f / 256);
        caster(lab, id, 1, 1, x, y, 23, 14, 8, 12, .78f, 3); /* 차폐체 처리에 caster 함수를 이용함 */
        caster(lab, id, 0, 1, x, y, 10, 2, 2, 10, .86f, 0);
    }
    for (int i = 0; i < lab->lights; i++) { /* int i = 0부터 i < lab->lights 동안 반복함 */
        const float positions[4][4] = {
            {428, 322, 16, 96}, {468, 322, 16, 96}, {480, 352, 24, 112}, {560, 288, 20, 80}};
        CastleGpuLight light = {0}; /* 광원(light): 모든 필드를 0으로 초기화함 */
        memcpy(light.position, positions[i % 4], sizeof(light.position));
        light.color[0] = i % 4 == 3 ? .41f : 1.12f;
        light.color[1] = i % 4 == 3 ? .76f : .73f; /* light.color[1]: i % 4 == 3 ? .76f : .73f 저장 */
        light.color[2] = i % 4 == 3 ? .72f : .36f;
        light.color[3] = lab->frame.sun_enabled ? .08f : .95f;
        light.tags[0] = i % 4 < 2 ? 1u : 0u; /* light.tags[0]: i % 4 < 2 ? 1u : 0u 저장 */
        (void)castle_gpu_light(lab->gpu, &light);
    }
    if (lab->hidden_case) /* lab->hidden_case 조건에 따라 분기함 */
        for (int y = 0; y < 40; y++)
            for (int x = 36; x < 64; x++)
                lab->terrain[y * 64 + x] = (unsigned char)(128 | (lab->hidden_case == 1 ? 2 : 4)); /* lab->terrain[y * 64 + x]: (unsigned char)(128 | (lab->hidden_case == 1 ? 2 : 4)) 저장 */
    castle_gpu_terrain(lab->gpu, lab->terrain, 64, 40);
}
static void submit(Lab *lab) { /* submit 함수의 처리 범위를 정의함 */
    lab->frame.sun[0] = cosf(lab->azimuth * DEG2RAD) * cosf(lab->elevation * DEG2RAD);
    lab->frame.sun[1] = sinf(lab->azimuth * DEG2RAD) * cosf(lab->elevation * DEG2RAD);
    lab->frame.sun[2] = sinf(lab->elevation * DEG2RAD); /* lab->frame.sun[2]: 사인 값 저장 */
    lab->frame.sun[3] = lab->elevation;
    (void)castle_gpu_begin(lab->gpu, &lab->frame);
    if (lab->shadow_scene) { /* lab->shadow_scene 조건에 따라 분기함 */
        shadow_scene(lab);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (lab->frame.smoke_probe) {
        memset(lab->terrain, 1, sizeof(lab->terrain)); /* lab의 지형(terrain) 메모리를 1으로 채움 */
        castle_gpu_terrain(lab->gpu, lab->terrain, lab->frame.map_width, lab->frame.map_height);
        CastleGpuEmitter emitter = {{480, 344, 44, 0}, {1, 0, 0, 0}};
        (void)castle_gpu_emitter(lab->gpu, &emitter); /* castle_gpu_emitter 함수를 호출함 */
        return;
    }
    if (lab->dense) { /* lab->dense 조건에 따라 분기함 */
        dense_scene(lab);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (lab->natural_scene) {
        natural_scene(lab); /* natural 장면 처리에 natural_scene 함수를 이용함 */
        return;
    }
    memset(lab->terrain, 1, sizeof(lab->terrain)); /* lab의 지형(terrain) 메모리를 1으로 채움 */
    for (int y = 0; y < 10; y++)
        for (int x = 0; x < 16; x++) {
            int road = y == 8 || (x == 4 && y >= 6 && y <= 8); /* 도로(road): 초기값으로 y == 8 || (x == 4 && y >= 6 && y <= 8) 이용 */
            int pond = ((x - 9) * (x - 9) * 3 + (y - 2) * (y - 2) * 4) < 17;
            Rectangle source = road ? (Rectangle){352, 376, 256, 256} : (Rectangle){32, 376, 256, 256};
            if (pond) { /* pond 조건에 따라 분기함 */
                CastleGpuSprite s = {0};
                s.destination[0] = x * 32.0f;
                s.destination[1] = y * 32.0f; /* s.destination[1]: y * 32.0f 저장 */
                s.destination[2] = 32;
                s.destination[3] = 32;
                s.source[0] = (x % 4) * 64.0f / lab->water.width; /* s.source[0]: (x % 4) * 64.0f / lab->water.width 저장 */
                s.source[1] = 640.0f / lab->water.height;
                s.source[2] = 64.0f / lab->water.width;
                s.source[3] = 64.0f / lab->water.height; /* s.source[3]: 64.0f / lab->water.height 저장 */
                for (int i = 0; i < 4; i++)
                    s.tint[i] = 1;
                s.tags[1] = GPU_MATERIAL_WATER; /* s.tags[1]: GPU 재질 물(GPU_MATERIAL_WATER) 저장 */
                (void)castle_gpu_sprite(lab->gpu, lab->water, (Texture2D){0}, (Texture2D){0}, &s);
            } else
                sprite(lab, road ? 5 : 4, 0, source, (Rectangle){x * 32.0f, y * 32.0f, 32, 32}, 0); /* 스프라이트 처리에 sprite 함수를 이용함 */
            if (road || pond)
                for (int yy = y * 2; yy < y * 2 + 2; yy++)
                    for (int xx = x * 2; xx < x * 2 + 2; xx++) /* int xx = x * 2부터 xx < x * 2 + 2 동안 반복함 */
                        lab->terrain[yy * 32 + xx] = pond ? 2 : 0;
        }
    sprite(lab, 1, 1, (Rectangle){32, 30, 256, 282}, (Rectangle){387, 55, 86, 95}, 86.0f / 256); /* 스프라이트 처리에 sprite 함수를 이용함 */
    sprite(lab, 2, 2, (Rectangle){352, 56, 256, 256}, (Rectangle){288, 84, 128, 128}, .5f);
    sprite(lab, 1, 3, (Rectangle){32, 30, 256, 282}, (Rectangle){88, 59, 144, 159}, 144.0f / 256);
    sprite(lab, 3, 4, (Rectangle){656, 24, 288, 288}, (Rectangle){231, 230, 42, 42}, 42.0f / 288); /* 스프라이트 처리에 sprite 함수를 이용함 */
    sprite(lab, 6, 5, (Rectangle){672, 376, 256, 256}, (Rectangle){388, 200, 80, 80}, 80.0f / 256);
    sprite(lab, 3, 6, (Rectangle){656, 24, 288, 288}, (Rectangle){53, 248, 38, 38}, 38.0f / 288);
    for (int y = 11; y < 14; y++) /* int y = 11부터 y < 14 동안 반복함 */
        for (int x = 6; x < 13; x++)
            lab->terrain[y * 32 + x] = 0;
    for (int y = 7; y < 10; y++) /* int y = 7부터 y < 10 동안 반복함 */
        for (int x = 25; x < 29; x++)
            lab->terrain[y * 32 + x] = 0;
    castle_gpu_terrain(lab->gpu, lab->terrain, 32, 20); /* castle GPU 지형 처리에 castle_gpu_terrain 함수를 이용함 */
    caster(lab, 1, 0, 0, 430, 139, 24, 32, 11, 24, .94f, 1);
    caster(lab, 1, 0, 2, 430, 139, 48, 38, 15, 30, .94f, 0);
    caster(lab, 1, 0, 0, 452, 132, 81, 4, 4, 13, .94f, 0); /* 차폐체 처리에 caster 함수를 이용함 */
    caster(lab, 2, 1, 1, 352, 212, 64, 42, 24, 32, .78f, 3);
    caster(lab, 2, 0, 1, 352, 212, 24, 5, 5, 24, .86f, 0);
    caster(lab, 3, 0, 0, 160, 200, 40, 54, 18, 40, .94f, 1); /* 차폐체 처리에 caster 함수를 이용함 */
    caster(lab, 3, 0, 2, 160, 200, 80, 64, 24, 50, .94f, 0);
    caster(lab, 3, 0, 0, 201, 192, 131, 7, 7, 17, .94f, 0);
    caster(lab, 4, 1, 1, 252, 272, 16, 6, 4, 16, .84f, 1); /* 차폐체 처리에 caster 함수를 이용함 */
    caster(lab, 5, 0, 1, 428, 280, 17, 26, 14, 17, .92f, 1);
    caster(lab, 6, 1, 1, 72, 286, 14, 5.5f, 3.8f, 14, .84f, 1);
    const float lamps[4][4] = { /* const float lamps[4][4]: 배열·구조체 초기 항목을 지정함 */
        {116, 224, 44, 115}, {198, 224, 44, 115}, {405, 153, 26, 80}, {454, 153, 26, 80}};
    for (int k = 0; k < lab->lights; k++) {
        CastleGpuLight light = {0}; /* 광원(light): 모든 필드를 0으로 초기화함 */
        memcpy(light.position, lamps[k % 4], sizeof(light.position));
        light.position[0] += (k / 4) * 18.0f;
        light.color[0] = 1.12f; /* light.color[0]: 1.12f 저장 */
        light.color[1] = .67f;
        light.color[2] = .28f;
        light.color[3] = .72f * fminf(1, fmaxf(0, (.55f - lab->frame.ambient) / .4f)); /* light.color[3]: .72f * fminf(1, fmaxf(0, (.55f - lab->frame.ambient) / .4f)) 저장 */
        light.tags[0] = (unsigned int)(k % 4 < 2 ? 3 : 1) | lab->owner_prefix;
        (void)castle_gpu_light(lab->gpu, &light); /* castle GPU 광원 처리에 castle_gpu_light 함수를 이용함 */
    }
    CastleGpuEmitter emitter = {{201, 192, 148, 0}, {0}};
    emitter.settings[0] = 1; /* emitter.settings[0]: 1 저장 */
    (void)castle_gpu_emitter(lab->gpu, &emitter);
    emitter.position[0] = 452;
    emitter.position[1] = 140; /* emitter.position[1]: 140 저장 */
    emitter.position[2] = 94;
    emitter.settings[0] = 2;
    (void)castle_gpu_emitter(lab->gpu, &emitter); /* castle_gpu_emitter 함수를 호출함 */
    if (lab->overflow)
        for (int i = 0; i < 256; i++)
            caster(lab, (unsigned int)i + 10000, 1, 1, 300, 250, 10, 2, 2, 10, 0, 0); /* 차폐체 처리에 caster 함수를 이용함 */
}
static Image test_frame(Lab *lab, float time) { /* test_frame의 회귀 검증 절차를 정의함 */
    lab->frame.time = time; /* lab->frame.time: 시간(time) 저장 */
    lab->frame.delta = .05f;
    submit(lab);
    BeginDrawing(); /* 화면 프레임 그리기를 시작함 */
    int okay = castle_gpu_render(lab->gpu);
    EndDrawing();
    if (!okay) /* okay 중 0 또는 널인 값이 있는지 확인함 */
        return (Image){0};
    Image image = LoadImageFromTexture(castle_gpu_output(lab->gpu));
    ImageFlipVertical(&image); /* ImageFlipVertical 함수를 호출함 */
    ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return image; /* 이미지(image) 반환 */
}
static int different_pixels(Image a, Image b, Rectangle region) { /* different 화소목록 관련 처리를 수행함 */
    if (!a.data || !b.data || a.width != b.width || a.height != b.height) /* !a.data || !b.data || a.width != b.width || a.height != b.height 조건에 따라 분기함 */
        return -1;
    int count = 0;
    for (int y = (int)region.y; y < (int)(region.y + region.height); y++) /* int y = (int)region.y부터 y < (int)(region.y + region.height) 동안 반복함 */
        for (int x = (int)region.x; x < (int)(region.x + region.width); x++) {
            size_t i = (size_t)y * a.width + x;
            count += memcmp(&((Color *)a.data)[i], &((Color *)b.data)[i], sizeof(Color)) != 0; /* 개수(count): memcmp(&((Color *)a.data)[i], &((Color *)b.data)[i], sizeof(Color)) != 0 더함 */
        }
    return count; /* 개수(count) 반환 */
}
static Image data_image(Lab *lab, int index) { /* 데이터 이미지 관련 처리를 수행함 */
    Image image = LoadImageFromTexture(castle_gpu_data_texture(lab->gpu, index)); /* 이미지(image): 초기값으로 LoadImageFromTexture 반환값 이용 */
    if (image.data) {
        ImageFlipVertical(&image);
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    }
    return image; /* 이미지(image) 반환 */
}
static int check_shadow_cut(Lab *lab) { /* 그림자 절단 처리를 검사함 */
    int errors = 0; /* 오류수(errors): 초기값으로 0 이용 */
    lab->shadow_scene = lab->frame.natural = 1;
    lab->frame.width = 512;
    lab->frame.height = 320; /* lab->frame.height: 320 저장 */
    lab->frame.pixel_scale = 1;
    lab->frame.map_width = 32;
    lab->frame.map_height = 20; /* lab->frame.map_height: 20 저장 */
    lab->frame.scale = 1;
    lab->frame.origin[0] = lab->frame.origin[1] = 0;
    lab->frame.foliage = lab->frame.grass = lab->frame.water = lab->frame.smoke = 0; /* lab->frame.foliage: lab->frame.grass = lab->frame.water = lab->frame.smoke = 0 저장 */
    lab->frame.shadows = 1;
    lab->elevation = 65;
    const int kinds[3] = {GPU_MATERIAL_ROCK, GPU_MATERIAL_ACTOR, GPU_MATERIAL_TREE}; /* kinds[3]: 배열·구조체 초기 항목을 지정함 */
    const char *names[3] = {"rock", "actor", "tree"};
    for (int object = 0; object < 3; object++)
        for (int flip = 0; flip < 2; flip++) { /* int flip = 0부터 flip < 2 동안 반복함 */
            lab->probe_kind = kinds[object];
            lab->flip_probe = flip;
            for (int light = 0; light < 5; light++) { /* int light = 0부터 light < 5 동안 반복함 */
                lab->azimuth = light == 1 ? 270.0f : light == 3 ? 45.0f : light == 4 ? 135.0f : 90.0f;
                lab->frame.sun_enabled = light != 2;
                lab->frame.view = light == 2 ? 4 : 3; /* lab->frame.view: light == 2 ? 4 : 3 저장 */
                Image shadow = test_frame(lab, 0), owner = data_image(lab, 3);
                if (!shadow.data || !owner.data) {
                    errors++; /* 오류수(errors)를 1 증가시킴 */
                    UnloadImage(shadow);
                    UnloadImage(owner);
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                }
                int leaked = 0, cast = 0, joined = 0, columns = 0;
                float size = object == 2 ? 96.0f : object == 1 ? 48.0f : 80.0f; /* 크기(size): 초기값으로 object == 2 ? 96.0f : object == 1 ? 48.0f : 80.0f 이용 */
                float strip = object == 2 ? .12f : object == 1 ? .20f : .40f;
                int global_front = -1;
                for (int y = 0; y < owner.height; y++) /* int y = 0부터 y < owner.height 동안 반복함 */
                    for (int x = 0; x < owner.width; x++) {
                        Color c = ((Color *)owner.data)[(size_t)y * owner.width + x];
                        if ((c.r || c.g || c.b || c.a) && y > global_front) /* (c.r || c.g || c.b || c.a) && y > global_front 조건에 따라 분기함 */
                            global_front = y;
                    }
                for (int x = 0; x < owner.width; x++) { /* int x = 0부터 x < owner.width 동안 반복함 */
                    int front = -1;
                    for (int y = 0; y < owner.height; y++) {
                        Color c = ((Color *)owner.data)[(size_t)y * owner.width + x]; /* 색상(c): 초기값으로 ((Color *)owner.data)[(size_t)y * owner.width + x] 이용 */
                        if (c.r || c.g || c.b || c.a)
                            front = y; /* front: 세로좌표(y) 저장 */
                    }
                    if (front < 224 - size * strip || (object == 1 && front < global_front - 2))
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    columns++;
                    for (int y = front + 1; y <= front + 14 && y < shadow.height; y++) {
                        Color c = ((Color *)shadow.data)[(size_t)y * shadow.width + x]; /* 색상(c): 초기값으로 ((Color *)shadow.data)[(size_t)y * shadow.width + x] 이용 */
                        int dark = c.r < 240;
                        if (light == 0 && y >= front + 2) {
                            if (dark && leaked < 4) /* dark && leaked < 4 조건에 따라 분기함 */
                                fprintf(stderr, "GPU SHADOW LEAK: kind=%s flip=%d x=%d y=%d front=%d value=%d\n",
                                        names[object], flip, x, y, front, c.r);
                            leaked += dark; /* leaked: dark 더함 */
                        }
                        if (light == 1) {
                            cast += dark; /* cast: dark 더함 */
                            if (y <= front + 2)
                                joined += dark; /* joined: dark 더함 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                /* 비스듬한 광선은 이웃 지지점의 그림자를 옆 열로 옮길 수 있습니다. */
                if (light >= 2)
                    for (int x = (int)(256 - size * .5f); x < (int)(256 + size * .5f); x++)
                        for (int y = global_front + 2; y <= global_front + 14 && y < shadow.height; y++) /* int y = global_front + 2부터 y <= global_front + 14 && y < shadow.height 동안 반복함 */
                            leaked += ((Color *)shadow.data)[(size_t)y * shadow.width + x].r < 240;
                errors += columns == 0 || leaked != 0 || (light == 1 && (cast < 8 || joined < 4));
                printf("GPU SHADOW CUT: object=%s flip=%d light=%s columns=%d front_leaks=%d cast=%d " /* 콘솔에 서식 문자열을 출력함 */
                       "joined=%d\n",
                       names[object], flip,
                       light == 0   ? "sun-front" /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                       : light == 1 ? "sun-back"
                       : light == 2 ? "point-front"
                       : light == 3 ? "sun-left-front" /* 삼항 조건식의 조건별 대체값을 이어 선택함 */
                                    : "sun-right-front",
                       columns, leaked, cast, joined);
                UnloadImage(shadow); /* CPU 이미지 메모리를 해제함 */
                UnloadImage(owner); /* CPU 이미지 메모리를 해제함 */
            }
        }
    errors += castle_gpu_validate(lab->gpu); /* 오류수(errors): castle_gpu_validate 반환값 더함 */
    printf("GPU SHADOW CUT CHECK: errors=%d\n", errors);
    return errors != 0; /* errors != 0 반환 */
}
static Rectangle occupied_bounds(Image image, int *pixels) { /* occupied 경계 관련 처리를 수행함 */
    int x0 = image.width, y0 = image.height, x1 = -1, y1 = -1; /* x0: 초기값으로 image.width, y0 = image.height, x1 = -1, y1 = -1 이용 */
    *pixels = 0;
    for (int y = 0; y < image.height; y++)
        for (int x = 0; x < image.width; x++) { /* int x = 0부터 x < image.width 동안 반복함 */
            Color c = ((Color *)image.data)[(size_t)y * image.width + x];
            if (!c.a)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            if (x < x0)
                x0 = x;
            if (y < y0) /* y < y0 조건에 따라 분기함 */
                y0 = y;
            if (x > x1)
                x1 = x; /* x1: 가로좌표(x) 저장 */
            if (y > y1)
                y1 = y;
            (*pixels)++; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        }
    return (Rectangle){(float)x0, (float)y0, (float)(x1 - x0 + 1), (float)(y1 - y0 + 1)}; /* (Rectangle){(float)x0, (float)y0, (float)(x1 - x0 + 1), (float)(y1 - y0 +… 반환 */
}
typedef struct GrassPriority {
    uint32_t seed, priority, rank; /* 시드(seed)·priority·등급(rank) 저장 공간을 선언함 */
} GrassPriority;
static uint32_t seed_hash(uint32_t seed) { /* 시드 해시 관련 처리를 수행함 */
    seed ^= seed >> 16; /* 시드(seed): seed >> 16 비트를 반전함 */
    seed *= 0x7feb352du;
    seed ^= seed >> 15;
    seed *= 0x846ca68bu; /* 시드(seed): 0x846ca68bu 곱함 */
    return seed ^ (seed >> 16);
}
static int priority_order(const void *a, const void *b) { /* priority_order 함수의 처리 범위를 정의함 */
    const GrassPriority *x = a, *y = b;
    if (x->priority != y->priority)
        return x->priority < y->priority ? -1 : 1; /* x->priority < y->priority ? -1 : 1 반환 */
    return x->rank < y->rank ? -1 : x->rank > y->rank;
}
static int seed_order(const void *a, const void *b) { /* 시드 order 관련 처리를 수행함 */
    uint32_t x = *(const uint32_t *)a, y = *(const uint32_t *)b;
    return x < y ? -1 : x > y; /* x < y ? -1 : x > y 반환 */
}
static int sample_order(const void *a, const void *b) { /* 표본 order 관련 처리를 수행함 */
    const Sample *x = a, *y = b; /* 가로좌표(x): 초기값으로 a, *y = b 이용 */
    return x->frame_id < y->frame_id ? -1 : x->frame_id > y->frame_id;
}
static int check_natural(Lab *lab) { /* natural 처리를 검사함 */
    int errors = 0;
    lab->natural_scene = lab->frame.natural = 1;
    lab->frame.width = 1024; /* lab->frame.width: 1024 저장 */
    lab->frame.height = 768;
    lab->frame.pixel_scale = 2;
    lab->frame.map_width = 64; /* lab->frame.map_width: 64 저장 */
    lab->frame.map_height = 40;
    lab->frame.scale = 1;
    lab->frame.origin[0] = 224; /* lab->frame.origin[0]: 224 저장 */
    lab->frame.origin[1] = 112;
    lab->frame.foliage = lab->frame.smoke = lab->frame.water = lab->frame.shadows = 0;
    lab->frame.grass = 1; /* lab->frame.grass: 1 저장 */
    lab->frame.view = 1;
    Image first = test_frame(lab, 11), second = test_frame(lab, 11);
    int changed = different_pixels(first, second, (Rectangle){0, 0, (float)first.width, (float)first.height}); /* 변경여부(changed): 초기값으로 different_pixels 반환값 이용 */
    errors += changed != 0;
    printf("GPU GRASS LAYOUT: repeat_changed=%d\n", changed);
    errors += castle_gpu_validate_scenery(lab->gpu); /* 오류수(errors): castle_gpu_validate_scenery 반환값 더함 */
    UnloadImage(first);
    UnloadImage(second);
    uint32_t original_seeds[16384], capped_seeds[512]; /* original_seeds[16384]·capped_seeds[512] 저장 공간을 선언함 */
    size_t original_count = castle_gpu_grass_snapshot(lab->gpu, original_seeds, 16384);
    GrassPriority *priorities = calloc(original_count ? original_count : 1, sizeof(*priorities));
    if (!priorities || original_count < 512) /* !priorities || original_count < 512 조건에 따라 분기함 */
        errors++;
    else {
        for (size_t i = 0; i < original_count; i++) /* size_t i = 0부터 i < original_count 동안 반복함 */
            priorities[i] =
                (GrassPriority){original_seeds[i], seed_hash(original_seeds[i] + 777u) >> 24, (uint32_t)i};
        qsort(priorities, original_count, sizeof(*priorities), priority_order); /* 비교 함수가 정한 순서로 배열을 정렬함 */
        for (int i = 0; i < 512; i++)
            original_seeds[i] = priorities[i].seed;
        lab->frame.grass_limit = 512; /* lab->frame.grass_limit: 512 저장 */
        first = test_frame(lab, 11);
        second = test_frame(lab, 11);
        int repeat = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            different_pixels(first, second, (Rectangle){0, 0, (float)first.width, (float)first.height});
        size_t selected = castle_gpu_grass_snapshot(lab->gpu, capped_seeds, 512);
        qsort(original_seeds, 512, sizeof(uint32_t), seed_order); /* 비교 함수가 정한 순서로 배열을 정렬함 */
        qsort(capped_seeds, selected, sizeof(uint32_t), seed_order);
        int matched = selected == 512 && memcmp(original_seeds, capped_seeds, sizeof(capped_seeds)) == 0;
        errors += !matched || repeat != 0; /* 오류수(errors): !matched || repeat != 0 더함 */
        printf("GPU GRASS BUDGET: candidates=%zu selected=%zu priority_match=%d repeat_changed=%d\n",
               original_count, selected, matched, repeat);
        UnloadImage(first); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(second);
        lab->frame.grass_limit = 0; /* lab->frame.grass_limit: 0 저장 */
    }
    free(priorities);
    lab->frame.grass = 0; /* lab->frame.grass: 0 저장 */
    lab->hidden_case = 1;
    first = test_frame(lab, 0);
    lab->hidden_case = 2; /* lab의 hidden_case: 2 저장 */
    second = test_frame(lab, 0);
    int known_changed = different_pixels(first, second, (Rectangle){0, 0, 352, (float)first.height});
    errors += known_changed != 0; /* 오류수(errors): known_changed != 0 더함 */
    printf("GPU FOG: unknown_terrain_changed known_pixels_changed=%d\n", known_changed);
    UnloadImage(first);
    UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
    lab->hidden_case = 0;
    first = test_frame(lab, 0);
    Image owner_first = data_image(lab, 3); /* 이미지(owner_first): 초기값으로 data_image 반환값 이용 */
    lab->frame.origin[0] += 128;
    second = test_frame(lab, 0);
    Image owner_second = data_image(lab, 3); /* 이미지(owner_second): 초기값으로 data_image 반환값 이용 */
    int seam_changes = 0, compared = 0;
    if (!first.data || !second.data || !owner_first.data || !owner_second.data)
        errors++; /* 오류수(errors)를 1 증가시킴 */
    else
        for (int y = 0; y < first.height; y++)
            for (int x = 128; x < first.width; x++) { /* int x = 128부터 x < first.width 동안 반복함 */
                size_t a = (size_t)y * first.width + x, b = (size_t)y * second.width + x - 128;
                Color oa = ((Color *)owner_first.data)[a], ob = ((Color *)owner_second.data)[b];
                if (oa.r || oa.g || oa.b || oa.a || ob.r || ob.g || ob.b || ob.a) /* oa.r || oa.g || oa.b || oa.a || ob.r || ob.g || ob.b || ob.a 조건에 따라 분기함 */
                    continue;
                seam_changes +=
                    memcmp(&((Color *)first.data)[a], &((Color *)second.data)[b], sizeof(Color)) != 0; /* 두 메모리 범위의 바이트를 비교함 */
                compared++;
            }
    errors += seam_changes != 0 || compared < 10000; /* 오류수(errors): seam_changes != 0 || compared < 10000 더함 */
    printf("GPU TERRAIN SEAM: compared=%d changed=%d\n", compared, seam_changes);
    UnloadImage(first);
    UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(owner_first);
    UnloadImage(owner_second);
    const int sizes[5][2] = {{800, 600}, {1024, 768}, {1440, 900}, {1920, 1080}, {1180, 812}}; /* const int sizes[5][2]: 배열·구조체 초기 항목을 지정함 */
    int grid_errors = 0, roundtrips = 0;
    for (int size = 0; size < 5; size++)
        for (int scale = 1; scale <= 6; scale++) { /* int scale = 1부터 scale <= 6 동안 반복함 */
            lab->frame.width = sizes[size][0];
            lab->frame.height = sizes[size][1];
            lab->frame.pixel_scale = scale; /* lab->frame.pixel_scale: 배율(scale) 저장 */
            CastleGpuViewport v = castle_gpu_viewport(&lab->frame);
            Vector2 p = {v.destination.x + 17.25f, v.destination.y + 41.75f};
            Vector2 q = castle_gpu_world_to_screen(&lab->frame, castle_gpu_screen_to_world(&lab->frame, p)); /* 2차원 벡터(q): 초기값으로 castle_gpu_world_to_screen 반환값 이용 */
            grid_errors += fabsf(q.x - p.x) > .001f || fabsf(q.y - p.y) > .001f;
            grid_errors += v.width * scale != v.destination.width || v.height * scale != v.destination.height;
            roundtrips++; /* roundtrips를 1 증가시킴 */
            if (scale != 3)
                continue;
            first = test_frame(lab, 0); /* 이미지(first): test_frame 반환값 저장 */
            RenderTexture2D target = LoadRenderTexture(lab->frame.width, lab->frame.height);
            BeginTextureMode(target);
            ClearBackground(BLACK); /* 현재 출력 대상을 지정 색으로 지움 */
            castle_gpu_present(lab->gpu,
                               (Rectangle){0, 0, (float)lab->frame.width, (float)lab->frame.height});
            EndTextureMode(); /* 기본 화면 출력으로 돌아감 */
            Image physical = LoadImageFromTexture(target.texture);
            ImageFlipVertical(&physical);
            ImageFormat(&physical, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
            if (!first.data || !physical.data)
                grid_errors++;
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                for (int y = 0; y < physical.height; y++)
                    for (int x = 0; x < physical.width; x++) {
                        Color expected = BLACK; /* 색상(expected): 초기값으로 BLACK 이용 */
                        int sx = x - (int)v.destination.x, sy = y - (int)v.destination.y;
                        if (sx >= 0 && sy >= 0 && sx < (int)v.destination.width &&
                            sy < (int)v.destination.height) /* if의 조건식에 sy < (int)v.destination.height) 항목을 결합함 */
                            expected = ((Color *)first.data)[(size_t)(sy / scale) * first.width + sx / scale];
                        grid_errors +=
                            memcmp(&expected, &((Color *)physical.data)[(size_t)y * physical.width + x], /* 두 메모리 범위의 바이트를 비교함 */
                                   sizeof(Color)) != 0;
                    }
            UnloadImage(first); /* CPU 이미지 메모리를 해제함 */
            UnloadImage(physical);
            UnloadRenderTexture(target); /* UnloadRenderTexture 함수를 호출함 */
        }
    printf("GPU PIXEL GRID: roundtrips=%d presentation_errors=%d\n", roundtrips, grid_errors);
    errors += grid_errors != 0; /* 오류수(errors): grid_errors != 0 더함 */
    lab->frame.width = 800;
    lab->frame.height = 600;
    lab->frame.pixel_scale = 2; /* lab->frame.pixel_scale: 2 저장 */
    lab->frame.origin[0] = 280;
    lab->frame.origin[1] = 154;
    lab->frame.view = 0; /* lab->frame.view: 0 저장 */
    lab->frame.smoke = 1;
    lab->frame.smoke_probe = 1;
    lab->frame.smoke_scale = 1; /* lab->frame.smoke_scale: 1 저장 */
    first = test_frame(lab, 0);
    UnloadImage(first);
    Image small = data_image(lab, 6); /* 이미지(small): 초기값으로 data_image 반환값 이용 */
    int small_pixels = 0, large_pixels = 0;
    Rectangle small_box = occupied_bounds(small, &small_pixels);
    lab->frame.smoke_scale = 4; /* lab->frame.smoke_scale: 4 저장 */
    first = test_frame(lab, 0);
    UnloadImage(first);
    Image large = data_image(lab, 6); /* 이미지(large): 초기값으로 data_image 반환값 이용 */
    Rectangle large_box = occupied_bounds(large, &large_pixels);
    float width_ratio = large_box.width / fmaxf(1, small_box.width),
          height_ratio = large_box.height / fmaxf(1, small_box.height); /* 높이 비율(height_ratio): large_box.height / fmaxf(1, small_box.height) 저장 */
    float area_ratio = (float)large_pixels / fmaxf(1, (float)small_pixels);
    errors += width_ratio < 3.2f || width_ratio > 4.8f || height_ratio < 3.2f || height_ratio > 4.8f ||
              area_ratio < 11 || area_ratio > 22; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    printf("GPU SMOKE SCALE: width=%.3f height=%.3f covered_area=%.3f\n", width_ratio, height_ratio,
           area_ratio);
    UnloadImage(small); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(large);
    lab->frame.smoke_probe = 2;
    first = test_frame(lab, 0); /* 이미지(first): test_frame 반환값 저장 */
    Image layer = data_image(lab, 6);
    lab->frame.smoke = 0;
    second = test_frame(lab, 0); /* second: test_frame 반환값 저장 */
    int cap_errors = 0, cap_pixels = 0;
    for (int y = 0; y < first.height; y++)
        for (int x = 0; x < first.width; x++) { /* int x = 0부터 x < first.width 동안 반복함 */
            size_t at = (size_t)y * first.width + x;
            Color puff = ((Color *)layer.data)[at];
            if (puff.a < 180) /* puff.a < 180 조건에 따라 분기함 */
                continue;
            float opacity = .375f;
            Color ground = ((Color *)second.data)[at], actual = ((Color *)first.data)[at]; /* 색상(ground): 초기값으로 ((Color *)second.data)[at], actual = ((Color *)first.data)[at] 이용 */
            float r = puff.r * (opacity / (puff.a / 255.0f)) + ground.r * (1 - opacity);
            float g = puff.g * (opacity / (puff.a / 255.0f)) + ground.g * (1 - opacity);
            float b = puff.b * (opacity / (puff.a / 255.0f)) + ground.b * (1 - opacity); /* 파랑 채널(b): 초기값으로 puff.b * (opacity / (puff.a / 255.0f)) + ground.b * (1 - opacity) 이용 */
            cap_errors += fabsf(actual.r - r) > 2 || fabsf(actual.g - g) > 2 || fabsf(actual.b - b) > 2;
            cap_pixels++; /* cap 화소목록(cap_pixels)를 1 증가시킴 */
        }
    errors += cap_errors != 0 || cap_pixels < 10;
    printf("GPU SMOKE OPACITY: capped_pixels=%d errors=%d\n", cap_pixels, cap_errors); /* 콘솔에 서식 문자열을 출력함 */
    UnloadImage(first);
    UnloadImage(second);
    UnloadImage(layer); /* CPU 이미지 메모리를 해제함 */
    printf("GPU NATURAL CHECK: errors=%d\n", errors);
    return errors != 0; /* errors != 0 반환 */
}
static int check_effects(Lab *lab) { /* 효과목록 처리를 검사함 */
    int errors = 0; /* 오류수(errors): 초기값으로 0 이용 */
    lab->frame.width = 512;
    lab->frame.height = 320;
    lab->frame.scale = 1; /* lab->frame.scale: 1 저장 */
    lab->frame.origin[0] = lab->frame.origin[1] = 0;
    lab->frame.foliage = lab->frame.grass = lab->frame.water = lab->frame.smoke = 0;
    Rectangle whole = {0, 0, 512, 320}; /* 사각형(whole): 배열·구조체 초기 항목을 지정함 */
    Image first = test_frame(lab, 0), second = test_frame(lab, 18);
    int stationary = different_pixels(first, second, whole);
    errors += stationary != 0; /* 오류수(errors): stationary != 0 더함 */
    UnloadImage(first);
    UnloadImage(second);
    int *features[] = {&lab->frame.foliage, &lab->frame.grass, &lab->frame.water, &lab->frame.smoke}; /* *features[]: 배열·구조체 초기 항목을 지정함 */
    const char *names[] = {"foliage", "grass", "water", "smoke"};
    for (int feature = 0; feature < 4; feature++) {
        *features[feature] = 1; /* *features[feature]: 1 저장 */
        first = test_frame(lab, 0);
        for (int step = 0; feature == 3 && step < 10; step++) {
            second = test_frame(lab, step * .05f); /* second: test_frame 반환값 저장 */
            UnloadImage(second);
        }
        second = test_frame(lab, 18); /* second: test_frame 반환값 저장 */
        int moved = different_pixels(first, second, whole);
        errors += moved < 8;
        printf("GPU EFFECT: %s changed=%d\n", names[feature], moved); /* 콘솔에 서식 문자열을 출력함 */
        if (feature == 0) {
            int root = different_pixels(first, second, (Rectangle){349, 193, 3, 13});
            printf("GPU ANCHOR: trunk_changed=%d\n", root); /* 콘솔에 서식 문자열을 출력함 */
            errors += root != 0;
        }
        if (feature == 2 && first.data && second.data) { /* feature == 2 && first.data && second.data 조건에 따라 분기함 */
            int outside = 0;
            for (int y = 0; y < 320; y++)
                for (int x = 0; x < 512; x++) { /* int x = 0부터 x < 512 동안 반복함 */
                    int dx = x / 32 - 9, dy = y / 32 - 2;
                    if (dx * dx * 3 + dy * dy * 4 < 17)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    size_t at = (size_t)y * 512 + x;
                    outside +=
                        memcmp(&((Color *)first.data)[at], &((Color *)second.data)[at], sizeof(Color)) != 0; /* 두 메모리 범위의 바이트를 비교함 */
                }
            errors += outside != 0;
            printf("GPU WATER: outside_changed=%d\n", outside); /* 콘솔에 서식 문자열을 출력함 */
        }
        UnloadImage(first);
        UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
        *features[feature] = 0;
    }
    /* 같은 씨앗·시각·굴뚝을 다시 열어도 이전 연기의 궤적을 이어받지 않습니다. */
    lab->frame.smoke = 1;
    lab->frame.reset_motion = 1;
    first = test_frame(lab, 9); /* 이미지(first): test_frame 반환값 저장 */
    lab->frame.reset_motion = 0;
    for (int step = 1; step <= 12; step++) {
        second = test_frame(lab, 9 + step * .05f); /* second: test_frame 반환값 저장 */
        UnloadImage(second);
    }
    lab->frame.reset_motion = 1; /* lab->frame.reset_motion: 1 저장 */
    second = test_frame(lab, 9);
    int reset_changed = different_pixels(first, second, whole);
    errors += reset_changed != 0; /* 오류수(errors): reset_changed != 0 더함 */
    printf("GPU WORLD RESET: same_world_changed=%d\n", reset_changed);
    UnloadImage(first);
    UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
    lab->frame.reset_motion = lab->frame.smoke = 0;
    first = test_frame(lab, 0);
    uint64_t fixed_updates = castle_gpu_stats(lab->gpu).static_updates; /* fixed_updates: 초기값으로 castle_gpu_stats(lab->gpu).static_updates 이용 */
    second = test_frame(lab, 18);
    errors += castle_gpu_stats(lab->gpu).static_updates != fixed_updates;
    UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
    lab->owner_prefix = 0xbf370000u;
    second = test_frame(lab, 0);
    int owner_changed = different_pixels(first, second, whole); /* owner 변경여부(owner_changed): 초기값으로 different_pixels 반환값 이용 */
    errors += owner_changed != 0;
    printf("GPU OWNER: full_id_changed=%d\n", owner_changed);
    UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
    lab->owner_prefix = 0;
    lab->overflow = 1;
    second = test_frame(lab, 0); /* second: test_frame 반환값 저장 */
    int overflow_changed = different_pixels(first, second, whole);
    errors += overflow_changed != 0 || castle_gpu_validate(lab->gpu) != 0 ||
              castle_gpu_stats(lab->gpu).tile_overflows == 0; /* castle GPU 능력치목록 처리에 castle_gpu_stats 함수를 이용함 */
    printf("GPU OVERFLOW: fallback_changed=%d\n", overflow_changed);
    UnloadImage(first);
    UnloadImage(second); /* CPU 이미지 메모리를 해제함 */
    lab->overflow = 0;
    lab->frame.view = 3;
    first = test_frame(lab, 0); /* 이미지(first): test_frame 반환값 저장 */
    lab->frame.shadows = 0;
    second = test_frame(lab, 0);
    int shadow_pixels = different_pixels(first, second, whole); /* 그림자 화소목록(shadow_pixels): 초기값으로 different_pixels 반환값 이용 */
    errors += shadow_pixels < 500;
    printf("GPU SHADOW: changed=%d\n", shadow_pixels);
    UnloadImage(first); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(second);
    lab->frame.shadows = 1;
    lab->frame.view = 0; /* lab->frame.view: 0 저장 */
    const int sizes[6][2] = {{800, 600}, {1024, 768}, {1440, 900}, {1920, 1080}, {1180, 812}, {512, 320}};
    CastleGpuStats stable = {0};
    for (int pass = 0; pass < 3; pass++) { /* int pass = 0부터 pass < 3 동안 반복함 */
        for (int i = 0; i < 6; i++) {
            lab->frame.width = sizes[i][0];
            lab->frame.height = sizes[i][1]; /* lab->frame.height: sizes[i][1] 저장 */
            lab->frame.scale = fminf(sizes[i][0] / 512.0f, sizes[i][1] / 320.0f);
            first = test_frame(lab, 0);
            errors += !first.data; /* 오류수(errors): !first.data 더함 */
            if (first.data) {
                int holes = 0;
                for (int y = 2; y < (int)(32 * lab->frame.scale); y++) /* int y = 2부터 y < (int)(32 * lab->frame.scale) 동안 반복함 */
                    for (int x = 2; x < (int)(512 * lab->frame.scale) - 1; x++)
                        holes += ((Color *)first.data)[(size_t)y * first.width + x].g < 30;
                errors += holes != 0; /* 오류수(errors): holes != 0 더함 */
                if (holes)
                    printf("GPU FLOOR: %dx%d holes=%d\n", sizes[i][0], sizes[i][1], holes);
                UnloadImage(first); /* CPU 이미지 메모리를 해제함 */
            }
        }
        CastleGpuStats current = castle_gpu_stats(lab->gpu); /* 현재값(current): 초기값으로 castle_gpu_stats 반환값 이용 */
        if (pass)
            errors += current.live_objects != stable.live_objects ||
                      current.texture_bytes != stable.texture_bytes || /* if의 조건식에 current.texture_bytes != stable.texture_bytes || 항목을 결합함 */
                      current.buffer_bytes != stable.buffer_bytes;
        stable = current; /* stable: 현재값(current) 저장 */
    }
    errors += castle_gpu_validate(lab->gpu) != 0;
    printf("GPU EFFECTS: stationary_changed=%d resize_passes=3 objects=%u errors=%d\n", stationary, /* 콘솔에 서식 문자열을 출력함 */
           stable.live_objects, errors);
    return errors != 0; /* errors != 0 반환 */
}
static int compare_double(const void *a, const void *b) { /* compare_double 함수의 처리 범위를 정의함 */
    double x = *(const double *)a, y = *(const double *)b; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    return (x > y) - (x < y);
}
static double percentile(double *values, int count, float fraction) { /* percentile 함수의 처리 범위를 정의함 */
    if (!count)
        return 0;
    qsort(values, (size_t)count, sizeof(*values), compare_double); /* 비교 함수가 정한 순서로 배열을 정렬함 */
    return values[(int)ceilf(count * fraction) - 1];
}
static void json_string(FILE *file, const char *text) { /* json_string 함수의 처리 범위를 정의함 */
    fputc('"', file);
    for (; *text; text++) {
        if (*text == '"' || *text == '\\') /* *text == '"' || *text == '\\' 조건에 따라 분기함 */
            fputc('\\', file);
        if ((unsigned char)*text >= 32)
            fputc(*text, file); /* 문자 하나를 파일 스트림에 기록함 */
    }
    fputc('"', file); /* 문자 하나를 파일 스트림에 기록함 */
}
static int benchmark_report(Lab *lab, Sample *samples, int count) { /* benchmark 보고서 관련 처리를 수행함 */
    if (!lab->report) /* lab의 보고서(report) 값이 비어 있는지 확인함 */
        return 0;
    double *values = malloc((size_t)(count ? count : 1) * sizeof(*values));
    FILE *file = platform_fopen_utf8(lab->report, "wb"); /* 파일 스트림(file): 초기값으로 한글 경로로 연 파일 스트림 이용 */
    if (!file || !values) {
        if (file)
            fclose(file); /* 파일 스트림을 닫음 */
        free(values);
        return 1; /* 1 반환 */
    }
    CastleGpuDevice device = castle_gpu_device();
    CastleGpuStats stats = castle_gpu_stats(lab->gpu); /* 능력치목록(stats): 초기값으로 castle_gpu_stats 반환값 이용 */
    fprintf(file, "{\n  \"renderer\": ");
    json_string(file, device.renderer);
    fprintf(file, ",\n  \"vendor\": "); /* 지정 스트림에 서식 문자열을 기록함 */
    json_string(file, device.vendor);
    fprintf(file, ",\n  \"opengl\": ");
    json_string(file, device.version); /* json_string 함수를 호출함 */
    fprintf(file,
            ",\n  \"software\": %s,\n  \"width\": %d, \"height\": %d, \"dense\": %s,\n"
            "  \"frames\": %d, \"warmup\": %d, \"samples\": %d,\n" /* 이름목록(names)의 순서에 맞춰 " \"frames\": %d, \"warmup\": %d, \"samples\": %d,\n" 초기 데이터를 배치함 */
            "  \"sprites\": %d, \"casters\": %d, \"lights\": %d, \"emitters\": %d,\n"
            "  \"grass_instances\": %d, \"smoke_particles\": %d,\n"
            "  \"texture_bytes\": %zu, \"buffer_bytes\": %zu, \"tile_overflows\": %d,\n" /* 이름목록(names)의 순서에 맞춰 " \"texture_bytes\": %zu, \"buffer_bytes\": %zu, \"tile_overflows\": %d,\n" 초기 데이터를 배치함 */
            "  \"foliage\": %d, \"grass\": %d, \"water\": %d, \"smoke\": %d,\n",
            device.software ? "true" : "false", lab->frame.width, lab->frame.height,
            lab->dense ? "true" : "false", (int)stats.frames, lab->warmup, count, stats.sprites, /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            stats.casters, stats.lights, stats.emitters, stats.grass_instances, stats.smoke_particles,
            stats.texture_bytes, stats.buffer_bytes, stats.tile_overflows, lab->frame.foliage,
            lab->frame.grass, lab->frame.water, lab->frame.smoke); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    fprintf(file,
            "  \"scene\": \"%s\", \"pixel_scale\": %d, \"logical_width\": %d, \"logical_height\": %d,\n",
            lab->shadow_scene    ? "shadow-cut" /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
            : lab->natural_scene ? "natural-slice"
                                 : "reference",
            stats.pixel_scale, stats.logical_width, stats.logical_height); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    fprintf(file, "  \"seed\": %u, \"elapsed_seconds\": %.4f,\n", lab->frame.world_seed,
            lab->elapsed_seconds);
    fprintf(file, "  \"sample_strategy\": \"%s\",\n", /* 지정 스트림에 서식 문자열을 기록함 */
            lab->seconds > 0 ? "rolling-one-in-sixty" : "every-frame");
    const char *names[7] = {"wall", "fields", "geometry", "shadows", "lighting", "smoke", "gpu_total"};
    for (int phase = 0; phase < 7; phase++) { /* int phase = 0부터 phase < 7 동안 반복함 */
        int n = 0;
        for (int i = 0; i < count; i++) {
            if (phase && !samples[i].timed) /* phase && !samples[i].timed 조건에 따라 분기함 */
                continue;
            double value = samples[i].wall;
            if (phase > 0 && phase < 6) /* phase > 0 && phase < 6 조건에 따라 분기함 */
                value = samples[i].phase[phase - 1];
            else if (phase == 6) {
                value = 0; /* 값(value): 0 저장 */
                for (int k = 0; k < 5; k++)
                    value += samples[i].phase[k]; /* 값(value): samples[i].phase[k] 더함 */
            }
            values[n++] = value; /* values[n++]: 값(value) 저장 */
        }
        double p50 = percentile(values, n, .50f), p95 = percentile(values, n, .95f),
               p99 = percentile(values, n, .99f); /* p99: percentile 반환값 저장 */
        fprintf(file, "  \"%s_ms\": {\"samples\": %d, \"p50\": %.4f, \"p95\": %.4f, \"p99\": %.4f},\n",
                names[phase], n, p50, p95, p99); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    fprintf(file, "  \"measurement_family\": \"%s\",\n  \"sample_data\": [\n",
            lab->frame.pixel_scale > 0 ? "natural-world-pixel" : "reference-fit"); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    for (int i = 0; i < count; i++)
        fprintf(file,
                "    {\"frame\": %llu, \"wall_ms\": %.5f, \"gpu_valid\": %s, \"phase_ms\": " /* 이름목록(names)의 순서에 맞춰 " {\"frame\": %llu, \"wall_ms\": %.5f, \"gpu_valid\": %s, \"phase_ms\": " 초기 데이터를 배치함 */
                "[%.5f,%.5f,%.5f,%.5f,%.5f]}%s\n",
                (unsigned long long)samples[i].frame_id, samples[i].wall, samples[i].timed ? "true" : "false",
                samples[i].phase[0], samples[i].phase[1], samples[i].phase[2], samples[i].phase[3], /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                samples[i].phase[4], i + 1 < count ? "," : "");
    fprintf(file, "  ]\n");
    fprintf(file, "}\n"); /* 지정 스트림에 서식 문자열을 기록함 */
    int error = ferror(file);
    error |= fclose(file) != 0;
    free(values); /* 값목록(values)의 동적 메모리를 해제함 */
    return error;
}
static void report(Lab *lab) { /* 보고서 관련 처리를 수행함 */
    CastleGpuStats s = castle_gpu_stats(lab->gpu);
    printf("GPU FRAME: frames=%llu software=%d fields_ms=%.3f geometry_ms=%.3f shadows_ms=%.3f "
           "lighting_ms=%.3f smoke_ms=%.3f textures=%zu buffers=%zu objects=%u sprites=%d casters=%d " /* "lighting_ms: %.3f smoke_ms=%.3f textures=%zu buffers=%zu objects=%u sprites=%d casters… 저장 */
           "lights=%d emitters=%d static_updates=%llu\n",
           (unsigned long long)s.frames, s.software, s.fields_ms, s.geometry_ms, s.shadows_ms, s.lighting_ms,
           s.smoke_ms, s.texture_bytes, s.buffer_bytes, s.live_objects, s.sprites, s.casters, s.lights, /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
           s.emitters, (unsigned long long)s.static_updates); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
}
static const char *hud_text =
    u8"GPU 픽셀 풍경 실험실  낮 밤 그림자 풀 잎 물 연기 켜짐 꺼짐 " /* 이름목록(names)의 순서에 맞춰 u8"GPU 픽셀 풍경 실험실 낮 밤 그림자 풀 잎 물 연기 켜짐 꺼짐 " 초기 데이터를 배치함 */
    u8"방향키 햇빛 방향·높이  오른쪽 마우스 횃불  Tab 원화·법선·그림자 보기  H 안내 소프트웨어 "
    u8"휠 확대 가운데 끌기 이동 정수 배율 논리 표시 접지 비교 바위 주민 나무 반전 "
    "0123456789x./:- LGWSMHTab ms FPS"; /* 이름목록(names)의 순서에 맞춰 "0123456789x./:- LGWSMHTab ms FPS" 초기 데이터를 배치함 */
static Font hud_font(const Lab *lab) { /* hud 글꼴 관련 처리를 수행함 */
    int count = 0, unique[512], unique_count = 0;
    int *points = LoadCodepoints(hud_text, &count); /* 점목록(points): 초기값으로 LoadCodepoints 반환값 이용 */
    for (int i = 0; points && i < count; i++) {
        int found = 0;
        for (int j = 0; j < unique_count; j++) /* int j = 0부터 j < unique_count 동안 반복함 */
            found |= unique[j] == points[i];
        if (!found && unique_count < 512)
            unique[unique_count++] = points[i]; /* unique[unique_count++]: points[i] 저장 */
    }
    UnloadCodepoints(points);
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    if (!game_join_path(path, sizeof(path), lab->assets, "fonts/Galmuri11.ttf"))
        return (Font){0};
    int size = 0; /* 크기(size): 초기값으로 0 이용 */
    unsigned char *bytes = game_read_bytes(path, &size);
    Font font = bytes ? LoadFontFromMemory(".ttf", bytes, size, 22, unique, unique_count) : (Font){0};
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    if (font.texture.id)
        SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);
    return font; /* 글꼴(font) 반환 */
}
static void hud(const Lab *lab) { /* hud 함수의 처리 범위를 정의함 */
    if (!lab->hud || !lab->font.texture.id) /* !lab->hud || !lab->font.texture.id 조건에 따라 분기함 */
        return;
    float y = (float)GetScreenHeight() - 82;
    DrawRectangle(0, (int)y, GetScreenWidth(), 82, (Color){15, 21, 24, 232}); /* 단색 사각형을 그림 */
    const char *text =
        TextFormat(u8"1 낮  2 밤  S 그림자  G 풀:%s  L 잎:%s  W 물:%s  M 연기:%s",
                   lab->frame.grass ? u8"켜짐" : u8"꺼짐", lab->frame.foliage ? u8"켜짐" : u8"꺼짐", /* TextFormat 호출의 후속 인자를 지정함: lab->frame.grass ? u8"켜짐" : u8"꺼짐", lab->frame.foliage ? u8"켜짐" : u8"… */
                   lab->frame.water ? u8"켜짐" : u8"꺼짐", lab->frame.smoke ? u8"켜짐" : u8"꺼짐");
    if (lab->shadow_scene)
        text = u8"접지 그림자 비교  3 바위  4 주민  5 나무  F 반전  1 낮  2 횃불"; /* 문자열(text): u8"접지 그림자 비교 3 바위 4 주민 5 나무 F 반전 1 낮 2 횃불" 저장 */
    DrawTextEx(lab->font, text, (Vector2){12, y + 6}, 20, 0, RAYWHITE);
    DrawTextEx(lab->font, u8"휠: 확대  가운데 끌기: 이동  방향키: 햇빛  오른쪽: 횃불  Tab: 보기  H: 안내",
               (Vector2){12, y + 32}, 18, 0, (Color){188, 199, 182, 255}); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
    CastleGpuStats s = castle_gpu_stats(lab->gpu);
    DrawTextEx(lab->font,
               TextFormat("GPU %.2f ms  /  %d FPS %s  /  %dx%d  %d%s", /* TextFormat 함수를 호출함 */
                          s.fields_ms + s.geometry_ms + s.shadows_ms + s.lighting_ms + s.smoke_ms, GetFPS(),
                          s.software ? u8"소프트웨어" : "", s.logical_width, s.logical_height,
                          lab->frame.pixel_scale, u8"배율"), /* TextFormat 호출의 후속 인자를 지정함: lab->frame.pixel_scale, u8"배율") */
               (Vector2){12, y + 56}, 18, 0, (Color){224, 190, 122, 255});
}
static int run(int argc, char **argv) { /* run 함수의 처리 범위를 정의함 */
    Lab lab = {0};
    int compute = 0, resources = 0, effects = 0, natural_checks = 0, shadow_checks = 0, result = 0;
    Sample *samples = NULL; /* 표본수(samples): 초기값으로 널 포인터 이용 */
    int sample_count = 0;
    uint64_t last_timed = 0;
    lab.lights = 4; /* lab의 광원목록(lights): 4 저장 */
    lab.warmup = 60;
    lab.hud = 1;
    lab.natural_scene = 1; /* lab의 natural 장면(natural_scene): 1 저장 */
    lab.probe_kind = GPU_MATERIAL_ROCK;
    lab.center = (Vector2){480, 304};
    lab.azimuth = 225; /* lab의 azimuth: 225 저장 */
    lab.elevation = 40;
    lab.frame = (CastleGpuFrame){.width = 1280,
                                 .height = 800, /* .height: 800 저장 */
                                 .world_seed = 314159,
                                 .pixel_scale = 3,
                                 .natural = 1, /* .natural: 1 저장 */
                                 .map_width = 32,
                                 .map_height = 20,
                                 .scale = 1, /* .scale: 1 저장 */
                                 .delta = 1.0f / 60,
                                 .ambient = .5f,
                                 .detail = 1.25f, /* .detail: 1.25f 저장 */
                                 .sun_enabled = 1,
                                 .shadows = 1,
                                 .foliage = 1, /* .foliage: 1 저장 */
                                 .grass = 1,
                                 .water = 1,
                                 .smoke = 1}; /* .smoke: 1} 저장 */
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help")) {
            puts(u8"GPU 픽셀 풍경 실험실\n" /* 문자열과 줄바꿈을 콘솔에 출력함 */
                 "  --assets dir --width 1920 --height 1080 --night --dense --lights 4|8|16\n"
                 "  --benchmark --frames 600 --warmup 60 --report result.json [--seconds 1800]\n"
                 "  --hidden --capture result.png --time 8 --view 0|1|2|3\n" /* 이름목록(names)의 순서에 맞춰 " --hidden --capture result.png --time 8 --view 0|1|2|3\n" 초기 데이터를 배치함 */
                 "  --no-motion --no-foliage --no-grass --no-water --no-smoke --no-shadows\n"
                 "  --azimuth 225 --elevation 40");
            puts(u8"  --scene natural-slice|reference|shadow-cut --pixel-scale 1..6\n" /* 문자열과 줄바꿈을 콘솔에 출력함 */
                 "  --check-natural  공통 픽셀·접촉·청크·풀·연기 검사\n"
                 "  --check-shadow-cut  원화 밑선에서 둥근 그림자 절단 검사\n"
                 "  --probe-object rock|npc|tree --flip  접지 비교 대상\n" /* 이름목록(names)의 순서에 맞춰 " --probe-object rock|npc|tree --flip 접지 비교 대상\n" 초기 데이터를 배치함 */
                 "  --capture-logical  표시 확대 전의 논리 화면 저장");
            return 0;
        } else if (!strcmp(argv[i], "--check-compute")) /* 앞 조건이 아니면 !strcmp(argv[i], "--check-compute") 조건에 따라 분기함 */
            compute = 1;
        else if (!strcmp(argv[i], "--check-resources"))
            resources = 1; /* 자원목록(resources): 1 저장 */
        else if (!strcmp(argv[i], "--check-effects"))
            effects = 1;
        else if (!strcmp(argv[i], "--check-shadow-cut")) /* 앞 조건이 아니면 !strcmp(argv[i], "--check-shadow-cut") 조건에 따라 분기함 */
            shadow_checks = 1;
        else if (!strcmp(argv[i], "--flip"))
            lab.flip_probe = 1; /* lab의 flip_probe: 1 저장 */
        else if (!strcmp(argv[i], "--probe-object") && i + 1 < argc) {
            const char *object = argv[++i];
            if (!strcmp(object, "rock")) /* !strcmp(object, "rock") 조건에 따라 분기함 */
                lab.probe_kind = GPU_MATERIAL_ROCK;
            else if (!strcmp(object, "npc"))
                lab.probe_kind = GPU_MATERIAL_ACTOR; /* lab의 probe 종류(probe_kind): GPU 재질 actor(GPU_MATERIAL_ACTOR) 저장 */
            else if (!strcmp(object, "tree"))
                lab.probe_kind = GPU_MATERIAL_TREE;
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                return 2;
        } else if (!strcmp(argv[i], "--check-natural") || !strcmp(argv[i], "--check-pixel-grid") ||
                   !strcmp(argv[i], "--check-ground-contact") || !strcmp(argv[i], "--check-terrain-seams") || /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                   !strcmp(argv[i], "--check-grass-layout") || !strcmp(argv[i], "--check-smoke-scale"))
            natural_checks = 1;
        else if (!strcmp(argv[i], "--hidden")) /* 앞 조건이 아니면 !strcmp(argv[i], "--hidden") 조건에 따라 분기함 */
            lab.hidden = 1;
        else if (!strcmp(argv[i], "--benchmark"))
            lab.benchmark = 1; /* lab의 benchmark: 1 저장 */
        else if (!strcmp(argv[i], "--dense"))
            lab.dense = 1;
        else if (!strcmp(argv[i], "--scene") && i + 1 < argc) { /* 앞 조건이 아니면 !strcmp(argv[i], "--scene") && i + 1 < argc 조건에 따라 분기함 */
            const char *scene = argv[++i];
            if (!strcmp(scene, "reference")) {
                lab.natural_scene = lab.frame.natural = lab.frame.pixel_scale = 0; /* lab의 natural 장면(natural_scene): lab.frame.natural = lab.frame.pixel_scale = 0 저장 */
            } else if (!strcmp(scene, "natural-slice"))
                lab.natural_scene = lab.frame.natural = 1;
            else if (!strcmp(scene, "shadow-cut")) { /* 앞 조건이 아니면 !strcmp(scene, "shadow-cut") 조건에 따라 분기함 */
                lab.shadow_scene = lab.frame.natural = 1;
                lab.center = (Vector2){256, 192};
                lab.frame.foliage = lab.frame.grass = lab.frame.water = lab.frame.smoke = 0; /* lab.frame.foliage: lab.frame.grass = lab.frame.water = lab.frame.smoke = 0 저장 */
                lab.azimuth = 90;
                lab.elevation = 65;
            } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                return 2;
        } else if (!strcmp(argv[i], "--pixel-scale") && i + 1 < argc)
            lab.frame.pixel_scale = atoi(argv[++i]); /* lab.frame.pixel_scale: atoi 반환값 저장 */
        else if (!strcmp(argv[i], "--assets") && i + 1 < argc)
            snprintf(lab.assets, sizeof(lab.assets), "%s", argv[++i]);
        else if (!strcmp(argv[i], "--report") && i + 1 < argc) /* 앞 조건이 아니면 !strcmp(argv[i], "--report") && i + 1 < argc 조건에 따라 분기함 */
            lab.report = argv[++i];
        else if (!strcmp(argv[i], "--warmup") && i + 1 < argc)
            lab.warmup = atoi(argv[++i]); /* lab의 warmup: atoi 반환값 저장 */
        else if (!strcmp(argv[i], "--seconds") && i + 1 < argc)
            lab.seconds = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--lights") && i + 1 < argc) /* 앞 조건이 아니면 !strcmp(argv[i], "--lights") && i + 1 < argc 조건에 따라 분기함 */
            lab.lights = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--time") && i + 1 < argc)
            lab.start_time = (float)atof(argv[++i]); /* lab의 시작 시간(start_time): atof 반환값 저장 */
        else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            int seed = atoi(argv[++i]);
            if (seed < 0) /* seed < 0 조건에 따라 분기함 */
                return 2;
            lab.frame.world_seed = (uint32_t)seed;
        } else if (!strcmp(argv[i], "--azimuth") && i + 1 < argc) /* 앞 조건이 아니면 !strcmp(argv[i], "--azimuth") && i + 1 < argc 조건에 따라 분기함 */
            lab.azimuth = (float)atof(argv[++i]);
        else if (!strcmp(argv[i], "--elevation") && i + 1 < argc)
            lab.elevation = (float)atof(argv[++i]); /* lab의 elevation: atof 반환값 저장 */
        else if (!strcmp(argv[i], "--capture") && i + 1 < argc)
            lab.capture = argv[++i];
        else if (!strcmp(argv[i], "--capture-logical")) /* 앞 조건이 아니면 !strcmp(argv[i], "--capture-logical") 조건에 따라 분기함 */
            lab.capture_logical = 1;
        else if (!strcmp(argv[i], "--frames") && i + 1 < argc)
            lab.frames = atoi(argv[++i]); /* lab의 frames: atoi 반환값 저장 */
        else if (!strcmp(argv[i], "--width") && i + 1 < argc)
            lab.frame.width = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--height") && i + 1 < argc) /* 앞 조건이 아니면 !strcmp(argv[i], "--height") && i + 1 < argc 조건에 따라 분기함 */
            lab.frame.height = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--night")) {
            lab.frame.sun_enabled = 0; /* lab.frame.sun_enabled: 0 저장 */
            lab.frame.ambient = .17f;
        } else if (!strcmp(argv[i], "--no-motion"))
            lab.frame.foliage = lab.frame.grass = lab.frame.water = lab.frame.smoke = 0; /* lab.frame.foliage: lab.frame.grass = lab.frame.water = lab.frame.smoke = 0 저장 */
        else if (!strcmp(argv[i], "--no-foliage"))
            lab.frame.foliage = 0;
        else if (!strcmp(argv[i], "--no-grass")) /* 앞 조건이 아니면 !strcmp(argv[i], "--no-grass") 조건에 따라 분기함 */
            lab.frame.grass = 0;
        else if (!strcmp(argv[i], "--no-water"))
            lab.frame.water = 0; /* lab.frame.water: 0 저장 */
        else if (!strcmp(argv[i], "--no-smoke"))
            lab.frame.smoke = 0;
        else if (!strcmp(argv[i], "--no-shadows")) /* 앞 조건이 아니면 !strcmp(argv[i], "--no-shadows") 조건에 따라 분기함 */
            lab.frame.shadows = 0;
        else if (!strcmp(argv[i], "--view") && i + 1 < argc)
            lab.frame.view = atoi(argv[++i]); /* lab.frame.view: atoi 반환값 저장 */
        else {
            fprintf(stderr, u8"알 수 없는 GPU 검사 인자: %s\n", argv[i]);
            return 2; /* 2 반환 */
        }
    }
    if (lab.frame.width < 64 || lab.frame.height < 64 || lab.frame.width > 3840 || lab.frame.height > 2160 || /* lab.frame.width < 64 || lab.frame.height < 64 || lab.frame.width > 3840 || lab.frame.height > 2… 조건에 따라 분기함 */
        lab.frame.pixel_scale < 0 || lab.frame.pixel_scale > 6 || lab.frames < 0 || lab.frames > 1000000 ||
        lab.lights < 0 || lab.lights > 16 || lab.warmup < 0 || lab.warmup > 1000000 ||
        !isfinite(lab.start_time) || !isfinite(lab.azimuth) || !isfinite(lab.elevation) || /* if의 조건식에 !isfinite(lab.start_time) || !isfinite(lab.azimuth) || !isfinite(lab.eleva… 항목을 결합함 */
        lab.elevation < 5 || lab.elevation > 85)
        return 2;
    if (!isfinite(lab.seconds) || lab.seconds < 0 || lab.seconds > 86400) /* !isfinite(lab.seconds) || lab.seconds < 0 || lab.seconds > 86400 조건에 따라 분기함 */
        return 2;
    if (!lab.assets[0]) {
        char exe[GAME_PATH_BYTES], file[GAME_PATH_BYTES]; /* exe[GAME_PATH_BYTES]·file[GAME_PATH_BYTES] 저장 공간을 선언함 */
        if (!game_executable_directory(exe, sizeof(exe), argv[0]) ||
            !game_join_path(lab.assets, sizeof(lab.assets), exe, "assets") ||
            !game_join_path(file, sizeof(file), lab.assets, "lighting_lab/pixel_albedo.png")) /* if의 조건식에 !game_join_path(file, sizeof(file), lab.assets, "lighting_lab/pixel_albedo… 항목을 결합함 */
            return 1;
        FILE *existing = platform_fopen_utf8(file, "rb");
        if (existing) /* existing 조건에 따라 분기함 */
            fclose(existing);
        else
            snprintf(lab.assets, sizeof(lab.assets), "%s/game/assets", CASTLE_GPU_ROOT); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    }
    if (compute || resources || effects) {
        lab.natural_scene = lab.frame.natural = lab.frame.pixel_scale = 0; /* lab의 natural 장면(natural_scene): lab.frame.natural = lab.frame.pixel_scale = 0 저장 */
    }
    if (lab.natural_scene) {
        lab.frame.map_width = 64; /* lab.frame.map_width: 64 저장 */
        lab.frame.map_height = 40;
    }
    if (lab.dense) /* lab.dense 조건에 따라 분기함 */
        lab.frame.map_width = lab.frame.map_height = 64;
    if (lab.dense)
        lab.frame.grass_density = .9f; /* lab.frame.grass_density: .9f 저장 */
    SetTraceLogLevel(LOG_WARNING);
    if (lab.shadow_scene) {
        lab.frame.map_width = 32; /* lab.frame.map_width: 32 저장 */
        lab.frame.map_height = 20;
    }
    SetConfigFlags(compute || resources || effects || natural_checks || shadow_checks || lab.hidden /* SetConfigFlags 함수를 호출함 */
                       ? FLAG_WINDOW_HIDDEN
                       : FLAG_WINDOW_RESIZABLE);
    InitWindow(lab.frame.width, lab.frame.height, u8"GPU 픽셀 풍경 실험실"); /* InitWindow 함수를 호출함 */
    if (!IsWindowReady())
        return 1;
    if (compute) { /* compute 조건에 따라 분기함 */
        result = castle_gpu_check_compute();
        CloseWindow();
        return result; /* 텍스처(result) 반환 */
    }
    if (resources) {
        for (int i = 0; i < 3; i++) { /* int i = 0부터 i < 3 동안 반복함 */
            CastleGpu *gpu = castle_gpu_create();
            if (!gpu) {
                result = 1; /* 텍스처(result): 1 저장 */
                break;
            }
            castle_gpu_destroy(gpu); /* castle GPU 처리를 해제함 (castle_gpu_destroy) */
            if (castle_gpu_live_objects())
                result = 1; /* 텍스처(result): 1 저장 */
        }
        printf("GPU RESOURCES: live=%u errors=%d\n", castle_gpu_live_objects(), result);
        CloseWindow(); /* CloseWindow 함수를 호출함 */
        return result;
    }
    lab.gpu = castle_gpu_create(); /* lab의 gpu: castle_gpu_create 반환값 저장 */
    if (!lab.gpu) {
        CloseWindow();
        return 1; /* 1 반환 */
    }
    lab.albedo = texture(&lab, "lighting_lab/pixel_albedo.png");
    lab.normal = texture(&lab, "lighting_lab/pixel_normals.png"); /* lab의 법선(normal): 텍스처 표본값 저장 */
    lab.surface = texture(&lab, "lighting_lab/pixel_surface.png");
    lab.water = texture(&lab, "terrain/biomes.png");
    lab.scenery = texture(&lab, "lighting_lab/scenery_masks.png"); /* lab의 scenery: 텍스처 표본값 저장 */
    lab.contact_policy = texture(&lab, "lighting_lab/contact_policy.png");
    lab.animal = texture(&lab, "animals/walk.png");
    lab.bridge = texture(&lab, "roads/bridges.png"); /* lab의 교량(bridge): 텍스처 표본값 저장 */
    if (!lab.albedo.id || !lab.normal.id || !lab.surface.id || !lab.water.id || !lab.scenery.id ||
        !lab.contact_policy.id || !lab.animal.id || !lab.bridge.id) {
        result = 1; /* 텍스처(result): 1 저장 */
        goto finish;
    }
    castle_gpu_scenery(lab.gpu, lab.scenery); /* castle_gpu_scenery 함수를 호출함 */
    castle_gpu_contact_policy(lab.gpu, lab.contact_policy);
    if (shadow_checks) {
        result = check_shadow_cut(&lab); /* 텍스처(result): check_shadow_cut 반환값 저장 */
        goto finish;
    }
    if (natural_checks) { /* natural_checks 조건에 따라 분기함 */
        result = check_natural(&lab);
        goto finish; /* finish 지정된 분기 지점으로 이동함 */
    }
    if (effects) {
        result = check_effects(&lab); /* 텍스처(result): check_effects 반환값 저장 */
        goto finish;
    }
    if ((lab.benchmark || lab.report) && !lab.frames) /* (lab.benchmark || lab.report) && !lab.frames 조건에 따라 분기함 */
        lab.frames = 600;
    if (lab.seconds > 0)
        lab.frames = 1000000; /* lab의 frames: 1000000 저장 */
    if (lab.capture && !lab.frames)
        lab.frames = 8;
    if (lab.report) { /* lab.report 조건에 따라 분기함 */
        samples = calloc(lab.seconds > 0 ? 6000 : (size_t)lab.frames, sizeof(*samples));
        if (!samples) {
            result = 1; /* 텍스처(result): 1 저장 */
            goto finish; /* finish 지정된 분기 지점으로 이동함 */
        }
    }
    if (!lab.frames) /* lab의 frames 값이 비어 있는지 확인함 */
        lab.font = hud_font(&lab);
    SetTargetFPS(lab.benchmark ? 0 : 60);
    double run_started = GetTime(); /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    CastleGpuStats soak_baseline = {0};
    int soak_ready = 0;
    for (int frame = 0; !WindowShouldClose(); frame++) { /* int frame = 0부터 !WindowShouldClose() 동안 반복함 */
        double started = GetTime();
        lab.frame.time = lab.start_time + frame / 60.0f;
        lab.frame.delta = 1.0f / 60; /* lab.frame.delta: 1.0f / 60 저장 */
        if (lab.seconds > 0) {
            lab.frame.delta = fminf(.05f, GetFrameTime());
            lab.start_time += lab.frame.delta; /* lab의 시작 시간(start_time): lab.frame.delta 더함 */
            lab.frame.time = lab.start_time;
        }
        if (!lab.frames) { /* lab의 frames 값이 비어 있는지 확인함 */
            if (lab.shadow_scene) {
                if (IsKeyPressed(KEY_THREE))
                    lab.probe_kind = GPU_MATERIAL_ROCK; /* lab의 probe 종류(probe_kind): GPU 재질 rock(GPU_MATERIAL_ROCK) 저장 */
                if (IsKeyPressed(KEY_FOUR))
                    lab.probe_kind = GPU_MATERIAL_ACTOR;
                if (IsKeyPressed(KEY_FIVE)) /* IsKeyPressed(KEY_FIVE) 조건에 따라 분기함 */
                    lab.probe_kind = GPU_MATERIAL_TREE;
                if (IsKeyPressed(KEY_F))
                    lab.flip_probe = !lab.flip_probe; /* lab의 flip_probe: !lab.flip_probe 저장 */
            }
            lab.frame.delta = fminf(.05f, GetFrameTime());
            lab.start_time += lab.frame.delta; /* lab의 시작 시간(start_time): lab.frame.delta 더함 */
            lab.frame.time = lab.start_time;
            lab.frame.width = GetScreenWidth();
            lab.frame.height = GetScreenHeight(); /* lab.frame.height: 창 높이 저장 */
        }
        float world_width = lab.dense ? 1024.0f : 512.0f, world_height = lab.dense ? 1024.0f : 320.0f;
        lab.frame.scale = fminf(lab.frame.width / world_width, lab.frame.height / world_height); /* lab.frame.scale: lab.frame.width / world_width·lab.frame.height / world_height 중 작은 값 저장 */
        lab.frame.origin[0] = (world_width - lab.frame.width / lab.frame.scale) * .5f;
        lab.frame.origin[1] = (world_height - lab.frame.height / lab.frame.scale) * .5f;
        if (lab.frame.pixel_scale > 0) { /* lab.frame.pixel_scale > 0 조건에 따라 분기함 */
            CastleGpuViewport viewport = castle_gpu_viewport(&lab.frame);
            lab.frame.scale = 1;
            lab.frame.origin[0] = lab.center.x - viewport.width * .5f; /* lab.frame.origin[0]: lab.center.x - viewport.width * .5f 저장 */
            lab.frame.origin[1] = lab.center.y - viewport.height * .5f;
        }
        if (!lab.frames) { /* lab의 frames 값이 비어 있는지 확인함 */
            if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
                Vector2 movement = GetMouseDelta();
                lab.center.x -= movement.x / fmaxf(1, (float)lab.frame.pixel_scale); /* lab.center.x: movement.x / fmaxf(1, (float)lab.frame.pixel_scale) 뺌 */
                lab.center.y -= movement.y / fmaxf(1, (float)lab.frame.pixel_scale);
            }
            if (GetMouseWheelMove() != 0) /* GetMouseWheelMove() != 0 조건에 따라 분기함 */
                lab.frame.pixel_scale = (int)fmaxf(1, fminf(6, lab.frame.pixel_scale + GetMouseWheelMove()));
            if (IsKeyPressed(KEY_ONE)) {
                lab.frame.sun_enabled = 1; /* lab.frame.sun_enabled: 1 저장 */
                lab.frame.ambient = .5f;
            }
            if (IsKeyPressed(KEY_TWO)) { /* IsKeyPressed(KEY_TWO) 조건에 따라 분기함 */
                lab.frame.sun_enabled = 0;
                lab.frame.ambient = .17f; /* lab.frame.ambient: .17f 저장 */
            }
            if (IsKeyPressed(KEY_S))
                lab.frame.shadows = !lab.frame.shadows; /* lab.frame.shadows: !lab.frame.shadows 저장 */
            if (IsKeyPressed(KEY_G))
                lab.frame.grass = !lab.frame.grass;
            if (IsKeyPressed(KEY_L)) /* IsKeyPressed(KEY_L) 조건에 따라 분기함 */
                lab.frame.foliage = !lab.frame.foliage;
            if (IsKeyPressed(KEY_W))
                lab.frame.water = !lab.frame.water; /* lab.frame.water: !lab.frame.water 저장 */
            if (IsKeyPressed(KEY_M))
                lab.frame.smoke = !lab.frame.smoke;
            if (IsKeyPressed(KEY_TAB)) /* IsKeyPressed(KEY_TAB) 조건에 따라 분기함 */
                lab.frame.view = (lab.frame.view + 1) % 4;
            if (IsKeyPressed(KEY_H))
                lab.hud = !lab.hud; /* lab의 hud: !lab.hud 저장 */
            if (IsKeyDown(KEY_LEFT))
                lab.azimuth -= .8f;
            if (IsKeyDown(KEY_RIGHT)) /* IsKeyDown(KEY_RIGHT) 조건에 따라 분기함 */
                lab.azimuth += .8f;
            if (IsKeyDown(KEY_UP))
                lab.elevation = fminf(80, lab.elevation + .5f); /* lab의 elevation: 80·lab.elevation + .5f 중 작은 값 저장 */
            if (IsKeyDown(KEY_DOWN))
                lab.elevation = fmaxf(12, lab.elevation - .5f); /* lab의 elevation: 12·lab.elevation - .5f 중 큰 값 저장 */
        }
        if (lab.frame.pixel_scale > 0) {
            CastleGpuViewport viewport = castle_gpu_viewport(&lab.frame); /* 뷰포트(viewport): 초기값으로 castle_gpu_viewport 반환값 이용 */
            lab.frame.origin[0] = lab.center.x - viewport.width * .5f;
            lab.frame.origin[1] = lab.center.y - viewport.height * .5f; /* lab.frame.origin[1]: lab.center.y - viewport.height * .5f 저장 */
        }
        submit(&lab);
        if (!lab.frames && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) { /* !lab.frames && IsMouseButtonDown(MOUSE_BUTTON_RIGHT) 조건에 따라 분기함 */
            Vector2 p = castle_gpu_screen_to_world(&lab.frame, GetMousePosition());
            CastleGpuLight light = {{p.x, p.y + 25, 28, 150}, {1.12f, .67f, .28f, 1.1f}, {0}};
            (void)castle_gpu_light(lab.gpu, &light); /* castle GPU 광원 처리에 castle_gpu_light 함수를 이용함 */
        }
        BeginDrawing();
        ClearBackground(BLACK); /* 현재 출력 대상을 지정 색으로 지움 */
        if (!castle_gpu_render(lab.gpu)) {
            EndDrawing();
            result = 1; /* 텍스처(result): 1 저장 */
            break;
        }
        castle_gpu_present(lab.gpu, (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()}); /* castle_gpu_present 함수를 호출함 */
        if (!lab.frames)
            hud(&lab);
        EndDrawing(); /* 완성 프레임을 화면에 표시함 */
        if (samples && frame >= lab.warmup) {
            CastleGpuStats stats = castle_gpu_stats(lab.gpu);
            if (lab.seconds <= 0) { /* lab.seconds <= 0 조건에 따라 분기함 */
                samples[sample_count++].wall = (GetTime() - started) * 1000;
                samples[sample_count - 1].frame_id = (uint64_t)frame;
            } else if ((frame - lab.warmup) % 60 == 0) { /* 앞 조건이 아니면 (frame - lab.warmup) % 60 == 0 조건에 따라 분기함 */
                size_t index = (size_t)(frame - lab.warmup) / 60 % 6000;
                samples[index] = (Sample){.wall = (GetTime() - started) * 1000, .frame_id = (uint64_t)frame};
                if (sample_count < 6000) /* sample_count < 6000 조건에 따라 분기함 */
                    sample_count++;
            }
            if (stats.timed_frames != last_timed && stats.timed_frame_id >= (uint64_t)lab.warmup && /* stats.timed_frames != last_timed && stats.timed_frame_id >= (uint64_t)lab.warmup && 조건에 따라 분기함 */
                (lab.seconds > 0 || stats.timed_frame_id < (uint64_t)lab.frames)) {
                uint64_t offset = stats.timed_frame_id - (uint64_t)lab.warmup;
                Sample *timed = lab.seconds > 0 ? (offset % 60 == 0 ? &samples[offset / 60 % 6000] : NULL) /* timed: 초기값으로 lab.seconds > 0 ? (offset % 60 == 0 ? &samples[offset / 60 % 6000] : NULL) 이용 */
                                                : &samples[offset];
                if (timed && timed->frame_id == stats.timed_frame_id) {
                    timed->phase[0] = stats.fields_ms; /* timed->phase[0]: stats의 fields_ms 저장 */
                    timed->phase[1] = stats.geometry_ms;
                    timed->phase[2] = stats.shadows_ms;
                    timed->phase[3] = stats.lighting_ms; /* timed->phase[3]: stats의 조명 ms(lighting_ms) 저장 */
                    timed->phase[4] = stats.smoke_ms;
                    timed->timed = 1; /* timed의 timed: 1 저장 */
                }
            }
            last_timed = stats.timed_frames; /* 마지막값 timed(last_timed): stats의 timed_frames 저장 */
        }
        if (lab.seconds > 0 && frame >= lab.warmup && frame % 300 == 0) {
            CastleGpuStats current = castle_gpu_stats(lab.gpu); /* 현재값(current): 초기값으로 castle_gpu_stats 반환값 이용 */
            if (soak_ready && (current.live_objects != soak_baseline.live_objects ||
                               current.texture_bytes != soak_baseline.texture_bytes ||
                               current.buffer_bytes != soak_baseline.buffer_bytes)) { /* if의 조건식에 current.buffer_bytes != soak_baseline.buffer_bytes)) { 항목을 결합함 */
                fprintf(stderr, u8"장시간 검사 중 GPU 자원 사용량이 증가했습니다.\n");
                result = 1;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            soak_baseline = current;
            soak_ready = 1; /* soak_ready: 1 저장 */
        }
        if (lab.frames && lab.seconds <= 0 && frame + 1 >= lab.frames)
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        if (lab.seconds > 0 && GetTime() - run_started >= lab.seconds)
            break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    lab.elapsed_seconds = GetTime() - run_started;
    if (lab.seconds > 0 && samples) /* lab.seconds > 0 && samples 조건에 따라 분기함 */
        qsort(samples, (size_t)sample_count, sizeof(*samples), sample_order);
    report(&lab);
    result |= castle_gpu_validate(lab.gpu); /* 텍스처(result): castle_gpu_validate 반환값 비트 표식을 합침 */
    result |= benchmark_report(&lab, samples, sample_count);
    if (lab.capture) {
        RenderTexture2D target = {0}; /* 목표(target): 모든 필드를 0으로 초기화함 */
        Texture2D capture_texture = castle_gpu_output(lab.gpu);
        if (lab.frame.pixel_scale > 0 && !lab.capture_logical) {
            target = LoadRenderTexture(lab.frame.width, lab.frame.height); /* 목표(target): LoadRenderTexture 반환값 저장 */
            BeginTextureMode(target);
            ClearBackground(BLACK);
            castle_gpu_present(lab.gpu, (Rectangle){0, 0, (float)lab.frame.width, (float)lab.frame.height}); /* castle_gpu_present 함수를 호출함 */
            EndTextureMode();
            capture_texture = target.texture; /* 텍스처(capture_texture): target의 텍스처(texture) 저장 */
        }
        Image image = LoadImageFromTexture(capture_texture);
        ImageFlipVertical(&image); /* ImageFlipVertical 함수를 호출함 */
        int size = 0;
        unsigned char *png = ExportImageToMemory(image, ".png", &size);
        result |= !png || !game_write_bytes(lab.capture, png, (size_t)size); /* 텍스처(result): !png || !game_write_bytes(lab.capture, png, (size_t)size) 비트 표식을 합침 */
        MemFree(png);
        UnloadImage(image);
        if (target.id) /* target.id 조건에 따라 분기함 */
            UnloadRenderTexture(target);
    }
finish: /* finish 분기 진입 지점을 정의함 */
    free(samples);
    if (lab.font.texture.id)
        UnloadFont(lab.font); /* UnloadFont 함수를 호출함 */
    UnloadTexture(lab.albedo);
    UnloadTexture(lab.normal);
    UnloadTexture(lab.surface); /* GPU 텍스처를 해제함 */
    UnloadTexture(lab.water);
    UnloadTexture(lab.scenery);
    UnloadTexture(lab.contact_policy); /* GPU 텍스처를 해제함 */
    UnloadTexture(lab.animal);
    UnloadTexture(lab.bridge);
    castle_gpu_destroy(lab.gpu); /* castle GPU 처리를 해제함 (castle_gpu_destroy) */
    if (castle_gpu_live_objects()) {
        fprintf(stderr, "GPU resource leak: %u\n", castle_gpu_live_objects());
        result = 1; /* 텍스처(result): 1 저장 */
    }
    CloseWindow();
    return result; /* 텍스처(result) 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    if (!game_arguments(&args, argc, argv))
        return 2;
    int result = run(args.count, args.values); /* 결과 코드(result): 초기값으로 run 반환값 이용 */
    game_arguments_free(&args);
    return result; /* 결과 코드(result) 반환 */
}
