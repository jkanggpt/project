/* 새로 그린 작업 원화22종을 같은 동작 축척의4프레임 아틀라스로 발행합니다. */
#include "image_ops.h"
#include "pipeline.h"
#include <limits.h>

/* 생성 원화의 행 높이가 조금 달라도 이웃 작업의 작은 파편을 섞지 않도록 긴 투명 골에서 자릅니다. */
static int work_boundary(Image source, int cut, int rows) {
    if (!cut)
        return 0;
    if (cut == rows)
        return source.height;
    int center = cut * source.height / rows, radius = source.height / rows / 2;
    int start = center - radius, end = center + radius, run = -1, best = center, longest = 0;
    const Color *pixels = source.data;
    for (int y = start; y <= end; y++) {
        int occupied = 0;
        for (int x = 0; x < source.width && !occupied; x++)
            occupied = pixels[y * source.width + x].a >= 16;
        if (!occupied && run < 0)
            run = y;
        if ((occupied || y == end) && run >= 0) {
            int length = y - run, middle = (run + y) / 2;
            if (length > longest || (length == longest && abs(middle - center) < abs(best - center))) {
                longest = length;
                best = middle;
            }
            run = -1;
        }
    }
    return best;
}

int art_work_effects(const char *in, const char *out) {
    static const char *const names[4] = {"fields_forestry.png", "resources_processing.png",
                                         "crafts_services.png", "logistics_culture.png"};
    static const int kinds[4][6] = {
        {1, 2, 3, 4, 5, 6}, {7, 8, 10, 11, 12, 13}, {14, 15, 16, 17, 18, 19}, {20, 21, 22, 23, 0, 0}};
    Image atlas = GenImageColor(256, 1472, BLANK);
    for (int sheet = 0; sheet < 4; sheet++) {
        Image source = art_read_png(in, names[sheet]);
        if (!source.data)
            continue;
        int rows = sheet == 3 ? 4 : 6;
        for (int row = 0; row < rows; row++) {
            Image frames[4];
            int left = INT_MAX, top = INT_MAX, right = 0, bottom = 0;
            for (int f = 0; f < 4; f++) {
                int x0 = f * source.width / 4, x1 = (f + 1) * source.width / 4,
                    y0 = work_boundary(source, row, rows), y1 = work_boundary(source, row + 1, rows);
                frames[f] = ImageFromImage(
                    source, (Rectangle){(float)x0, (float)y0, (float)(x1 - x0), (float)(y1 - y0)});
                Color *pixels = frames[f].data;
                for (int p = 0; p < frames[f].width * frames[f].height; p++)
                    if (pixels[p].a < 16)
                        pixels[p] = BLANK;
                Rectangle b = GetImageAlphaBorder(frames[f], .06f);
                if (b.width < 1 || b.height < 1) {
                    art_errors++;
                    continue;
                }
                if (b.x < left)
                    left = (int)b.x;
                if (b.y < top)
                    top = (int)b.y;
                if (b.x + b.width > right)
                    right = (int)(b.x + b.width);
                if (b.y + b.height > bottom)
                    bottom = (int)(b.y + b.height);
            }
            if (left < right && top < bottom) {
                float scale = 56.0f / fmaxf((float)(right - left), (float)(bottom - top));
                int width = (int)((right - left) * scale + .5f), height = (int)((bottom - top) * scale + .5f);
                for (int f = 0; f < 4; f++) {
                    Image cell =
                        ImageFromImage(frames[f], (Rectangle){(float)left, (float)top, (float)(right - left),
                                                              (float)(bottom - top)});
                    ImageResizeNN(&cell, width, height);
                    ImageDraw(&atlas, cell, (Rectangle){0, 0, (float)width, (float)height},
                              (Rectangle){f * 64.0f + (64 - width) / 2.0f,
                                          (kinds[sheet][row] - 1) * 64.0f + (64 - height) / 2.0f,
                                          (float)width, (float)height},
                              WHITE);
                    UnloadImage(cell);
                }
            }
            for (int f = 0; f < 4; f++)
                UnloadImage(frames[f]);
        }
        UnloadImage(source);
    }
    art_save_png(out, "work_effects.png", atlas);
    UnloadImage(atlas);
    printf("WORK EFFECT ART: types=22 frames=88 errors=%d\n", art_errors);
    return art_errors ? 1 : 0;
}
