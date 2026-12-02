/* 법선은 세계 X·Y·Z 축이며 화면 아래쪽은 양의 Y, 위쪽 표면은 양의 Z입니다. */
#include "sprite_materials.h"
#include "assets_index.h"
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#include "storage.h"
#include "trace.h"
#include <stdint.h> /* stdint.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

typedef struct Profile {
    char name[32];
    int kind, roof, y, z, curve, detail, minimum, maximum, lx, ly, lz, reference; /* 종류(kind)·roof·세로좌표(y)·높이(z)·curve·상세도(detail)·최솟값(minimum)·최댓값(maximum)·lx·ly·lz·reference 저장 공간을 선언함 */
} Profile;
typedef struct Entry {
    char id[128], stage[256], profile[32], mode[32]; /* id[128]·stage[256]·profile[32]·mode[32] 저장 공간을 선언함 */
    int width, height, columns, rows, divisor;
} Entry;
typedef struct Vector { /* Vector 구조체의 멤버 구성을 정의함 */
    int x, y, z;
} Vector;
typedef struct Guide { /* Guide 구조체의 멤버 구성을 정의함 */
    char id[128];
    int shape, roof, ridge, height, roughness, emission, glow_top, glow_bottom; /* shape·roof·ridge·높이(height)·roughness·발광량(emission)·glow 상단(glow_top)·glow 하단(glow_bottom) 저장 공간을 선언함 */
} Guide;
typedef struct Tone {
    uint64_t sum[64]; /* sum[64] 저장 공간을 선언함 */
    unsigned count[64];
} Tone;
typedef struct Catalog { /* Catalog 구조체의 멤버 구성을 정의함 */
    Profile profiles[16];
    Entry entries[512];
    Guide guides[512]; /* guides[512] 저장 공간을 선언함 */
    int profiles_count, count, guides_count;
} Catalog;

