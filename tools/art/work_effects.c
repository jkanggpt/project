/* 새로 그린 작업 원화22종을 같은 동작 축척의4프레임 아틀라스로 발행합니다. */
#include "image_ops.h"
#include "pipeline.h"
#include <limits.h> /* limits.h의 선언을 이용함 */

/* 생성 원화의 행 높이가 조금 달라도 이웃 작업의 작은 파편을 섞지 않도록 긴 투명 골에서 자릅니다. */
static int work_boundary(Image source, int cut, int rows) { /* 작업 boundary 관련 처리를 수행함 */
    if (!cut)
        return 0; /* 0 반환 */
    if (cut == rows)
        return source.height;
    int center = cut * source.height / rows, radius = source.height / rows / 2; /* 중심(center): 초기값으로 cut * source.height / rows, radius = source.height / rows / 2 이용 */
    int start = center - radius, end = center + radius, run = -1, best = center, longest = 0;
    const Color *pixels = source.data;
    for (int y = start; y <= end; y++) { /* int y = start부터 y <= end 동안 반복함 */
        int occupied = 0;
        for (int x = 0; x < source.width && !occupied; x++)
            occupied = pixels[y * source.width + x].a >= 16; /* occupied: pixels[y * source.width + x].a >= 16 저장 */
        if (!occupied && run < 0)
            run = y;
        if ((occupied || y == end) && run >= 0) { /* (occupied || y == end) && run >= 0 조건에 따라 분기함 */
            int length = y - run, middle = (run + y) / 2;
            if (length > longest || (length == longest && abs(middle - center) < abs(best - center))) {
                longest = length; /* longest: 길이(length) 저장 */
                best = middle;
            }
            run = -1; /* run: -1 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}

int art_work_effects(const char *in, const char *out) { /* 작업 효과목록 관련 처리를 수행함 */
    static const char *const names[4] = {"fields_forestry.png", "resources_processing.png", /* static const char *const names[4]: 배열·구조체 초기 항목을 지정함 */
                                         "crafts_services.png", "logistics_culture.png"};
    static const int kinds[4][6] = {
        {1, 2, 3, 4, 5, 6}, {7, 8, 10, 11, 12, 13}, {14, 15, 16, 17, 18, 19}, {20, 21, 22, 23, 0, 0}}; /* 이름목록(names)의 순서에 맞춰 {1, 2, 3, 4, 5, 6}, {7, 8, 10, 11, 12, 13}, {14, 15, 16, 17, 18, 19}, {20, 21, 22, 2… 초기 데이터를 배치함 */
    Image atlas = GenImageColor(256, 1472, BLANK);
    for (int sheet = 0; sheet < 4; sheet++) {
        Image source = art_read_png(in, names[sheet]); /* 이미지(source): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
        if (!source.data)
            continue;
        int rows = sheet == 3 ? 4 : 6; /* 행수(rows): 초기값으로 sheet == 3 ? 4 : 6 이용 */
        for (int row = 0; row < rows; row++) {
            Image frames[4];
            int left = INT_MAX, top = INT_MAX, right = 0, bottom = 0; /* 왼쪽(left): 초기값으로 INT_MAX, top = INT_MAX, right = 0, bottom = 0 이용 */
            for (int f = 0; f < 4; f++) {
                int x0 = f * source.width / 4, x1 = (f + 1) * source.width / 4,
                    y0 = work_boundary(source, row, rows), y1 = work_boundary(source, row + 1, rows); /* y0: work_boundary 반환값 저장 */
                frames[f] = ImageFromImage(
                    source, (Rectangle){(float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0)});
                Color *pixels = frames[f].data; /* 색상(pixels): 초기값으로 frames[f].data 이용 */
                for (int p = 0; p < frames[f].width * frames[f].height; p++)
                    if (pixels[p].a < 16)
                        pixels[p] = BLANK; /* pixels[p]: BLANK 저장 */
                Rectangle b = GetImageAlphaBorder(frames[f], .06f);
                if (b.width < 1 || b.height < 1) {
                    art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
                    continue;
                }
                if (b.x < left) /* b.x < left 조건에 따라 분기함 */
                    left = (int)b.x;
                if (b.y < top)
                    top = (int)b.y; /* 상단(top): (int)b.y 저장 */
                if (b.x + b.width > right)
                    right = (int)(b.x + b.width);
                if (b.y + b.height > bottom) /* b.y + b.height > bottom 조건에 따라 분기함 */
                    bottom = (int)(b.y + b.height);
            }
            if (left < right && top < bottom) { /* left < right && top < bottom 조건에 따라 분기함 */
                float scale = 56.0f / fmaxf((float)(right - left), (float)(bottom - top));
                int width = (int)((right - left) * scale + .5f), height = (int)((bottom - top) * scale + .5f);
                for (int f = 0; f < 4; f++) { /* int f = 0부터 f < 4 동안 반복함 */
                    Image cell =
                        ImageFromImage(frames[f], (Rectangle){(float)left, (float)top, (float)(right - left),
                                                              (float)(bottom - top)}); /* ImageFromImage 호출의 후속 인자를 지정함: (float)(bottom - top)}) */
                    ImageResizeNN(&cell, width, height);
                    ImageDraw(&atlas, cell, (Rectangle){0, 0, (float)width, (float)height},
                              (Rectangle){f * 64.0f + (64 - width) / 2.0f, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                                          (kinds[sheet][row] - 1) * 64.0f + (64 - height) / 2.0f,
                                          (float)width, (float)height},
                              WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
                    UnloadImage(cell); /* CPU 이미지 메모리를 해제함 */
                }
            }
            for (int f = 0; f < 4; f++) /* int f = 0부터 f < 4 동안 반복함 */
                UnloadImage(frames[f]);
        }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "work_effects.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    printf("WORK EFFECT ART: types=22 frames=88 errors=%d\n", art_errors);
    return art_errors ? 1 : 0; /* art_errors ? 1 : 0 반환 */
}
