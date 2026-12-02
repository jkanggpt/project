#include "pipeline.h"
/* nature — 현재 아트 파이프라인 단계 */
#include "raylib.h"
#include "storage.h"
#include <stdint.h> /* stdint.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
static int errors;
static Image read_image(const char *dir, const char *name) { /* 이미지 처리를 읽음 */
    char path[GAME_PATH_BYTES];
    int n = 0;
    Image im = {0}; /* 이미지(im): 모든 필드를 0으로 초기화함 */
    unsigned char *data;
    if (!game_join_path(path, sizeof(path), dir, name))
        return im; /* 이미지(im) 반환 */
    data = game_read_bytes(path, &n);
    if (data) {
        im = LoadImageFromMemory(".png", data, n); /* 이미지(im): 디코딩한 이미지 저장 */
        free(data);
    }
    if (im.data) /* im.data 조건에 따라 분기함 */
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    else
        errors++; /* 오류수(errors)를 1 증가시킴 */
    return im;
}
static void write_image(const char *dir, const char *name, Image im) { /* 이미지 처리를 기록함 */
    char path[GAME_PATH_BYTES];
    int n = 0;
    unsigned char *data = ExportImageToMemory(im, ".png", &n); /* 데이터(data): 초기값으로 ExportImageToMemory 반환값 이용 */
    if (!data || !game_join_path(path, sizeof(path), dir, name) || !game_write_bytes(path, data, (size_t)n))
        errors++;
    if (data) /* data 조건에 따라 분기함 */
        MemFree(data);
}
static Image cell(Image src, int x, int y, int cols, int rows) { /* 칸 관련 처리를 수행함 */
    int left = x * src.width / cols, top = y * src.height / rows;
    return ImageFromImage(src,
                          (Rectangle){(float)left, (float)top, (float)((x + 1) * src.width / cols - left), /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                                      (float)((y + 1) * src.height / rows - top)});
}
/* 생성 원화의 행 간격이 조금 달라도 투명한 골에서 잘라 이웃 종이 섞이지 않게 합니다. */
static int row_cut(Image src, int row, int rows) { /* 행 절단 관련 처리를 수행함 */
    if (!row)
        return 0; /* 0 반환 */
    if (row == rows)
        return src.height;
    int nominal = row * src.height / rows, radius = src.height / rows / 2, best = nominal, /* 기준길이(nominal): 초기값으로 row * src.height / rows, radius = src.height / rows / 2, best = nominal 이용 */
        minimum = INT32_MAX;
    const Color *p = (const Color *)src.data;
    for (int y = nominal - radius; y <= nominal + radius; y++) { /* int y = nominal - radius부터 y <= nominal + radius 동안 반복함 */
        int count = 0;
        for (int x = 0; x < src.width; x++)
            count += p[y * src.width + x].a >= 96; /* 개수(count): p[y * src.width + x].a >= 96 더함 */
        if (count < minimum || (count == minimum && abs(y - nominal) < abs(best - nominal))) {
            minimum = count;
            best = y; /* 최선값(best): 세로좌표(y) 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
static int column_cut(Image src, int column, int top, int bottom) { /* 열 절단 관련 처리를 수행함 */
    if (!column) /* 열(column) 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    if (column == 4)
        return src.width; /* src의 너비(width) 반환 */
    int nominal = column * src.width / 4, radius = src.width / 16, best = nominal, minimum = INT32_MAX;
    const Color *p = (const Color *)src.data;
    for (int x = nominal - radius; x <= nominal + radius; x++) { /* int x = nominal - radius부터 x <= nominal + radius 동안 반복함 */
        int count = 0;
        for (int y = top; y < bottom; y++)
            count += p[y * src.width + x].a >= 96; /* 개수(count): p[y * src.width + x].a >= 96 더함 */
        if (count < minimum || (count == minimum && abs(x - nominal) < abs(best - nominal))) {
            minimum = count;
            best = x; /* 최선값(best): 가로좌표(x) 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
static void draw_frame(Image *atlas, Image src, int col, int row, int size, int alpha) { /* 프레임 처리를 그림 */
    int width, height; /* 너비(width)·높이(height) 저장 공간을 선언함 */
    float scale;
    if (!src.data) {
        errors++; /* 오류수(errors)를 1 증가시킴 */
        return;
    }
    if (alpha) { /* alpha 조건에 따라 분기함 */
        Color *p = (Color *)src.data;
        int clear = 0;
        for (int i = 0; i < src.width * src.height; i++) { /* int i = 0부터 i < src.width * src.height 동안 반복함 */
            if (p[i].a < 96) {
                p[i] = BLANK;
                clear++; /* 초기화(clear)를 1 증가시킴 */
            } else
                p[i].a = 255; /* p[i].a: 255 저장 */
        }
        if (!clear)
            errors++; /* 오류수(errors)를 1 증가시킴 */
        ImageAlphaCrop(&src, 0.1f);
    }
    scale = (float)(size - 4) / src.width; /* 배율(scale): (float)(size - 4) / src.width 저장 */
    if ((float)(size - 4) / src.height < scale)
        scale = (float)(size - 4) / src.height;
    width = alpha ? (int)(src.width * scale) : size; /* 너비(width): alpha ? (int)(src.width * scale) : size 저장 */
    height = alpha ? (int)(src.height * scale) : size;
    ImageResizeNN(&src, width > 0 ? width : 1, height > 0 ? height : 1);
    ImageDraw(atlas, src, (Rectangle){0, 0, (float)src.width, (float)src.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
              (Rectangle){col * (float)size + (size - src.width) / 2.0f, (row + 1) * (float)size - src.height,
                          (float)src.width, (float)src.height},
              WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
    UnloadImage(src);
}
static void animation_row(Image *dst, Image src, int source_row, int rows, int target_row) { /* 애니메이션 행 관련 처리를 수행함 */
    Image frames[4];
    int maxw = 1, maxh = 1;
    int top = row_cut(src, source_row, rows), bottom = row_cut(src, source_row + 1, rows); /* 상단(top): 초기값으로 row_cut 반환값 이용 */
    for (int c = 0; c < 4; c++) {
        int left = column_cut(src, c, top, bottom), right = column_cut(src, c + 1, top, bottom);
        frames[c] = ImageFromImage( /* frames[c]: ImageFromImage( 저장 */
            src, (Rectangle){(float)left, (float)top, (float)(right - left), (float)(bottom - top)});
        Color *p = (Color *)frames[c].data;
        for (int i = 0; i < frames[c].width * frames[c].height; i++) /* int i = 0부터 i < frames[c].width * frames[c].height 동안 반복함 */
            if (p[i].a < 96)
                p[i] = BLANK;
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                p[i].a = 255;
        ImageAlphaCrop(&frames[c], .1f);
        if (frames[c].width > maxw) /* frames[c].width > maxw 조건에 따라 분기함 */
            maxw = frames[c].width;
        if (frames[c].height > maxh)
            maxh = frames[c].height; /* maxh: frames[c].height 저장 */
    }
    float scale = 92.0f / (maxw > maxh ? maxw : maxh);
    for (int c = 0; c < 4; c++) { /* int c = 0부터 c < 4 동안 반복함 */
        int w = (int)(frames[c].width * scale + .5f), h = (int)(frames[c].height * scale + .5f);
        ImageResizeNN(&frames[c], w > 0 ? w : 1, h > 0 ? h : 1);
        ImageDraw(dst, frames[c], (Rectangle){0, 0, (float)w, (float)h}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                  (Rectangle){c * 96.0f + (96 - w) / 2.0f, (target_row + 1) * 96.0f - h, (float)w, (float)h},
                  WHITE);
        UnloadImage(frames[c]); /* CPU 이미지 메모리를 해제함 */
    }
}
static void characters(const char *in, const char *out) { /* characters 함수의 처리 범위를 정의함 */
    const int newkind[9] = {5, 16, 17, 18, 19, 20, 21, 22, 23}, swim[5] = {3, 6, 13, 18, 21},
              attack[9] = {11, 12, 13, 14, 15, 16, 17, 19, 20};
    Image old = read_image(out, "animal_walk.png"), walk = GenImageColor(384, 2304, BLANK); /* 이미지(old): 초기값으로 read_image 반환값 이용 */
    Image raw = read_image(in, "new_walk.png"), water = read_image(in, "swim.png"),
          fight = read_image(in, "attack.png");
    Image swims = GenImageColor(384, 2304, BLANK), attacks = GenImageColor(384, 2304, BLANK), /* 이미지(swims): 초기값으로 지정 크기·바탕색의 이미지 이용 */
          icons = GenImageColor(384, 576, BLANK);
    if (old.data)
        ImageDraw(&walk, old, (Rectangle){0, 0, 384, 1536}, (Rectangle){0, 0, 384, 1536}, WHITE); /* 원본 이미지 영역을 대상 이미지에 합성함 */
    /* 알파카 칸을 낙타로 교체하고 새 8종을 추가합니다. 기존 15종의 동작은 보존합니다. */
    for (int r = 0; r < 9; r++) {
        for (int y = newkind[r] * 96; y < (newkind[r] + 1) * 96; y++)
            for (int x = 0; x < 384; x++) /* int x = 0부터 x < 384 동안 반복함 */
                ((Color *)walk.data)[y * 384 + x] = BLANK;
        if (raw.data)
            animation_row(&walk, raw, r, 9, newkind[r]); /* 애니메이션 행 처리에 animation_row 함수를 이용함 */
    }
    for (int r = 0; r < 5; r++)
        if (water.data) /* water.data 조건에 따라 분기함 */
            animation_row(&swims, water, r, 5, swim[r]);
    for (int r = 0; r < 9; r++)
        if (fight.data) /* fight.data 조건에 따라 분기함 */
            animation_row(&attacks, fight, r, 9, attack[r]);
    for (int k = 0; k < 24; k++) {
        Image frame = ImageFromImage(walk, (Rectangle){96, k * 96.0f, 96, 96}); /* 이미지(frame): 초기값으로 ImageFromImage 반환값 이용 */
        ImageDraw(&icons, frame, (Rectangle){0, 0, 96, 96},
                  (Rectangle){(k % 4) * 96.0f, (k / 4) * 96.0f, 96, 96}, WHITE);
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
    }
    write_image(out, "animal_walk.png", walk);
    write_image(out, "animal_swim.png", swims); /* 이미지 처리를 기록함 (write_image) */
    write_image(out, "animal_attack.png", attacks);
    write_image(out, "animals.png", icons);
    UnloadImage(old); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(raw);
    UnloadImage(water);
    UnloadImage(fight); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(walk);
    UnloadImage(swims);
    UnloadImage(attacks); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(icons);
}
static void scenery(const char *in, const char *out) { /* scenery 함수의 처리 범위를 정의함 */
    Image trees = read_image(in, "trees.png"), treeatlas = GenImageColor(640, 512, BLANK),
          manor = read_image(in, "manors.png");
    char name[80]; /* name[80] 저장 공간을 선언함 */
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 5; c++)
            if (trees.data) /* trees.data 조건에 따라 분기함 */
                draw_frame(&treeatlas, cell(trees, c, r, 5, 4), c, r, 128, 1);
    write_image(out, "trees.png", treeatlas);
    UnloadImage(trees); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(treeatlas);
    for (int r = 0; r < 2; r++)
        for (int c = 0; c < 3; c++) /* int c = 0부터 c < 3 동안 반복함 */
            if (manor.data) {
                Image frame = GenImageColor(256, 256, BLANK);
                draw_frame(&frame, cell(manor, c, r, 3, 2), 0, 0, 256, 1); /* 프레임 처리를 그림 (draw_frame) */
                snprintf(name, sizeof(name), "manor_%d.png", r * 3 + c);
                write_image(out, name, frame);
                UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
            }
    UnloadImage(manor); /* CPU 이미지 메모리를 해제함 */
}
static void ground(const char *in, const char *out) { /* 지상 관련 처리를 수행함 */
    Image src = read_image(in, "biomes.png"), atlas = GenImageColor(256, 768, BLANK); /* 이미지(src): 초기값으로 read_image 반환값 이용 */
    Image transitions = GenImageColor(1024, 768, BLANK);
    Image roads = read_image(in, "roads.png"), roadatlas = GenImageColor(192, 64, BLANK);
    if (src.data) /* src.data 조건에 따라 분기함 */
        for (int r = 0; r < 12; r++) {
            Image tile = cell(src, r % 3, r / 3, 3, 4);
            ImageResizeNN(&tile, 64, 64); /* 최근접 표본으로 이미지 크기를 맞춤 */
            for (int c = 0; c < 4; c++) {
                Image variant = ImageCopy(tile);
                if (c & 1) /* c & 1 조건에 따라 분기함 */
                    ImageFlipHorizontal(&variant);
                if (c & 2)
                    ImageFlipVertical(&variant); /* ImageFlipVertical 함수를 호출함 */
                ImageDraw(&atlas, variant, (Rectangle){0, 0, 64, 64},
                          (Rectangle){c * 64.0f, r * 64.0f, 64, 64}, WHITE);
                UnloadImage(variant); /* CPU 이미지 메모리를 해제함 */
            }
            for (int mask = 0; mask < 16; mask++)
                for (int y = 0; y < 64; y++) /* int y = 0부터 y < 64 동안 반복함 */
                    for (int x = 0; x < 64; x++) {
                        int edge = 64;
                        if ((mask & 1) && y < edge) /* (mask & 1) && y < edge 조건에 따라 분기함 */
                            edge = y;
                        if ((mask & 2) && 63 - x < edge)
                            edge = 63 - x; /* edge: 63 - x 저장 */
                        if ((mask & 4) && 63 - y < edge)
                            edge = 63 - y;
                        if ((mask & 8) && x < edge) /* (mask & 8) && x < edge 조건에 따라 분기함 */
                            edge = x;
                        Color p = ((Color *)tile.data)[y * 64 + x];
                        p.a = (unsigned char)(edge < 12 ? (12 - edge) * 170 / 12 : 0); /* p의 a: (unsigned char)(edge < 12 ? (12 - edge) * 170 / 12 : 0) 저장 */
                        ((Color *)transitions.data)[(r * 64 + y) * 1024 + mask * 64 + x] = p;
                    }
            UnloadImage(tile); /* CPU 이미지 메모리를 해제함 */
        }
    if (roads.data)
        for (int c = 0; c < 3; c++) /* int c = 0부터 c < 3 동안 반복함 */
            draw_frame(&roadatlas, cell(roads, c, 0, 3, 1), c, 0, 64, 0);
    write_image(out, "biomes.png", atlas);
    write_image(out, "biome_edges.png", transitions); /* 이미지 처리를 기록함 (write_image) */

    write_image(out, "road_tiles.png", roadatlas);
    UnloadImage(src);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(transitions);
    UnloadImage(roads);
    UnloadImage(roadatlas); /* CPU 이미지 메모리를 해제함 */
}
static void check_atlas(const char *dir, const char *name, int cols, int rows, int size, unsigned mask, /* 아틀라스 처리를 검사함 */
                        int opaque, int animation) { /* check_atlas 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Image im = read_image(dir, name);
    if (!im.data)
        return; /* 현재 함수 처리를 끝냄 */
    if (im.width != cols * size || im.height != rows * size) {
        errors++;
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    for (int r = 0; r < rows; r++) /* int r = 0부터 r < rows 동안 반복함 */
        if (mask & (1u << r)) {
            unsigned first = 0;
            int changed = 0; /* 변경여부(changed): 초기값으로 0 이용 */
            for (int c = 0; c < cols; c++) {
                int solid = 0, clear = 0;
                unsigned hash = 2166136261u; /* 해시(hash): 초기값으로 2166136261u 이용 */
                for (int y = 0; y < size; y++)
                    for (int x = 0; x < size; x++) {
                        Color p = ((Color *)im.data)[(r * size + y) * im.width + c * size + x]; /* 색상(p): 초기값으로 ((Color *)im.data)[(r * size + y) * im.width + c * size + x] 이용 */
                        solid += p.a != 0;
                        clear += p.a != 255;
                        hash = (hash ^ (unsigned)ColorToInt(p)) * 16777619u; /* 해시(hash): (hash ^ (unsigned)ColorToInt(p)) * 16777619u 저장 */
                    }
                if (solid < 20 || (opaque && clear) || (!opaque && !clear))
                    errors++; /* 오류수(errors)를 1 증가시킴 */
                if (!c)
                    first = hash;
                else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                    changed |= first != hash;
            }
            if (animation && !changed) /* animation && !changed 조건에 따라 분기함 */
                errors++;
        }
    UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
}
static void check_all(const char *dir) { /* all 처리를 검사함 */
    char name[80]; /* name[80] 저장 공간을 선언함 */
    check_atlas(dir, "trees.png", 5, 4, 128, 15, 0, 0);
    check_atlas(dir, "animal_walk.png", 4, 24, 96, 0xffffff, 0, 1);
    check_atlas(dir, "animal_swim.png", 4, 24, 96, /* 아틀라스 처리를 검사함 (check_atlas) */
                (1u << 3) | (1u << 6) | (1u << 13) | (1u << 18) | (1u << 21), 0, 1);
    check_atlas(dir, "animal_attack.png", 4, 24, 96,
                (1u << 11) | (1u << 12) | (1u << 13) | (1u << 14) | (1u << 15) | (1u << 16) | (1u << 17) | /* check_atlas 호출의 후속 인자를 지정함: (1u << 11) | (1u << 12) | (1u << 13) | (1u << 14) | (1u << 15) | (1u … */
                    (1u << 19) | (1u << 20),
                0, 1);
    check_atlas(dir, "biomes.png", 4, 12, 64, 4095, 1, 0); /* 아틀라스 처리를 검사함 (check_atlas) */
    check_atlas(dir, "road_tiles.png", 3, 1, 64, 1, 1, 0);
    for (int r = 0; r < 6; r++) {
        snprintf(name, sizeof(name), "manor_%d.png", r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        Image im = read_image(dir, name);
        if (!im.data || im.width < 64 || im.height < 64 || im.width > 384 || im.height > 384)
            errors++; /* 오류수(errors)를 1 증가시킴 */
        if (im.data) {
            Rectangle bounds = GetImageAlphaBorder(im, .1f);
            if (bounds.width < 32 || bounds.height < 32) /* bounds.width < 32 || bounds.height < 32 조건에 따라 분기함 */
                errors++;
        }
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
}
int art_stage_nature(int argc, char **argv) { /* stage 자연 관련 처리를 수행함 */

    if (argc != 3) {

        return 2; /* 2 반환 */
    }
    SetTraceLogLevel(LOG_WARNING);
    if (!strcmp(argv[1], "--shore")) /* !strcmp(argv[1], "--shore") 조건에 따라 분기함 */
        errors += art_curved_shore(art_input("nature"),argv[2]);
    else if (!strcmp(argv[1], "--check"))
        check_all(argv[2]); /* all 처리를 검사함 (check_all) */
    else {
        characters(argv[1], argv[2]);
        scenery(argv[1], argv[2]); /* scenery 함수를 호출함 */
        ground(argv[1], argv[2]);
        check_all(argv[2]); /* all 처리를 검사함 (check_all) */
    }

    printf("Art: %d errors\n", errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
