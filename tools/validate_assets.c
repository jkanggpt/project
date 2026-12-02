/* validate_assets.c — JSON 정본에서 생성된 목록 전체를 GPU 없이 검사합니다. */
#include "assets_index.h"
#include "raylib.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
static uint32_t checksum(const unsigned char *data, int size) { /* 검사합 관련 처리를 수행함 */
    uint32_t crc = UINT32_MAX;
    for (int i = 0; i < size; i++) { /* int i = 0부터 i < size 동안 반복함 */
        crc ^= data[i];
        for (int bit = 0; bit < 8; bit++)
            crc = (crc >> 1) ^ ((0u - (crc & 1u)) & UINT32_C(0xedb88320)); /* 검사합(crc): (crc >> 1) ^ ((0u - (crc & 1u)) & UINT32_C(0xedb88320)) 저장 */
    }
    return ~crc; /* ~crc 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    if (!game_arguments(&args, argc, argv))
        return 2;
    const char *directory = args.count > 1 ? args.values[1] : "game/assets"; /* 폴더(directory): 초기값으로 args.count > 1 ? args.values[1] : "game/assets" 이용 */
    int errors = 0;
    SetTraceLogLevel(LOG_WARNING);
    for (int i = 0; i < CASTLE_ASSET_COUNT; i++) { /* int i = 0부터 i < CASTLE_ASSET_COUNT 동안 반복함 */
        const CastleAssetRecord *record = &CASTLE_ASSETS[i];
        char path[GAME_PATH_BYTES];
        int size = 0; /* 크기(size): 초기값으로 0 이용 */
        if (!game_join_path(path, sizeof(path), directory, record->path)) {
            errors++;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        unsigned char *bytes = game_read_bytes(path, &size);
        if (!bytes || size <= 0) { /* !bytes || size <= 0 조건에 따라 분기함 */
            fprintf(stderr, "Missing asset: %s (%s)\n", record->id, record->path);
            free(bytes);
            errors++; /* 오류수(errors)를 1 증가시킴 */
            continue;
        }
        if (checksum(bytes, size) != record->crc) { /* checksum(bytes, size) != record->crc 조건에 따라 분기함 */
            fprintf(stderr, "Changed asset: %s\n", record->path);
            errors++; /* 오류수(errors)를 1 증가시킴 */
        }
        if (!strcmp(record->kind, "texture")) {
            Image image = LoadImageFromMemory(".png", bytes, size); /* 이미지(image): 초기값으로 디코딩한 이미지 이용 */
            if (!image.data || image.width != record->width || image.height != record->height ||
                record->columns < 1 || record->rows < 1 || image.width % record->columns ||
                image.height % record->rows) { /* if의 조건식에 image.height % record->rows) { 항목을 결합함 */
                fprintf(stderr, "Invalid image geometry: %s\n", record->path);
                errors++; /* 오류수(errors)를 1 증가시킴 */
            }
            if (image.data)
                UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
        } else if (!strcmp(record->kind, "audio")) {
            Wave wave = LoadWaveFromMemory(".ogg", bytes, size);
            if (!wave.data) { /* wave의 데이터(data) 값이 비어 있는지 확인함 */
                fprintf(stderr, "Invalid sound: %s\n", record->path);
                errors++; /* 오류수(errors)를 1 증가시킴 */
            }
            if (wave.data)
                UnloadWave(wave); /* UnloadWave 함수를 호출함 */
        }
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    }
    printf("ASSETS CHECK: checked=%d errors=%d\n", CASTLE_ASSET_COUNT, errors);
    game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
    return errors ? 1 : 0;
}
