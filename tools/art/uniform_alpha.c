/* 셀 외부에서 닿는 중성 흰 배경만 탐색합니다. 내부 흰 옷은 마스크에 포함하지 않습니다. */
#include "uniform_alpha.h"
#include "raylib.h"
#include "storage.h"
#include "platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int background(Color c) {
    return c.a < 8 ||
           (c.r >= 246 && c.g >= 246 && c.b >= 246 && abs((int)c.r - c.g) < 7 && abs((int)c.r - c.b) < 7);
}
static Image read_png(const char *path) {
    int size = 0;
    unsigned char *bytes = game_read_bytes(path, &size);
    printf("ARTINPUT\t%s\n", path);
    Image image = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0};
    free(bytes);
    return image;
}
static int write_png(Image image, const char *path) {
    int size = 0;
    unsigned char *bytes = ExportImageToMemory(image, ".png", &size);
    int ok = bytes && game_write_bytes(path, bytes, (size_t)size);
    if (bytes)
        MemFree(bytes);
    if (ok)
        printf("ARTOUTPUT\t%s\n", path);
    return ok;
}
/* 모든 복장·방향·동작을 밝은 대비 바탕에서 검토하며 실행 원본은 바꾸지 않습니다. */
int art_uniform_alpha_review(const char *directory, const char *output) {
    const char *names[6] = {"uniform_camp", "uniform_lodge", "uniform_barracks", "uniform_garrison",
                            "villagers", "uniform_pest_control"};
    if (!game_make_dirs(output))
        return 1;
    char path[GAME_PATH_BYTES];
    int errors = 0;
    for (int atlas = 0; atlas < 6; atlas++) {
        snprintf(path, sizeof(path), "%s/%s.png", directory, names[atlas]);
        Image im = read_png(path);
        if (!im.data) {
            errors++;
            continue;
        }
        for (int page = 0; page < 4; page++) {
            Image contact = GenImageColor(im.width, 12 * 96, BLANK);
            Color *pixels = contact.data;
            for (int y = 0; y < contact.height; y++)
                for (int x = 0; x < contact.width; x++)
                    pixels[(size_t)y * contact.width + x] =
                        ((x / 12 + y / 12) & 1) ? (Color){219, 250, 241, 255} : (Color){174, 83, 148, 255};
            ImageDraw(&contact, im, (Rectangle){0, page * 12 * 96.0f, (float)im.width, 12 * 96},
                      (Rectangle){0, 0, (float)im.width, 12 * 96}, WHITE);
            snprintf(path, sizeof(path), "%s/%s_%d.png", output, names[atlas], page);
            errors += !write_png(contact, path);
            UnloadImage(contact);
        }
        UnloadImage(im);
    }
    return errors ? 1 : 0;
}
int art_uniform_alpha(const char *directory, int apply) {
    const char *names[4] = {"camp", "lodge", "barracks", "garrison"};
    char path[2048];
    snprintf(path, sizeof(path), "%s/uniform_alpha.csv", directory);
    FILE *report = platform_fopen_utf8(path, "wb");
    if (!report)
        return 1;
    fputs("atlas,column,row,external_white,internal_white,mask_approved\n", report);
    Image contact = GenImageColor(96 * 8, 96 * 24, (Color){39, 63, 54, 255});
    int shown = 0, errors = 0;
    for (int a = 0; a < 4; a++) {
        snprintf(path, sizeof(path), "%s/uniform_%s.png", directory, names[a]);
        Image im = read_png(path);
        if (!im.data || im.width != 2304 || im.height != 4608) {
            if (im.data)
                UnloadImage(im);
            errors++;
            continue;
        }
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        Color *pixels = im.data;
        for (int row = 0; row < 48; row++)
            for (int col = 0; col < 24; col++) {
                unsigned char seen[9216] = {0};
                int queue[9216], head = 0, tail = 0, removed = 0, preserved = 0;
                for (int p = 0; p < 9216; p++)
                    if (p < 96 || p >= 9120 || p % 96 == 0 || p % 96 == 95) {
                        Color c = pixels[(size_t)(row * 96 + p / 96) * 2304 + col * 96 + p % 96];
                        if (background(c) && !seen[p]) {
                            seen[p] = 1;
                            queue[tail++] = p;
                        }
                    }
                while (head < tail) {
                    int p = queue[head++], x = p % 96, y = p / 96;
                    const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                    for (int d = 0; d < 4; d++) {
                        int xx = x + dx[d], yy = y + dy[d], q = yy * 96 + xx;
                        if (xx < 0 || xx >= 96 || yy < 0 || yy >= 96 || seen[q])
                            continue;
                        if (background(pixels[(size_t)(row * 96 + yy) * 2304 + col * 96 + xx])) {
                            seen[q] = 1;
                            queue[tail++] = q;
                        }
                    }
                }
                for (int p = 0; p < 9216; p++) {
                    Color c = pixels[(size_t)(row * 96 + p / 96) * 2304 + col * 96 + p % 96];
                    if (c.a >= 8 && background(c)) {
                        if (seen[p])
                            removed++;
                        else
                            preserved++;
                    }
                }
                if (!removed)
                    continue;
                /* 비교판에서 확인한 여섯 셀만 배경입니다. 그 밖의 밝은 무기/의상 픽셀은 보존합니다. */
                int approved = a == 0 && row == 4 &&
                               (col == 4 || col == 5 || col == 7 || col == 12 || col == 20 || col == 23);
                fprintf(report, "%s,%d,%d,%d,%d,%d\n", names[a], col, row, removed, preserved, approved);
                if (shown < 96)
                    ImageDraw(&contact, im, (Rectangle){col * 96.0f, row * 96.0f, 96, 96},
                              (Rectangle){(shown % 4) * 192.0f, (shown / 4) * 96.0f, 96, 96}, WHITE);
                for (int p = 0; p < 9216; p++) {
                    Color *c = &pixels[(size_t)(row * 96 + p / 96) * 2304 + col * 96 + p % 96];
                    if (approved && seen[p] && c->a >= 8 && background(*c))
                        c->a = 0;
                }
                if (shown < 96)
                    ImageDraw(&contact, im, (Rectangle){col * 96.0f, row * 96.0f, 96, 96},
                              (Rectangle){(shown % 4) * 192.0f + 96, (shown / 4) * 96.0f, 96, 96}, WHITE);
                shown++;
            }
        if (apply && !write_png(im, path))
            errors++;
        UnloadImage(im);
    }
    fclose(report);
    snprintf(path, sizeof(path), "%s/uniform_alpha_review.png", directory);
    write_png(contact, path);
    UnloadImage(contact);
    printf("UNIFORM MASK: affected=%d errors=%d apply=%d\n", shown, errors, apply);
    return errors ? 1 : 0;
}
