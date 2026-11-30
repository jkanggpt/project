/* 정면·후면·측면 원화의 공통 축척을 보존해 결전 아틀라스를 만듭니다. */
#include "image_ops.h"
#include "pipeline.h"
#include <limits.h>

static int pack(const char *input, const char *output, const char *name, int columns, int rows, int size) {
    Image source = art_read_png(input, name);
    if (!source.data) return 1;
    Image atlas = GenImageColor(columns * size, rows * size, BLANK);
    /* 모든 셀에 같은 배율을 적용합니다. 날개를 편 프레임이 몸통을 축소시키지 않습니다. */
    float scale = fminf((size - 8.0f) / (source.width / (float)columns),
                       (size - 8.0f) / (source.height / (float)rows));
    for (int y = 0; y < rows; y++) for (int x = 0; x < columns; x++) {
        int x0 = x * source.width / columns, x1 = (x + 1) * source.width / columns;
        int y0 = y * source.height / rows, y1 = (y + 1) * source.height / rows;
        Image cell = ImageFromImage(source, (Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)});
        Color *p = cell.data;
        for (int i = 0; i < cell.width * cell.height; i++) if (p[i].a < 16) p[i] = BLANK;
        int w = (int)(cell.width * scale), h = (int)(cell.height * scale);
        ImageResizeNN(&cell, w, h);
        ImageDraw(&atlas, cell, (Rectangle){0,0,(float)w,(float)h},
                  (Rectangle){x*size+(size-w)/2.0f,y*size+(size-h)/2.0f,(float)w,(float)h}, WHITE);
        UnloadImage(cell);
    }
    art_save_png(output, name, atlas);
    UnloadImage(atlas); UnloadImage(source);
    return 0;
}
int art_boss(const char *input, const char *output) {
    const char *skins[3] = {"red", "ancient", "black"};
    const char *directions[3] = {"_front", "", "_back"};
    int failed = 0;
    for (int skin = 0; skin < 3; skin++) for (int direction = 0; direction < 3; direction++) {
        char name[80];
        snprintf(name, sizeof(name), "dragon_%s%s.png", skins[skin], directions[direction]);
        failed |= pack(input, output, name, 8, 7, 192);
    }
    failed |= pack(input, output, "wyvern.png", 4, 2, 96);
    failed |= pack(input, output, "boss_fx.png", 8, 4, 128);
    failed |= pack(input, output, "boss_tokens.png", 4, 2, 64);
    printf("BOSS ART: dragon=504 wyvern=8 effects=32 icons=8 failed=%d\n", failed);
    return failed;
}
