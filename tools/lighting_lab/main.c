/* main.c — 실제 게임과 분리한 2D 노멀·높이·차폐 조명 실험실 */
#include "lighting_lab.h"
#include "storage.h"
#include "raymath.h" /* raymath.h의 선언을 이용함 */
#include "rlgl.h"
#if !defined(_WIN32)
#include <GL/gl.h> /* GL/gl.h의 선언을 이용함 */
#endif
#define GLFW_INCLUDE_NONE
#include "GLFW/glfw3.h" /* GLFW/glfw3.h의 선언을 이용함 */
#include "gbuffer.h"
#include "lighting.h"
#include <errno.h> /* errno.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
#ifndef CASTLE_LIGHTING_ROOT
#define CASTLE_LIGHTING_ROOT "." /* castle 조명 루트폴더(CASTLE_LIGHTING_ROOT) 상수를 "."로 정의함 */
#endif
#define BUFFER_W 512
#define BUFFER_H 384 /* 버퍼 높이(BUFFER_H) 상수를 384로 정의함 */
#define WORLD_LEFT (-16.0f)
#define WORLD_TOP (-8.0f)
#define WORLD_W 256.0f /* 월드 너비(WORLD_W) 상수를 256.0f로 정의함 */
#define WORLD_H 192.0f

typedef struct LabObject {
    int kind, flip; /* 종류(kind)·flip 저장 공간을 선언함 */
    Vector2 position;
} LabObject;
typedef struct Lab { /* Lab 구조체의 멤버 구성을 정의함 */
    Texture2D albedo, normals, surface;
    RenderTexture2D buffer[3], result;
    Shader geometry, lighting; /* geometry·조명(lighting) 저장 공간을 선언함 */
    Font font;
    Rectangle bounds[LAB_KIND_COUNT], viewport;
    LabObject objects[16]; /* objects[16] 저장 공간을 선언함 */
    int object_count;
    int mode, sun, torch, interior, cursor, paused;
    float azimuth, elevation, ambient, exposure, time; /* azimuth·elevation·ambient·exposure·시간(time) 저장 공간을 선언함 */
    Vector3 cursor_position;
    double frame_ms; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
} Lab;
static const char *const mode_names[] = {u8"알베도", u8"노멀 조명", u8"그림자 포함",
                                         u8"노멀",   u8"높이",      u8"차폐"}; /* 모드 이름목록(mode_names)의 순서에 맞춰 u8"노멀", u8"높이", u8"차폐"} 초기 데이터를 배치함 */
