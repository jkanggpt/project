/* 셀 외부에서 닿는 중성 흰 배경만 탐색합니다. 내부 흰 옷은 마스크에 포함하지 않습니다. */
#include "uniform_alpha.h"
#include "raylib.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include "platform.h"
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
static int background(Color c) { /* background 함수의 처리 범위를 정의함 */
    return c.a < 8 || /* c.a < 8 || 반환 */
           (c.r >= 246 && c.g >= 246 && c.b >= 246 && abs((int)c.r - c.g) < 7 && abs((int)c.r - c.b) < 7);
}
static Image read_png(const char *path) { /* png 처리를 읽음 */
    int size = 0;
    unsigned char *bytes = game_read_bytes(path, &size);
    printf("ARTINPUT\t%s\n", path); /* 콘솔에 서식 문자열을 출력함 */
    Image image = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0};
    free(bytes);
    return image; /* 이미지(image) 반환 */
}
static int write_png(Image image, const char *path) { /* png 처리를 기록함 */
    int size = 0; /* 크기(size): 초기값으로 0 이용 */
    unsigned char *bytes = ExportImageToMemory(image, ".png", &size);
    int ok = bytes && game_write_bytes(path, bytes, (size_t)size);
    if (bytes) /* bytes 조건에 따라 분기함 */
        MemFree(bytes);
    if (ok)
        printf("ARTOUTPUT\t%s\n", path); /* 콘솔에 서식 문자열을 출력함 */
    return ok;
}
/* 모든 복장·방향·동작을 밝은 대비 바탕에서 검토하며 실행 원본은 바꾸지 않습니다. */
int art_uniform_alpha_review(const char *directory, const char *output) { /* 근무복 투명도 검토 관련 처리를 수행함 */
    const char *names[6] = {"uniform_camp", "uniform_lodge", "uniform_barracks", "uniform_garrison",
                            "villagers", "uniform_pest_control"}; /* 이름목록(names)의 순서에 맞춰 "villagers", "uniform_pest_control"} 초기 데이터를 배치함 */
    if (!game_make_dirs(output))
        return 1;
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int errors = 0;
    for (int atlas = 0; atlas < 6; atlas++) {
        snprintf(path, sizeof(path), "%s/%s.png", directory, names[atlas]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        Image im = read_png(path);
        if (!im.data) {
            errors++; /* 오류수(errors)를 1 증가시킴 */
            continue;
        }
        for (int page = 0; page < 4; page++) { /* int page = 0부터 page < 4 동안 반복함 */
            Image contact = GenImageColor(im.width, 12 * 96, BLANK);
            Color *pixels = contact.data;
            for (int y = 0; y < contact.height; y++) /* int y = 0부터 y < contact.height 동안 반복함 */
                for (int x = 0; x < contact.width; x++)
                    pixels[(size_t)y * contact.width + x] =
                        ((x / 12 + y / 12) & 1) ? (Color){219, 250, 241, 255} : (Color){174, 83, 148, 255}; /* pixels[(size_t)y * contact.width + x]의 초기값·계산식을 이어 구성함 */
            ImageDraw(&contact, im, (Rectangle){0, page * 12 * 96.0f, (float)im.width, 12 * 96},
                      (Rectangle){0, 0, (float)im.width, 12 * 96}, WHITE);
            snprintf(path, sizeof(path), "%s/%s_%d.png", output, names[atlas], page); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            errors += !write_png(contact, path);
            UnloadImage(contact); /* CPU 이미지 메모리를 해제함 */
        }
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
int art_uniform_alpha(const char *directory, int apply) { /* 근무복 투명도 관련 처리를 수행함 */
    const char *names[4] = {"camp", "lodge", "barracks", "garrison"}; /* *names[4]: 배열·구조체 초기 항목을 지정함 */
    char path[2048];
    snprintf(path, sizeof(path), "%s/uniform_alpha.csv", directory);
    FILE *report = platform_fopen_utf8(path, "wb"); /* 파일 스트림(report): 초기값으로 한글 경로로 연 파일 스트림 이용 */
    if (!report)
        return 1;
    fputs("atlas,column,row,external_white,internal_white,mask_approved\n", report); /* 문자열을 지정 스트림에 기록함 */
    Image contact = GenImageColor(96 * 8, 96 * 24, (Color){39, 63, 54, 255});
    int shown = 0, errors = 0;
    for (int a = 0; a < 4; a++) { /* int a = 0부터 a < 4 동안 반복함 */
        snprintf(path, sizeof(path), "%s/uniform_%s.png", directory, names[a]);
        Image im = read_png(path);
        if (!im.data || im.width != 2304 || im.height != 4608) { /* !im.data || im.width != 2304 || im.height != 4608 조건에 따라 분기함 */
            if (im.data)
                UnloadImage(im);
            errors++; /* 오류수(errors)를 1 증가시킴 */
            continue;
        }
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
        Color *pixels = im.data;
        for (int row = 0; row < 48; row++)
            for (int col = 0; col < 24; col++) { /* int col = 0부터 col < 24 동안 반복함 */
                unsigned char seen[9216] = {0};
                int queue[9216], head = 0, tail = 0, removed = 0, preserved = 0;
                for (int p = 0; p < 9216; p++) /* int p = 0부터 p < 9216 동안 반복함 */
                    if (p < 96 || p >= 9120 || p % 96 == 0 || p % 96 == 95) {
                        Color c = pixels[(size_t)(row * 96 + p / 96) * 2304 + col * 96 + p % 96];
                        if (background(c) && !seen[p]) { /* background(c) && !seen[p] 조건에 따라 분기함 */
                            seen[p] = 1;
                            queue[tail++] = p; /* queue[tail++]: p 저장 */
                        }
                    }
                while (head < tail) { /* head < tail인 동안 반복함 */
                    int p = queue[head++], x = p % 96, y = p / 96;
                    const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                    for (int d = 0; d < 4; d++) { /* int d = 0부터 d < 4 동안 반복함 */
                        int xx = x + dx[d], yy = y + dy[d], q = yy * 96 + xx;
                        if (xx < 0 || xx >= 96 || yy < 0 || yy >= 96 || seen[q])
                            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                        if (background(pixels[(size_t)(row * 96 + yy) * 2304 + col * 96 + xx])) {
                            seen[q] = 1;
                            queue[tail++] = q; /* queue[tail++]: q 저장 */
                        }
                    }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                for (int p = 0; p < 9216; p++) {
                    Color c = pixels[(size_t)(row * 96 + p / 96) * 2304 + col * 96 + p % 96];
                    if (c.a >= 8 && background(c)) { /* c.a >= 8 && background(c) 조건에 따라 분기함 */
                        if (seen[p])
                            removed++;
                        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                            preserved++; /* preserved를 1 증가시킴 */
                    }
                }
                if (!removed) /* removed 중 누락된 인자가 있는지 확인함 */
                    continue;
                /* 비교판에서 확인한 여섯 셀만 배경입니다. 그 밖의 밝은 무기/의상 픽셀은 보존합니다. */
                int approved = a == 0 && row == 4 &&
                               (col == 4 || col == 5 || col == 7 || col == 12 || col == 20 || col == 23);
                fprintf(report, "%s,%d,%d,%d,%d,%d\n", names[a], col, row, removed, preserved, approved); /* 지정 스트림에 서식 문자열을 기록함 */
                if (shown < 96)
                    ImageDraw(&contact, im, (Rectangle){col * 96.0f, row * 96.0f, 96, 96},
                              (Rectangle){(shown % 4) * 192.0f, (shown / 4) * 96.0f, 96, 96}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                for (int p = 0; p < 9216; p++) {
                    Color *c = &pixels[(size_t)(row * 96 + p / 96) * 2304 + col * 96 + p % 96];
                    if (approved && seen[p] && c->a >= 8 && background(*c)) /* approved && seen[p] && c->a >= 8 && background(*c) 조건에 따라 분기함 */
                        c->a = 0;
                }
                if (shown < 96) /* shown < 96 조건에 따라 분기함 */
                    ImageDraw(&contact, im, (Rectangle){col * 96.0f, row * 96.0f, 96, 96},
                              (Rectangle){(shown % 4) * 192.0f + 96, (shown / 4) * 96.0f, 96, 96}, WHITE);
                shown++; /* shown를 1 증가시킴 */
            }
        if (apply && !write_png(im, path))
            errors++; /* 오류수(errors)를 1 증가시킴 */
        UnloadImage(im);
    }
    fclose(report); /* 파일 스트림을 닫음 */
    snprintf(path, sizeof(path), "%s/uniform_alpha_review.png", directory);
    write_png(contact, path);
    UnloadImage(contact); /* CPU 이미지 메모리를 해제함 */
    printf("UNIFORM MASK: affected=%d errors=%d apply=%d\n", shown, errors, apply);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
