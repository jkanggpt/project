/* test_current_save.c — 현재 스키마의 반복 보존·손상·미지원 입력 거부 */
#include "expansion.h"
#include "mem.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static World *new_world(void) { /* 월드 처리를 생성함 */
    CoreNewGameParams p = {0};
    World *w = NULL; /* 월드(w): 초기값으로 널 포인터 이용 */
    p.seed = 42;
    p.ruleset = 1;
    strcpy(p.castle_name, u8"현재 저장 검사"); /* 널 문자를 포함해 문자열을 복사함 */
    if (core_create(&p, NULL, &w) != CORE_OK)
        return NULL;
    return w; /* 월드(w) 반환 */
}
static uint32_t reference_crc(const char *text, size_t size) { /* reference_crc 함수의 처리 범위를 정의함 */
    uint32_t crc = UINT32_MAX; /* 검사합(crc): 초기값으로 uint32 최댓값(UINT32_MAX) 이용 */
    for (size_t i = 0; i < size; i++) {
        crc ^= (unsigned char)text[i];
        for (int b = 0; b < 8; b++) /* int b = 0부터 b < 8 동안 반복함 */
            crc = (crc >> 1) ^ ((0u - (crc & 1u)) & UINT32_C(0xedb88320));
    }
    return ~crc; /* ~crc 반환 */
}
static char *read_file(const char *path, size_t *size) { /* 파일 처리를 읽음 */
    FILE *f = fopen(path, "rb"); /* 파일 스트림(f): 초기값으로 연 파일 스트림 이용 */
    if (!f)
        return NULL;
    if (fseek(f, 0, SEEK_END)) { /* fseek(f, 0, SEEK_END) 조건에 따라 분기함 */
        fclose(f);
        return NULL; /* 널 포인터 반환 */
    }
    long n = ftell(f);
    if (n < 0 || fseek(f, 0, SEEK_SET)) { /* n < 0 || fseek(f, 0, SEEK_SET) 조건에 따라 분기함 */
        fclose(f);
        return NULL; /* 널 포인터 반환 */
    }
    char *text = malloc((size_t)n + 1);
    if (!text) { /* 문자열(text) 중 0 또는 널인 값이 있는지 확인함 */
        fclose(f);
        return NULL; /* 널 포인터 반환 */
    }
    if (fread(text, 1, (size_t)n, f) != (size_t)n) {
        free(text); /* 문자열(text)의 동적 메모리를 해제함 */
        fclose(f);
        return NULL; /* 널 포인터 반환 */
    }
    fclose(f);
    text[n] = 0; /* text[n]: 0 저장 */
    *size = (size_t)n;
    return text; /* 문자열(text) 반환 */
}
static int write_file(const char *path, const char *bytes, size_t size) { /* 파일 처리를 기록함 */
    FILE *f = fopen(path, "wb"); /* 파일 스트림(f): 초기값으로 연 파일 스트림 이용 */
    if (!f)
        return 0;
    int ok = fwrite(bytes, 1, size, f) == size; /* 성공여부(ok): 초기값으로 fwrite(bytes, 1, size, f) == size 이용 */
    if (fclose(f))
        ok = 0;
    return ok; /* 성공여부(ok) 반환 */
}
static void remove_slot(const char *path) { /* 슬롯 처리를 제거함 */
    char backup[128]; /* backup[128] 저장 공간을 선언함 */
    remove(path);
    snprintf(backup, sizeof(backup), "%s.bak", path);
    remove(backup); /* 지정 경로의 파일을 제거함 */
}
void test_current_save_cycles(void) { /* test_current_save_cycles의 회귀 검증 절차를 정의함 */
    World *world = new_world(); /* 월드(world): 초기값으로 new_world 반환값 이용 */
    CHECK(world);
    const char *path = "current_cycles.sav";
    remove_slot(path); /* 슬롯 처리를 제거함 (remove_slot) */
    for (int i = 0; i < 1000; i++) {
        if (i % 100 == 0)
            CHECK_EQ(core_tick(world, 1), CORE_OK); /* core_tick(world, 1)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        long blocks = mem_test_live_blocks();
        uint64_t before = 0, after = 0;
        World *copy = NULL; /* 월드(copy): 초기값으로 널 포인터 이용 */
        int32_t line = 0;
        CHECK_EQ(core_state_hash(world, &before), CORE_OK);
        CHECK_EQ(core_save(world, path), CORE_OK); /* core_save(world, path)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(core_load(path, NULL, &copy, &line), CORE_OK);
        CHECK(copy);
        CHECK_EQ(core_state_hash(copy, &after), CORE_OK); /* core_state_hash(copy, &after)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(before, after);
        CHECK_EQ(core_validate(copy), 0);
        core_destroy(copy); /* 월드와 소유 메모리를 해제함 */
        CHECK_EQ(mem_test_live_blocks(), blocks);
        if (i == 0 || i == 99 || i == 999)
            printf("current save cycles=%d hash=%llu\n", i + 1, (unsigned long long)before); /* 콘솔에 서식 문자열을 출력함 */
    }
    core_destroy(world);
    remove_slot(path); /* 슬롯 처리를 제거함 (remove_slot) */
}
void test_current_save_unsupported(void) { /* test_current_save_unsupported의 회귀 검증 절차를 정의함 */
    World *world = new_world(); /* 월드(world): 초기값으로 new_world 반환값 이용 */
    CHECK(world);
    uint64_t before = 0, after = 0;
    CHECK_EQ(core_state_hash(world, &before), CORE_OK); /* core_state_hash(world, &before)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    const char *path = "unsupported_schema.sav";
    for (int schema = 0; schema <= CORE_SAVE_VERSION + 1; schema++) {
        if (schema == CORE_SAVE_VERSION || schema == 16 || schema == 17) /* schema == CORE_SAVE_VERSION || schema == 16 || schema == 17 조건에 따라 분기함 */
            continue;
        char header[64];
        snprintf(header, sizeof(header), "MAGICCASTLE_SAVE %d\n", schema); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        CHECK(write_file(path, header, strlen(header)));
        World *copy = NULL;
        int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
        CHECK_EQ(core_load(path, NULL, &copy, &line), CORE_ERR_VERSION);
        CHECK(copy == NULL);
        CHECK_EQ(line, 1); /* 줄(line)의 기대값 1 일치 여부를 검사함 */
        CoreSaveInfoView info;
        CHECK_EQ(core_peek_save(path, NULL, &info), CORE_ERR_VERSION);
        CHECK_EQ(info.version, schema); /* info의 version의 기대값 저장스키마(schema) 일치 여부를 검사함 */
        CHECK_EQ(core_state_hash(world, &after), CORE_OK);
        CHECK_EQ(before, after); /* 이전(before)의 기대값 이후(after) 일치 여부를 검사함 */
    }
    core_destroy(world);
    remove_slot(path); /* 슬롯 처리를 제거함 (remove_slot) */
}
void test_current_save_integrity(void) { /* test_current_save_integrity의 회귀 검증 절차를 정의함 */
    CHECK_EQ(reference_crc("123456789", 9), UINT32_C(0xcbf43926)); /* reference_crc("123456789", 9)의 기대값 UINT32_C 반환값 일치 여부를 검사함 */
    World *world = new_world();
    CHECK(world);
    const char *good = "integrity_current.sav", *bad = "invalid_current.sav"; /* good: 초기값으로 "integrity_current.sav", *bad = "invalid_current.sav" 이용 */
    CHECK_EQ(core_save(world, good), CORE_OK);
    size_t size = 0;
    char *text = read_file(good, &size); /* 문자열(text): 초기값으로 read_file 반환값 이용 */
    CHECK(text);
    uint64_t before = 0, after = 0;
    CHECK_EQ(core_state_hash(world, &before), CORE_OK); /* core_state_hash(world, &before)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    char *seed = strstr(text, "seed=42");
    CHECK(seed);
    seed[6] = '3'; /* seed[6]: '3' 저장 */
    CHECK(write_file(bad, text, size));
    World *copy = NULL;
    int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */
    CHECK_EQ(core_load(bad, NULL, &copy, &line), CORE_ERR_FORMAT);
    CHECK(copy == NULL);
    CHECK_EQ(core_state_hash(world, &after), CORE_OK); /* core_state_hash(world, &after)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(before, after);
    CHECK(write_file(bad, text, size - 1));
    CHECK_EQ(core_load(bad, NULL, &copy, &line), CORE_ERR_FORMAT); /* core_load(bad, NULL, &copy, &line)의 기대값 코어 err 서식(CORE_ERR_FORMAT) 일치 여부를 검사함 */
    CHECK(copy == NULL);
    free(text);
    text = read_file(good, &size); /* 문자열(text): read_file 반환값 저장 */
    CHECK(text);
    /* 체크섬은 올바르지만 필수 타일 하나가 없는 파일도 거부합니다. */
    char *tile = strstr(text, "\ntile=0,");
    CHECK(tile);
    tile++; /* 타일(tile)를 1 증가시킴 */
    char *end = strchr(tile, '\n');
    CHECK(end);
    end++; /* 끝점(end)를 1 증가시킴 */
    memmove(tile, end, strlen(end) + 1);
    char *footer = strstr(text, "MAGICCASTLE_CHECKSUM ");
    CHECK(footer); /* footer 조건이 참인지 검사함 */
    size_t payload = (size_t)(footer - text);
    uint32_t crc = reference_crc(text, payload);
    snprintf(footer, strlen(footer) + 1, "MAGICCASTLE_CHECKSUM %020llu %08x\n", (unsigned long long)payload, /* 버퍼 한도 안에서 서식 문자열을 만듦 */
             (unsigned)crc);
    CHECK(write_file(bad, text, strlen(text)));
    CHECK_EQ(core_load(bad, NULL, &copy, &line), CORE_ERR_FORMAT); /* core_load(bad, NULL, &copy, &line)의 기대값 코어 err 서식(CORE_ERR_FORMAT) 일치 여부를 검사함 */
    CHECK(copy == NULL);
    CHECK(line > 1);
    CHECK_EQ(core_load(good, NULL, &copy, &line), CORE_OK); /* core_load(good, NULL, &copy, &line)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(copy);
    CHECK_EQ(core_state_hash(copy, &after), CORE_OK);
    CHECK_EQ(before, after); /* 이전(before)의 기대값 이후(after) 일치 여부를 검사함 */
    core_destroy(copy);
    core_destroy(world);
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
    remove_slot(good);
    remove_slot(bad); /* 슬롯 처리를 제거함 (remove_slot) */
}