static char *shader_text(const char *const *lines) { /* 셰이더 문자열 관련 처리를 수행함 */
    size_t size = 1;
    for (int i = 0; lines[i]; i++) /* int i = 0부터 lines[i] 동안 반복함 */
        size += strlen(lines[i]);
    char *text = malloc(size);
    if (!text) /* 문자열(text) 중 0 또는 널인 값이 있는지 확인함 */
        return NULL;
    text[0] = 0;
    size_t at = 0; /* at: 초기값으로 0 이용 */
    for (int i = 0; lines[i]; i++) {
        size_t n = strlen(lines[i]);
        memcpy(text + at, lines[i], n); /* lines[i] 내용을 text + at로 복사함 */
        at += n;
    }
    text[at] = 0; /* text[at]: 0 저장 */
    return text;
}
static Image image_file(const char *path) { /* 이미지 파일 관련 처리를 수행함 */
    int length = 0;
    unsigned char *bytes = game_read_bytes(path, &length);
    Image image = bytes ? LoadImageFromMemory(".png", bytes, length) : (Image){0}; /* 이미지(image): 초기값으로 bytes ? LoadImageFromMemory(".png", bytes, length) : (Image){0} 이용 */
    free(bytes);
    if (image.data)
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    return image;
}
static Texture2D texture_file(const char *path) { /* 텍스처 파일 관련 처리를 수행함 */
    Image image = image_file(path);
    Texture2D texture = image.data ? LoadTextureFromImage(image) : (Texture2D){0};
    if (image.data) /* image.data 조건에 따라 분기함 */
        UnloadImage(image);
    if (texture.id)
        SetTextureFilter(texture, TEXTURE_FILTER_POINT); /* 텍스처의 확대·축소 표본 방식을 설정함 */
    return texture;
}
static int export_image(Image image, const char *path) { /* export 이미지 관련 처리를 수행함 */
    int length = 0;
    unsigned char *bytes = ExportImageToMemory(image, ".png", &length);
    int ok = bytes && game_write_bytes(path, bytes, (size_t)length); /* 성공여부(ok): 초기값으로 bytes && game_write_bytes(path, bytes, (size_t)length) 이용 */
    MemFree(bytes);
    return ok; /* 성공여부(ok) 반환 */
}
static int screenshot(const char *directory, const char *name, int scene_only, Lab *lab) { /* screenshot 함수의 처리 범위를 정의함 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    if (!game_make_dirs(directory) || !game_join_path(path, sizeof(path), directory, name))
        return 0;
    Image image = scene_only ? LoadImageFromTexture(lab->result.texture) : LoadImageFromScreen(); /* 이미지(image): 초기값으로 scene_only ? LoadImageFromTexture(lab->result.texture) : LoadImageFromScr… 이용 */
    if (!image.data)
        return 0;
    if (scene_only) /* scene_only 조건에 따라 분기함 */
        ImageFlipVertical(&image);
    int ok = export_image(image, path);
    UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
    return ok;
}
static Font korean_font(void) { /* korean 글꼴 관련 처리를 수행함 */
    const char *letters =
        u8"맵 · 조명 실험실 정사각 지면 높이 발밑 정렬 알베도 노멀 그림자 포함 차폐 낮 석양 밤 태양 방향 "
        u8"고도 토치 실내등 이동광 켜짐 꺼짐 인물 정지 재생 화살표 좌우 상하 드래그 월드 좌표 창문을 통과한 " /* 모드 이름목록(mode_names)의 순서에 맞춰 u8"고도 토치 실내등 이동광 켜짐 꺼짐 인물 정지 재생 화살표 좌우 상하 드래그 월드 좌표 창문을 통과한 " 초기 데이터를 배치함 */
        u8"빛 벽 뒤 바닥 주의 프레임 소프트웨어 기준 구체 건물 나무 바위 상자 물 잔디 석재 원화 "
        u8"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz[]/.,:()-+%";
    int count = 0, unique_count = 0; /* 개수(count): 초기값으로 0, unique_count = 0 이용 */
    int *points = LoadCodepoints(letters, &count), unique[512];
    for (int i = 0; i < count && unique_count < 512; i++) {
        int exists = 0; /* exists: 초기값으로 0 이용 */
        for (int j = 0; j < unique_count; j++)
            exists |= unique[j] == points[i];
        if (!exists && points[i] >= 32) /* !exists && points[i] >= 32 조건에 따라 분기함 */
            unique[unique_count++] = points[i];
    }
    UnloadCodepoints(points); /* UnloadCodepoints 함수를 호출함 */
    char path[GAME_PATH_BYTES];
    int length = 0;
    (void)snprintf(path, sizeof(path), "%s/game/assets/fonts/Galmuri11.ttf", CASTLE_LIGHTING_ROOT); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    unsigned char *bytes = game_read_bytes(path, &length);
    Font font = bytes ? LoadFontFromMemory(".ttf", bytes, length, 20, unique, unique_count) : (Font){0};
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    if (font.texture.id)
        SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);
    return font; /* 글꼴(font) 반환 */
}
static int load_lab(Lab *lab) { /* lab 처리를 불러옴 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    (void)snprintf(path, sizeof(path), "%s/game/assets/lighting_lab/lighting_albedo.png",
                   CASTLE_LIGHTING_ROOT);
    Image albedo = image_file(path); /* 이미지(albedo): 초기값으로 image_file 반환값 이용 */
    if (!albedo.data)
        return 0;
    for (int i = 0; i < LAB_KIND_COUNT; i++) { /* int i = 0부터 i < LAB_KIND_COUNT 동안 반복함 */
        Image cell = ImageFromImage(albedo, (Rectangle){(float)((i % 4) * LAB_CELL),
                                                        (float)((i / 4) * LAB_CELL), LAB_CELL, LAB_CELL});
        lab->bounds[i] = GetImageAlphaBorder(cell, .5f); /* lab->bounds[i]: 유효 알파 화소를 감싼 사각형 저장 */
        UnloadImage(cell);
    }
    lab->albedo = LoadTextureFromImage(albedo); /* lab의 이미지(albedo): 이미지에서 생성한 GPU 텍스처 저장 */
    UnloadImage(albedo);
    SetTextureFilter(lab->albedo, TEXTURE_FILTER_POINT);
    (void)snprintf(path, sizeof(path), "%s/game/assets/lighting_lab/lighting_normals.png", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                   CASTLE_LIGHTING_ROOT);
    lab->normals = texture_file(path);
    (void)snprintf(path, sizeof(path), "%s/game/assets/lighting_lab/lighting_surface.png", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                   CASTLE_LIGHTING_ROOT);
    lab->surface = texture_file(path);
    char *g = shader_text(LAB_GBUFFER_LINES), *l = shader_text(LAB_LIGHTING_LINES); /* g: 초기값으로 shader_text 반환값 이용 */
    if (!g || !l) {
        free(g);
        free(l); /* l의 동적 메모리를 해제함 */
        return 0;
    }
    lab->geometry = LoadShaderFromMemory(NULL, g); /* lab의 geometry: LoadShaderFromMemory 반환값 저장 */
    lab->lighting = LoadShaderFromMemory(NULL, l);
    free(g);
    free(l); /* l의 동적 메모리를 해제함 */
    if (!lab->geometry.id || !lab->lighting.id || lab->geometry.id == rlGetShaderIdDefault() ||
        lab->lighting.id == rlGetShaderIdDefault())
        return 0; /* 0 반환 */
    for (int i = 0; i < 3; i++) {
        lab->buffer[i] = LoadRenderTexture(BUFFER_W, BUFFER_H);
        if (!lab->buffer[i].id) /* !lab->buffer[i].id 조건에 따라 분기함 */
            return 0;
        SetTextureFilter(lab->buffer[i].texture, TEXTURE_FILTER_POINT); /* 텍스처의 확대·축소 표본 방식을 설정함 */
    }
    lab->result = LoadRenderTexture(BUFFER_W, BUFFER_H);
    if (!lab->result.id) /* !lab->result.id 조건에 따라 분기함 */
        return 0;
    SetTextureFilter(lab->result.texture, TEXTURE_FILTER_POINT);
    lab->font = korean_font(); /* lab의 글꼴(font): korean_font 반환값 저장 */
    return lab->albedo.id && lab->normals.id && lab->surface.id && lab->font.texture.id && lab->result.id;
}
static void free_lab(Lab *lab) { /* lab 처리를 해제함 */
    if (lab->font.texture.id)
        UnloadFont(lab->font);
    if (lab->albedo.id) /* lab->albedo.id 조건에 따라 분기함 */
        UnloadTexture(lab->albedo);
    if (lab->normals.id)
        UnloadTexture(lab->normals); /* GPU 텍스처를 해제함 */
    if (lab->surface.id)
        UnloadTexture(lab->surface);
    for (int i = 0; i < 3; i++) /* int i = 0부터 i < 3 동안 반복함 */
        if (lab->buffer[i].id)
            UnloadRenderTexture(lab->buffer[i]);
    if (lab->result.id) /* lab->result.id 조건에 따라 분기함 */
        UnloadRenderTexture(lab->result);
    if (lab->geometry.id && lab->geometry.id != rlGetShaderIdDefault())
        UnloadShader(lab->geometry); /* UnloadShader 함수를 호출함 */
    if (lab->lighting.id && lab->lighting.id != rlGetShaderIdDefault())
        UnloadShader(lab->lighting); /* UnloadShader 함수를 호출함 */
}
static void preset(Lab *lab, int which) { /* preset 함수의 처리 범위를 정의함 */
    lab->mode = 2; /* lab의 모드(mode): 2 저장 */
    lab->torch = 1;
    lab->interior = 1;
    lab->cursor = 0; /* lab의 커서(cursor): 0 저장 */
    lab->sun = which != 2;
    lab->azimuth = which == 1 ? 215.0f : 135.0f;
    lab->elevation = which == 1 ? 16.0f : 55.0f; /* lab의 elevation: which == 1 ? 16.0f : 55.0f 저장 */
    lab->ambient = which == 2 ? .025f : which == 1 ? .08f : .24f;
    lab->exposure = 1.1f; /* lab의 exposure: 1.1f 저장 */
}
static int compare_objects(const void *left, const void *right) { /* compare_objects 함수의 처리 범위를 정의함 */
    const LabObject *a = left, *b = right; /* a: 초기값으로 left, *b = right 이용 */
    return (a->position.y > b->position.y) - (a->position.y < b->position.y);
}
static void scene(Lab *lab) { /* 장면 관련 처리를 수행함 */
    float t = lab->time;
    int walk[] = {LAB_NPC, LAB_NPC_STEP_A, LAB_NPC_STEP_B, LAB_NPC_STEP_C};
    LabObject objects[] = {{LAB_HOUSE, 0, {64, 72}}, /* objects[]: 배열·구조체 초기 항목을 지정함 */
                           {LAB_OPEN_HOUSE, 0, {168, 72}},
                           {LAB_TREE, 0, {24, 120}},
                           {LAB_ROCK, 0, {144, 132}}, /* objects의 순서에 맞춰 {LAB_ROCK, 0, {144, 132}} 초기 데이터를 배치함 */
                           {LAB_CRATE, 0, {90, 124}},
                           {LAB_TORCH, 0, {112, 124}},
                           {LAB_WALL, 0, {168, 148}}, /* objects의 순서에 맞춰 {LAB_WALL, 0, {168, 148}} 초기 데이터를 배치함 */
                           {LAB_BALL, 0, {212, 132}},
                           {walk[(int)(t * 5) % 4], 0, {128 + sinf(t * .45f) * 24, 110}},
                           {LAB_NPC, 1, {40, 148}}}; /* objects의 순서에 맞춰 {LAB_NPC, 1, {40, 148}}} 초기 데이터를 배치함 */
    lab->object_count = (int)(sizeof(objects) / sizeof(objects[0]));
    memcpy(lab->objects, objects, sizeof(objects));
    qsort(lab->objects, (size_t)lab->object_count, sizeof(lab->objects[0]), compare_objects); /* 비교 함수가 정한 순서로 배열을 정렬함 */
}
static void maps(Lab *lab) { /* maps 함수의 처리 범위를 정의함 */
    SetShaderValueTexture(lab->geometry, GetShaderLocation(lab->geometry, "normalAtlas"), lab->normals); /* SetShaderValueTexture 함수를 호출함 */
    SetShaderValueTexture(lab->geometry, GetShaderLocation(lab->geometry, "surfaceAtlas"), lab->surface);
}
static void draw_sprite(Lab *lab, int kind, Vector2 pos, int flip) { /* 스프라이트 처리를 그림 */
    Rectangle bounds = lab->bounds[kind];
    Rectangle src = {kind % 4 * LAB_CELL + bounds.x, kind / 4 * LAB_CELL + bounds.y, bounds.width,
                     bounds.height}; /* Rectangle src의 초기값·계산식을 이어 구성함 */
    Rectangle dst = {pos.x + (flip ? LAB_ANCHOR_X - (bounds.x + bounds.width) / LAB_SCALE
                                   : bounds.x / LAB_SCALE - LAB_ANCHOR_X),
                     pos.y + bounds.y / LAB_SCALE - LAB_ANCHOR_Y, bounds.width / LAB_SCALE, /* Rectangle dst의 초기값·계산식을 이어 구성함 */
                     bounds.height / LAB_SCALE};
    if (flip)
        src.width = -src.width; /* src의 너비(width): -src.width 저장 */
    DrawTexturePro(lab->albedo, src, dst, (Vector2){0}, 0, WHITE);
}
static void geometry_buffers(Lab *lab) { /* geometry_buffers 함수의 처리 범위를 정의함 */
    Camera2D camera = {{-WORLD_LEFT * 2, -WORLD_TOP * 2}, {0, 0}, 0, 2};
    for (int pass = 0; pass < 3; pass++) {
        BeginTextureMode(lab->buffer[pass]); /* 출력을 렌더 텍스처로 전환함 */
        ClearBackground(BLANK);
        BeginMode2D(camera);
        BeginShaderMode(lab->geometry); /* 후속 그리기에 셰이더를 적용함 */
        rlDisableColorBlend();
        SetShaderValue(lab->geometry, GetShaderLocation(lab->geometry, "bufferPass"), &pass,
                       SHADER_UNIFORM_INT); /* SetShaderValue 호출의 후속 인자를 지정함: SHADER_UNIFORM_INT) */
        float flip = 1;
        SetShaderValue(lab->geometry, GetShaderLocation(lab->geometry, "normalFlip"), &flip,
                       SHADER_UNIFORM_FLOAT); /* SetShaderValue 호출의 후속 인자를 지정함: SHADER_UNIFORM_FLOAT) */
        maps(lab);
        for (int y = 0; y < 11; y++)
            for (int x = 0; x < 14; x++) { /* int x = 0부터 x < 14 동안 반복함 */
                int kind = y == 6 || (x == 3 && y > 3 && y < 7) || (x == 10 && y > 3 && y < 7) ? LAB_STONE
                                                                                               : LAB_GRASS;
                if (x > 10 && y < 3) /* x > 10 && y < 3 조건에 따라 분기함 */
                    kind = LAB_WATER;
                if (x < 3 && y > 8)
                    kind = LAB_DIRT; /* 종류(kind): LAB_DIRT 저장 */
                draw_sprite(lab, kind, (Vector2){(float)(x * 16 + 8), (float)(y * 16 + 8)}, 0);
            }
        for (int i = 0; i < lab->object_count; i++) { /* int i = 0부터 i < lab->object_count 동안 반복함 */
            LabObject *object = &lab->objects[i];
            float next_flip = object->flip ? -1.0f : 1.0f;
            if (next_flip != flip) { /* next_flip != flip 조건에 따라 분기함 */
                rlDrawRenderBatchActive();
                flip = next_flip;
                SetShaderValue(lab->geometry, GetShaderLocation(lab->geometry, "normalFlip"), &flip, /* SetShaderValue 함수를 호출함 */
                               SHADER_UNIFORM_FLOAT);
                maps(lab); /* maps 함수를 호출함 */
            }
            draw_sprite(lab, object->kind, object->position, object->flip); /* 스프라이트 처리를 그림 (draw_sprite) */
        }
        rlDrawRenderBatchActive();
        rlEnableColorBlend(); /* rlEnableColorBlend 함수를 호출함 */
        EndShaderMode();
        EndMode2D();
        EndTextureMode(); /* 기본 화면 출력으로 돌아감 */
    }
}
static void uniform_float(Shader shader, const char *name, float value) { /* 근무복 float 관련 처리를 수행함 */
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_FLOAT);
}
static void uniform_vec3(Shader shader, const char *name, Vector3 value) { /* 근무복 vec3 관련 처리를 수행함 */
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_VEC3);
}
static int scene_occluders(Lab *lab, float *centers, float *extents) { /* 장면 occluders 관련 처리를 수행함 */
    int count = 0;
    for (int i = 0; i < lab->object_count; i++) {
        LabPrimitive model[LAB_MAX_MODEL]; /* model[LAB_MAX_MODEL] 저장 공간을 선언함 */
        LabObject *object = &lab->objects[i];
        int parts = lab_model(object->kind, model);
        for (int j = 0; j < parts; j++) /* int j = 0부터 j < parts 동안 반복함 */
            if (model[j].occluder) {
                if (count == LAB_MAX_OCCLUDERS) {
                    fprintf(stderr, "Too many lighting occluders\n"); /* 지정 스트림에 서식 문자열을 기록함 */
                    return -1;
                }
                LabPrimitive *p = &model[j]; /* p: 초기값으로 &model[j] 이용 */
                centers[count * 4] = object->position.x + (object->flip ? -p->center.x : p->center.x);
                centers[count * 4 + 1] = object->position.y + p->center.y;
                centers[count * 4 + 2] = p->center.z; /* centers[count * 4 + 2]: p->center.z 저장 */
                centers[count * 4 + 3] = (float)p->shape;
                extents[count * 4] = p->extent.x;
                extents[count * 4 + 1] = p->extent.y; /* extents[count * 4 + 1]: p->extent.y 저장 */
                extents[count * 4 + 2] = p->extent.z;
                count++; /* 개수(count)를 1 증가시킴 */
            }
    }
    return count; /* 개수(count) 반환 */
}
static int lighting_pass(Lab *lab) { /* 조명 pass 관련 처리를 수행함 */
    float centers[LAB_MAX_OCCLUDERS * 4] = {0}, extents[LAB_MAX_OCCLUDERS * 4] = {0}; /* centers[LAB_MAX_OCCLUDERS * 4]: 배열·구조체 초기 항목을 지정함 */
    int count = scene_occluders(lab, centers, extents);
    if (count < 0)
        return 0; /* 0 반환 */
    float az = lab->azimuth * DEG2RAD, elevation = lab->elevation * DEG2RAD;
    Vector3 sun = {cosf(az) * cosf(elevation), sinf(az) * cosf(elevation), sinf(elevation)};
    Vector3 sun_color = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        lab->sun ? (lab->elevation < 25 ? (Vector3){2.3f, 1.1f, .45f} : (Vector3){1.65f, 1.55f, 1.35f})
                 : (Vector3){0};
    Vector3 ambient = {lab->ambient * .68f, lab->ambient * .82f, lab->ambient}; /* 3차원 벡터(ambient): 배열·구조체 초기 항목을 지정함 */
    float positions[16] = {112,
                           124,
                           24, /* positions의 순서에 맞춰 24 초기 데이터를 배치함 */
                           100,
                           49.5f,
                           73, /* positions의 순서에 맞춰 73 초기 데이터를 배치함 */
                           18,
                           92,
                           168, /* positions의 순서에 맞춰 168 초기 데이터를 배치함 */
                           72,
                           20,
                           84, /* positions의 순서에 맞춰 84 초기 데이터를 배치함 */
                           lab->cursor_position.x,
                           lab->cursor_position.y,
                           lab->cursor_position.z, /* lab->cursor_position.z 식의 인자·연산을 이어 구성함 */
                           90};
    float colors[16] = {2.1f, .82f,  .22f, lab->torch ? 3.2f + .15f * sinf(lab->time * 13) : 0,
                        2.1f, 1.05f, .40f, lab->interior ? 2.4f : 0, /* float colors[16]의 초기값·계산식을 이어 구성함 */
                        1.8f, .85f,  .25f, lab->interior ? 2.2f : 0,
                        .48f, 1.1f,  2.0f, lab->cursor ? 3.0f : 0};
    Shader shader = lab->lighting; /* 셰이더(shader): 초기값으로 lab의 조명(lighting) 이용 */
    Vector2 origin = {WORLD_LEFT, WORLD_TOP}, size = {WORLD_W, WORLD_H};
    BeginTextureMode(lab->result);
    ClearBackground(BLACK); /* 현재 출력 대상을 지정 색으로 지움 */
    BeginShaderMode(shader);
    SetShaderValueTexture(shader, GetShaderLocation(shader, "normalBuffer"), lab->buffer[1].texture);
    SetShaderValueTexture(shader, GetShaderLocation(shader, "surfaceBuffer"), lab->buffer[2].texture); /* SetShaderValueTexture 함수를 호출함 */
    SetShaderValue(shader, GetShaderLocation(shader, "worldOrigin"), &origin, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader, GetShaderLocation(shader, "worldSize"), &size, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader, GetShaderLocation(shader, "displayMode"), &lab->mode, SHADER_UNIFORM_INT); /* SetShaderValue 함수를 호출함 */
    SetShaderValue(shader, GetShaderLocation(shader, "occluderCount"), &count, SHADER_UNIFORM_INT);
    SetShaderValueV(shader, GetShaderLocation(shader, "occluderCenter[0]"), centers, SHADER_UNIFORM_VEC4,
                    count); /* SetShaderValueV 호출의 후속 인자를 지정함: count) */
    SetShaderValueV(shader, GetShaderLocation(shader, "occluderExtent[0]"), extents, SHADER_UNIFORM_VEC4,
                    count);
    SetShaderValueV(shader, GetShaderLocation(shader, "lightPosition[0]"), positions, SHADER_UNIFORM_VEC4, 4); /* SetShaderValueV 함수를 호출함 */
    SetShaderValueV(shader, GetShaderLocation(shader, "lightColor[0]"), colors, SHADER_UNIFORM_VEC4, 4);
    uniform_vec3(shader, "sunDirection", sun);
    uniform_vec3(shader, "sunColor", sun_color); /* 근무복 vec3 처리에 uniform_vec3 함수를 이용함 */
    uniform_vec3(shader, "ambientColor", ambient);
    uniform_float(shader, "exposure", lab->exposure);
    uniform_float(shader, "torchEnabled", (float)lab->torch); /* 근무복 float 처리에 uniform_float 함수를 이용함 */
    uniform_float(shader, "interiorEnabled", (float)lab->interior);
    uniform_float(shader, "clockTime", lab->time);
    DrawTexturePro(lab->buffer[0].texture, (Rectangle){0, 0, BUFFER_W, -BUFFER_H}, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                   (Rectangle){0, 0, BUFFER_W, BUFFER_H}, (Vector2){0}, 0, WHITE);
    EndShaderMode();
    EndTextureMode(); /* 기본 화면 출력으로 돌아감 */
    return 1;
}
static void text(Lab *lab, float x, float y, Color color, const char *s) { /* 문자열 관련 처리를 수행함 */
    DrawTextEx(lab->font, s, (Vector2){x, y}, 20, 0, color);
}
static int button(Lab *lab, Rectangle r, const char *label, int selected) { /* 버튼 관련 처리를 수행함 */
    int hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, selected ? (Color){113, 81, 43, 255}
                        : hover  ? (Color){63, 65, 75, 255} /* DrawRectangleRec 호출의 후속 인자를 지정함: : hover ? (Color){63, 65, 75, 255} */
                                 : (Color){34, 40, 49, 255});
    DrawRectangleLinesEx(r, 1, selected ? GOLD : (Color){83, 89, 98, 255});
    text(lab, r.x + 10, r.y + 8, RAYWHITE, label); /* 문자열 처리에 text 함수를 이용함 */
    return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}