static int clamp(int n, int lo, int hi) { return n < lo ? lo : n > hi ? hi : n; } /* clamp: n < lo ? lo : n > hi ? hi : n 반환 */
static unsigned root(uint64_t n) {
    uint64_t result = 0, bit = UINT64_C(1) << 62;
    while (bit > n) /* bit > n인 동안 반복함 */
        bit >>= 2;
    while (bit) {
        if (n >= result + bit) { /* n >= result + bit 조건에 따라 분기함 */
            n -= result + bit;
            result = (result >> 1) + bit;
        } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            result >>= 1;
        bit >>= 2; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    }
    return (unsigned)result; /* (unsigned)result 반환 */
}
static Vector unit(Vector v) { /* unit 함수의 처리 범위를 정의함 */
    unsigned length = root((uint64_t)((int64_t)v.x * v.x + (int64_t)v.y * v.y + (int64_t)v.z * v.z)); /* 길이(length): 초기값으로 root 반환값 이용 */
    if (!length)
        return (Vector){0, 0, 4096};
    return (Vector){(int)((int64_t)v.x * 4096 / length), (int)((int64_t)v.y * 4096 / length), /* (Vector){(int)((int64_t)v.x * 4096 / length), (int)((int64_t)v.y * 4096 /… 반환 */
                    (int)((int64_t)v.z * 4096 / length)}; /* return 호출의 후속 인자를 지정함: (int)((int64_t)v.z * 4096 / length)} */
}
static unsigned char encode(int v) { return (unsigned char)clamp(((v + 4096) * 255 + 4096) / 8192, 0, 255); }
static int luminance(Color c) { return (77 * c.r + 150 * c.g + 29 * c.b) / 256; } /* luminance: (77 * c.r + 150 * c.g + 29 * c.b) / 256 반환 */
static const CastleAssetRecord *record(const char *id) { /* 기록 관련 처리를 수행함 */
    for (int i = 0; i < CASTLE_ASSET_COUNT; i++)
        if (!strcmp(CASTLE_ASSETS[i].id, id)) /* !strcmp(CASTLE_ASSETS[i].id, id) 조건에 따라 분기함 */
            return &CASTLE_ASSETS[i];
    return NULL; /* 널 포인터 반환 */
}
static unsigned char *read(const char *base, const char *relative, int *size) {
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    return game_join_path(path, sizeof(path), base, relative) ? art_read_bytes(path, size) : NULL;
}
static int catalog(Catalog *c, const char *sources) { /* catalog 함수의 처리 범위를 정의함 */
    int size = 0, version = 0, offset = 0;
    memset(c, 0, sizeof(*c));
    unsigned char *bytes = read(sources, "sprite_materials/profiles.txt", &size); /* 바이트수(bytes): 초기값으로 read 반환값 이용 */
    if (!bytes)
        return 0;
    char *text = calloc((size_t)size + 1, 1); /* 문자열(text): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    if (!text) {
        free(bytes);
        return 0; /* 0 반환 */
    }
    memcpy(text, bytes, (size_t)size);
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    int ok = sscanf(text, "CASTLE_MATERIAL_PROFILES %d\nPROFILES %d\n%n", &version, &c->profiles_count,
                    &offset) == 2 &&
             version == 1 && c->profiles_count > 0 && c->profiles_count <= 16; /* int ok의 초기값·계산식을 이어 구성함 */
    char *line = text + offset;
    for (int i = 0; ok && i < c->profiles_count; i++) {
        Profile *p = &c->profiles[i]; /* p: 초기값으로 &c->profiles[i] 이용 */
        ok = sscanf(line, "%31s %d %d %d %d %d %d %d %d %d %d %d %d%n", p->name, &p->kind, &p->roof, &p->y,
                    &p->z, &p->curve, &p->detail, &p->minimum, &p->maximum, &p->lx, &p->ly, &p->lz,
                    &p->reference, &offset) == 13; /* ok의 초기값·계산식을 이어 구성함 */
        line += offset;
    }
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
    bytes = read(sources, "sprite_materials/catalog.txt", &size);
    if (!bytes)
        return 0; /* 0 반환 */
    text = calloc((size_t)size + 1, 1);
    if (!text) {
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
        return 0;
    }
    memcpy(text, bytes, (size_t)size); /* 바이트수(bytes) 내용을 문자열(text)로 복사함 */
    free(bytes);
    ok = ok && sscanf(text, "CASTLE_SPRITE_MATERIALS %d\nASSETS %d\n%n", &version, &c->count, &offset) == 2 &&
         version == 1 && c->count > 0 && c->count <= 512; /* free 호출의 후속 인자를 지정함: version == 1 && c->count > 0 && c->count <= 512 */
    line = text + offset;
    for (int i = 0; ok && i < c->count; i++) {
        Entry *e = &c->entries[i]; /* e: 초기값으로 &c->entries[i] 이용 */
        ok = sscanf(line, "%127s %255s %d %d %d %d %d %31s %31s%n", e->id, e->stage, &e->width, &e->height,
                    &e->columns, &e->rows, &e->divisor, e->profile, e->mode, &offset) == 9;
        ok = ok && e->columns > 0 && e->rows > 0 && e->divisor > 0 && e->width > 0 && e->height > 0 && /* 성공여부(ok): ok && e->columns > 0 && e->rows > 0 && e->divisor > 0 && e->width > 0 && … 저장 */
             e->width % (e->columns * e->divisor) == 0 && e->height % (e->rows * e->divisor) == 0 &&
             record(e->id);
        line += offset; /* 줄(line): 오프셋(offset) 더함 */
    }
    free(text);
    bytes = read(sources, "sprite_materials/guides.txt", &size); /* 바이트수(bytes): read 반환값 저장 */
    if (!bytes)
        return 0;
    text = calloc((size_t)size + 1, 1); /* 문자열(text): 0으로 채워 할당한 메모리 포인터 저장 */
    if (!text) {
        free(bytes);
        return 0; /* 0 반환 */
    }
    memcpy(text, bytes, (size_t)size);
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    ok = ok &&
         sscanf(text, "CASTLE_MATERIAL_GUIDES %d\nGUIDES %d\n%n", &version, &c->guides_count, &offset) == 2 &&
         version == 1 && c->guides_count > 0 && c->guides_count <= 512; /* sscanf 호출의 후속 인자를 지정함: version == 1 && c->guides_count > 0 && c->guides_count <= 512 */
    line = text + offset;
    for (int i = 0; ok && i < c->guides_count; i++) {
        Guide *g = &c->guides[i]; /* g: 초기값으로 &c->guides[i] 이용 */
        ok = sscanf(line, "%127s %d %d %d %d %d %d %d %d%n", g->id, &g->shape, &g->roof, &g->ridge,
                    &g->height, &g->roughness, &g->emission, &g->glow_top, &g->glow_bottom, &offset) == 9 &&
             g->shape >= 0 && g->shape <= 9 && g->roof >= 0 && g->roof <= 256 && g->ridge >= 0 && /* ok의 초기값·계산식을 이어 구성함 */
             g->ridge <= 256 && g->height >= 0 && g->height <= 256 && g->roughness >= 0 &&
             g->roughness <= 255 && g->emission >= 0 && g->emission <= 3 && g->glow_top >= 0 &&
             g->glow_bottom <= 256 && g->glow_top <= g->glow_bottom && record(g->id); /* ok의 초기값·계산식을 이어 구성함 */
        line += offset;
    }
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
    return ok;
}
static const Guide *guide(const Catalog *c, const Entry *e) { /* 안내 관련 처리를 수행함 */
    for (int i = 0; i < c->guides_count; i++)
        if (!strcmp(e->id, c->guides[i].id))
            return &c->guides[i]; /* &c->guides[i] 반환 */
    return NULL;
}
static const Profile *profile(const Catalog *c, const Entry *e) { /* 기준점 관련 처리를 수행함 */
    for (int i = 0; i < c->profiles_count; i++)
        if (!strcmp(e->profile, c->profiles[i].name))
            return &c->profiles[i]; /* &c->profiles[i] 반환 */
    return NULL;
}
static Image image_read(const char *base, const char *relative) { /* 이미지 처리를 읽음 */
    int size = 0;
    unsigned char *bytes = read(base, relative, &size);
    Image image = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0}; /* 이미지(image): 초기값으로 bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0} 이용 */
    free(bytes);
    if (image.data)
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    return image;
}
static int write_image(const char *output, const char *kind, const char *path, Image image) { /* 이미지 처리를 기록함 */
    char relative[GAME_PATH_BYTES], destination[GAME_PATH_BYTES], parent[GAME_PATH_BYTES];
    snprintf(relative, sizeof(relative), "materials/%s/%s", kind, path);
    if (!game_join_path(destination, sizeof(destination), output, relative)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return 0;
    snprintf(parent, sizeof(parent), "%s", destination);
    char *slash = strrchr(parent, '/'); /* slash: 초기값으로 strrchr 반환값 이용 */
    if (!slash)
        return 0;
    *slash = 0; /* slash: 0 저장 */
    if (!game_make_dirs(parent))
        return 0;
    int size = 0; /* 크기(size): 초기값으로 0 이용 */
    unsigned char *bytes = ExportImageToMemory(image, ".png", &size);
    int ok = bytes && art_write_bytes(destination, bytes, (size_t)size);
    MemFree(bytes); /* raylib에서 할당한 메모리를 해제함 */
    return ok;
}
static int similar(Color a, Color b) { /* similar 함수의 처리 범위를 정의함 */
    int sa = a.r + a.g + a.b + 1, sb = b.r + b.g + b.b + 1;
    return b.a >= 32 && abs(a.r * 256 / sa - b.r * 256 / sb) + abs(a.g * 256 / sa - b.g * 256 / sb) < 32; /* b.a >= 32 && abs(a.r * 256 / sa - b.r * 256 / sb) + abs(a.g * 256 / sa - … 반환 */
}
static int chroma(Color c) { /* chroma 함수의 처리 범위를 정의함 */
    int total = c.r + c.g + c.b + 1; /* 합계(total): 초기값으로 c.r + c.g + c.b + 1 이용 */
    return clamp(c.r * 8 / total, 0, 7) * 8 + clamp(c.g * 8 / total, 0, 7);
}
static Color delight(Color c, int local, int reference, const Profile *p) { /* delight 함수의 처리 범위를 정의함 */
    /* 색상별 저주파 밝기만 중화하고 선화·작은 질감의 상대 대비를 보존합니다. */
    if (luminance(c) < 32 || local < 24 || reference < 24)
        return c;
    int gain = clamp(4096 + (reference * 4096 / local - 4096) * 3 / 4, p->minimum, p->maximum); /* gain: 초기값으로 4096 + (reference * 4096 / local - 4096…의 p->minimum~p->maximum 범위 제한값 이용 */
    int maximum = c.r > c.g ? c.r : c.g;
    maximum = maximum > c.b ? maximum : c.b;
    if (maximum) /* maximum 조건에 따라 분기함 */
        gain = clamp(gain, 0, 255 * 4096 / maximum);
    c.r = (unsigned char)((c.r * gain + 2048) / 4096);
    c.g = (unsigned char)((c.g * gain + 2048) / 4096); /* c의 g: (unsigned char)((c.g * gain + 2048) / 4096) 저장 */
    c.b = (unsigned char)((c.b * gain + 2048) / 4096);
    return c; /* 색상(c) 반환 */
}
static void tone_add(Tone *tone, Color c) { /* tone 처리를 추가함 */
    if (c.a < 128 || luminance(c) < 32) /* c.a < 128 || luminance(c) < 32 조건에 따라 분기함 */
        return;
    int key = chroma(c);
    tone->sum[key] += (unsigned)luminance(c); /* tone->sum[key]: luminance 반환값 더함 */
    tone->count[key]++;
}
static int tone_mean(const Tone *tone, int key, int fallback) { /* tone_mean 함수의 처리 범위를 정의함 */
    return tone->count[key] ? (int)(tone->sum[key] / tone->count[key]) : fallback;
}
static int patch_mean(const Tone *patches, int columns, int rows, int x, int y, int key, int reference) { /* patch_mean 함수의 처리 범위를 정의함 */
    int bx = x >= 8 ? (x - 8) / 16 : 0, by = y >= 8 ? (y - 8) / 16 : 0;
    int fx = x >= 8 ? (x - 8) % 16 * 16 : 0, fy = y >= 8 ? (y - 8) % 16 * 16 : 0;
    int sum = 0, weights = 0; /* 합계(sum): 초기값으로 0, weights = 0 이용 */
    for (int yy = 0; yy < 2; yy++)
        for (int xx = 0; xx < 2; xx++) {
            const Tone *t = &patches[clamp(by + yy, 0, rows - 1) * columns + clamp(bx + xx, 0, columns - 1)]; /* t: 초기값으로 &patches[clamp(by + yy, 0, rows - 1) * columns + clamp(bx + xx, 0, column… 이용 */
            int weight = (xx ? fx : 256 - fx) * (yy ? fy : 256 - fy) / 256;
            if (t->count[key] >= 6) {
                sum += tone_mean(t, key, reference) * weight; /* 합계(sum): tone_mean(t, key, reference) * weight 더함 */
                weights += weight; /* 가중치목록(weights): 가중치(weight) 더함 */
            }
        }
    return weights ? sum / weights : reference; /* weights ? sum / weights : reference 반환 */
}
static int plant(Color c) { return c.g * 100 > c.r * 110 && c.g * 100 > c.b * 110 && luminance(c) > 35; } /* plant: c.g * 100 > c.r * 110 && c.g * 100 > c.b * 110 && luminance(c) > 35 반환 */
static void distance_field(const Color *pixels, int stride, int w, int h, uint16_t *d, int vegetation) { /* 거리 직종 관련 처리를 수행함 */
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            d[y * w + x] = (pixels[y * stride + x].a < 32 || (vegetation && !plant(pixels[y * stride + x]))) /* d[y * w + x]: (pixels[y * stride + x].a < 32 || (vegetation && !plant(pixels[y * stride… 저장 */
                               ? 0
                               : (uint16_t)(x == 0 || y == 0 || x == w - 1 || y == h - 1 ? 3 : 30000);
    for (int y = 0; y < h; y++) /* int y = 0부터 y < h 동안 반복함 */
        for (int x = 0; x < w; x++) {
            int i = y * w + x, best = d[i];
            if (x) /* x 조건에 따라 분기함 */
                best = best < d[i - 1] + 3 ? best : d[i - 1] + 3;
            if (y)
                best = best < d[i - w] + 3 ? best : d[i - w] + 3; /* 최선값(best): best < d[i - w] + 3 ? best : d[i - w] + 3 저장 */
            if (x && y)
                best = best < d[i - w - 1] + 4 ? best : d[i - w - 1] + 4;
            if (x + 1 < w && y) /* x + 1 < w && y 조건에 따라 분기함 */
                best = best < d[i - w + 1] + 4 ? best : d[i - w + 1] + 4;
            d[i] = (uint16_t)best; /* d[i]: (uint16_t)best 저장 */
        }
    for (int y = h - 1; y >= 0; y--)
        for (int x = w - 1; x >= 0; x--) { /* int x = w - 1부터 x >= 0 동안 반복함 */
            int i = y * w + x, best = d[i];
            if (x + 1 < w)
                best = best < d[i + 1] + 3 ? best : d[i + 1] + 3; /* 최선값(best): best < d[i + 1] + 3 ? best : d[i + 1] + 3 저장 */
            if (y + 1 < h)
                best = best < d[i + w] + 3 ? best : d[i + w] + 3;
            if (x + 1 < w && y + 1 < h) /* x + 1 < w && y + 1 < h 조건에 따라 분기함 */
                best = best < d[i + w + 1] + 4 ? best : d[i + w + 1] + 4;
            if (x && y + 1 < h)
                best = best < d[i + w - 1] + 4 ? best : d[i + w - 1] + 4; /* 최선값(best): best < d[i + w - 1] + 4 ? best : d[i + w - 1] + 4 저장 */
            d[i] = (uint16_t)best; /* d[i]: (uint16_t)best 저장 */
        }
}
static int roof_pixel(Guide g, Color c, int y) { /* roof 화소 관련 처리를 수행함 */
    int colored = (c.r * 100 > c.g * 124 && c.r * 100 > c.b * 130) ||
                  (c.b * 100 > c.r * 125 && c.b * 100 > c.g * 97) ||
                  (c.g * 100 > c.r * 120 && c.g * 100 > c.b * 110); /* int colored의 초기값·계산식을 이어 구성함 */
    return (g.shape == 1 || g.shape == 2 || g.shape == 3 || g.shape == 9) &&
           ((y < g.roof && (colored || luminance(c) < 45)) || (colored && y < clamp(g.roof + 32, 0, 210))); /* return 호출의 후속 인자를 지정함: ((y < g.roof && (colored || luminance(c) < 45)) || (colored && y < cl… */
}
/* 발광은 흰빛에 가까운 불꽃·유리 중심에서만 시작하고 2화소 안의 따뜻한 화소로만 넓힙니다.
   주황 벽돌·크림색 회벽처럼 색만 비슷한 칠은 중심 조건을 통과하지 못합니다. */
static int emission_seed(Color c, int kind) { /* 발광량 시드 관련 처리를 수행함 */
    int light = luminance(c);
    if (kind == 2) /* kind == 2 조건에 따라 분기함 */
        return (c.b >= 170 && c.b * 100 > c.r * 118 && c.b * 100 > c.g * 112 && light >= 120) ||
               (c.g >= 170 && c.b >= 170 && c.g * 100 > c.r * 130 && c.b * 100 > c.r * 130);
    return c.r >= 235 && c.g >= 160 && c.r - c.b >= 115 && light >= 170; /* c.r >= 235 && c.g >= 160 && c.r - c.b >= 115 && light >= 170 반환 */
}
static int emission_warm(Color c, int kind) { /* 발광량 warm 관련 처리를 수행함 */
    if (kind == 2) /* kind == 2 조건에 따라 분기함 */
        return c.b >= 120 && c.b * 100 > c.r * 110;
    return c.r >= 210 && c.g >= 100 && c.r - c.b >= 110; /* c.r >= 210 && c.g >= 100 && c.r - c.b >= 110 반환 */
}
static void emission_mask(const Color *source, int stride, int w, int h, Guide g, int top, int bottom, /* 발광량 마스크 관련 처리를 수행함 */
                          unsigned char *glow) { /* emission_mask 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    memset(glow, 0, (size_t)w * h);
    if (!g.emission)
        return; /* 현재 함수 처리를 끝냄 */
    for (int y = 0; y < h; y++) {
        int band = (y - top) * 256 / (bottom - top + 1);
        if (band < g.glow_top || band > g.glow_bottom) /* band < g.glow_top || band > g.glow_bottom 조건에 따라 분기함 */
            continue;
        for (int x = 0; x < w; x++) {
            Color c = source[y * stride + x]; /* 색상(c): 초기값으로 source[y * stride + x] 이용 */
            if (c.a >= 32 && emission_seed(c, g.emission))
                glow[y * w + x] = (unsigned char)clamp((luminance(c) - 110) * 2 + 60, 120, 240); /* glow[y * w + x]: (luminance(c) - 110) * 2 + 60의 120~240 범위 제한값 저장 */
        }
    }
    for (int y = 0; y < h; y++) /* int y = 0부터 y < h 동안 반복함 */
        for (int x = 0; x < w; x++) {
            Color c = source[y * stride + x];
            if (glow[y * w + x] || c.a < 32 || !emission_warm(c, g.emission)) /* glow[y * w + x] || c.a < 32 || !emission_warm(c, g.emission) 조건에 따라 분기함 */
                continue;
            int best = 0;
            for (int dy = -2; dy <= 2; dy++) /* int dy = -2부터 dy <= 2 동안 반복함 */
                for (int dx = -2; dx <= 2; dx++) {
                    int xx = x + dx, yy = y + dy;
                    if (xx >= 0 && yy >= 0 && xx < w && yy < h && glow[yy * w + xx] > best && /* xx >= 0 && yy >= 0 && xx < w && yy < h && glow[yy * w + xx] > best && 조건에 따라 분기함 */
                        emission_seed(source[yy * stride + xx], g.emission))
                        best = glow[yy * w + xx]; /* 최선값(best): glow[yy * w + xx] 저장 */
                }
            glow[y * w + x] = (unsigned char)(best * 3 / 5); /* glow[y * w + x]: (unsigned char)(best * 3 / 5) 저장 */
        }
}
static Vector macro_normal(Profile p, Guide g, Color c, int x, int y, int dx, int dy) { /* macro 법선 관련 처리를 수행함 */
    Vector n = {0, 0, 4096};
    if (roof_pixel(g, c, y)) {
        int direction = x < g.ridge ? -1 : 1; /* 방향(direction): 초기값으로 x < g.ridge ? -1 : 1 이용 */
        if (g.shape == 3)
            n = (Vector){(x - g.ridge) * 2800 / 128, 1200 + y * 900 / (g.roof + 1), 3200};
        else if (g.shape == 2) /* 앞 조건이 아니면 g.shape == 2 조건에 따라 분기함 */
            n = x < g.ridge / 2 || x > g.ridge + (256 - g.ridge) / 2 ? (Vector){direction * 2300, 1100, 3250}
                                                                     : (Vector){0, 2650, 3050};
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            n = (Vector){direction * (g.shape == 9 ? 1100 : 1800), 2150, 3250};
    } else if (g.shape == 1 || g.shape == 2 || g.shape == 3 || g.shape == 6 || g.shape == 9) {
        if ((g.shape == 6 && y < g.roof) || (g.shape == 9 && plant(c) && y > g.roof)) /* (g.shape == 6 && y < g.roof) || (g.shape == 9 && plant(c) && y > g.roof) 조건에 따라 분기함 */
            n = (Vector){0, 0, 4096};
        else
            n = (Vector){x < 30 ? -1500 : x > 226 ? 1500 : 0, 3900, 850}; /* n: (Vector){x < 30 ? -1500 : x > 226 ? 1500 : 0, 3900, 850} 저장 */
    } else if (g.shape == 4 || g.shape == 5 || g.shape == 8 || (g.shape == 7 && plant(c))) {
        int curve = p.curve;
        n = (Vector){0, g.shape == 7 ? 400 : p.y, g.shape == 7 ? 4050 : p.z}; /* n: (Vector){0, g.shape == 7 ? 400 : p.y, g.shape == 7 ? 4050 : p.z} 저장 */
        if (!strcmp(p.name, "foliage") && y > 180 && abs(x - 128) < 40 && !plant(c)) {
            n = (Vector){0, 3650, 1550};
            curve = 200; /* curve: 200 저장 */
        }
        n.x -= dx * curve;
        n.y -= dy * curve / 2; /* n의 세로좌표(y): dy * curve / 2 뺌 */
        n.z += dy * curve / 2;
        if (g.shape == 5)
            n.x += (x - 128) * 800 / 128; /* n의 가로좌표(x): (x - 128) * 800 / 128 더함 */
        if (g.shape == 4 && strcmp(p.name, "foliage")) {
            n.x = (n.x + (x - 128) * 1100 / 128) / 512 * 512;
            n.y = n.y / 512 * 512; /* n의 세로좌표(y): n.y / 512 * 512 저장 */
            n.z = n.z / 512 * 512; /* n의 높이(z): n.z / 512 * 512 저장 */
        }
    }
    n.z = clamp(n.z, 600, 8192); /* n의 높이(z): n.z의 600~8192 범위 제한값 저장 */
    return unit(n);
}
static int bake_frame(const Color *source, int stride, Color *albedo, unsigned char *normal, /* bake 프레임 관련 처리를 수행함 */
                      int normal_stride, int w, int h, int divisor, Profile p, unsigned char *surface,
                      const Guide *shape, const Tone *reference) {
    uint16_t *distance = malloc((size_t)w * h * sizeof(*distance)); /* 거리(distance): 초기값으로 할당한 메모리 포인터 이용 */
    Vector *vectors = malloc((size_t)w * h * sizeof(*vectors));
    Color *surfaces = malloc((size_t)w * h * sizeof(*surfaces));
    unsigned char *glow = malloc((size_t)w * h); /* glow: 초기값으로 할당한 메모리 포인터 이용 */
    int columns = (w + 15) / 16, rows = (h + 15) / 16;
    Tone *patches = calloc((size_t)columns * rows, sizeof(*patches));
    if (!distance || !vectors || !patches || !surfaces || !glow) { /* 거리(distance)·vectors·patches·색상(surfaces)·glow 중 0 또는 널인 값이 있는지 확인함 */
        free(distance);
        free(vectors);
        free(patches); /* patches의 동적 메모리를 해제함 */
        free(surfaces);
        free(glow);
        return 0; /* 0 반환 */
    }
    Guide fallback = {"fixture",
                      p.kind == 1                ? 1 /* Guide fallback의 초기값·계산식을 이어 구성함 */
                      : p.kind == 2              ? 4
                      : !strcmp(p.name, "field") ? 7
                                                 : 0, /* Guide fallback의 초기값·계산식을 이어 구성함 */
                      p.roof,
                      128,
                      p.kind ? 256 : 32, /* Guide fallback의 초기값·계산식을 이어 구성함 */
                      235,
                      0,
                      0, /* 순서에 맞춰 0 초기 데이터를 배치함 */
                      0};
    Guide g = shape ? *shape : fallback;
    Tone frame_tone = {0}; /* 프레임 tone(frame_tone): 모든 필드를 0으로 초기화함 */
    int left = w, right = 0, top = h, bottom = 0;
    distance_field(source, stride, w, h, distance, g.shape == 7);
    for (int y = 0; y < h; y++) /* int y = 0부터 y < h 동안 반복함 */
        for (int x = 0; x < w; x++) {
            Color c = source[y * stride + x];
            tone_add(&frame_tone, c); /* tone 처리를 추가함 (tone_add) */
            tone_add(&patches[(y / 16) * columns + x / 16], c);
            if (c.a >= 32) {
                if (x < left) /* x < left 조건에 따라 분기함 */
                    left = x;
                if (x > right)
                    right = x; /* 오른쪽(right): 가로좌표(x) 저장 */
                if (y < top)
                    top = y;
                if (y > bottom) /* y > bottom 조건에 따라 분기함 */
                    bottom = y; /* 하단(bottom): 세로좌표(y) 저장 */
            }
        }
    if (!reference) /* reference 중 0 또는 널인 값이 있는지 확인함 */
        reference = &frame_tone;
    if (bottom < top)
        top = bottom = 0; /* 상단(top): bottom = 0 저장 */
    emission_mask(source, stride, w, h, g, top, bottom, glow);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) { /* int x = 0부터 x < w 동안 반복함 */
            Color c = source[y * stride + x];
            int key = chroma(c), mean = tone_mean(reference, key, luminance(c));
            int local = patch_mean(patches, columns, rows, x, y, key, mean); /* local: 초기값으로 patch_mean 반환값 이용 */
            albedo[y * stride + x] = c.a >= 32 ? delight(c, local, mean, &p) : c;
        }
    for (int y = 0; y < h; y++) /* int y = 0부터 y < h 동안 반복함 */
        for (int x = 0; x < w; x++) {
            int at = y * stride + x, i = y * w + x;
            Color c = source[at]; /* 색상(c): 초기값으로 source[at] 이용 */
            vectors[i] = (Vector){0, 0, 4096};
            surfaces[i] = (Color){0, 0, 255, 255};
            if (c.a < 32) /* c.a < 32 조건에 따라 분기함 */
                continue;
            int xx = (x - left) * 256 / (right - left + 1), yy = (y - top) * 256 / (bottom - top + 1);
            int dx = (int)distance[y * w + clamp(x + 2, 0, w - 1)] - distance[y * w + clamp(x - 2, 0, w - 1)]; /* 가로차이(dx): 초기값으로 (int)distance[y * w + clamp(x + 2, 0, w - 1)] - distance[y * w + clamp(x … 이용 */
            int dy = (int)distance[clamp(y + 2, 0, h - 1) * w + x] - distance[clamp(y - 2, 0, h - 1) * w + x];
            Vector base = macro_normal(p, g, c, xx, yy, clamp(dx, -6, 6), clamp(dy, -6, 6));
            Color l = albedo[y * stride + clamp(x - 1, 0, w - 1)], /* 색상(l): 초기값으로 albedo[y * stride + clamp(x - 1, 0, w - 1)] 이용 */
                  r = albedo[y * stride + clamp(x + 1, 0, w - 1)],
                  u = albedo[clamp(y - 1, 0, h - 1) * stride + x],
                  d = albedo[clamp(y + 1, 0, h - 1) * stride + x]; /* d: albedo[clamp(y + 1, 0, h - 1) * stride + x] 저장 */
            int gx = similar(albedo[at], l) && similar(albedo[at], r)
                         ? clamp(luminance(r) - luminance(l), -12, 12)
                         : 0; /* int gx의 초기값·계산식을 이어 구성함 */
            int gy = similar(albedo[at], u) && similar(albedo[at], d)
                         ? clamp(luminance(d) - luminance(u), -12, 12)
                         : 0; /* int gy의 초기값·계산식을 이어 구성함 */
            base.x -= gx * p.detail;
            base.y -= gy * p.detail / 2;
            base.z += gy * p.detail / 2; /* base의 높이(z): gy * p.detail / 2 더함 */
            vectors[i] = unit(base);
            int height = g.height * clamp(bottom - y, 0, h) / (bottom - top + 1);
            if (g.shape == 0 || (g.shape == 7 && !plant(c))) /* g.shape == 0 || (g.shape == 7 && !plant(c)) 조건에 따라 분기함 */
                height = 0;
            int roughness = g.roughness;
            if (g.shape == 7) /* g.shape == 7 조건에 따라 분기함 */
                roughness = plant(c) ? 238 : c.g < c.r ? 247 : g.roughness;
            if (g.shape <= 3 && !roof_pixel(g, c, yy) && c.b * 100 > c.r * 135 && c.b * 100 > c.g * 108)
                roughness = 65; /* roughness: 65 저장 */
            int neighbors = (luminance(l) + luminance(r) + luminance(u) + luminance(d)) / 4;
            int ao = luminance(c) >= 32 ? 255 - clamp((neighbors - luminance(c) - 18) * 2, 0, 40) : 255;
            surfaces[i] = (Color){(unsigned char)clamp(height, 0, 255), glow[i], (unsigned char)roughness, /* surfaces[i]: (Color){(unsigned char)clamp(height, 0, 255), glow[i], (unsigned char)rou… 저장 */
                                  (unsigned char)ao};
        }
    for (int y = 0; y < h; y += divisor) /* int y = 0부터 y < h 동안 반복함 */
        for (int x = 0; x < w; x += divisor) {
            Vector sum = {0};
            int count = 0, height = 0, roughness = 0, brightest = 0, ao = 255; /* 개수(count): 초기값으로 0, height = 0, roughness = 0, brightest = 0, ao = 255 이용 */
            for (int yy = 0; yy < divisor; yy++)
                for (int xx = 0; xx < divisor; xx++)
                    if (source[(y + yy) * stride + x + xx].a >= 32) { /* source[(y + yy) * stride + x + xx].a >= 32 조건에 따라 분기함 */
                        int at = (y + yy) * w + x + xx;
                        Vector v = vectors[at];
                        sum.x += v.x; /* sum의 가로좌표(x): v의 가로좌표(x) 더함 */
                        sum.y += v.y;
                        sum.z += v.z;
                        Color s = surfaces[at]; /* 색상(s): 초기값으로 surfaces[at] 이용 */
                        count++;
                        height += s.r;
                        roughness += s.b; /* roughness: s의 색상(b) 더함 */
                        if (s.g > brightest)
                            brightest = s.g;
                        if (s.a < ao) /* s.a < ao 조건에 따라 분기함 */
                            ao = s.a;
                    }
            sum = unit(sum); /* 합계(sum): unit 반환값 저장 */
            int at = y / divisor * normal_stride + x / divisor;
            normal[at * 3] = encode(sum.x);
            normal[at * 3 + 1] = encode(sum.y); /* normal[at * 3 + 1]: encode 반환값 저장 */
            normal[at * 3 + 2] = encode(sum.z);
            if (surface) {
                Color result = {(unsigned char)(count ? height / count : 0), (unsigned char)brightest, /* 색상(result): 배열·구조체 초기 항목을 지정함 */
                                (unsigned char)(count ? roughness / count : 255), (unsigned char)ao};
                memcpy(surface + at * 4, &result, sizeof(result)); /* 색상(result) 내용을 surface + at * 4로 복사함 */
            }
        }
    free(distance); /* 거리(distance)의 동적 메모리를 해제함 */
    free(vectors);
    free(patches);
    free(surfaces); /* 색상(surfaces)의 동적 메모리를 해제함 */
    free(glow);
    return 1; /* 1 반환 */
}
/* 회전 .0~.3은 하나의 원화 계열로 묶어 같은 밝기 기준을 사용합니다. */
static void family_key(const char *id, char *key, size_t bytes) { /* family 키 관련 처리를 수행함 */
    snprintf(key, bytes, "%s", id);
    size_t length = strlen(key); /* 길이(length): 초기값으로 문자열 바이트 길이 이용 */
    if (length > 2 && key[length - 2] == '.' && key[length - 1] >= '0' && key[length - 1] <= '3')
        key[length - 2] = 0; /* key[length - 2]: 0 저장 */
}
static void tone_merge(Tone *into, const Tone *from) { /* tone_merge 함수의 처리 범위를 정의함 */
    for (int i = 0; i < 64; i++) { /* int i = 0부터 i < 64 동안 반복함 */
        into->sum[i] += from->sum[i];
        into->count[i] += from->count[i]; /* into->count[i]: from->count[i] 더함 */
    }
}
static Image entry_image(const char *input, const Entry *e, int staged) { /* entry 이미지 관련 처리를 수행함 */
    const CastleAssetRecord *a = record(e->id);
    Image image = a ? image_read(input, staged ? e->stage : a->path) : (Image){0};
    if (image.data && (image.width != e->width || image.height != e->height)) { /* image.data && (image.width != e->width || image.height != e->height) 조건에 따라 분기함 */
        UnloadImage(image);
        image = (Image){0}; /* 이미지(image): (Image){0} 저장 */
    }
    return image; /* 이미지(image) 반환 */
}
static Profile cell_profile(const Catalog *c, const Entry *e, const Profile *base, int cell) { /* 칸 기준점 관련 처리를 수행함 */
    Profile selected = *base; /* 선택값(selected): 초기값으로 기준값(base) 이용 */
    if (!strcmp(e->id, "terrain.props")) {
        const char *name = cell < 4 ? "foliage" : cell < 8 ? "rock" : "flat";
        for (int j = 0; j < c->profiles_count; j++) /* int j = 0부터 j < c->profiles_count 동안 반복함 */
            if (!strcmp(name, c->profiles[j].name))
                selected = c->profiles[j]; /* 선택값(selected): c->profiles[j] 저장 */
    }
    return selected; /* 선택값(selected) 반환 */
}
static int aligned_entry(const Entry *e) { /* aligned_entry 함수의 처리 범위를 정의함 */
    return !strncmp(e->id,"buildings.great_manor.",22) || /* !strncmp(e->id,"buildings.great_manor.",22) || 반환 */
                          !strncmp(e->id,"buildings.logging_base.",23) ||
                          !strncmp(e->id,"buildings.pest_control.",23) ||
                          !strncmp(e->id,"boss.dragon_full.",17) || /* aligned_entry 함수의 후속 인자·출력 버퍼 형식을 지정함 */
                          !strcmp(e->id,"units.uniform_pest_control") ||
                          !strcmp(e->id,"terrain.biome_gpu_detail"); /* aligned_entry 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
int art_sprite_materials(const char *sources, const char *input, const char *output, int staged) { /* 스프라이트 재질목록 관련 처리를 수행함 */
    Catalog *c = malloc(sizeof(*c)); /* 색상(c): 초기값으로 할당한 메모리 포인터 이용 */
    Tone *tones = c ? calloc(512, sizeof(*tones)) : NULL;
    if (!c || !tones || !catalog(c, sources)) {
        free(c); /* 색상(c)의 동적 메모리를 해제함 */
        free(tones);
        fprintf(stderr, u8"재료 목록을 읽지 못했습니다\n");
        return 1; /* 1 반환 */
    }
    int files = 0, frames = 0, failed = 0;
    /* 1단계: 같은 계열의 모든 프레임에서 색상별 평균 밝기를 모읍니다. */
    for (int i = 0; i < c->count && !failed; i++) {
        const Entry *e = &c->entries[i];
        if (strcmp(e->mode, "baked")) /* strcmp(e->mode, "baked") 조건에 따라 분기함 */
            continue;
        if (!guide(c, e) || !profile(c, e)) {
            fprintf(stderr, u8"재료 지침 누락: %s\n", e->id); /* 지정 스트림에 서식 문자열을 기록함 */
            failed = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        Image original = entry_image(input, e, staged);
        if (!original.data) { /* original의 데이터(data) 값이 비어 있는지 확인함 */
            fprintf(stderr, u8"재료 입력 오류: %s\n", e->id);
            failed = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        const Color *pixels = original.data;
        for (int at = 0; at < e->width * e->height; at++) /* int at = 0부터 at < e->width * e->height 동안 반복함 */
            tone_add(&tones[i], pixels[at]);
        UnloadImage(original); /* CPU 이미지 메모리를 해제함 */
    }
    for (int i = 0; i < c->count && !failed; i++) {
        const Entry *e = &c->entries[i]; /* e: 초기값으로 &c->entries[i] 이용 */
        if (strcmp(e->mode, "baked"))
            continue;
        const CastleAssetRecord *a = record(e->id); /* 색상(a): 초기값으로 record 반환값 이용 */
        const Profile *p = profile(c, e);
        const Guide *g = guide(c, e);
        char key[128], other[128]; /* key[128]·other[128] 저장 공간을 선언함 */
        family_key(e->id, key, sizeof(key));
        Tone reference = {0};
        for (int j = 0; j < c->count; j++) { /* int j = 0부터 j < c->count 동안 반복함 */
            family_key(c->entries[j].id, other, sizeof(other));
            if (!strcmp(key, other) && !strcmp(c->entries[j].mode, "baked"))
                tone_merge(&reference, &tones[j]); /* tone_merge 함수를 호출함 */
        }
        Image original = entry_image(input, e, staged);
        if (!original.data) { /* original의 데이터(data) 값이 비어 있는지 확인함 */
            failed = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        Image albedo = ImageCopy(original);
        int nw = e->width / e->divisor, nh = e->height / e->divisor; /* nw: 초기값으로 e->width / e->divisor, nh = e->height / e->divisor 이용 */
        Image normals = {calloc((size_t)nw * nh, 3), nw, nh, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8};
        Image surface = {calloc((size_t)nw * nh, 4), nw, nh, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        int ok = albedo.data && normals.data && surface.data, w = e->width / e->columns, /* 성공여부(ok): 초기값으로 albedo.data && normals.data && surface.data, w = e->width / e->columns 이용 */
            h = e->height / e->rows;
        for (int row = 0; ok && row < e->rows; row++)
            for (int col = 0; ok && col < e->columns; col++) { /* int col = 0부터 ok && col < e->columns 동안 반복함 */
                int at = row * h * e->width + col * w, n = row * h / e->divisor * nw + col * w / e->divisor;
                Profile selected = cell_profile(c, e, p, row * e->columns + col);
                ok = bake_frame((Color *)original.data + at, e->width, (Color *)albedo.data + at, /* 성공여부(ok): bake_frame((Color *)original.data + at, e->width, (Color *)albedo.data + … 저장 */
                                (unsigned char *)normals.data + n * 3, nw, w, h, e->divisor, selected,
                                (unsigned char *)surface.data + n * 4, g, &reference); /* ok의 초기값·계산식을 이어 구성함 */
            }
        int aligned_new = aligned_entry(e);
        if (ok && aligned_new && e->divisor == 1) { /* ok && aligned_new && e->divisor == 1 조건에 따라 분기함 */
            ImageFormat(&normals,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            Color *np=normals.data,*sp=surface.data,*ap=original.data;
            for(int pixel=0;pixel<nw*nh;pixel++){np[pixel].a=ap[pixel].a;sp[pixel].a=ap[pixel].a;} /* int pixel=0부터 pixel<nw*nh 동안 반복함 */
            if(!strncmp(e->id,"boss.dragon_full.",17)) {
                UnloadImage(albedo);albedo=ImageCopy(original); /* CPU 이미지 메모리를 해제함 */
            }
        }
        ok = ok && write_image(output, "albedo", a->path, albedo) && /* 성공여부(ok): ok && write_image(output, "albedo", a->path, albedo) && 저장 */
             write_image(output, "normals", a->path, normals) &&
             write_image(output, "surface", a->path, surface);
        UnloadImage(original); /* CPU 이미지 메모리를 해제함 */
        if (albedo.data)
            UnloadImage(albedo);
        free(normals.data); /* normals의 데이터(data)의 동적 메모리를 해제함 */
        free(surface.data);
        if (!ok) {
            fprintf(stderr, u8"재료 굽기 실패: %s\n", e->id); /* 지정 스트림에 서식 문자열을 기록함 */
            failed = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        files++;
        frames += e->columns * e->rows; /* frames: e->columns * e->rows 더함 */
    }
    free(tones);
    free(c); /* 색상(c)의 동적 메모리를 해제함 */
    printf("SPRITE MATERIALS: sheets=%d cells=%d errors=%d\n", files, frames, failed);
    return failed; /* failed 반환 */
}
int art_sprite_materials_check(const char *sources, const char *runtime) { /* 스프라이트 재질목록 처리를 검사함 */
    Catalog *catalog_data = malloc(sizeof(*catalog_data)); /* catalog 데이터(catalog_data): 초기값으로 할당한 메모리 포인터 이용 */
    if (!catalog_data || !catalog(catalog_data, sources)) {
        free(catalog_data);
        return 1; /* 1 반환 */
    }
    const Catalog *c = catalog_data;
    int errors = 0, files = 0; /* 오류수(errors): 초기값으로 0, files = 0 이용 */
    uint64_t pixels = 0;
    for (int i = 0; i < CASTLE_ASSET_COUNT; i++) {
        const CastleAssetRecord *a = &CASTLE_ASSETS[i]; /* 색상(a): 초기값으로 &CASTLE_ASSETS[i] 이용 */
        int world = !strncmp(a->path, "buildings/", 10) || !strncmp(a->path, "terrain/", 8) ||
                    !strncmp(a->path, "units/", 6) || !strncmp(a->path, "roads/", 6) ||
                    !strncmp(a->path, "boats/", 6) || !strncmp(a->path, "animals/", 8); /* int world의 초기값·계산식을 이어 구성함 */
        if (!world || strcmp(a->kind, "texture"))
            continue;
        int found = 0; /* 발견여부(found): 초기값으로 0 이용 */
        for (int j = 0; j < c->count; j++)
            if (!strcmp(c->entries[j].id, a->id))
                found++; /* 발견여부(found)를 1 증가시킴 */
        if (found != 1) {
            fprintf(stderr, u8"세계 재료 목록 누락·중복: %s\n", a->id);
            errors++; /* 오류수(errors)를 1 증가시킴 */
        }
    }
    for (int i = 0; i < c->count; i++) { /* int i = 0부터 i < c->count 동안 반복함 */
        const Entry *e = &c->entries[i];
        int found = 0;
        for (int j = 0; j < CASTLE_MATERIAL_COUNT; j++) { /* int j = 0부터 j < CASTLE_MATERIAL_COUNT 동안 반복함 */
            const CastleMaterialRecord *m = &CASTLE_MATERIALS[j];
            if (strcmp(m->id, e->id))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            found++;
            errors += strcmp(m->mode, e->mode) != 0 || m->divisor != e->divisor;
            if (!strcmp(e->mode, "baked")) { /* !strcmp(e->mode, "baked") 조건에 따라 분기함 */
                char expected[GAME_PATH_BYTES];
                snprintf(expected, sizeof(expected), "materials/albedo/%s", record(e->id)->path);
                errors += strcmp(expected, m->albedo) != 0; /* 오류수(errors): strcmp(expected, m->albedo) != 0 더함 */
                snprintf(expected, sizeof(expected), "materials/normals/%s", record(e->id)->path);
                errors += strcmp(expected, m->normal) != 0;
                snprintf(expected, sizeof(expected), "materials/surface/%s", record(e->id)->path); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                errors += strcmp(expected, m->surface) != 0; /* 오류수(errors): strcmp(expected, m->surface) != 0 더함 */
            }
        }
        errors += found != 1; /* 오류수(errors): found != 1 더함 */
    }
    for (int i = 0; i < c->count; i++) {
        const Entry *e = &c->entries[i]; /* e: 초기값으로 &c->entries[i] 이용 */
        if (strcmp(e->mode, "baked"))
            continue;
        const CastleAssetRecord *a = record(e->id); /* 색상(a): 초기값으로 record 반환값 이용 */
        const Profile *p = profile(c, e);
        char path[GAME_PATH_BYTES];
        Image original = image_read(runtime, a->path); /* 이미지(original): 초기값으로 image_read 반환값 이용 */
        snprintf(path, sizeof(path), "materials/albedo/%s", a->path);
        Image albedo = image_read(runtime, path);
        snprintf(path, sizeof(path), "materials/normals/%s", a->path); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        Image normal = image_read(runtime, path);
        snprintf(path, sizeof(path), "materials/surface/%s", a->path);
        Image surface = image_read(runtime, path); /* 이미지(surface): 초기값으로 image_read 반환값 이용 */
        const Guide *g = guide(c, e);
        int ok = p && g && original.data && original.width == e->width && original.height == e->height &&
                 albedo.data && normal.data && albedo.width == e->width && albedo.height == e->height && /* int ok의 초기값·계산식을 이어 구성함 */
                 normal.width == e->width / e->divisor && normal.height == e->height / e->divisor &&
                 surface.data && surface.width == normal.width && surface.height == normal.height;
        int invalid = 0, aligned = aligned_entry(e) && e->divisor == 1; /* invalid: 초기값으로 0, aligned = aligned_entry(e) && e->divisor == 1 이용 */
        if (ok)
            for (int at = 0; at < e->width * e->height; at++) {
                Color s = ((Color *)original.data)[at], d = ((Color *)albedo.data)[at]; /* 색상(s): 초기값으로 ((Color *)original.data)[at], d = ((Color *)albedo.data)[at] 이용 */
                invalid += s.a != d.a;
                if (s.a) {
                    int before[3] = {s.r, s.g, s.b}, after[3] = {d.r, d.g, d.b}; /* before[3]: 배열·구조체 초기 항목을 지정함 */
                    for (int j = 0; j < 3; j++) {
                        invalid += after[j] * 4096 < before[j] * p->minimum - 4096;
                        invalid += after[j] * 4096 > before[j] * p->maximum + 4096; /* invalid: after[j] * 4096 > before[j] * p->maximum + 4096 더함 */
                    }
                    if (luminance(s) < 32)
                        invalid += memcmp(&s, &d, sizeof(s)) != 0; /* invalid: memcmp(&s, &d, sizeof(s)) != 0 더함 */
                }
            }
        if (ok) /* ok 조건에 따라 분기함 */
            for (int at = 0; at < normal.width * normal.height; at++) {
                Color n = ((Color *)normal.data)[at];
                int x = n.r * 2 - 255, y = n.g * 2 - 255, z = n.b * 2 - 255, length = x * x + y * y + z * z; /* 가로좌표(x): 초기값으로 n.r * 2 - 255, y = n.g * 2 - 255, z = n.b * 2 - 255, length = x * x + y *… 이용 */
                invalid += length < 63000 || length > 67500 || z <= 0;
                if(aligned)invalid += n.a != ((Color *)original.data)[at].a; /* aligned 조건에 따라 분기함 */
            }
        /* 표면 RGBA: R 상대 높이, G 발광, B 거칠기, A 틈새 차폐. 빈 칸은 평평·무광·차폐 없음입니다. */
        if (ok)
            for (int y = 0; y < surface.height; y++)
                for (int x = 0; x < surface.width; x++) { /* int x = 0부터 x < surface.width 동안 반복함 */
                    Color m = ((Color *)surface.data)[y * surface.width + x];
                    int opaque = 0;
                    for (int yy = 0; yy < e->divisor; yy++) /* int yy = 0부터 yy < e->divisor 동안 반복함 */
                        for (int xx = 0; xx < e->divisor; xx++)
                            opaque +=
                                ((Color *) /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                                     original.data)[(y * e->divisor + yy) * e->width + x * e->divisor + xx]
                                    .a >= 32;
                    if(aligned)invalid += m.a != ((Color *)original.data)[y*e->width+x].a; /* aligned 조건에 따라 분기함 */
                    if (!opaque)
                        invalid += m.r != 0 || m.g != 0 || m.b != 255 || (!aligned && m.a != 255);
                    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                        invalid += (!aligned && m.a < 215) || (!g->emission && m.g != 0) ||
                                   m.r > (g->height * 255 + 255) / 256 + 1; /* if의 조건식에 m.r > (g->height * 255 + 255) / 256 + 1 항목을 결합함 */
                }
        if (!ok || invalid) {
            errors++; /* 오류수(errors)를 1 증가시킴 */
            fprintf(stderr, u8"재료 계약 오류: %s (%d)\n", e->id, invalid);
        }
        if (original.data) /* original.data 조건에 따라 분기함 */
            UnloadImage(original);
        if (albedo.data)
            UnloadImage(albedo); /* CPU 이미지 메모리를 해제함 */
        if (normal.data)
            UnloadImage(normal);
        if (surface.data) /* surface.data 조건에 따라 분기함 */
            UnloadImage(surface);
        files++;
        pixels += (uint64_t)e->width * e->height; /* 색상(pixels): (uint64_t)e->width * e->height 더함 */
    }
    printf("MATERIAL CONTRACTS: sheets=%d pixels=%llu errors=%d\n", files, (unsigned long long)pixels,
           errors); /* printf 서식에 대응하는 후속 출력 필드를 전달함 */
    free(catalog_data);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
int art_sprite_materials_test(void) { /* 스프라이트 재질목록 검사 관련 처리를 수행함 */
    static Color source[32 * 16], albedo[32 * 16]; /* source[32 * 16]·albedo[32 * 16] 저장 공간을 선언함 */
    static unsigned char normals[32 * 16 * 3], repeat[32 * 16 * 3], surface[32 * 16 * 4];
    memset(source, 0, sizeof(source));
    Profile p = {"rock", 2, 0, 1900, 3550, 480, 40, 3584, 5120, -1800, 2400, 2800, 3500}; /* p: 배열·구조체 초기 항목을 지정함 */
    for (int y = 2; y < 14; y++)
        for (int x = 2; x < 14; x++)
            source[y * 32 + x] = (Color){100, 110, 120, 255}; /* source[y * 32 + x]: (Color){100, 110, 120, 255} 저장 */
    int ok = bake_frame(source, 32, albedo, normals, 32, 16, 16, 1, p, surface, NULL, NULL);
    for (int y = 0; y < 16; y++)
        for (int x = 16; x < 32; x++) /* int x = 16부터 x < 32 동안 반복함 */
            source[y * 32 + x] = (Color){240, 4, 12, 255};
    ok = ok && bake_frame(source, 32, albedo, repeat, 32, 16, 16, 1, p, NULL, NULL, NULL) &&
         !memcmp(normals, repeat, sizeof(normals)); /* ok의 초기값·계산식을 이어 구성함 */
    int frame_independence = ok;
    int left = (8 * 32 + 2) * 3, right = (8 * 32 + 13) * 3, top = (2 * 32 + 8) * 3,
        bottom = (13 * 32 + 8) * 3; /* 하단(bottom): (13 * 32 + 8) * 3 저장 */
    ok = ok && normals[left] < 128 && normals[right] > 128 && normals[top + 2] > normals[bottom + 2] &&
         normals[top + 1] < normals[bottom + 1];
    int axes = ok; /* axes: 초기값으로 성공여부(ok) 이용 */
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++)
            ok = ok && albedo[y * 32 + x].a == source[y * 32 + x].a; /* 성공여부(ok): ok && albedo[y * 32 + x].a == source[y * 32 + x].a 저장 */
    /* 표면: 위로 갈수록 높고, 빈 칸은 평평·무광, 차폐는 제한된 범위입니다. */
    ok = ok && surface[(3 * 32 + 8) * 4] > surface[(12 * 32 + 8) * 4] && surface[0] == 0 &&
         surface[2] == 255 && surface[3] == 255 && surface[(8 * 32 + 8) * 4 + 3] >= 215;
    int surfaces = ok; /* 색상(surfaces): 초기값으로 성공여부(ok) 이용 */
    Color plot[16 * 16], corrected[16 * 16];
    unsigned char plot_normals[16 * 16 * 3], plot_surface[16 * 16 * 4];
    Profile field = {"field", 0, 0, 400, 4050, 280, 28, 3712, 4864, -1800, 2400, 2800, 3500}; /* 직종(field): 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < 16 * 16; i++)
        plot[i] = (Color){100, 70, 40, 255};
    for (int y = 2; y <= 6; y++) /* int y = 2부터 y <= 6 동안 반복함 */
        for (int x = 2; x <= 6; x++)
            plot[y * 16 + x] = (Color){80, 130, 55, 255};
    ok = ok && bake_frame(plot, 16, corrected, plot_normals, 16, 16, 16, 1, field, plot_surface, NULL, NULL); /* 성공여부(ok): ok && bake_frame(plot, 16, corrected, plot_normals, 16, 16, 16, 1, field,… 저장 */
    ok = ok && plot_normals[(4 * 16 + 2) * 3] < 128 && plot_normals[(4 * 16 + 6) * 3] > 128 &&
         plot_normals[(12 * 16 + 12) * 3] == 128 && plot_surface[(12 * 16 + 12) * 4] == 0;
    int field_plant = ok; /* 직종 plant(field_plant): 초기값으로 성공여부(ok) 이용 */
    /* 같은 계열 기준: 어둡게 칠한 회전과 밝게 칠한 회전의 큰 명암 차이를 줄입니다. */
    Color dark[16 * 16], light_side[16 * 16], dark_out[16 * 16], light_out[16 * 16];
    unsigned char scratch[16 * 16 * 3];
    for (int i = 0; i < 16 * 16; i++) { /* int i = 0부터 i < 16 * 16 동안 반복함 */
        dark[i] = (Color){92, 74, 60, 255};
        light_side[i] = (Color){132, 106, 86, 255}; /* light_side[i]: (Color){132, 106, 86, 255} 저장 */
    }
    Tone family = {0};
    for (int i = 0; i < 16 * 16; i++) { /* int i = 0부터 i < 16 * 16 동안 반복함 */
        tone_add(&family, dark[i]);
        tone_add(&family, light_side[i]); /* tone 처리를 추가함 (tone_add) */
    }
    ok = ok && bake_frame(dark, 16, dark_out, scratch, 16, 16, 16, 1, p, NULL, NULL, &family) &&
         bake_frame(light_side, 16, light_out, scratch, 16, 16, 16, 1, p, NULL, NULL, &family); /* bake 프레임 처리에 bake_frame 함수를 이용함 */
    int before = luminance(light_side[136]) - luminance(dark[136]),
        after = luminance(light_out[136]) - luminance(dark_out[136]);
    ok = ok && after < before; /* 성공여부(ok): ok && after < before 저장 */
    int family_tone = ok;
    /* 발광 지침: 따뜻한 창 화소만 발광하고 지침이 없으면 0입니다. */
    Guide window = {"fixture.window", 1, 80, 128, 256, 200, 1, 0, 256};
    Color lamp[16 * 16], lamp_out[16 * 16];
    unsigned char lamp_surface[16 * 16 * 4]; /* lamp_surface[16 * 16 * 4] 저장 공간을 선언함 */
    for (int i = 0; i < 16 * 16; i++)
        lamp[i] = (Color){120, 100, 90, 255};
    lamp[8 * 16 + 8] = (Color){250, 200, 90, 255}; /* lamp[8 * 16 + 8]: (Color){250, 200, 90, 255} 저장 */
    ok = ok && bake_frame(lamp, 16, lamp_out, scratch, 16, 16, 16, 1, p, lamp_surface, &window, NULL) &&
         lamp_surface[(8 * 16 + 8) * 4 + 1] > 0 && lamp_surface[(2 * 16 + 2) * 4 + 1] == 0;
    ok = ok && bake_frame(lamp, 16, lamp_out, scratch, 16, 16, 16, 1, p, lamp_surface, NULL, NULL) && /* 성공여부(ok): ok && bake_frame(lamp, 16, lamp_out, scratch, 16, 16, 16, 1, p, lamp_surf… 저장 */
         lamp_surface[(8 * 16 + 8) * 4 + 1] == 0;
    int emission_guide = ok;
    printf("MATERIAL FIXTURES: frame_independence=%d alpha=1 world_axes=%d surface=%d field_plant=%d " /* 콘솔에 서식 문자열을 출력함 */
           "family_tone=%d emission=%d errors=%d\n",
           frame_independence, axes, surfaces, field_plant, family_tone, emission_guide, !ok);
    return ok ? 0 : 1; /* ok ? 0 : 1 반환 */
}
