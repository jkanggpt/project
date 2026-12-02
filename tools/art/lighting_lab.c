/* lighting_lab.c — 동일한 표면에서 무조명 색·법선·높이·발광을 함께 굽습니다. */
#include "lighting_lab.h"
#include "raymath.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include "trace.h"
#include <float.h>
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

enum {
    MAT_GRASS,
    MAT_STONE, /* MAT_STONE 열거 항목을 정의함 */
    MAT_WOOD,
    MAT_ROOF,
    MAT_PLASTER, /* MAT_PLASTER 열거 항목을 정의함 */
    MAT_CLOTH,
    MAT_LEAVES,
    MAT_WATER, /* MAT_WATER 열거 항목을 정의함 */
    MAT_DIRT,
    MAT_SKIN,
    MAT_DARK, /* MAT_DARK 열거 항목을 정의함 */
    MAT_FLAME,
    MAT_GLASS /* MAT_GLASS 열거 항목을 정의함 */
};
static void add(LabPrimitive *p, int *n, int shape, int material, int solid, float x, float y, float z, /* 추가 관련 처리를 수행함 */
                float w, float d, float h) { /* add 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (*n < LAB_MAX_MODEL)
        p[(*n)++] = (LabPrimitive){{x, y, z}, {w, d, h}, shape, material, solid}; /* p[(*n)++]: (LabPrimitive){{x, y, z}, {w, d, h}, shape, material, solid} 저장 */
}
int lab_model(int kind, LabPrimitive out[LAB_MAX_MODEL]) { /* lab_model 함수의 처리 범위를 정의함 */
    int n = 0; /* n: 초기값으로 0 이용 */
    if (kind <= LAB_WATER) {
        const int materials[4] = {MAT_GRASS, MAT_STONE, MAT_DIRT, MAT_WATER};
        add(out, &n, 0, materials[kind], 0, 0, 0, -.0001f, 8, 8, .0001f); /* 추가 처리에 add 함수를 이용함 */
    } else if (kind == LAB_HOUSE || kind == LAB_OPEN_HOUSE) {
        add(out, &n, 0, MAT_WOOD, 0, 0, 0, -.2f, 24, 18, .2f);
        add(out, &n, 0, MAT_PLASTER, 1, 0, -17, 14, 24, 1, 14); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 0, MAT_PLASTER, 1, -23, 0, 14, 1, 16, 14);
        add(out, &n, 0, MAT_PLASTER, 1, 23, 0, 14, 1, 16, 14);
        /* 앞 벽의 창 두 개와 중앙 출입구는 차폐 모양에서도 비워 둡니다. */
        add(out, &n, 0, MAT_PLASTER, 1, -21, 17, 14, 3, 1, 14);
        add(out, &n, 0, MAT_PLASTER, 1, 21, 17, 14, 3, 1, 14);
        add(out, &n, 0, MAT_PLASTER, 1, -8, 17, 14, 3, 1, 14); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 0, MAT_PLASTER, 1, 8, 17, 14, 3, 1, 14);
        add(out, &n, 0, MAT_PLASTER, 1, 0, 17, 26, 18, 1, 2);
        add(out, &n, 0, MAT_PLASTER, 1, -14.5f, 17, 3, 3.5f, 1, 3); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 0, MAT_PLASTER, 1, 14.5f, 17, 3, 3.5f, 1, 3);
        add(out, &n, 0, MAT_GLASS, 0, -14.5f, 17.15f, 15, 3.4f, .12f, 8.8f);
        add(out, &n, 0, MAT_GLASS, 0, 14.5f, 17.15f, 15, 3.4f, .12f, 8.8f); /* 추가 처리에 add 함수를 이용함 */
        if (kind == LAB_HOUSE)
            add(out, &n, 2, MAT_ROOF, 1, 0, 0, 28, 26, 20, 15);
    } else if (kind == LAB_NPC || (kind >= LAB_NPC_STEP_A && kind <= LAB_NPC_STEP_C)) { /* 앞 조건이 아니면 kind == LAB_NPC || (kind >= LAB_NPC_STEP_A && kind <= LAB_NPC_STEP_C) 조건에 따라 분기함 */
        float phase = kind == LAB_NPC ? 0 : (kind - LAB_NPC_STEP_A + 1) * PI / 2;
        float stride = sinf(phase) * 2;
        add(out, &n, 0, MAT_CLOTH, 1, -1.8f, stride, 4.5f, 1.3f, 1.5f, 4.5f); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 0, MAT_CLOTH, 1, 1.8f, -stride, 4.5f, 1.3f, 1.5f, 4.5f);
        add(out, &n, 1, MAT_CLOTH, 1, 0, 0, 13, 4, 2.8f, 6);
        add(out, &n, 1, MAT_CLOTH, 1, -4.2f, -stride, 13, 1.1f, 1.2f, 4.5f); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 1, MAT_CLOTH, 1, 4.2f, stride, 13, 1.1f, 1.2f, 4.5f);
        add(out, &n, 1, MAT_SKIN, 1, 0, 0, 22, 3.5f, 3, 3.6f);
        add(out, &n, 1, MAT_DARK, 1, 0, -.6f, 24.5f, 3.7f, 3.1f, 1.3f); /* 추가 처리에 add 함수를 이용함 */
    } else if (kind == LAB_TREE) {
        add(out, &n, 0, MAT_WOOD, 1, 0, 0, 11, 2, 2, 11);
        add(out, &n, 1, MAT_LEAVES, 1, -7, 0, 25, 9, 9, 10); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 1, MAT_LEAVES, 1, 7, 0, 27, 10, 9, 11);
        add(out, &n, 1, MAT_LEAVES, 1, 0, -4, 34, 10, 9, 10);
    } else if (kind == LAB_ROCK) { /* 앞 조건이 아니면 kind == LAB_ROCK 조건에 따라 분기함 */
        add(out, &n, 1, MAT_STONE, 1, -3, 0, 6, 10, 8, 8);
        add(out, &n, 1, MAT_STONE, 1, 6, 2, 4, 6, 5, 5);
    } else if (kind == LAB_CRATE) { /* 앞 조건이 아니면 kind == LAB_CRATE 조건에 따라 분기함 */
        add(out, &n, 0, MAT_WOOD, 1, 0, 0, 8, 8, 6, 8);
    } else if (kind == LAB_TORCH) {
        add(out, &n, 0, MAT_WOOD, 1, 0, 0, 9, 1, 1, 9); /* 추가 처리에 add 함수를 이용함 */
        add(out, &n, 0, MAT_DARK, 1, 0, 0, 18, 3, 3, 2);
        add(out, &n, 1, MAT_FLAME, 0, 0, 0, 24, 2.5f, 2.5f, 5);
    } else if (kind == LAB_WALL) { /* 앞 조건이 아니면 kind == LAB_WALL 조건에 따라 분기함 */
        add(out, &n, 0, MAT_STONE, 1, 0, 0, 14, 24, 2, 14);
        add(out, &n, 0, MAT_STONE, 1, -22, 0, 17, 3, 3, 17);
        add(out, &n, 0, MAT_STONE, 1, 22, 0, 17, 3, 3, 17); /* 추가 처리에 add 함수를 이용함 */
    } else if (kind == LAB_BALL) {
        add(out, &n, 1, MAT_PLASTER, 1, 0, 0, 7, 7, 7, 7); /* 추가 처리에 add 함수를 이용함 */
    }
    return n; /* n 반환 */
}