static void interface(Lab *lab, int input) { /* interface 함수의 처리 범위를 정의함 */
    float w = (float)GetScreenWidth(), h = (float)GetScreenHeight(), side = 300;
    float available_w = w - side - 42, available_h = h - 70;
    float scale = fminf(available_w / WORLD_W, available_h / WORLD_H); /* 배율(scale): 초기값으로 available_w / WORLD_W·available_h / WORLD_H 중 작은 값 이용 */
    lab->viewport = (Rectangle){18 + (available_w - WORLD_W * scale) / 2,
                                42 + (available_h - WORLD_H * scale) / 2, WORLD_W * scale, WORLD_H * scale};
    Rectangle v = lab->viewport; /* 사각형(v): 초기값으로 lab의 뷰포트(viewport) 이용 */
    DrawTexturePro(lab->result.texture, (Rectangle){0, 0, BUFFER_W, -BUFFER_H}, v, (Vector2){0}, 0, WHITE);
    DrawRectangleLinesEx(v, 1, (Color){94, 101, 113, 255});
    text(lab, 18, 12, GOLD, u8"정사각 지면 · 높이 · 발밑 정렬"); /* 문자열 처리에 text 함수를 이용함 */
    float x = w - side - 6, y = 18;
    text(lab, x, y, GOLD, u8"조명 실험실");
    y += 36; /* 세로좌표(y): 36 더함 */
    for (int i = 0; i < 6; i++) {
        char label[80];
        snprintf(label, sizeof(label), "[%d] %s", i + 1, mode_names[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        if (button(lab, (Rectangle){x, y, side - 14, 34}, label, lab->mode == i) && input)
            lab->mode = i;
        y += 39; /* 세로좌표(y): 39 더함 */
    }
    const char *names[3] = {u8"낮", u8"석양", u8"밤"};
    for (int i = 0; i < 3; i++) /* int i = 0부터 i < 3 동안 반복함 */
        if (button(lab, (Rectangle){x + i * 93, y, 86, 36}, names[i], 0) && input)
            preset(lab, i);
    y += 47; /* 세로좌표(y): 47 더함 */
    char label[180];
    snprintf(label, sizeof(label), u8"태양 방향 %.0f / 고도 %.0f", lab->azimuth, lab->elevation);
    text(lab, x, y, RAYWHITE, label); /* 문자열 처리에 text 함수를 이용함 */
    y += 29;
    text(lab, x, y, GRAY, u8"화살표: 좌우 방향 / 상하 고도");
    y += 35; /* 세로좌표(y): 35 더함 */
    int *flags[4] = {&lab->sun, &lab->torch, &lab->interior, &lab->cursor};
    const char *flag_names[4] = {u8"[S] 태양", u8"[T] 토치", u8"[I] 실내등", u8"[M] 이동광"};
    for (int i = 0; i < 4; i++) { /* int i = 0부터 i < 4 동안 반복함 */
        snprintf(label, sizeof(label), "%s : %s", flag_names[i], *flags[i] ? u8"켜짐" : u8"꺼짐");
        if (button(lab, (Rectangle){x, y, side - 14, 34}, label, *flags[i]) && input)
            *flags[i] = !*flags[i]; /* *flags[i]: !*flags[i] 저장 */
        y += 39;
    }
    text(lab, x, y, GRAY, u8"맵 드래그: 이동광 월드 좌표"); /* 문자열 처리에 text 함수를 이용함 */
    y += 28;
    text(lab, x, y, GRAY, u8"[P] 인물 정지 / 재생");
    y += 31; /* 세로좌표(y): 31 더함 */
    snprintf(label, sizeof(label), u8"프레임 %.1f ms", lab->frame_ms);
    text(lab, x, y, GRAY, label); /* 문자열 처리에 text 함수를 이용함 */
}
static void input(Lab *lab, float dt) { /* 입력 관련 처리를 수행함 */
    for (int i = 0; i < 6; i++) /* int i = 0부터 i < 6 동안 반복함 */
        if (IsKeyPressed(KEY_ONE + i))
            lab->mode = i;
    if (IsKeyPressed(KEY_S)) /* IsKeyPressed(KEY_S) 조건에 따라 분기함 */
        lab->sun = !lab->sun;
    if (IsKeyPressed(KEY_T))
        lab->torch = !lab->torch; /* lab의 torch: !lab->torch 저장 */
    if (IsKeyPressed(KEY_I))
        lab->interior = !lab->interior;
    if (IsKeyPressed(KEY_M)) /* IsKeyPressed(KEY_M) 조건에 따라 분기함 */
        lab->cursor = !lab->cursor;
    if (IsKeyPressed(KEY_P))
        lab->paused = !lab->paused; /* lab의 paused: !lab->paused 저장 */
    if (IsKeyPressed(KEY_N))
        preset(lab, lab->sun ? 2 : 0);
    if (IsKeyDown(KEY_LEFT)) /* IsKeyDown(KEY_LEFT) 조건에 따라 분기함 */
        lab->azimuth -= dt * 60;
    if (IsKeyDown(KEY_RIGHT))
        lab->azimuth += dt * 60; /* lab의 azimuth: dt * 60 더함 */
    if (IsKeyDown(KEY_UP))
        lab->elevation = fminf(85, lab->elevation + dt * 35);
    if (IsKeyDown(KEY_DOWN)) /* IsKeyDown(KEY_DOWN) 조건에 따라 분기함 */
        lab->elevation = fmaxf(5, lab->elevation - dt * 35);
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), lab->viewport)) {
        Rectangle v = lab->viewport; /* 사각형(v): 초기값으로 lab의 뷰포트(viewport) 이용 */
        lab->cursor_position = (Vector3){WORLD_LEFT + (GetMouseX() - v.x) / v.width * WORLD_W,
                                         WORLD_TOP + (GetMouseY() - v.y) / v.height * WORLD_H + 24, 24};
        lab->cursor = 1; /* lab의 커서(cursor): 1 저장 */
    }
}
static int render(Lab *lab, int handle_input) { /* 렌더링 관련 처리를 수행함 */
    double start = GetTime();
    scene(lab);
    geometry_buffers(lab); /* geometry_buffers 함수를 호출함 */
    if (!lighting_pass(lab))
        return 0;
    BeginDrawing(); /* 화면 프레임 그리기를 시작함 */
    ClearBackground((Color){16, 22, 30, 255});
    interface(lab, handle_input);
    EndDrawing(); /* 완성 프레임을 화면에 표시함 */
    lab->frame_ms = (GetTime() - start) * 1000;
    return 1; /* 1 반환 */
}
static int vector_text(char *text, size_t capacity, const float *values, int count) { /* 벡터 문자열 관련 처리를 수행함 */
    size_t at = 0; /* at: 초기값으로 0 이용 */
    text[0] = 0;
    for (int i = 0; i < count; i++) {
        int n = snprintf(text + at, capacity - at, "%s%.6f", i ? "," : "", values[i]); /* n: 초기값으로 snprintf 반환값 이용 */
        if (n < 0 || (size_t)n >= capacity - at)
            return 0;
        at += (size_t)n; /* at: (size_t)n 더함 */
    }
    return 1; /* 1 반환 */
}
static int export_preview(Lab *lab, const char *directory) { /* export 미리보기 관련 처리를 수행함 */
    if (!game_make_dirs(directory)) /* !game_make_dirs(directory) 조건에 따라 분기함 */
        return 1;
    scene(lab);
    geometry_buffers(lab); /* geometry_buffers 함수를 호출함 */
    Image images[3] = {{0}};
    int errors = 0;
    const char *names[] = {"albedo.png", "normals.png", "surface.png"}; /* *names[]: 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < 3; i++) {
        images[i] = LoadImageFromTexture(lab->buffer[i].texture);
        if (!images[i].data) { /* !images[i].data 조건에 따라 분기함 */
            errors++;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        ImageFlipVertical(&images[i]); /* ImageFlipVertical 함수를 호출함 */
    }
    /* 색 공간·알파 보정이 데이터 채널을 바꾸지 않게 거칠기를 별도 불투명 PNG로 보냅니다. */
    Image roughness = GenImageColor(BUFFER_W, BUFFER_H, WHITE);
    if (!roughness.data)
        errors++; /* 오류수(errors)를 1 증가시킴 */
    if (!errors) {
        for (int i = 0; i < BUFFER_W * BUFFER_H; i++) {
            Color *surface = &((Color *)images[2].data)[i]; /* 색상(surface): 초기값으로 &((Color *)images[2].data)[i] 이용 */
            ((Color *)roughness.data)[i] = (Color){surface->a, surface->a, surface->a, 255};
            surface->a = 255; /* surface의 a: 255 저장 */
        }
        char path[GAME_PATH_BYTES];
        for (int i = 0; i < 3; i++) /* int i = 0부터 i < 3 동안 반복함 */
            errors +=
                !(game_join_path(path, sizeof(path), directory, names[i]) && export_image(images[i], path));
        errors += !(game_join_path(path, sizeof(path), directory, "roughness.png") && /* 오류수(errors): !(game_join_path(path, sizeof(path), directory, "roughness.png") && 더함 */
                    export_image(roughness, path));
    }
    for (int i = 0; i < 3; i++) /* int i = 0부터 i < 3 동안 반복함 */
        if (images[i].data)
            UnloadImage(images[i]);
    if (roughness.data) /* roughness.data 조건에 따라 분기함 */
        UnloadImage(roughness);
    float centers[LAB_MAX_OCCLUDERS * 4] = {0}, extents[LAB_MAX_OCCLUDERS * 4] = {0};
    int count = scene_occluders(lab, centers, extents); /* 개수(count): 초기값으로 scene_occluders 반환값 이용 */
    char center_text[6400], extent_text[6400], json[14000], path[GAME_PATH_BYTES];
    if (count < 0 || !vector_text(center_text, sizeof(center_text), centers, count * 4) ||
        !vector_text(extent_text, sizeof(extent_text), extents, count * 4)) /* if의 조건식에 !vector_text(extent_text, sizeof(extent_text), extents, count * 4)) 항목을 결합함 */
        return 1;
    int length = snprintf(json, sizeof(json),
                          "{\"width\":%d,\"height\":%d,\"origin\":[%.1f,%.1f],\"size\":[%.1f,%.1f]," /* centers의 순서에 맞춰 "{\"width\":%d,\"height\":%d,\"origin\":[%.1f,%.1f],\"size\":[%.1f,%.1f]," 초기 데이터를 배치함 */
                          "\"count\":%d,\"centers\":[%s],\"extents\":[%s]}\n",
                          BUFFER_W, BUFFER_H, (double)WORLD_LEFT, (double)WORLD_TOP, (double)WORLD_W,
                          (double)WORLD_H, count, center_text, extent_text); /* int length의 초기값·계산식을 이어 구성함 */
    if (length < 0 || (size_t)length >= sizeof(json))
        return 1;
    errors += !(game_join_path(path, sizeof(path), directory, "scene.json") && /* 오류수(errors): !(game_join_path(path, sizeof(path), directory, "scene.json") && 더함 */
                game_write_bytes(path, json, (size_t)length));
    printf("LIGHTING PREVIEW: occluders=%d errors=%d\n", count, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
static float pixel_light(Lab *lab, float world_x, float screen_y) { /* 화소 광원 관련 처리를 수행함 */
    Image image = LoadImageFromTexture(lab->result.texture); /* 이미지(image): 초기값으로 LoadImageFromTexture 반환값 이용 */
    ImageFlipVertical(&image);
    int x = (int)((world_x - WORLD_LEFT) / WORLD_W * BUFFER_W),
        y = (int)((screen_y - WORLD_TOP) / WORLD_H * BUFFER_H); /* 세로좌표(y): (int)((screen_y - WORLD_TOP) / WORLD_H * BUFFER_H) 저장 */
    Color c = GetImageColor(image, x, y);
    UnloadImage(image);
    return (.2126f * c.r + .7152f * c.g + .0722f * c.b) / 255; /* (.2126f * c.r + .7152f * c.g + .0722f * c.b) / 255 반환 */
}
static int verify_render(Lab *lab) { /* verify 처리를 그림 */
    int errors = 0; /* 오류수(errors): 초기값으로 0 이용 */
    preset(lab, 2);
    lab->time = 0;
    lab->interior = 0; /* lab의 interior: 0 저장 */
    lab->ambient = .015f;
    lab->mode = 1;
    if (!render(lab, 0)) /* !render(lab, 0) 조건에 따라 분기함 */
        return 1;
    float no_shadow = pixel_light(lab, 160, 156);
    lab->mode = 2; /* lab의 모드(mode): 2 저장 */
    if (!render(lab, 0))
        return 1;
    float shadow = pixel_light(lab, 160, 156); /* 그림자(shadow): 초기값으로 pixel_light 반환값 이용 */
    if (!(no_shadow > shadow + .025f))
        errors++;
    printf("GPU shadow: unoccluded=%.4f blocked=%.4f\n", no_shadow, shadow); /* 콘솔에 서식 문자열을 출력함 */
    lab->torch = 0;
    lab->interior = 1;
    lab->mode = 1; /* lab의 모드(mode): 1 저장 */
    if (!render(lab, 0))
        return 1;
    float wall_no_shadow = pixel_light(lab, 36, 112); /* 성벽 no 그림자(wall_no_shadow): 초기값으로 pixel_light 반환값 이용 */
    lab->mode = 2;
    if (!render(lab, 0))
        return 1; /* 1 반환 */
    float wall = pixel_light(lab, 36, 112), window = pixel_light(lab, 49.5f, 116);
    if (!(wall_no_shadow > wall + .015f && window > wall + .015f))
        errors++; /* 오류수(errors)를 1 증가시킴 */
    printf("GPU window: wall_without_occlusion=%.4f wall=%.4f opening=%.4f\n", wall_no_shadow, wall, window);
    lab->mode = 1;
    lab->interior = 0; /* lab의 interior: 0 저장 */
    lab->sun = 1;
    lab->elevation = 15;
    lab->azimuth = 0; /* lab의 azimuth: 0 저장 */
    if (!render(lab, 0))
        return 1;
    float east = pixel_light(lab, 216, 124); /* east: 초기값으로 pixel_light 반환값 이용 */
    lab->azimuth = 180;
    if (!render(lab, 0))
        return 1; /* 1 반환 */
    float west = pixel_light(lab, 216, 124);
    if (!(east > west + .04f))
        errors++; /* 오류수(errors)를 1 증가시킴 */
    printf("GPU normal direction: east=%.4f west=%.4f\n", east, west);
    lab->elevation = 80;
    if (!render(lab, 0)) /* !render(lab, 0) 조건에 따라 분기함 */
        return 1;
    float high_sun = pixel_light(lab, 112, 160);
    lab->elevation = 5; /* lab의 elevation: 5 저장 */
    if (!render(lab, 0))
        return 1;
    float low_sun = pixel_light(lab, 112, 160); /* 하한 sun(low_sun): 초기값으로 pixel_light 반환값 이용 */
    if (!(high_sun > low_sun + .08f))
        errors++;
    printf("GPU floor +Z: high_sun=%.4f low_sun=%.4f errors=%d\n", high_sun, low_sun, errors); /* 콘솔에 서식 문자열을 출력함 */
    lab->azimuth = 0;
    lab->elevation = 75;
    lab->mode = 1; /* lab의 모드(mode): 1 저장 */
    if (!render(lab, 0))
        return 1;
    float high_clear = pixel_light(lab, 128, 148); /* 상한 초기화(high_clear): 초기값으로 pixel_light 반환값 이용 */
    lab->mode = 2;
    if (!render(lab, 0))
        return 1; /* 1 반환 */
    float high_shadow = pixel_light(lab, 128, 148);
    lab->elevation = 10;
    lab->mode = 1; /* lab의 모드(mode): 1 저장 */
    if (!render(lab, 0))
        return 1;
    float low_clear = pixel_light(lab, 128, 148); /* 하한 초기화(low_clear): 초기값으로 pixel_light 반환값 이용 */
    lab->mode = 2;
    if (!render(lab, 0))
        return 1; /* 1 반환 */
    float low_shadow = pixel_light(lab, 128, 148);
    if (!(high_shadow >= high_clear - .02f && low_clear > low_shadow + .02f))
        errors++; /* 오류수(errors)를 1 증가시킴 */
    printf("GPU shadow reach: high_clear=%.4f high_shadow=%.4f low_clear=%.4f low_shadow=%.4f errors=%d\n",
           high_clear, high_shadow, low_clear, low_shadow, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
static int check_assets(void) { /* 에셋목록 처리를 검사함 */
    const char *names[3] = {"lighting_albedo.png", "lighting_normals.png", "lighting_surface.png"}; /* *names[3]: 배열·구조체 초기 항목을 지정함 */
    Image images[3] = {{0}};
    int errors = 0;
    unsigned counts[LAB_KIND_COUNT] = {0}; /* counts[LAB_KIND_COUNT]: 모든 필드를 0으로 초기화함 */
    for (int i = 0; i < 3; i++) {
        char path[GAME_PATH_BYTES];
        snprintf(path, sizeof(path), "%s/game/assets/lighting_lab/%s", CASTLE_LIGHTING_ROOT, names[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        images[i] = image_file(path);
        if (!images[i].data || images[i].width != LAB_ATLAS || images[i].height != LAB_ATLAS)
            errors++; /* 오류수(errors)를 1 증가시킴 */
    }
    if (!errors)
        for (int y = 0; y < LAB_ATLAS; y++) /* int y = 0부터 y < LAB_ATLAS 동안 반복함 */
            for (int x = 0; x < LAB_ATLAS; x++) {
                int i = y * LAB_ATLAS + x;
                Color a = ((Color *)images[0].data)[i], n = ((Color *)images[1].data)[i]; /* 색상(a): 초기값으로 ((Color *)images[0].data)[i], n = ((Color *)images[1].data)[i] 이용 */
                if ((a.a >= 128) != (n.a >= 128)) {
                    errors++;
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                }
                if (a.a < 128)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                counts[y / LAB_CELL * 4 + x / LAB_CELL]++;
                Vector3 normal = {n.r / 127.5f - 1, n.g / 127.5f - 1, n.b / 127.5f - 1};
                if (fabsf(Vector3Length(normal) - 1) > .015f) /* fabsf(Vector3Length(normal) - 1) > .015f 조건에 따라 분기함 */
                    errors++;
                Color s = ((Color *)images[2].data)[i];
                if (s.r > 64) /* s.r > 64 조건에 따라 분기함 */
                    errors++;
                if (y / LAB_CELL == 0 && x / LAB_CELL < 3 && normal.z < .85f)
                    errors++; /* 오류수(errors)를 1 증가시킴 */
            }
    for (int i = 0; i < LAB_KIND_COUNT; i++)
        if (counts[i] < 10) /* counts[i] < 10 조건에 따라 분기함 */
            errors++;
    for (int i = 0; i < 3; i++)
        if (images[i].data) /* images[i].data 조건에 따라 분기함 */
            UnloadImage(images[i]);
    printf("LIGHTING MAPS: types=%d aligned=1 normalized=1 errors=%d\n", LAB_KIND_COUNT, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
static int number(const char *value, int *out) { /* number: 텍스트 필드를 정수로 읽음 */
    char *end; /* 끝점(end) 저장 공간을 선언함 */
    errno = 0;
    long parsed = strtol(value, &end, 10);
    if (!*value || *end || errno || parsed < 0 || parsed > 1000000) /* !*value || *end || errno || parsed < 0 || parsed > 1000000 조건에 따라 분기함 */
        return 0;
    *out = (int)parsed;
    return 1; /* 1 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    if (argc > 1 && !strcmp(argv[1], "--check-geometry")) /* argc > 1 && !strcmp(argv[1], "--check-geometry") 조건에 따라 분기함 */
        return lab_geometry_check();
    if (argc > 1 && !strcmp(argv[1], "--check-assets"))
        return check_assets(); /* check_assets 반환값 반환 */
    if (argc == 4 && !strcmp(argv[1], "--bake")) {
        if (!game_make_dirs(argv[3]))
            return 1; /* 1 반환 */
        return art_lighting_bake(argv[2], argv[3]);
    }
    const char *capture = NULL, *preview = NULL; /* capture: 초기값으로 NULL, *preview = NULL 이용 */
    int verify = 0, frames = 0, width = 1280, height = 800, initial_preset = 2;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--verify-render")) /* !strcmp(argv[i], "--verify-render") 조건에 따라 분기함 */
            verify = 1;
        else if (i + 1 < argc && !strcmp(argv[i], "--capture-dir"))
            capture = argv[++i]; /* capture: argv[++i] 저장 */
        else if (i + 1 < argc && !strcmp(argv[i], "--export-preview"))
            preview = argv[++i];
        else if (i + 1 < argc && !strcmp(argv[i], "--frames")) { /* 앞 조건이 아니면 i + 1 < argc && !strcmp(argv[i], "--frames") 조건에 따라 분기함 */
            if (!number(argv[++i], &frames))
                return 2;
        } else if (i + 1 < argc && !strcmp(argv[i], "--width")) { /* 앞 조건이 아니면 i + 1 < argc && !strcmp(argv[i], "--width") 조건에 따라 분기함 */
            if (!number(argv[++i], &width))
                return 2;
        } else if (i + 1 < argc && !strcmp(argv[i], "--height")) { /* 앞 조건이 아니면 i + 1 < argc && !strcmp(argv[i], "--height") 조건에 따라 분기함 */
            if (!number(argv[++i], &height))
                return 2;
        } else if (i + 1 < argc && !strcmp(argv[i], "--preset")) { /* 앞 조건이 아니면 i + 1 < argc && !strcmp(argv[i], "--preset") 조건에 따라 분기함 */
            const char *name = argv[++i];
            if (!strcmp(name, "day"))
                initial_preset = 0; /* initial_preset: 0 저장 */
            else if (!strcmp(name, "sunset"))
                initial_preset = 1;
            else if (!strcmp(name, "night")) /* 앞 조건이 아니면 !strcmp(name, "night") 조건에 따라 분기함 */
                initial_preset = 2;
            else
                return 2; /* 2 반환 */
        } else {
            fprintf(stderr, "Usage: castle_lighting_lab [--capture-dir DIR] [--export-preview DIR] "
                            "[--verify-render] [--frames N] " /* counts의 순서에 맞춰 "[--verify-render] [--frames N] " 초기 데이터를 배치함 */
                            "[--preset day|sunset|night] [--width N --height N]\n");
            return 2; /* 2 반환 */
        }
    }
    if (width < 1000 || height < 720 || width > 3840 || height > 2160 || frames < 0) /* width < 1000 || height < 720 || width > 3840 || height > 2160 || frames < 0 조건에 따라 분기함 */
        return 2;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE); /* SetConfigFlags 함수를 호출함 */
    /* raylib 초기화 전에 디스플레이 연결 실패를 정상 종료로 처리합니다. */
    if (!glfwInit()) {
        fprintf(stderr, "Lighting test could not connect to a graphical display\n");
        return 1; /* 1 반환 */
    }
    glfwTerminate();
    InitWindow(width, height, u8"마법성채 조명 실험실"); /* InitWindow 함수를 호출함 */
    if (!IsWindowReady()) {
        fprintf(stderr, "Lighting test could not open a graphical display\n");
        return 1; /* 1 반환 */
    }
#if !defined(_WIN32)
    printf("LIGHTING GPU: vendor=%s renderer=%s version=%s\n", (const char *)glGetString(GL_VENDOR), /* 콘솔에 서식 문자열을 출력함 */
           (const char *)glGetString(GL_RENDERER), (const char *)glGetString(GL_VERSION));
#endif
    SetWindowMinSize(1000, 720); /* SetWindowMinSize 함수를 호출함 */
    SetTargetFPS(capture || preview || verify || frames ? 0 : 60);
    Lab lab = {0};
    int result = 0; /* 결과(result): 초기값으로 0 이용 */
    if (!IsWindowReady() || !load_lab(&lab)) {
        fprintf(stderr, "Lighting resources or GLSL 120 shader failed\n");
        free_lab(&lab); /* lab 처리를 해제함 (free_lab) */
        if (IsWindowReady())
            CloseWindow();
        return 1; /* 1 반환 */
    }
    preset(&lab, initial_preset);
    lab.cursor_position = (Vector3){112, 48, 24}; /* lab의 3차원 벡터(cursor_position): (Vector3){112, 48, 24} 저장 */
    if (preview)
        result = export_preview(&lab, preview);
    else if (verify) /* 앞 조건이 아니면 verify 조건에 따라 분기함 */
        result = verify_render(&lab);
    else if (capture) {
        const char *names[] = {"albedo.png",  "day.png",    "day-normal-only.png", /* *names[]: 배열·구조체 초기 항목을 지정함 */
                               "sunset.png",  "night.png",  "night-normal-only.png",
                               "normals.png", "height.png", "occlusion.png"};
        for (int i = 0; i < 9; i++) { /* int i = 0부터 i < 9 동안 반복함 */
            preset(&lab, i == 0 || i == 1 || i == 2 ? 0 : i == 3 ? 1 : 2);
            if (i == 0)
                lab.mode = 0; /* lab의 모드(mode): 0 저장 */
            if (i == 2 || i == 5)
                lab.mode = 1;
            if (i >= 6) /* i >= 6 조건에 따라 분기함 */
                lab.mode = i - 3;
            lab.time = 0;
            for (int f = 0; f < 2; f++) /* int f = 0부터 f < 2 동안 반복함 */
                if (!render(&lab, 0))
                    result = 1;
            if (!screenshot(capture, names[i], 0, &lab)) /* !screenshot(capture, names[i], 0, &lab) 조건에 따라 분기함 */
                result = 1;
        }
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        int frame = 0, measured = 0;
        double total_ms = 0, maximum_ms = 0;
        while (!WindowShouldClose() && (!frames || frame < frames)) { /* !WindowShouldClose() && (!frames || frame < frames)인 동안 반복함 */
            float dt = fminf(GetFrameTime(), .1f);
            input(&lab, dt);
            if (!lab.paused) /* lab의 paused 값이 비어 있는지 확인함 */
                lab.time += dt;
            if (!render(&lab, 1)) {
                result = 1; /* 결과(result): 1 저장 */
                break;
            }
            /* 초기 셰이더 준비 프레임을 빼고 표시까지의 벽시계 시간을 기록합니다. */
            if (frame >= 10) {
                measured++;
                total_ms += lab.frame_ms; /* 전체 ms(total_ms): lab의 프레임 ms(frame_ms) 더함 */
                if (lab.frame_ms > maximum_ms)
                    maximum_ms = lab.frame_ms; /* 최댓값 ms(maximum_ms): lab의 프레임 ms(frame_ms) 저장 */
            }
            frame++; /* 프레임(frame)를 1 증가시킴 */
        }
        printf("LIGHTING FRAMES: frames=%d measured=%d mean_ms=%.2f max_ms=%.2f last_ms=%.2f\n", frame,
               measured, measured ? total_ms / measured : 0, maximum_ms, lab.frame_ms); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    }
    free_lab(&lab);
    CloseWindow(); /* CloseWindow 함수를 호출함 */
    return result;
}
