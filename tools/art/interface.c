#include "pipeline.h"
#include "lighting_lab.h"
#include "lighting_pixels.h" /* lighting_pixels.h의 선언을 이용함 */
#include "gpu_scenery.h"
/* interface — 현재 아트 파이프라인 단계 */
#include "raylib.h"
#include "storage.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static int errors; /* 오류수(errors) 저장 공간을 선언함 */
static int seam(Image im, int n, int count, int vertical, int start, int end) { /* seam 함수의 처리 범위를 정의함 */
    int extent = vertical ? im.width : im.height;
    if (!n) /* n 중 누락된 인자가 있는지 확인함 */
        return 0;
    if (n == count)
        return extent; /* 범위(extent) 반환 */
    int nominal = n * extent / count, best = nominal, score = 2147483647, radius = extent / count / 3;
    const Color *pixels = im.data;
    for (int p = nominal - radius; p <= nominal + radius; p++) { /* int p = nominal - radius부터 p <= nominal + radius 동안 반복함 */
        int found = 0;
        for (int q = start; q < end; q++)
            found += pixels[vertical ? q * im.width + p : p * im.width + q].a >= 24; /* 발견여부(found): pixels[vertical ? q * im.width + p : p * im.width + q].a >= 24 더함 */
        int cost = found * 100 + abs(p - nominal);
        if (cost < score) {
            score = cost; /* 점수(score): 비용(cost) 저장 */
            best = p; /* 최선값(best): p 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
static Image read_image(const char *dir, const char *name) { /* 이미지 처리를 읽음 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int size = 0;
    Image im = {0};
    if (!game_join_path(path, sizeof(path), dir, name)) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        errors++;
        return im; /* 이미지(im) 반환 */
    }
    unsigned char *bytes = game_read_bytes(path, &size);
    if (bytes) { /* bytes 조건에 따라 분기함 */
        im = LoadImageFromMemory(".png", bytes, size);
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    }
    if (!im.data) {
        fprintf(stderr, "Missing image: %s\n", path); /* 지정 스트림에 서식 문자열을 기록함 */
        errors++;
        return im; /* 이미지(im) 반환 */
    }
    ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return im; /* 이미지(im) 반환 */
}
static void write_image(const char *dir, const char *name, Image im) { /* 이미지 처리를 기록함 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int size = 0;
    unsigned char *bytes = ExportImageToMemory(im, ".png", &size);
    if (!bytes || !game_join_path(path, sizeof(path), dir, name) || /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        !game_write_bytes(path, bytes, (size_t)size))
        errors++;
    MemFree(bytes); /* raylib에서 할당한 메모리를 해제함 */
}
static void sheet(const char *input, const char *output, const char *name, int columns, int rows, int size, /* sheet 함수의 처리 범위를 정의함 */
                  int trim) { /* sheet 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Image raw = read_image(input, name), atlas = GenImageColor(columns * size, rows * size, BLANK);
    if (!raw.data) {
        UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    for (int y = 0; y < rows; y++) /* int y = 0부터 y < rows 동안 반복함 */
        for (int x = 0; x < columns; x++) {
            int top = seam(raw, y, rows, 0, 0, raw.width), bottom = seam(raw, y + 1, rows, 0, 0, raw.width);
            int left = seam(raw, x, columns, 1, top, bottom), /* 왼쪽(left): 초기값으로 seam 반환값 이용 */
                right = seam(raw, x + 1, columns, 1, top, bottom);
            Image im = ImageFromImage(
                raw, (Rectangle){(float)left, (float)top, (float)(right - left), (float)(bottom - top)}); /* Image im의 초기값·계산식을 이어 구성함 */
            Color *pixels = im.data;
            for (int p = 0; p < im.width * im.height; p++)
                if (pixels[p].a < 24) /* pixels[p].a < 24 조건에 따라 분기함 */
                    pixels[p] = BLANK;
            if (trim)
                ImageAlphaCrop(&im, .12f); /* 알파 기준으로 투명 여백을 잘라냄 */
            float scale = (size - 8.0f) / (im.width > im.height ? im.width : im.height);
            int w = (int)(im.width * scale + .5f), h = (int)(im.height * scale + .5f);
            ImageResizeNN(&im, w, h); /* 최근접 표본으로 이미지 크기를 맞춤 */
            ImageDraw(&atlas, im, (Rectangle){0, 0, (float)w, (float)h},
                      (Rectangle){x * (float)size + (size - w) / 2, y * (float)size + (size - h) / 2,
                                  (float)w, (float)h}, /* ImageDraw 호출의 후속 인자를 지정함: (float)w, (float)h} */
                      WHITE);
            UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        }
    write_image(output, name, atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(raw);
}
static void portraits(const char *output) { /* portraits 함수의 처리 범위를 정의함 */
    Image residents = read_image(output, "villagers.png"), atlas = GenImageColor(512, 384, BLANK);
    if (!residents.data) {
        UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    for (int i = 0; i < 48; i++) { /* int i = 0부터 i < 48 동안 반복함 */
        Image front = ImageFromImage(residents, (Rectangle){96, i * 96.0f, 96, 96});
        Rectangle bounds = GetImageAlphaBorder(front, .1f);
        float height = bounds.height * .48f, side = height + 4; /* 높이(height): 초기값으로 bounds.height * .48f, side = height + 4 이용 */
        Rectangle crop = {48 - side * .5f, bounds.y - 2, side, side};
        if (crop.x < 0)
            crop.x = 0; /* crop의 가로좌표(x): 0 저장 */
        if (crop.y < 0)
            crop.y = 0;
        Image face = ImageFromImage(front, crop); /* 이미지(face): 초기값으로 ImageFromImage 반환값 이용 */
        ImageResizeNN(&face, 60, 60);
        ImageDraw(&atlas, face, (Rectangle){0, 0, 60, 60},
                  (Rectangle){(i % 8) * 64.0f + 2, (i / 8) * 64.0f + 2, 60, 60}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        UnloadImage(face);
        UnloadImage(front); /* CPU 이미지 메모리를 해제함 */
    }
    write_image(output, "portraits.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(residents);
}
static void check(const char *dir, const char *name, int columns, int rows, int size) { /* 검사 관련 처리를 수행함 */
    Image im = read_image(dir, name);
    if (!im.data)
        return; /* 현재 함수 처리를 끝냄 */
    if (im.width != columns * size || im.height != rows * size) {
        errors++;
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    Color *pixels = im.data; /* 색상(pixels): 초기값으로 im의 데이터(data) 이용 */
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < columns; c++) {
            int count = 0, border = 0; /* 개수(count): 초기값으로 0, border = 0 이용 */
            for (int y = 0; y < size; y++)
                for (int x = 0; x < size; x++)
                    if (pixels[(r * size + y) * im.width + c * size + x].a > 16) { /* pixels[(r * size + y) * im.width + c * size + x].a > 16 조건에 따라 분기함 */
                        count++;
                        if (x < 2 || y < 2 || x >= size - 2 || y >= size - 2)
                            border++; /* border를 1 증가시킴 */
                    }
            if (!count || border) {
                fprintf(stderr, "Invalid cell %s %d,%d: %d pixels / %d border\n", name, c, r, count, border); /* 지정 스트림에 서식 문자열을 기록함 */
                errors++; /* 오류수(errors)를 1 증가시킴 */
            }
        }
    UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
}
int art_stage_interface(int argc, char **argv) { /* art_stage_interface 함수의 처리 범위를 정의함 */

    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    const char *out = art_stage_output();
    if (argc > 1 && !strcmp(argv[1], "--manor")) {
        Image manor = read_image(art_input("manor"), "colony_manor.png"); /* 이미지(manor): 초기값으로 read_image 반환값 이용 */
        if (manor.data) {
            ImageAlphaCrop(&manor, .1f);
            int maximum = manor.width > manor.height ? manor.width : manor.height; /* 최댓값(maximum): 초기값으로 manor.width > manor.height ? manor.width : manor.height 이용 */
            float scale = 380.0f / maximum;
            ImageResizeNN(&manor, (int)(manor.width * scale + .5f), (int)(manor.height * scale + .5f));
            Image canvas = GenImageColor(384, 384, BLANK); /* 이미지(canvas): 초기값으로 지정 크기·바탕색의 이미지 이용 */
            ImageDraw(&canvas, manor, (Rectangle){0, 0, (float)manor.width, (float)manor.height},
                      (Rectangle){(384 - manor.width) / 2.0f, 382.0f - manor.height, (float)manor.width,
                                  (float)manor.height}, /* ImageDraw 호출의 후속 인자를 지정함: (float)manor.height} */
                      WHITE);
            write_image(out, "manor_0.png", canvas);
            UnloadImage(canvas); /* CPU 이미지 메모리를 해제함 */
            UnloadImage(manor);
        }
    } else if (argc > 1 && !strcmp(argv[1], "--check")) { /* 앞 조건이 아니면 argc > 1 && !strcmp(argv[1], "--check") 조건에 따라 분기함 */
        if (argc > 2)
            out = argv[2];
        check(out, "portraits.png", 8, 6, 64); /* 검사 처리에 check 함수를 이용함 */
        check(out, "combat_fx.png", 6, 8, 128);
        check(out, "factions.png", 3, 2, 128);
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        portraits(out);
        sheet(art_input("effects"), out, "combat_fx.png", 6, 8, 128, 0);
        sheet(art_input("effects"), out, "factions.png", 3, 2, 128, 1); /* sheet 함수를 호출함 */
        errors += art_lighting_bake(art_input("lighting_lab/materials.png"), out);
        errors += art_pixel_lighting(art_input("lighting_pixels"), out);
        errors += art_gpu_scenery(art_input("gpu_scenery/masks.txt"), out); /* 오류수(errors): art_gpu_scenery 반환값 더함 */
        errors += art_gpu_contacts(art_input("gpu_scenery/contacts.txt"), out);
    }
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