/* 볼록 모양의 모든 반공간을 잘라 첫 교차와 바깥 법선을 구합니다. */
static int clip_plane(Vector3 n, float bound, Vector3 p, Vector3 d, float *near_t, float *far_t, /* clip_plane 함수의 처리 범위를 정의함 */
                      Vector3 *normal) {
    float denominator = Vector3DotProduct(n, d), distance = bound - Vector3DotProduct(n, p); /* denominator: 초기값으로 Vector3DotProduct 반환값 이용 */
    if (fabsf(denominator) < 1e-7f)
        return distance >= 0;
    float t = distance / denominator; /* t: 초기값으로 distance / denominator 이용 */
    if (denominator < 0) {
        if (t > *near_t) {
            *near_t = t; /* 가까운거리 t(near_t): t 저장 */
            *normal = Vector3Normalize(n);
        }
    } else if (t < *far_t) /* 앞 조건이 아니면 t < *far_t 조건에 따라 분기함 */
        *far_t = t;
    return *near_t <= *far_t; /* *near_t <= *far_t 반환 */
}
int lab_intersect(const LabPrimitive *s, Vector3 origin, Vector3 direction, float maximum, LabHit *hit) { /* lab_intersect 함수의 처리 범위를 정의함 */
    Vector3 p = Vector3Subtract(origin, s->center), normal = {0}; /* 3차원 벡터(p): 초기값으로 Vector3Subtract(origin, s->center), normal = {0} 이용 */
    float near_t = -FLT_MAX, far_t = maximum;
    if (s->shape == 1) {
        Vector3 q = Vector3Divide(p, s->extent), d = Vector3Divide(direction, s->extent); /* 3차원 벡터(q): 초기값으로 Vector3Divide 반환값 이용 */
        float aa = Vector3DotProduct(d, d), bb = Vector3DotProduct(q, d), cc = Vector3DotProduct(q, q) - 1;
        float discriminant = bb * bb - aa * cc;
        if (discriminant < 0 || aa < 1e-9f) /* discriminant < 0 || aa < 1e-9f 조건에 따라 분기함 */
            return 0;
        near_t = (-bb - sqrtf(discriminant)) / aa;
        far_t = (-bb + sqrtf(discriminant)) / aa; /* far_t: (-bb + sqrtf(discriminant)) / aa 저장 */
        if (near_t < .001f)
            near_t = far_t;
        Vector3 at = Vector3Add(p, Vector3Scale(direction, near_t)); /* 3차원 벡터(at): 초기값으로 Vector3Add 반환값 이용 */
        normal =
            Vector3Normalize((Vector3){at.x / (s->extent.x * s->extent.x), at.y / (s->extent.y * s->extent.y),
                                       at.z / (s->extent.z * s->extent.z)}); /* Vector3Normalize 호출의 후속 인자를 지정함: at.z / (s->extent.z * s->extent.z)}) */
    } else {
        Vector3 normals[7] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, -1}, {0, 0, 1}, {0, 0, 0}};
        float bounds[7] = {s->extent.x, s->extent.x, s->extent.y, s->extent.y, s->extent.z, s->extent.z, 0}; /* bounds[7]: 배열·구조체 초기 항목을 지정함 */
        int count = 6;
        if (s->shape == 2) {
            float slope = s->extent.z / s->extent.x; /* slope: 초기값으로 s->extent.z / s->extent.x 이용 */
            bounds[4] = 1;
            normals[5] = (Vector3){slope, 0, 1};
            bounds[5] = s->extent.z; /* bounds[5]: s->extent.z 저장 */
            normals[6] = (Vector3){-slope, 0, 1};
            bounds[6] = s->extent.z;
            count = 7; /* 개수(count): 7 저장 */
        }
        for (int i = 0; i < count; i++)
            if (!clip_plane(normals[i], bounds[i], p, direction, &near_t, &far_t, &normal)) /* !clip_plane(normals[i], bounds[i], p, direction, &near_t, &far_t, &normal) 조건에 따라 분기함 */
                return 0;
        if (near_t < .001f)
            return 0; /* 0 반환 */
    }
    if (near_t < .001f || near_t >= maximum || far_t < near_t)
        return 0; /* 0 반환 */
    if (hit) {
        hit->distance = near_t;
        hit->position = Vector3Add(origin, Vector3Scale(direction, near_t)); /* hit의 위치(position): Vector3Add 반환값 저장 */
        hit->normal = normal;
        hit->material = s->material;
        if (s->shape == 2 && fabsf(normal.y) > .5f) /* s->shape == 2 && fabsf(normal.y) > .5f 조건에 따라 분기함 */
            hit->material = MAT_PLASTER;
    }
    return 1; /* 1 반환 */
}

