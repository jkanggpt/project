#include "pipeline.h"
/* buildings — 현재 아트 파이프라인 단계 */
#include "castle_expansion.h"
#include "raylib.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static const int IDS[17][4] = {
    {16, 17, 1, 18},  {19, 20, 2, 21},  {22, 23, 24, 25}, {26, 27, 4, 28},  {5, 29, 6, 30},  {31, 32, 33, 11},
    {34, 35, 36, 12}, {37, 38, 39, 10}, {40, 41, 42, 9},  {43, 8, 44, 45},  {7, 46, 47, 48}, {49, 50, 13, 51}, /* 순서에 맞춰 {34, 35, 36, 12}, {37, 38, 39, 10}, {40, 41, 42, 9}, {43, 8, 44, 45}, {7, 46, 47, 48… 초기 데이터를 배치함 */
    {52, 53, 54, 55}, {56, 57, 58, 59}, {14, 60, 3, 61},  {62, 15, 63, 64}, {0, -1, -1, -1},
};
static int failures; /* failures 저장 공간을 선언함 */
static Image read_png(const char *dir, const char *name) { /* png 처리를 읽음 */
    char path[GAME_PATH_BYTES];
    int n = 0; /* n: 초기값으로 0 이용 */
    unsigned char *data;
    Image im = {0};
    if (!game_join_path(path, sizeof(path), dir, name)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return im;
    data = game_read_bytes(path, &n);
    if (data) { /* data 조건에 따라 분기함 */
        im = LoadImageFromMemory(".png", data, n);
        free(data); /* 데이터(data)의 동적 메모리를 해제함 */
    }
    if (im.data)
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    else {
        fprintf(stderr, "Missing: %s\n", path);
        failures++; /* failures를 1 증가시킴 */
    }
    return im; /* 이미지(im) 반환 */
}
static void write_png(const char *dir, const char *name, Image im) { /* png 처리를 기록함 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int n = 0;
    unsigned char *bytes = ExportImageToMemory(im, ".png", &n);
    if (!bytes || !game_join_path(path, sizeof(path), dir, name) || /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        !game_write_bytes(path, bytes, (size_t)n)) {
        fprintf(stderr, "Export failed: %s\n", name);
        failures++; /* failures를 1 증가시킴 */
    }
    if (bytes)
        MemFree(bytes); /* raylib에서 할당한 메모리를 해제함 */
}
static Image slice(Image src, int col, int row, int cols, int rows) { /* slice 함수의 처리 범위를 정의함 */
    int x = col * src.width / cols, y = row * src.height / rows; /* 가로좌표(x): 초기값으로 col * src.width / cols, y = row * src.height / rows 이용 */
    return ImageFromImage(src, (Rectangle){(float)x, (float)y, (float)((col + 1) * src.width / cols - x),
                                           (float)((row + 1) * src.height / rows - y)}); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
}
static void trim(Image *im) { /* 공백제거 관련 처리를 수행함 */
    Color *pixels = (Color *)im->data; /* 색상(pixels): 초기값으로 (Color *)im->data 이용 */
    int i, clear = 0, solid = 0;
    for (i = 0; i < im->width * im->height; i++) {
        if (pixels[i].a < 96) { /* pixels[i].a < 96 조건에 따라 분기함 */
            pixels[i] = BLANK;
            clear++;
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            pixels[i].a = 255;
            solid++; /* solid를 1 증가시킴 */
        }
    }
    if (!clear || !solid) { /* 초기화(clear)·solid 중 0 또는 널인 값이 있는지 확인함 */
        fprintf(stderr, "Source requires real transparent alpha\n");
        failures++; /* failures를 1 증가시킴 */
    }
    ImageAlphaCrop(im, 0.1f); /* 알파 기준으로 투명 여백을 잘라냄 */
}
/* 생성 시트의 열 중심이 조금 달라도 투명한 골 사이에서 잘라 이웃 그림이 섞이지 않게 합니다. */
static int building_cut(Image src, int column, int row, int rows) { /* 건물 절단 관련 처리를 수행함 */
    const Color *pixels = (const Color *)src.data;
    int nominal = column * src.width / 4, radius = src.width / 16, x, y, best = nominal, /* 기준길이(nominal): 초기값으로 column * src.width / 4, radius = src.width / 16, x, y, best = nominal 이용 */
        count_best = INT32_MAX;
    int y0 = row * src.height / rows, y1 = (row + 1) * src.height / rows;
    if (!column) /* 열(column) 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    if (column == 4)
        return src.width; /* src의 너비(width) 반환 */
    for (x = nominal - radius; x <= nominal + radius; x++) {
        int count = 0;
        for (y = y0; y < y1; y++) /* y = y0부터 y < y1 동안 반복함 */
            count += pixels[y * src.width + x].a >= 96;
        if (count < count_best || (count == count_best && abs(x - nominal) < abs(best - nominal))) {
            best = x; /* 최선값(best): 가로좌표(x) 저장 */
            count_best = count; /* 개수 최선값(count_best): 개수(count) 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
static Image building_slice(Image src, int column, int row, int rows) { /* 건물 slice 관련 처리를 수행함 */
    int left = building_cut(src, column, row, rows), right = building_cut(src, column + 1, row, rows); /* 왼쪽(left): 초기값으로 building_cut 반환값 이용 */
    int top = row * src.height / rows, bottom = (row + 1) * src.height / rows;
    return ImageFromImage(src,
                          (Rectangle){(float)left, (float)top, (float)(right - left), (float)(bottom - top)}); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
}
static void fit(Image *im, int width, int height) { /* 맞춤 관련 처리를 수행함 */
    float scale = (float)width / im->width, other = (float)height / im->height; /* 배율(scale): 초기값으로 (float)width / im->width, other = (float)height / im->height 이용 */
    int w, h;
    if (other < scale)
        scale = other; /* 배율(scale): other 저장 */
    w = (int)(im->width * scale + 0.5f);
    h = (int)(im->height * scale + 0.5f);
    ImageResizeNN(im, w ? w : 1, h ? h : 1); /* 최근접 표본으로 이미지 크기를 맞춤 */
}
static void atlas(const char *in, const char *out, const char *name, int cols, int rows, int size, /* 아틀라스 관련 처리를 수행함 */
                  int alpha) { /* atlas 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Image src = read_png(in, name), dst = GenImageColor(cols * size, rows * size, BLANK);
    int x, y;
    if (!src.data) { /* src의 데이터(data) 값이 비어 있는지 확인함 */
        UnloadImage(dst);
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (y = 0; y < rows; y++)
        for (x = 0; x < cols; x++) { /* x = 0부터 x < cols 동안 반복함 */
            Image frame = slice(src, x, y, cols, rows);
            if (alpha) {
                trim(&frame); /* 공백제거 처리에 trim 함수를 이용함 */
                fit(&frame, size - 4, size - 4);
            } else
                ImageResizeNN(&frame, size, size); /* 최근접 표본으로 이미지 크기를 맞춤 */
            ImageDraw(&dst, frame, (Rectangle){0, 0, (float)frame.width, (float)frame.height},
                      (Rectangle){(float)(x * size + (size - frame.width) / 2),
                                  (float)((y + 1) * size - frame.height), (float)frame.width, /* ImageDraw 호출의 후속 인자를 지정함: (float)((y + 1) * size - frame.height), (float)frame.width */
                                  (float)frame.height},
                      WHITE);
            UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
        }
    write_png(out, name, dst);
    UnloadImage(dst); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(src);
}
static void check_png(const char *dir, const char *name, int alpha) { /* png 처리를 검사함 */
    Image im = read_png(dir, name);
    int i, clear = 0, solid = 0;
    if (!im.data) /* im의 데이터(data) 값이 비어 있는지 확인함 */
        return;
    for (i = 0; i < im.width * im.height; i++) {
        Color c = ((Color *)im.data)[i]; /* 색상(c): 초기값으로 ((Color *)im.data)[i] 이용 */
        if (c.a)
            solid++;
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            clear++;
    }
    if (!solid || (alpha && !clear) || (!alpha && clear)) { /* !solid || (alpha && !clear) || (!alpha && clear) 조건에 따라 분기함 */
        fprintf(stderr, "Invalid alpha: %s\n", name);
        failures++; /* failures를 1 증가시킴 */
    }
    UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
}
static void resource_files(const char *in, const char *out) { /* 자원 files 관련 처리를 수행함 */
    Image src = read_png(in, "resource_icons.png"); /* 이미지(src): 초기값으로 read_png 반환값 이용 */
    int i;
    if (!src.data)
        return; /* 현재 함수 처리를 끝냄 */
    for (i = 0; i < 15; i++) {
        Image im = slice(src, i % 4, i / 4, 4, 4);
        char name[64]; /* name[64] 저장 공간을 선언함 */
        trim(&im);
        fit(&im, 64, 64);
        (void)snprintf(name, sizeof(name), "res_%s.png", core_expansion_resource_key(i)); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        write_png(out, name, im);
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
    UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
}
static void check_animation_assets(const char *out) { /* 애니메이션 에셋목록 처리를 검사함 */
    Image animal = read_png(out, "animal_walk.png"), wall = read_png(out, "wall_links.png"); /* 이미지(animal): 초기값으로 read_png 반환값 이용 */
    int row, col, x, y;
    if (animal.data) {
        if (animal.width != 384 || (animal.height != 1536 && animal.height != 2304)) /* animal.width != 384 || (animal.height != 1536 && animal.height != 2304) 조건에 따라 분기함 */
            failures++;
        else
            for (row = 0; row < animal.height / 96; row++) { /* row = 0부터 row < animal.height / 96 동안 반복함 */
                unsigned first = 0;
                int changed = 0;
                for (col = 0; col < 4; col++) { /* col = 0부터 col < 4 동안 반복함 */
                    unsigned hash = 2166136261u;
                    int solid = 0, feet = 0;
                    for (y = 0; y < 96; y++) /* y = 0부터 y < 96 동안 반복함 */
                        for (x = 0; x < 96; x++) {
                            Color p = ((Color *)animal.data)[(row * 96 + y) * animal.width + col * 96 + x];
                            solid += p.a != 0; /* solid: p.a != 0 더함 */
                            feet += p.a != 0 && y >= 89;
                            hash = (hash ^ (unsigned)ColorToInt(p)) * 16777619u; /* 해시(hash): (hash ^ (unsigned)ColorToInt(p)) * 16777619u 저장 */
                        }
                    if (solid < 150 || !feet) {
                        fprintf(stderr, "Empty/misaligned animal %d frame %d\n", row, col); /* 지정 스트림에 서식 문자열을 기록함 */
                        failures++;
                    }
                    if (!col) /* 열(col) 중 0 또는 널인 값이 있는지 확인함 */
                        first = hash;
                    else
                        changed |= hash != first; /* 변경여부(changed): hash != first 비트 표식을 합침 */
                }
                if (!changed) {
                    fprintf(stderr, "Static animal row %d\n", row); /* 지정 스트림에 서식 문자열을 기록함 */
                    failures++; /* failures를 1 증가시킴 */
                }
            }
        UnloadImage(animal); /* CPU 이미지 메모리를 해제함 */
    }
    if (wall.data) {
        if (wall.width != 2048 || wall.height != 512) /* wall.width != 2048 || wall.height != 512 조건에 따라 분기함 */
            failures++;
        else
            for (row = 0; row < 4; row++) /* row = 0부터 row < 4 동안 반복함 */
                for (col = 0; col < 16; col++) {
                    int solid = 0, edges[4] = {0};
                    for (y = 0; y < 128; y++) /* y = 0부터 y < 128 동안 반복함 */
                        for (x = 0; x < 128; x++) {
                            Color p = ((Color *)wall.data)[(row * 128 + y) * wall.width + col * 128 + x];
                            if (!p.a) /* p의 a 값이 비어 있는지 확인함 */
                                continue;
                            solid++;
                            edges[0] += y == 0; /* edges[0]: y == 0 더함 */
                            edges[1] += x == 127;
                            edges[2] += y == 127;
                            edges[3] += x == 0; /* edges[3]: x == 0 더함 */
                        }
                    if (solid < 500)
                        failures++; /* failures를 1 증가시킴 */
                    for (x = 0; x < 4; x++)
                        if ((col & (1 << x)) && !edges[x]) {
                            fprintf(stderr, "Disconnected wall %d mask %d edge %d\n", row, col, x); /* 지정 스트림에 서식 문자열을 기록함 */
                            failures++; /* failures를 1 증가시킴 */
                        }
                }
        UnloadImage(wall); /* CPU 이미지 메모리를 해제함 */
    }
}
static void animation_assets(const char *in, const char *out) { /* 애니메이션 에셋목록 관련 처리를 수행함 */
    Image dst = GenImageColor(384, 1536, BLANK);
    int group, row, col;
    for (group = 0; group < 4; group++) { /* group = 0부터 group < 4 동안 반복함 */
        char name[64];
        Image src;
        (void)snprintf(name, sizeof(name), "animal_walk_%d.png", group); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        src = read_png(in, name);
        if (!src.data)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        for (row = 0; row < 4; row++) {
            Image frames[4];
            int maxw = 0, maxh = 0; /* maxw: 초기값으로 0, maxh = 0 이용 */
            for (col = 0; col < 4; col++) {
                frames[col] = slice(src, col, row, 4, 4);
                trim(&frames[col]); /* 공백제거 처리에 trim 함수를 이용함 */
                if (frames[col].width > maxw)
                    maxw = frames[col].width;
                if (frames[col].height > maxh) /* frames[col].height > maxh 조건에 따라 분기함 */
                    maxh = frames[col].height;
            }
            for (col = 0; col < 4; col++) { /* col = 0부터 col < 4 동안 반복함 */
                float scale = 92.0f / (maxw > maxh ? maxw : maxh);
                int w = (int)(frames[col].width * scale), h = (int)(frames[col].height * scale);
                ImageResizeNN(&frames[col], w ? w : 1, h ? h : 1); /* 최근접 표본으로 이미지 크기를 맞춤 */
                ImageDraw(&dst, frames[col],
                          (Rectangle){0, 0, (float)frames[col].width, (float)frames[col].height},
                          (Rectangle){col * 96.0f + (96 - w) / 2.0f, (group * 4 + row + 1) * 96.0f - h, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                                      (float)w, (float)h},
                          WHITE);
                UnloadImage(frames[col]); /* CPU 이미지 메모리를 해제함 */
            }
        }
        UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
    }
    write_png(out, "animal_walk.png", dst);
    UnloadImage(dst); /* CPU 이미지 메모리를 해제함 */
    {
        Image src = read_png(in, "wall_modules.png"), links = GenImageColor(2048, 512, BLANK);
        if (src.data) { /* src.data 조건에 따라 분기함 */
            for (row = 0; row < 4; row++) {
                Image post = slice(src, 0, row, 4, 4), horizontal = slice(src, 1, row, 4, 4),
                      vertical = slice(src, 2, row, 4, 4); /* 세로방향(vertical): slice 반환값 저장 */
                trim(&post);
                trim(&horizontal);
                trim(&vertical); /* 공백제거 처리에 trim 함수를 이용함 */
                ImageResizeNN(&post, 64, 64);
                ImageResizeNN(&horizontal, 128, 64);
                ImageResizeNN(&vertical, 64, 128); /* 최근접 표본으로 이미지 크기를 맞춤 */
                for (col = 0; col < 16; col++) {
                    Image tile = GenImageColor(128, 128, BLANK);
                    if (col & 1) /* col & 1 조건에 따라 분기함 */
                        ImageDraw(&tile, vertical, (Rectangle){0, 0, 64, 64}, (Rectangle){32, 0, 64, 64},
                                  WHITE);
                    if (col & 2) /* col & 2 조건에 따라 분기함 */
                        ImageDraw(&tile, horizontal, (Rectangle){64, 0, 64, 64}, (Rectangle){64, 32, 64, 64},
                                  WHITE);
                    if (col & 4) /* col & 4 조건에 따라 분기함 */
                        ImageDraw(&tile, vertical, (Rectangle){0, 64, 64, 64}, (Rectangle){32, 64, 64, 64},
                                  WHITE);
                    if (col & 8) /* col & 8 조건에 따라 분기함 */
                        ImageDraw(&tile, horizontal, (Rectangle){0, 0, 64, 64}, (Rectangle){0, 32, 64, 64},
                                  WHITE);
                    ImageDraw(&tile, post, (Rectangle){0, 0, 64, 64}, (Rectangle){32, 32, 64, 64}, WHITE); /* 원본 이미지 영역을 대상 이미지에 합성함 */
                    ImageDraw(&links, tile, (Rectangle){0, 0, 128, 128},
                              (Rectangle){col * 128.0f, row * 128.0f, 128, 128}, WHITE);
                    UnloadImage(tile); /* CPU 이미지 메모리를 해제함 */
                }
                UnloadImage(post);
                UnloadImage(horizontal); /* CPU 이미지 메모리를 해제함 */
                UnloadImage(vertical);
            }
            UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
        }
        write_png(out, "wall_links.png", links);
        UnloadImage(links); /* CPU 이미지 메모리를 해제함 */
    }
}
int art_stage_buildings(int argc, char **argv) { /* stage 건물목록 관련 처리를 수행함 */

    int check, i, row, rot;
    const char *in, *out;
    char name[128]; /* name[128] 저장 공간을 선언함 */

    check = argc == 3 && strcmp(argv[1], "--check") == 0;
    if (!check && argc != 3) {
        fprintf(stderr, "Usage: castle_expansion_art <source> <output> | --check <output>\n"); /* 지정 스트림에 서식 문자열을 기록함 */

        return 2;
    }
    in = argv[1]; /* in = argv[1] 셰이더 입력·출력 인터페이스를 선언함 */
    out = argv[2];
    SetTraceLogLevel(LOG_WARNING);
    (void)game_make_dirs(out); /* 저장·출력 경로에 필요한 폴더를 생성함 */
    if (!check)
        for (i = 0; i < 17; i++) {
            Image src; /* 이미지(src) 저장 공간을 선언함 */
            int rows = i == 16 ? 1 : 4;
            (void)snprintf(name, sizeof(name), i == 16 ? "keep_turns.png" : "buildings_%02d.png", i);
            src = read_png(in, name); /* 이미지(src): read_png 반환값 저장 */
            if (!src.data)
                continue;
            for (row = 0; row < rows; row++) /* row = 0부터 row < rows 동안 반복함 */
                for (rot = 0; rot < 4; rot++) {
                    CoreExpansionBuildingInfo info;
                    Image frame = building_slice(src, rot, row, rows); /* 이미지(frame): 초기값으로 building_slice 반환값 이용 */
                    trim(&frame);
                    fit(&frame, 256, 384);
                    (void)core_expansion_building_info(IDS[i][row], &info); /* 건물 종류의 표시 수치를 조회함 */
                    (void)snprintf(name, sizeof(name), "%s_%d.png", info.key, rot);
                    write_png(out, name, frame);
                    UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
                }
            UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
        }
    if (!check) {
        atlas(in, out, "status_icons.png", 6, 4, 64, 1); /* 아틀라스 처리에 atlas 함수를 이용함 */
        atlas(in, out, "resource_icons.png", 4, 4, 64, 1);
        atlas(in, out, "animals.png", 4, 4, 96, 1);
        atlas(in, out, "biomes.png", 4, 8, 64, 0); /* 아틀라스 처리에 atlas 함수를 이용함 */
        resource_files(in, out);
        animation_assets(in, out); /* 애니메이션 에셋목록 처리에 animation_assets 함수를 이용함 */
    }
    for (i = 0; i < 65; i++)
        for (rot = 0; rot < 4; rot++) { /* rot = 0부터 rot < 4 동안 반복함 */
            CoreExpansionBuildingInfo info;
            (void)core_expansion_building_info(i, &info);
            (void)snprintf(name, sizeof(name), "%s_%d.png", info.key, rot); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            check_png(out, name, 1);
        }
    check_png(out, "status_icons.png", 1); /* png 처리를 검사함 (check_png) */
    check_png(out, "resource_icons.png", 1);
    check_png(out, "animals.png", 1);
    check_png(out, "biomes.png", 0); /* png 처리를 검사함 (check_png) */
    check_png(out, "animal_walk.png", 1);
    check_png(out, "wall_links.png", 1);
    check_animation_assets(out); /* 애니메이션 에셋목록 처리를 검사함 (check_animation_assets) */

    fprintf(stdout,
            "Expansion art: 260 building views, 6 atlases, 64 animal poses, 64 wall masks, %d errors\n",
            failures); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    return failures ? 1 : 0;
}
