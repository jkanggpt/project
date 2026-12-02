/* 정면·후면·측면 원화의 공통 축척을 보존해 결전 아틀라스를 만듭니다. */
#include "image_ops.h"
#include "pipeline.h"
#include <limits.h> /* limits.h의 선언을 이용함 */

static int pack(const char *input, const char *output, const char *name, int columns, int rows, int size) { /* 패킹 관련 처리를 수행함 */
    Image source = art_read_png(input, name);
    if (!source.data) return 1; /* source의 데이터(data) 값이 비어 있는지 확인함 */
    Image atlas = GenImageColor(columns * size, rows * size, BLANK);
    /* 모든 셀에 같은 배율을 적용합니다. 날개를 편 프레임이 몸통을 축소시키지 않습니다. */
    float scale = fminf((size - 8.0f) / (source.width / (float)columns),
                       (size - 8.0f) / (source.height / (float)rows));
    for (int y = 0; y < rows; y++) for (int x = 0; x < columns; x++) { /* int y = 0부터 y < rows 동안 반복함 */
        int x0 = x * source.width / columns, x1 = (x + 1) * source.width / columns;
        int y0 = y * source.height / rows, y1 = (y + 1) * source.height / rows;
        Image cell = ImageFromImage(source, (Rectangle){(float)x0,(float)y0,(float)(x1-x0),(float)(y1-y0)}); /* 이미지(cell): 초기값으로 ImageFromImage 반환값 이용 */
        Color *p = cell.data;
        for (int i = 0; i < cell.width * cell.height; i++) if (p[i].a < 16) p[i] = BLANK;
        int w = (int)(cell.width * scale), h = (int)(cell.height * scale); /* 너비(w): 초기값으로 (int)(cell.width * scale), h = (int)(cell.height * scale) 이용 */
        ImageResizeNN(&cell, w, h);
        ImageDraw(&atlas, cell, (Rectangle){0,0,(float)w,(float)h},
                  (Rectangle){x*size+(size-w)/2.0f,y*size+(size-h)/2.0f,(float)w,(float)h}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        UnloadImage(cell);
    }
    art_save_png(output, name, atlas); /* 이미지를 PNG로 저장함 */
    UnloadImage(atlas); UnloadImage(source);
    return 0; /* 0 반환 */
}
int art_boss(const char *input, const char *output) { /* art_boss 함수의 처리 범위를 정의함 */
    int failed = 0; /* failed: 초기값으로 0 이용 */
    failed |= pack(input, output, "wyvern.png", 4, 2, 96);
    failed |= pack(input, output, "boss_fx.png", 8, 4, 128);
    failed |= pack(input, output, "boss_tokens.png", 4, 2, 64); /* failed: pack 반환값 비트 표식을 합침 */
    printf("BOSS ART: whole_dragon=separate_stage wyvern=8 effects=32 icons=8 failed=%d\n", failed);
    return failed; /* failed 반환 */
}
