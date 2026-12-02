#include "image_ops.h"
#include "pipeline.h"
/* image_ops — 투명 경계·셀 분리·최근접 확대의 공용 구현 */
#include "raylib.h"
#include "storage.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
int art_errors;
static const void *cached_pixels; /* 캐시된 화소목록(cached_pixels) 저장 공간을 선언함 */
static int cached_rows, cached_cuts[65];
static int *row_scores, *row_parent;
static int64_t *row_cost; /* 행 비용(row_cost) 저장 공간을 선언함 */
static const void *column_pixels;
static int column_top, column_bottom, column_count, column_cuts[65];
static void optimal_cuts(const int *scores, int extent, int count, int *cuts) { /* 최적 절단위치 관련 처리를 수행함 */
    size_t slots = (size_t)(count + 1) * (extent + 1);
    int64_t *cost = malloc(slots * sizeof(*cost));
    int *parent = calloc(slots, sizeof(*parent)); /* 이전경로(parent): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    if (!cost || !parent) {
        art_errors++;
        free(cost); /* 비용(cost)의 동적 메모리를 해제함 */
        free(parent);
        for (int i = 0; i <= count; i++)
            cuts[i] = i * extent / count; /* cuts[i]: i * extent / count 저장 */
        return;
    }
    for (size_t i = 0; i < slots; i++) /* size_t i = 0부터 i < slots 동안 반복함 */
        cost[i] = INT64_MAX / 4;
    cost[0] = 0;
    int nominal = extent / count, low = nominal / 2, high = nominal * 17 / 10; /* 기준길이(nominal): 초기값으로 extent / count, low = nominal / 2, high = nominal * 17 / 10 이용 */
    for (int row = 1; row <= count; row++)
        for (int y = row * low; y <= extent && y <= row * high; y++) {
            if (row == count && y != extent) /* row == count && y != extent 조건에 따라 분기함 */
                continue;
            for (int length = low; length <= high && length <= y; length++) {
                int previous = y - length; /* 이전값(previous): 초기값으로 y - length 이용 */
                int64_t value = cost[(size_t)(row - 1) * (extent + 1) + previous] +
                                (int64_t)(length - nominal) * (length - nominal) / 8;
                if (row < count) /* row < count 조건에 따라 분기함 */
                    value += (int64_t)scores[y] * 1000;
                size_t index = (size_t)row * (extent + 1) + y;
                if (value < cost[index]) { /* value < cost[index] 조건에 따라 분기함 */
                    cost[index] = value;
                    parent[index] = previous; /* parent[index]: 이전값(previous) 저장 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    int y = extent;
    cuts[count] = y;
    for (int row = count; row > 0; row--) { /* int row = count부터 row > 0 동안 반복함 */
        y = parent[(size_t)row * (extent + 1) + y];
        cuts[row - 1] = y; /* cuts[row - 1]: 세로좌표(y) 저장 */
    }
    free(cost);
    free(parent); /* 이전경로(parent)의 동적 메모리를 해제함 */
}
Image art_read_png(const char *dir, const char *name) { /* art_read_png: PNG 원본을 RGBA 이미지로 읽음 */
    cached_pixels = NULL; /* 캐시된 화소목록(cached_pixels): 널 포인터 저장 */
    column_pixels = NULL;
    char path[GAME_PATH_BYTES];
    int count = 0; /* 개수(count): 초기값으로 0 이용 */
    Image im = {0};
    if (!game_join_path(path, sizeof(path), dir, name)) {
        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
        return im;
    }
    unsigned char *p = game_read_bytes(path, &count); /* p: 초기값으로 game_read_bytes 반환값 이용 */
    if (p) {
        im = LoadImageFromMemory(".png", p, count);
        free(p); /* p의 동적 메모리를 해제함 */
    }
    if (!im.data)
        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
    else
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return im; /* 이미지(im) 반환 */
}
void art_save_png(const char *dir, const char *name, Image im) { /* art_save_png: 이미지를 PNG로 저장함 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int count = 0;
    unsigned char *p = ExportImageToMemory(im, ".png", &count);
    if (!p || !game_join_path(path, sizeof(path), dir, name) || !game_write_bytes(path, p, (size_t)count)) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        art_errors++;
    MemFree(p); /* raylib에서 할당한 메모리를 해제함 */
}
void art_clean(Image *im) { /* art_clean: 알파 경계를 정리해 배경 잔상을 제거함 */
    Color *p = im->data; /* 색상(p): 초기값으로 im의 데이터(data) 이용 */
    for (int i = 0; i < im->width * im->height; i++)
        if (p[i].a < 96)
            p[i] = BLANK; /* p[i]: BLANK 저장 */
        else
            p[i].a = 255; /* p[i].a: 255 저장 */
}
int art_seam(Image im, int n, int count, int vertical, int start, int end) { /* art_seam: 인접 셀의 투명 경계에서 절단 위치를 구함 */
    int extent = vertical ? im.width : im.height; /* 범위(extent): 초기값으로 vertical ? im.width : im.height 이용 */
    if (!n)
        return 0;
    if (n == count) /* n == count 조건에 따라 분기함 */
        return extent;
    if (vertical && count <= 64) {
        if (column_pixels != im.data || column_top != start || column_bottom != end || /* column_pixels != im.data || column_top != start || column_bottom != end || 조건에 따라 분기함 */
            column_count != count) {
            int *scores = calloc((size_t)im.width + 1, sizeof(int));
            if (!scores) { /* 경계점수(scores) 중 0 또는 널인 값이 있는지 확인함 */
                art_errors++;
                return n * extent / count; /* n * extent / count 반환 */
            }
            const Color *pixels = im.data;
            for (int x = 0; x < im.width; x++) /* int x = 0부터 x < im.width 동안 반복함 */
                for (int y = start; y < end; y++)
                    scores[x] += pixels[y * im.width + x].a >= 96;
            optimal_cuts(scores, im.width, count, column_cuts); /* 최적 절단위치 처리에 optimal_cuts 함수를 이용함 */
            free(scores);
            column_pixels = im.data;
            column_top = start; /* 열 상단(column_top): 시작점(start) 저장 */
            column_bottom = end;
            column_count = count; /* 열 개수(column_count): 개수(count) 저장 */
        }
        return column_cuts[n]; /* column_cuts[n] 반환 */
    }
    if (!vertical && count <= 64) {
        if (cached_pixels != im.data || cached_rows != count) { /* cached_pixels != im.data || cached_rows != count 조건에 따라 분기함 */
            size_t slots = (size_t)(count + 1) * (im.height + 1);
            free(row_scores);
            free(row_parent); /* 행 이전경로(row_parent)의 동적 메모리를 해제함 */
            free(row_cost);
            row_scores = calloc((size_t)im.height + 1, sizeof(int));
            row_parent = malloc(slots * sizeof(int)); /* 행 이전경로(row_parent): 할당한 메모리 포인터 저장 */
            row_cost = malloc(slots * sizeof(int64_t));
            if (!row_scores || !row_parent || !row_cost) {
                art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
                return n * extent / count;
            }
            const Color *pixels = im.data; /* 색상(pixels): 초기값으로 im의 데이터(data) 이용 */
            for (int y = 0; y < im.height; y++)
                for (int x = 0; x < im.width; x++)
                    row_scores[y] += pixels[y * im.width + x].a >= 96; /* row_scores[y]: pixels[y * im.width + x].a >= 96 더함 */
            for (size_t i = 0; i < slots; i++)
                row_cost[i] = INT64_MAX / 4;
            row_cost[0] = 0; /* row_cost[0]: 0 저장 */
            int nominal = im.height / count, low = nominal / 2, high = nominal * 17 / 10;
            for (int row = 1; row <= count; row++)
                for (int y = row * low; y <= im.height && y <= row * high; y++) { /* int y = row * low부터 y <= im.height && y <= row * high 동안 반복함 */
                    if (row == count && y != im.height)
                        continue;
                    for (int length = low; length <= high && length <= y; length++) { /* int length = low부터 length <= high && length <= y 동안 반복함 */
                        int previous = y - length;
                        int64_t value = row_cost[(size_t)(row - 1) * (im.height + 1) + previous];
                        value += (int64_t)(length - nominal) * (length - nominal) / 8; /* 값(value): (int64_t)(length - nominal) * (length - nominal) / 8 더함 */
                        if (row < count)
                            value += (int64_t)row_scores[y] * 1000;
                        size_t index = (size_t)row * (im.height + 1) + y; /* 인덱스(index): 초기값으로 (size_t)row * (im.height + 1) + y 이용 */
                        if (value < row_cost[index]) {
                            row_cost[index] = value;
                            row_parent[index] = previous; /* row_parent[index]: 이전값(previous) 저장 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
            int y = im.height;
            cached_cuts[count] = y;
            for (int row = count; row > 0; row--) { /* int row = count부터 row > 0 동안 반복함 */
                y = row_parent[(size_t)row * (im.height + 1) + y];
                cached_cuts[row - 1] = y; /* cached_cuts[row - 1]: 세로좌표(y) 저장 */
            }
            cached_pixels = im.data;
            cached_rows = count; /* 캐시된 행수(cached_rows): 개수(count) 저장 */
        }
        return cached_cuts[n]; /* cached_cuts[n] 반환 */
    }
    int nominal = n * extent / count, best = nominal, score = INT32_MAX, radius = extent / count / 3;
    Color *p = im.data; /* 색상(p): 초기값으로 im의 데이터(data) 이용 */
    for (int x = nominal - radius; x <= nominal + radius; x++) {
        int found = 0;
        for (int y = start; y < end; y++) /* int y = start부터 y < end 동안 반복함 */
            found += p[vertical ? y * im.width + x : x * im.width + y].a >= 96;
        if (found < score || (found == score && abs(x - nominal) < abs(best - nominal))) {
            best = x; /* 최선값(best): 가로좌표(x) 저장 */
            score = found; /* 점수(score): 발견여부(found) 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
Image art_cut(Image im, int col, int row, int cols, int rows) { /* art_cut: 원본 시트에서 해당 행·열의 셀을 분리함 */
    int top = art_seam(im, row, rows, 0, 0, im.width), bottom = art_seam(im, row + 1, rows, 0, 0, im.width); /* 상단(top): 초기값으로 art_seam 반환값 이용 */
    int left = art_seam(im, col, cols, 1, top, bottom), right = art_seam(im, col + 1, cols, 1, top, bottom);
    Image result = ImageFromImage(
        im, (Rectangle){(float)left, (float)top, (float)(right - left), (float)(bottom - top)}); /* Image result의 초기값·계산식을 이어 구성함 */
    art_clean(&result);
    ImageAlphaCrop(&result, .1f);
    return result; /* 이미지(result) 반환 */
}
void art_paste(Image *atlas, Image frame, int col, int row, int size, float scale) { /* art_paste 함수의 처리 범위를 정의함 */
    int w = (int)(frame.width * scale + .5f), h = (int)(frame.height * scale + .5f); /* 너비(w): 초기값으로 (int)(frame.width * scale + .5f), h = (int)(frame.height * scale + .5f) 이용 */
    if (w < 1 || h < 1) {
        art_errors++;
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    ImageResizeNN(&frame, w, h); /* 최근접 표본으로 이미지 크기를 맞춤 */
    ImageDraw(
        atlas, frame, (Rectangle){0, 0, (float)w, (float)h},
        (Rectangle){col * (float)size + (size - w) / 2.0f, (row + 1) * (float)size - h, (float)w, (float)h}, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        WHITE);
    UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
}
void art_sequence(Image *atlas, Image src, int source_row, int rows, int target_row, int target_col, int cols, /* art_sequence 함수의 처리 범위를 정의함 */
                  int offset) { /* art_sequence 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Image frames[4];
    int max = 1;
    for (int f = 0; f < 4; f++) { /* int f = 0부터 f < 4 동안 반복함 */
        frames[f] = art_cut(src, f + offset, source_row, cols, rows);
        if (frames[f].width > max)
            max = frames[f].width; /* 최댓값(max): frames[f].width 저장 */
        if (frames[f].height > max)
            max = frames[f].height; /* 최댓값(max): frames[f].height 저장 */
    }
    for (int f = 0; f < 4; f++)
        art_paste(atlas, frames[f], target_col + f, target_row, 96, 92.0f / max); /* art_paste 함수를 호출함 */
}

void art_image_reset(void) { /* 이미지 처리를 초기화함 */
    free(row_scores); /* 행 경계점수(row_scores)의 동적 메모리를 해제함 */
    free(row_parent);
    free(row_cost);
    row_scores = NULL; /* 행 경계점수(row_scores): 널 포인터 저장 */
    row_parent = NULL;
    row_cost = NULL;
    cached_pixels = NULL; /* 캐시된 화소목록(cached_pixels): 널 포인터 저장 */
    column_pixels = NULL;
    cached_rows = 0;
    column_count = 0; /* 열 개수(column_count): 0 저장 */
}
