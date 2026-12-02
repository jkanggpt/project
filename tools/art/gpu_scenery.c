/* 외부 그림 없이 보관한 픽셀 마스크와 팔레트로 여덟 변형을 만듭니다. */
#include "gpu_scenery.h"
#include "trace.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>

int art_gpu_scenery(const char *source, const char *output) { /* art_gpu_scenery 함수의 처리 범위를 정의함 */
    int size = 0, palette[18], version = 0; /* 크기(size): 초기값으로 0, palette[18], version = 0 이용 */
    unsigned char *bytes = art_read_bytes(source, &size);
    if (!bytes)
        return 1; /* 1 반환 */
    char *text = malloc((size_t)size + 1);
    if (!text) {
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
        return 1;
    }
    memcpy(text, bytes, (size_t)size); /* 바이트수(bytes) 내용을 문자열(text)로 복사함 */
    text[size] = 0;
    free(bytes);
    int consumed = 0; /* consumed: 초기값으로 0 이용 */
    int parsed =
        sscanf(text,
               "CASTLE_SCENERY %d GRASS %d %d %d %d %d %d %d %d %d " /* 순서에 맞춰 "CASTLE_SCENERY %d GRASS %d %d %d %d %d %d %d %d %d " 초기 데이터를 배치함 */
               "SMOKE %d %d %d %d %d %d %d %d %d MASK %n",
               &version, &palette[0], &palette[1], &palette[2], &palette[3], &palette[4], &palette[5],
               &palette[6], &palette[7], &palette[8], &palette[9], &palette[10], &palette[11], &palette[12], /* sscanf 호출의 후속 인자를 지정함: &palette[6], &palette[7], &palette[8], &palette[9], &palette[10], &pa… */
               &palette[13], &palette[14], &palette[15], &palette[16], &palette[17], &consumed);
    unsigned char mask[32][16] = {{0}};
    int error = parsed != 19 || version != 1; /* 오류(error): 초기값으로 parsed != 19 || version != 1 이용 */
    for (int i = 0; i < 18; i++)
        if (!error && (palette[i] < 0 || palette[i] > 255))
            error = 1; /* 오류(error): 1 저장 */
    const char *cursor = text + consumed;
    for (int y = 0; y < 32 && !error; y++) {
        if (cursor + 16 > text + size) { /* cursor + 16 > text + size 조건에 따라 분기함 */
            error = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        for (int x = 0; x < 16; x++) {
            char c = *cursor++; /* c: 초기값으로 *cursor++ 이용 */
            if (c != '.' && (c < '1' || c > '3')) {
                error = 1;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            mask[y][x] = c == '.' ? 0 : (unsigned char)(c - '0'); /* mask[y][x]: c == '.' ? 0 : (unsigned char)(c - '0') 저장 */
        }
        if (*cursor == '\r')
            cursor++; /* 커서(cursor)를 1 증가시킴 */
        if (*cursor != '\n' && *cursor != 0)
            error = 1;
        if (*cursor) /* *cursor 조건에 따라 분기함 */
            cursor++;
    }
    Image image = GenImageColor(128, 32, BLANK); /* 이미지(image): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    if (!image.data)
        error = 1;
    for (int kind = 0; kind < 2 && !error; kind++) /* int kind = 0부터 kind < 2 && !error 동안 반복함 */
        for (int variant = 0; variant < 8; variant++)
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++) { /* int x = 0부터 x < 16 동안 반복함 */
                    int sx = variant & 1 ? 15 - x : x, sy = y;
                    if (!kind)
                        sx += y < 10 ? (variant / 2) % 3 - 1 : 0; /* sx: y < 10 ? (variant / 2) % 3 - 1 : 0 더함 */
                    else if (variant & 2)
                        sy = 15 - y;
                    if (kind && (variant & 4)) { /* kind && (variant & 4) 조건에 따라 분기함 */
                        int swap = sx;
                        sx = sy;
                        sy = swap; /* sy: swap 저장 */
                    }
                    if (sx < 0 || sx >= 16)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    int level = mask[kind * 16 + sy][sx];
                    if (!level)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    int index = kind * 9 + (level - 1) * 3;
                    ((Color *)image.data)[(kind * 16 + y) * 128 + variant * 16 + x] =
                        (Color){(unsigned char)palette[index], (unsigned char)palette[index + 1], /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
                                (unsigned char)palette[index + 2], 255};
                }
    if (!error) { /* 오류(error) 중 0 또는 널인 값이 있는지 확인함 */
        char path[GAME_PATH_BYTES];
        int count = 0;
        unsigned char *png = ExportImageToMemory(image, ".png", &count); /* png: 초기값으로 ExportImageToMemory 반환값 이용 */
        error = !png || !game_join_path(path, sizeof(path), output, "scenery_masks.png") ||
                !art_write_bytes(path, png, (size_t)count);
        MemFree(png); /* raylib에서 할당한 메모리를 해제함 */
    }
    if (image.data)
        UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
    free(text);
    printf("GPU SCENERY ART: variants=8 errors=%d\n", error);
    return error; /* 오류(error) 반환 */
}
int art_gpu_contacts(const char *source, const char *output) { /* GPU 접점목록 관련 처리를 수행함 */
    int size = 0, version = 0, consumed = 0; /* 크기(size): 초기값으로 0, version = 0, consumed = 0 이용 */
    unsigned char *bytes = art_read_bytes(source, &size);
    if (!bytes)
        return 1; /* 1 반환 */
    char *text = malloc((size_t)size + 1);
    if (!text) {
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
        return 1;
    }
    memcpy(text, bytes, (size_t)size); /* 바이트수(bytes) 내용을 문자열(text)로 복사함 */
    text[size] = 0;
    free(bytes);
    int error = sscanf(text, "CASTLE_CONTACTS %d %n", &version, &consumed) != 1 || version != 1; /* 오류(error): 초기값으로 sscanf(text, "CASTLE_CONTACTS %d %n", &version, &consumed) != 1 || versio… 이용 */
    const char *cursor = text + consumed;
    Image image = GenImageColor(8, 1, BLANK);
    if (!image.data) /* image의 데이터(data) 값이 비어 있는지 확인함 */
        error = 1;
    for (int i = 0; i < 8 && !error; i++) {
        int kind = 0, strip = 0, depth = 0, lower = 0, count = 0; /* 종류(kind): 초기값으로 0, strip = 0, depth = 0, lower = 0, count = 0 이용 */
        if (sscanf(cursor, "%d %d %d %d %n", &kind, &strip, &depth, &lower, &count) != 4 || kind != i ||
            strip < 0 || strip > 153 || depth < 0 || depth > 24 || lower < 0 || lower > 8) {
            error = 1; /* 오류(error): 1 저장 */
            break;
        }
        cursor += count; /* 커서(cursor): 개수(count) 더함 */
        ((Color *)image.data)[i] =
            (Color){(unsigned char)strip, (unsigned char)depth, (unsigned char)lower, 255}; /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
    }
    if (!error) {
        char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
        int count = 0;
        unsigned char *png = ExportImageToMemory(image, ".png", &count);
        error = !png || !game_join_path(path, sizeof(path), output, "contact_policy.png") || /* 오류(error): !png || !game_join_path(path, sizeof(path), output, "contact_policy.png")… 저장 */
                !art_write_bytes(path, png, (size_t)count);
        MemFree(png); /* raylib에서 할당한 메모리를 해제함 */
    }
    if (image.data)
        UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
    free(text);
    printf("GPU CONTACT ART: kinds=8 errors=%d\n", error);
    return error; /* 오류(error) 반환 */
}