static unsigned char channel(float x) {
    return (unsigned char)fmaxf(0, fminf(255, floorf(x * 255 + .50001f))); /* 0·fminf(255, floorf(x * 255 + .500… 중 큰 값 반환 */
}
static Color material_color(const Image *materials, int material, Vector3 p, Vector3 n) { /* 재질 색상 관련 처리를 수행함 */
    if (material == MAT_SKIN) { /* material == MAT_SKIN 조건에 따라 분기함 */
        Color skin = {205, 153, 111, 255};
        if (n.y > .35f && p.z > 21 && p.z < 22.2f && fabsf(fabsf(p.x) - 1.4f) < .6f)
            skin = (Color){36, 30, 28, 255}; /* 색상(skin): (Color){36, 30, 28, 255} 저장 */
        return skin;
    }
    if (material == MAT_DARK) /* material == MAT_DARK 조건에 따라 분기함 */
        return (Color){48, 37, 31, 255};
    if (material == MAT_FLAME)
        return (Color){255, 149, 42, 255}; /* (Color){255, 149, 42, 255} 반환 */
    if (material == MAT_GLASS)
        return (Color){234, 164, 70, 255};
    float u = p.x / 16, v = p.y / 16; /* u: 초기값으로 p.x / 16, v = p.y / 16 이용 */
    if (fabsf(n.z) < .5f) {
        u = (fabsf(n.x) > .5f ? p.y : p.x) / 16;
        v = -p.z / 16; /* v: -p.z / 16 저장 */
    }
    u -= floorf(u);
    v -= floorf(v); /* v: 정수 방향으로 내린 값 뺌 */
    int cw = materials->width / 3, ch = materials->height / 3;
    int x = material % 3 * cw + (int)(u * (cw - 2)) + 1, y = material / 3 * ch + (int)(v * (ch - 2)) + 1;
    Color result = ((Color *)materials->data)[y * materials->width + x]; /* 색상(result): 초기값으로 ((Color *)materials->data)[y * materials->width + x] 이용 */
    result.a = 255;
    if (material == MAT_CLOTH && p.z < 2)
        result = (Color){48, 37, 31, 255}; /* 색상(result): (Color){48, 37, 31, 255} 저장 */
    return result;
}
/* 재질 노멀의 녹색은 텍스처 위쪽입니다. 표면의 월드 축으로 옮겨 합칩니다. */
static Vector3 material_normal(const Image *normals, int material, Vector3 p, Vector3 n) { /* 재질 법선 관련 처리를 수행함 */
    if (material >= MAT_SKIN)
        return n; /* 3차원 벡터(n) 반환 */
    Vector3 u_axis = {1, 0, 0}, up_axis = {0, -1, 0};
    float u = p.x / 16, v = p.y / 16;
    if (fabsf(n.z) < .5f) { /* fabsf(n.z) < .5f 조건에 따라 분기함 */
        if (fabsf(n.x) > .5f) {
            u = p.y / 16;
            u_axis = (Vector3){0, 1, 0}; /* 3차원 벡터(u_axis): (Vector3){0, 1, 0} 저장 */
        }
        v = -p.z / 16;
        up_axis = (Vector3){0, 0, 1}; /* up_axis: (Vector3){0, 0, 1} 저장 */
    }
    u -= floorf(u);
    v -= floorf(v); /* v: 정수 방향으로 내린 값 뺌 */
    int cw = normals->width / 3, ch = normals->height / 3;
    int x = material % 3 * cw + (int)(u * (cw - 2)) + 1, y = material / 3 * ch + (int)(v * (ch - 2)) + 1;
    Color pixel = ((Color *)normals->data)[y * normals->width + x]; /* 색상(pixel): 초기값으로 ((Color *)normals->data)[y * normals->width + x] 이용 */
    Vector3 detail = {pixel.r / 127.5f - 1, pixel.g / 127.5f - 1, pixel.b / 127.5f - 1};
    Vector3 tangent =
        Vector3Normalize(Vector3Subtract(u_axis, Vector3Scale(n, Vector3DotProduct(u_axis, n)))); /* 3차원 벡터를 단위 길이로 정규화함 */
    Vector3 up = Vector3Subtract(up_axis, Vector3Scale(n, Vector3DotProduct(up_axis, n)));
    up = Vector3Normalize(Vector3Subtract(up, Vector3Scale(tangent, Vector3DotProduct(up, tangent))));
    const float strengths[9] = {.24f, .40f, .32f, .35f, .10f, .24f, .28f, .15f, .34f}; /* strengths[9]: 배열·구조체 초기 항목을 지정함 */
    float dx = fmaxf(-1, fminf(1, detail.x / fmaxf(.3f, detail.z))) * strengths[material];
    float dy = fmaxf(-1, fminf(1, detail.y / fmaxf(.3f, detail.z))) * strengths[material];
    return Vector3Normalize(Vector3Add(n, Vector3Add(Vector3Scale(tangent, dx), Vector3Scale(up, dy)))); /* Vector3Normalize 반환값 반환 */
}
static int write_png(const char *out, const char *name, Image im) { /* png 처리를 기록함 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int length = 0;
    unsigned char *bytes = ExportImageToMemory(im, ".png", &length);
    int ok = bytes && game_join_path(path, sizeof(path), out, name) && /* 성공여부(ok): 초기값으로 bytes && game_join_path(path, sizeof(path), out, name) && 이용 */
             art_write_bytes(path, bytes, (size_t)length);
    MemFree(bytes);
    return ok; /* 성공여부(ok) 반환 */
}
int art_lighting_bake(const char *source, const char *output) { /* 조명 bake 관련 처리를 수행함 */
    int length = 0, errors = 0; /* 길이(length): 초기값으로 0, errors = 0 이용 */
    unsigned char *bytes = art_read_bytes(source, &length);
    Image materials = bytes ? LoadImageFromMemory(".png", bytes, length) : (Image){0};
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    if (!materials.data || materials.width < 9 || materials.height < 9) {
        if (materials.data)
            UnloadImage(materials); /* CPU 이미지 메모리를 해제함 */
        return 1;
    }
    ImageFormat(&materials, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    char normal_path[GAME_PATH_BYTES];
    snprintf(normal_path, sizeof(normal_path), "%s", source);
    char *slash = strrchr(normal_path, '/'), *back = strrchr(normal_path, '\\'); /* slash: 초기값으로 strrchr 반환값 이용 */
    if (back && (!slash || back > slash))
        slash = back;
    if (slash) /* slash 조건에 따라 분기함 */
        *(slash + 1) = 0;
    else
        normal_path[0] = 0; /* normal_path[0]: 0 저장 */
    size_t used = strlen(normal_path);
    snprintf(normal_path + used, sizeof(normal_path) - used, "material_normals.png");
    int normal_length = 0; /* 법선 길이(normal_length): 초기값으로 0 이용 */
    unsigned char *normal_bytes = art_read_bytes(normal_path, &normal_length);
    Image material_normals =
        normal_bytes ? LoadImageFromMemory(".png", normal_bytes, normal_length) : (Image){0}; /* Image material_normals의 초기값·계산식을 이어 구성함 */
    free(normal_bytes);
    if (!material_normals.data || material_normals.width < 9 || material_normals.height < 9) {
        UnloadImage(materials); /* CPU 이미지 메모리를 해제함 */
        if (material_normals.data)
            UnloadImage(material_normals);
        return 1; /* 1 반환 */
    }
    ImageFormat(&material_normals, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Image albedo = GenImageColor(LAB_ATLAS, LAB_ATLAS, BLANK); /* 이미지(albedo): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    Image normals = GenImageColor(LAB_ATLAS, LAB_ATLAS, BLANK);
    Image surface = GenImageColor(LAB_ATLAS, LAB_ATLAS, BLANK);
    if (!albedo.data || !normals.data || !surface.data) { /* !albedo.data || !normals.data || !surface.data 조건에 따라 분기함 */
        UnloadImage(materials);
        UnloadImage(material_normals);
        UnloadImage(albedo); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(normals);
        UnloadImage(surface);
        return 1; /* 1 반환 */
    }
    Vector3 direction = Vector3Normalize((Vector3){0, -1, -1});
    for (int kind = 0; kind < LAB_KIND_COUNT; kind++) { /* int kind = 0부터 kind < LAB_KIND_COUNT 동안 반복함 */
        LabPrimitive model[LAB_MAX_MODEL];
        int count = lab_model(kind, model);
        for (int y = 0; y < LAB_CELL; y++) /* int y = 0부터 y < LAB_CELL 동안 반복함 */
            for (int x = 0; x < LAB_CELL; x++) {
                float sx = (x + .5f) / LAB_SCALE - LAB_ANCHOR_X, sy = (y + .5f) / LAB_SCALE - LAB_ANCHOR_Y;
                Vector3 origin = {sx, sy + 128, 128}; /* 3차원 벡터(origin): 배열·구조체 초기 항목을 지정함 */
                LabHit closest = {.distance = 1000};
                int found = 0;
                for (int i = 0; i < count; i++) { /* int i = 0부터 i < count 동안 반복함 */
                    LabHit hit;
                    if (lab_intersect(&model[i], origin, direction, closest.distance, &hit)) {
                        closest = hit; /* closest: hit 저장 */
                        found = 1; /* 발견여부(found): 1 저장 */
                    }
                }
                if (!found) /* 발견여부(found) 중 누락된 인자가 있는지 확인함 */
                    continue;
                Vector3 n = closest.normal, at = closest.position;
                if (kind == LAB_WATER) /* kind == LAB_WATER 조건에 따라 분기함 */
                    n = Vector3Normalize((Vector3){.10f * cosf(at.x * .5f), .10f * sinf(at.y * .6f), 1});
                if (kind == LAB_ROCK)
                    n = Vector3Normalize((Vector3){roundf(n.x * 4), roundf(n.y * 4), roundf(n.z * 4)}); /* 3차원 벡터(n): Vector3Normalize 반환값 저장 */
                Vector3 base_normal = n;
                n = material_normal(&material_normals, closest.material, at, n);
                int index = (kind / 4 * LAB_CELL + y) * LAB_ATLAS + kind % 4 * LAB_CELL + x; /* 인덱스(index): 초기값으로 (kind / 4 * LAB_CELL + y) * LAB_ATLAS + kind % 4 * LAB_CELL + x 이용 */
                ((Color *)albedo.data)[index] = material_color(&materials, closest.material, at, base_normal);
                ((Color *)normals.data)[index] = (Color){channel(n.x * .5f + .5f), channel(n.y * .5f + .5f),
                                                         channel(n.z * .5f + .5f), 255}; /* channel 함수를 호출함 */
                unsigned height = (unsigned)fmaxf(0, fminf(65535, floorf(at.z * 256 + .50001f)));
                float emission = closest.material == MAT_FLAME ? 1 : closest.material == MAT_GLASS ? .65f : 0;
                float roughness = closest.material == MAT_WATER   ? .10f /* roughness: 초기값으로 closest.material == MAT_WATER ? .10f 이용 */
                                  : closest.material == MAT_GLASS ? .20f
                                                                  : .85f;
                ((Color *)surface.data)[index] = /* unsigned height의 초기값·계산식을 이어 구성함 */
                    (Color){(unsigned char)(height >> 8), (unsigned char)(height & 255), channel(emission),
                            channel(roughness)}; /* channel 함수를 호출함 */
            }
    }
    errors += !write_png(output, "lighting_albedo.png", albedo); /* 오류수(errors): !write_png(output, "lighting_albedo.png", albedo) 더함 */
    errors += !write_png(output, "lighting_normals.png", normals);
    errors += !write_png(output, "lighting_surface.png", surface);
    UnloadImage(materials); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(material_normals);
    UnloadImage(albedo);
    UnloadImage(normals); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(surface);
    printf("LIGHTING BAKE: kinds=%d errors=%d\n", LAB_KIND_COUNT, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
int lab_geometry_check(void) { /* lab geometry 처리를 검사함 */
    LabPrimitive model[LAB_MAX_MODEL]; /* model[LAB_MAX_MODEL] 저장 공간을 선언함 */
    LabHit hit;
    int errors = 0;
    int count = lab_model(LAB_GRASS, model); /* 개수(count): 초기값으로 lab_model 반환값 이용 */
    if (count != 1 || !lab_intersect(model, (Vector3){0, 0, 10}, (Vector3){0, 0, -1}, 20, &hit) ||
        hit.normal.z < .999f || fabsf(hit.position.z) > .001f)
        errors++; /* 오류수(errors)를 1 증가시킴 */
    count = lab_model(LAB_HOUSE, model);
    /* 앞 창은 열려 있지만 옆 벽은 점광원을 막아야 합니다. */
    int window_blocked = 0, wall_blocked = 0;
    for (int i = 0; i < count; i++)
        if (model[i].occluder) { /* model[i].occluder 조건에 따라 분기함 */
            window_blocked |=
                lab_intersect(&model[i], (Vector3){-14.5f, 0, 16}, (Vector3){0, 1, 0}, 30, NULL);
            wall_blocked |= lab_intersect(&model[i], (Vector3){-21, 0, 16}, (Vector3){0, 1, 0}, 30, NULL); /* 성벽 막힘(wall_blocked): lab_intersect 반환값 비트 표식을 합침 */
        }
    if (window_blocked || !wall_blocked)
        errors++; /* 오류수(errors)를 1 증가시킴 */
    LabPrimitive box = {{0, 0, 8}, {4, 4, 8}, 0, MAT_WOOD, 1};
    if (!lab_intersect(&box, (Vector3){0, 0, 30}, (Vector3){0, 0, -1}, 40, &hit) || hit.normal.z < .999f)
        errors++; /* 오류수(errors)를 1 증가시킴 */
    if (lab_intersect(&box, (Vector3){20, 0, 2}, (Vector3){1, 0, 0}, 30, NULL))
        errors++;
    printf("LIGHTING GEOMETRY: floor_normal=+Z window_clear=%d wall_blocks=%d errors=%d\n", !window_blocked, /* 콘솔에 서식 문자열을 출력함 */
           wall_blocked, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
