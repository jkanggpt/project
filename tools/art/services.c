#include "image_ops.h"
#include "pipeline.h"

static void paste_cell(Image *atlas, Image frame, int c, int r, int size, int extent) { /* paste 칸 관련 처리를 수행함 */
    Rectangle border = GetImageAlphaBorder(frame, .1f);
    if (border.width < 2 || border.height < 2) {
        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
        UnloadImage(frame);
        return; /* 현재 함수 처리를 끝냄 */
    }
    ImageAlphaCrop(&frame, .1f);
    int max = frame.width > frame.height ? frame.width : frame.height; /* 최댓값(max): 초기값으로 frame.width > frame.height ? frame.width : frame.height 이용 */
    float scale = extent / (float)max;
    ImageResizeNN(&frame, (int)(frame.width * scale + .5f), (int)(frame.height * scale + .5f));
    ImageDraw(atlas, frame, (Rectangle){0, 0, (float)frame.width, (float)frame.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
              (Rectangle){c * (float)size + (size - frame.width) / 2.0f,
                          (r + 1) * (float)size - frame.height - 2, (float)frame.width, (float)frame.height},
              WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
    UnloadImage(frame);
}
static void building_sheet(const char *in, const char *out, const char *key) { /* 건물 sheet 관련 처리를 수행함 */
    char name[96];
    snprintf(name, sizeof(name), "%s.png", key);
    Image source = art_read_png(in, name); /* 이미지(source): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
    if (!source.data)
        return;
    for (int rot = 0; rot < 4; rot++) { /* int rot = 0부터 rot < 4 동안 반복함 */
        int index = (int[]){0, 3, 2, 1}[rot];
        Image im = art_cut(source, index % 2, index / 2, 2, 2);
        int max = im.width > im.height ? im.width : im.height; /* 최댓값(max): 초기값으로 im.width > im.height ? im.width : im.height 이용 */
        float scale = 384.0f / max;
        ImageResizeNN(&im, (int)(im.width * scale + .5f), (int)(im.height * scale + .5f));
        snprintf(name, sizeof(name), "%s_%d.png", key, rot); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        art_save_png(out, name, im);
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
static void small(const char *in, const char *out, const char *name, int cols, int rows, int size, /* small 함수의 처리 범위를 정의함 */
                  int extent) { /* small 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Image source = art_read_png(in, name), atlas = GenImageColor(cols * size, rows * size, BLANK);
    if (source.data)
        for (int r = 0; r < rows; r++) /* int r = 0부터 r < rows 동안 반복함 */
            for (int c = 0; c < cols; c++)
                paste_cell(&atlas, art_cut(source, c, r, cols, rows), c, r, size, extent);
    art_save_png(out, name, atlas); /* 이미지를 PNG로 저장함 */
    if (!strcmp(name, "merchant.png")) {
        Image portrait = ImageFromImage(atlas, (Rectangle){0, 0, 96, 58});
        art_save_png(out, "merchant_portrait.png", portrait); /* 이미지를 PNG로 저장함 */
        UnloadImage(portrait);
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(atlas);
}
static void observatory_motion(const char *in, const char *out) { /* observatory_motion 함수의 처리 범위를 정의함 */
    Image atlas = GenImageColor(1024, 4096, BLANK);
    char name[96];
    for (int rot = 0; rot < 4; rot++) { /* int rot = 0부터 rot < 4 동안 반복함 */
        snprintf(name, sizeof(name), "observatory_motion_%d.png", rot);
        Image source = art_read_png(in, name);
        if (!source.data) /* source의 데이터(data) 값이 비어 있는지 확인함 */
            continue;
        Image frames[16];
        int maximum = 1; /* 최댓값(maximum): 초기값으로 1 이용 */
        for (int f = 0; f < 16; f++) {
            frames[f] = art_cut(source, f % 4, f / 4, 4, 4);
            if (frames[f].width > maximum) /* frames[f].width > maximum 조건에 따라 분기함 */
                maximum = frames[f].width;
            if (frames[f].height > maximum)
                maximum = frames[f].height; /* 최댓값(maximum): frames[f].height 저장 */
        }
        float scale = 250.0f / maximum;
        for (int f = 0; f < 16; f++) { /* int f = 0부터 f < 16 동안 반복함 */
            Image im = frames[f];
            ImageResizeNN(&im, (int)(im.width * scale + .5f), (int)(im.height * scale + .5f));
            ImageDraw(&atlas, im, (Rectangle){0, 0, (float)im.width, (float)im.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                      (Rectangle){f % 4 * 256.0f + (256 - im.width) / 2.0f,
                                  (rot * 4 + f / 4 + 1) * 256.0f - im.height - 2, (float)im.width,
                                  (float)im.height}, /* ImageDraw 호출의 후속 인자를 지정함: (float)im.height} */
                      WHITE);
            UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "observatory_motion.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
}
static void check(const char *out) { /* 검사 관련 처리를 수행함 */
    const char *keys[4] = {"clay_pit", "water_tower", "observatory", "art_museum"}; /* *keys[4]: 배열·구조체 초기 항목을 지정함 */
    char name[96];
    for (int k = 0; k < 4; k++)
        for (int r = 0; r < 4; r++) { /* int r = 0부터 r < 4 동안 반복함 */
            snprintf(name, sizeof(name), "%s_%d.png", keys[k], r);
            Image im = art_read_png(out, name);
            if (im.data) { /* im.data 조건에 따라 분기함 */
                Rectangle b = GetImageAlphaBorder(im, .1f);
                if (b.width < 32 || b.height < 32 || im.width > 384 || im.height > 384)
                    art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
            }
            UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        }
    Image motion = art_read_png(out, "observatory_motion.png");
    if (motion.data) { /* motion.data 조건에 따라 분기함 */
        if (motion.width != 1024 || motion.height != 4096)
            art_errors++;
        for (int r = 0; r < 16; r++) /* int r = 0부터 r < 16 동안 반복함 */
            for (int c = 0; c < 4; c++) {
                Image im = ImageFromImage(motion, (Rectangle){c * 256.0f, r * 256.0f, 256, 256});
                if (GetImageAlphaBorder(im, .1f).width < 50) /* GetImageAlphaBorder(im, .1f).width < 50 조건에 따라 분기함 */
                    art_errors++;
                UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
            }
    }
    UnloadImage(motion); /* CPU 이미지 메모리를 해제함 */
    Image portrait = art_read_png(out, "merchant_portrait.png");
    if (portrait.data && (portrait.width != 96 || portrait.height != 58))
        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
    UnloadImage(portrait);
    Image soil = art_read_png(out, "soil_markers.png");
    if (soil.data && (soil.width != 512 || soil.height != 256)) /* soil.data && (soil.width != 512 || soil.height != 256) 조건에 따라 분기함 */
        art_errors++;
    UnloadImage(soil);
    const char *files[4] = {"merchant.png", "fishing_boats.png", "bridge_parts.png", "ore_soil.png"}; /* *files[4]: 배열·구조체 초기 항목을 지정함 */
    const int cols[4] = {6, 4, 4, 4}, rows[4] = {4, 4, 4, 3}, sizes[4] = {96, 128, 128, 128};
    for (int k = 0; k < 4; k++) {
        Image im = art_read_png(out, files[k]); /* 이미지(im): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
        if (im.data) {
            if (im.width != cols[k] * sizes[k] || im.height != rows[k] * sizes[k])
                art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
            for (int r = 0; r < rows[k]; r++)
                for (int c = 0; c < cols[k]; c++) {
                    int count = 0, transparent = 0; /* 개수(count): 초기값으로 0, transparent = 0 이용 */
                    for (int y = r * sizes[k]; y < (r + 1) * sizes[k]; y++)
                        for (int x = c * sizes[k]; x < (c + 1) * sizes[k]; x++) {
                            Color p = ((Color *)im.data)[y * im.width + x]; /* 색상(p): 초기값으로 ((Color *)im.data)[y * im.width + x] 이용 */
                            count += p.a > 0;
                            transparent += p.a == 0; /* transparent: p.a == 0 더함 */
                        }
                    if (count < 20 || !transparent)
                        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
                }
        }
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
}
int art_stage_services(int argc, char **argv) { /* art_stage_services 함수의 처리 범위를 정의함 */

    SetTraceLogLevel(LOG_WARNING);
    if (argc != 3) {

        return 2; /* 2 반환 */
    }
    if (!strcmp(argv[1], "--check"))
        check(argv[2]); /* 검사 처리에 check 함수를 이용함 */
    else {
        const char *keys[4] = {"clay_pit", "water_tower", "observatory", "art_museum"};
        for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
            building_sheet(argv[1], argv[2], keys[i]);
        observatory_motion(argv[1], argv[2]);
        small(argv[1], argv[2], "soil_markers.png", 4, 2, 128, 122); /* small 함수를 호출함 */
        small(argv[1], argv[2], "merchant.png", 6, 4, 96, 90);
        small(argv[1], argv[2], "fishing_boats.png", 4, 4, 128, 122);
        small(argv[1], argv[2], "ore_soil.png", 4, 3, 128, 122); /* small 함수를 호출함 */
        Image parts = art_read_png(argv[1], "bridge_parts.png"), atlas = GenImageColor(512, 512, BLANK);
        if (parts.data)
            for (int r = 0; r < 4; r++) /* int r = 0부터 r < 4 동안 반복함 */
                for (int c = 0; c < 4; c++) {
                    Image frame =
                        ImageFromImage(parts, (Rectangle){c * parts.width / 4.0f, r * parts.height / 4.0f, /* 이미지의 지정 사각형을 새 이미지로 복사함 */
                                                          parts.width / 4.0f, parts.height / 4.0f});
                    art_clean(&frame);
                    if (r < 3) /* r < 3 조건에 따라 분기함 */
                        ImageAlphaCrop(&frame, .1f);
                    ImageResizeNN(&frame, 128, 128);
                    ImageDraw(&atlas, frame, (Rectangle){0, 0, 128, 128}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                              (Rectangle){c * 128.0f, r * 128.0f, 128, 128}, WHITE);
                    UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
                }
        art_save_png(argv[2], "bridge_parts.png", atlas);
        UnloadImage(parts); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(atlas);
        check(argv[2]); /* 검사 처리에 check 함수를 이용함 */
    }

    printf("Art art_errors=%d\n", art_errors);
    return art_errors ? 1 : 0; /* art_errors ? 1 : 0 반환 */
}
