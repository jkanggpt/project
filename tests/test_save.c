/*
 * test_save.c — 저장/불러오기: 왕복 해시, .bak, 한글 경로, 망가진 파일 (퍼징), 메모리 부족,
 *               슬롯 목록용 요약(core_peek_save), 성채 이름 검사
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

#include "mem.h"
#include "platform.h"
#include "rng.h" /* rng.h의 선언을 이용함 */
#include "save.h"
#include "test_town.h"
#include "test_util.h" /* test_util.h의 선언을 이용함 */
#include "world.h"

static uint64_t hash_of(const CoreWorld *world) { /* 해시 of 관련 처리를 수행함 */
    uint64_t hash = 0; /* 해시(hash): 초기값으로 0 이용 */
    (void)core_state_hash(world, &hash);
    return hash; /* 해시(hash) 반환 */
}

/* 시간을 조금 진행하고 자원을 바꾼 월드 (기본값만 저장되는 실수를 잡기 위해) */
static CoreWorld *make_played_world(int32_t seed) { /* played 월드 처리를 생성함 */
    CoreWorld *world = test_make_world(seed, CORE_DIFF_HARSH);
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return NULL;
    }
    /* 걷기 도착을 알려 주며 진행 (알리지 않으면 아무도 밥을 먹지 못해 모두 떠나고 패배함) */
    test_keep_alive(world);
    (void)test_run(world, 1000);
    test_keep_alive(world); /* 영주관 생존여부 처리에 test_keep_alive 함수를 이용함 */
    world->bank.amount[CORE_RES_GOLD] = 12345;
    world->bank.amount[CORE_RES_HERBS] = 7;
    return world; /* 월드(world) 반환 */
}

static void remove_save_files(const char *path) { /* 저장 files 처리를 제거함 */
    char buffer[512]; /* buffer[512] 저장 공간을 선언함 */
    (void)platform_remove_file(path);
    snprintf(buffer, sizeof(buffer), "%s.bak", path);
    (void)platform_remove_file(buffer); /* 한글 경로의 파일을 제거함 */
    snprintf(buffer, sizeof(buffer), "%s.tmp", path);
    (void)platform_remove_file(buffer); /* 한글 경로의 파일을 제거함 */
}

void test_save_roundtrip_same_hash(void) { /* test_save_roundtrip_same_hash의 회귀 검증 절차를 정의함 */
    const char *path = "roundtrip.sav"; /* 경로(path): 초기값으로 "roundtrip.sav" 이용 */
    CoreWorld *world = make_played_world(2024);
    CoreWorld *loaded = NULL;
    CoreSummaryView a; /* 월드 요약(a) 저장 공간을 선언함 */
    CoreSummaryView b;
    int32_t line = -1;

    CHECK(world != NULL); /* world != NULL 조건이 참인지 검사함 */
    remove_save_files(path);
    CHECK_EQ(core_save(world, path), CORE_OK);
    CHECK(!platform_file_exists("roundtrip.sav.tmp")); /* !platform_file_exists("roundtrip.sav.tmp") 조건이 참인지 검사함 */
    CHECK_EQ(core_load(path, NULL, &loaded, &line), CORE_OK);
    CHECK(loaded != NULL);
    CHECK_EQ(line, 0); /* 줄(line)의 기대값 0 일치 여부를 검사함 */
    CHECK(hash_of(world) == hash_of(loaded));
    CHECK_EQ(core_validate(loaded), 0);
    CHECK_EQ(core_get_summary(world, &a), CORE_OK); /* core_get_summary(world, &a)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_get_summary(loaded, &b), CORE_OK);
    /* cost_grid_rev 는 "바뀌었는지" 알리는 수정 번호라 저장하지 않습니다 */
    a.cost_grid_rev = 0;
    b.cost_grid_rev = 0;
    CHECK(memcmp(&a, &b, sizeof(a)) == 0); /* memcmp(&a, &b, sizeof(a)) == 0 조건이 참인지 검사함 */

    /* 불러온 뒤에도 같은 미래가 나와야 합니다 (난수 상태까지 저장되었는지) */
    CHECK(test_run(world, 500));
    CHECK(test_run(loaded, 500));
    if (hash_of(world) != hash_of(loaded)) { /* hash_of(world) != hash_of(loaded) 조건에 따라 분기함 */
        core_save(world, "future_original.sav");
        core_save(loaded, "future_loaded.sav"); /* 현재 월드를 검사합과 함께 원자적으로 저장함 */
    }
    CHECK(hash_of(world) == hash_of(loaded));
    CHECK(rng_next(&world->rng) == rng_next(&loaded->rng)); /* rng_next(&world->rng) == rng_next(&loaded->rng) 조건이 참인지 검사함 */

    core_destroy(world);
    core_destroy(loaded);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
}

void test_save_keeps_backup(void) { /* test_save_keeps_backup의 회귀 검증 절차를 정의함 */
    const char *path = "backup.sav"; /* 경로(path): 초기값으로 "backup.sav" 이용 */
    CoreWorld *world = make_played_world(5);
    CoreWorld *loaded = NULL;
    uint64_t first_hash; /* 첫값 해시(first_hash) 저장 공간을 선언함 */

    CHECK(world != NULL);
    remove_save_files(path);
    CHECK_EQ(core_save(world, path), CORE_OK); /* core_save(world, path)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(!platform_file_exists("backup.sav.bak")); /* 처음 저장할 때는 백업할 것이 없음 */
    first_hash = hash_of(world);

    CHECK_EQ(core_tick(world, 10), CORE_OK);
    CHECK_EQ(core_save(world, path), CORE_OK); /* core_save(world, path)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK(platform_file_exists("backup.sav.bak"));

    /* .bak 은 이전 상태, 본 파일은 새 상태 */
    CHECK_EQ(core_load("backup.sav.bak", NULL, &loaded, NULL), CORE_OK);
    CHECK(hash_of(loaded) == first_hash);
    core_destroy(loaded); /* 월드와 소유 메모리를 해제함 */
    CHECK_EQ(core_load(path, NULL, &loaded, NULL), CORE_OK);
    CHECK(hash_of(loaded) == hash_of(world));
    core_destroy(loaded); /* 월드와 소유 메모리를 해제함 */
    core_destroy(world);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
}

void test_save_korean_path(void) { /* test_save_korean_path의 회귀 검증 절차를 정의함 */
    /* Windows 사용자 폴더에 한글이 있는 경우를 흉내 냅니다 (Windows CI 에서 _wfopen/MoveFileExW 경로를 확인)
     */
    const char *dir = u8"세이브_폴더";
    const char *path = u8"세이브_폴더/바람언덕 성채.sav";
    CoreWorld *world = make_played_world(31); /* 월드(world): 초기값으로 make_played_world 반환값 이용 */
    CoreWorld *loaded = NULL;
    CoreSummaryView summary;

    CHECK(world != NULL); /* world != NULL 조건이 참인지 검사함 */
    CHECK_EQ(world_set_name(world, u8"바람언덕 🏰 성채"), CORE_OK);
    CHECK_EQ(platform_make_dir(dir), 0);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
    CHECK_EQ(core_save(world, path), CORE_OK);
    CHECK_EQ(core_save(world, path), CORE_OK); /* 두 번째 저장: 대상이 있는 상태에서 바꿔치기 + .bak */
    CHECK(platform_file_exists(u8"세이브_폴더/바람언덕 성채.sav.bak"));
    CHECK_EQ(core_load(path, NULL, &loaded, NULL), CORE_OK);
    CHECK(hash_of(world) == hash_of(loaded)); /* hash_of(world) == hash_of(loaded) 조건이 참인지 검사함 */
    CHECK_EQ(core_get_summary(loaded, &summary), CORE_OK);
    CHECK(strcmp(summary.castle_name, u8"바람언덕 🏰 성채") == 0);
    core_destroy(world); /* 월드와 소유 메모리를 해제함 */
    core_destroy(loaded);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
}

void test_save_refuses_invalid_world(void) { /* test_save_refuses_invalid_world의 회귀 검증 절차를 정의함 */
    const char *path = "invalid.sav"; /* 경로(path): 초기값으로 "invalid.sav" 이용 */
    CoreWorld *world = test_make_world(4, CORE_DIFF_NORMAL);
    CHECK(world != NULL);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
    world->bank.amount[CORE_RES_WOOD] = -10;
    CHECK_EQ(core_save(world, path), CORE_ERR_INVALID_ARG);
    CHECK(!platform_file_exists(path)); /* !platform_file_exists(path) 조건이 참인지 검사함 */
    CHECK_EQ(core_save(world, "no_such_dir/x.sav"), CORE_ERR_INVALID_ARG);
    world->bank.amount[CORE_RES_WOOD] = 0;
    CHECK_EQ(core_save(world, "no_such_dir/x.sav"), CORE_ERR_FILE_OPEN); /* core_save(world, "no_such_dir/x.sav")의 기대값 코어 err 파일 열기(CORE_ERR_FILE_OPEN) 일치 여부를 검사함 */
    core_destroy(world);
}

void test_load_missing_file(void) { /* test_load_missing_file의 회귀 검증 절차를 정의함 */
    CoreWorld *loaded = (CoreWorld *)&loaded;
    int32_t line = 99;
    CHECK_EQ(core_load("definitely_missing.sav", NULL, &loaded, &line), CORE_ERR_FILE_OPEN); /* core_load("definitely_missing.sav", NULL, &loaded, &li…의 기대값 코어 err 파일 열기(CORE_ERR_FILE_OPEN) 일치 여부를 검사함 */
    CHECK(loaded == NULL);
    CHECK_EQ(line, 0); /* 줄(line)의 기대값 0 일치 여부를 검사함 */
}

/* 정상 세이브 파일 내용을 만들어 돌려줍니다 (free 필요) */
static char *make_valid_save_text(size_t *out_size) { /* 유효성 저장 문자열 처리를 생성함 */
    char path[128];
    CoreWorld *world = make_played_world(77); /* 월드(world): 초기값으로 make_played_world 반환값 이용 */
    char *data;
    snprintf(path, sizeof(path), "%s_source.sav", test_current_name());
    if (world == NULL) { /* world == NULL 조건에 따라 분기함 */
        return NULL;
    }
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
    if (core_save(world, path) != CORE_OK) {
        core_destroy(world);
        return NULL; /* 널 포인터 반환 */
    }
    core_destroy(world);
    data = test_read_file(path, out_size); /* 데이터(data): test_read_file 반환값 저장 */
    remove_save_files(path);
    return data; /* 데이터(data) 반환 */
}

/* text 를 파일로 쓰고 불러 봅니다. 결과 코드를 돌려줍니다 */
static int32_t load_text(const char *text, size_t size, int32_t *out_line) { /* 문자열 처리를 불러옴 */
    char path[128];
    CoreWorld *loaded = NULL; /* 월드(loaded): 초기값으로 널 포인터 이용 */
    int32_t rc;
    snprintf(path, sizeof(path), "%s_case.sav", test_current_name());
    if (!test_write_file(path, text, size)) { /* !test_write_file(path, text, size) 조건에 따라 분기함 */
        return 12345;
    }
    rc = core_load(path, NULL, &loaded, out_line); /* rc: 월드 불러오기 성공·실패 코드 저장 */
    if (rc == CORE_OK) {
        /* 망가뜨렸는데도 읽혔다면, 적어도 불변 조건은 지켜야 합니다 */
        if (core_validate(loaded) != 0) {
            rc = 54321; /* rc: 54321 저장 */
        }
        core_destroy(loaded);
    } else if (loaded != NULL) { /* 앞 조건이 아니면 loaded != NULL 조건에 따라 분기함 */
        rc = 99999; /* 실패했는데 월드를 돌려주면 안 됨 */
    }
    (void)platform_remove_file(path);
    return rc; /* rc 반환 */
}

/* text 안의 needle 을 replacement 로 한 번 바꾼 새 문자열 (free 필요) */
static char *replace_once(const char *text, const char *needle, const char *replacement) { /* replace_once 함수의 처리 범위를 정의함 */
    const char *at = strstr(text, needle);
    size_t prefix; /* prefix 저장 공간을 선언함 */
    size_t total;
    char *result;
    if (at == NULL) { /* at == NULL 조건에 따라 분기함 */
        return NULL;
    }
    prefix = (size_t)(at - text); /* prefix: (size_t)(at - text) 저장 */
    total = strlen(text) - strlen(needle) + strlen(replacement);
    result = (char *)malloc(total + 1);
    if (result == NULL) { /* result == NULL 조건에 따라 분기함 */
        return NULL;
    }
    memcpy(result, text, prefix); /* 문자열(text) 내용을 결과(result)로 복사함 */
    strcpy(result + prefix, replacement);
    strcat(result, at + strlen(needle));
    return result; /* 결과(result) 반환 */
}

void test_load_wrong_version(void) { /* test_load_wrong_version의 회귀 검증 절차를 정의함 */
    size_t size = 0; /* 크기(size): 초기값으로 0 이용 */
    char *text = make_valid_save_text(&size);
    char *changed;
    int32_t line = 0; /* 줄(line): 초기값으로 0 이용 */

    CHECK(text != NULL);
    CHECK_EQ(load_text(text, size, &line), CORE_OK);

    changed = replace_once(text, "MAGICCASTLE_SAVE 18", "MAGICCASTLE_SAVE 1899"); /* 변경여부(changed): replace_once 반환값 저장 */
    CHECK(changed != NULL);
    CHECK_EQ(load_text(changed, strlen(changed), &line), CORE_ERR_VERSION);
    CHECK_EQ(line, 1); /* 줄(line)의 기대값 1 일치 여부를 검사함 */
    free(changed);

    changed = replace_once(text, "MAGICCASTLE_SAVE 18", "SOMETHING_ELSE 2");
    CHECK(changed != NULL); /* changed != NULL 조건이 참인지 검사함 */
    CHECK_EQ(load_text(changed, strlen(changed), &line), CORE_ERR_FORMAT);
    free(changed);

    /* 체크섬이 있는 현재 파일은 수동 줄바꿈 변환도 손상으로 거부합니다. */
    {
        size_t i;
        size_t j = 0; /* j: 초기값으로 0 이용 */
        char *crlf = (char *)malloc(size * 2 + 1);
        CHECK(crlf != NULL);
        for (i = 0; i < size; i++) { /* i = 0부터 i < size 동안 반복함 */
            if (text[i] == '\n') {
                crlf[j++] = '\r'; /* crlf[j++]: '\r' 저장 */
            }
            crlf[j++] = text[i]; /* crlf[j++]: text[i] 저장 */
        }
        CHECK_EQ(load_text(crlf, j, &line), CORE_ERR_FORMAT);
        free(crlf); /* crlf의 동적 메모리를 해제함 */
    }
    CHECK_EQ(load_text("", 0, &line), CORE_ERR_FORMAT);
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
}

static uint32_t current_crc(const char *text, size_t size) { /* 현재 CRC 관련 처리를 수행함 */
    uint32_t c = UINT32_MAX; /* c: 초기값으로 uint32 최댓값(UINT32_MAX) 이용 */
    for (size_t i = 0; i < size; i++) {
        c ^= (unsigned char)text[i];
        for (int bit = 0; bit < 8; bit++) /* int bit = 0부터 bit < 8 동안 반복함 */
            c = (c >> 1) ^ ((0u - (c & 1u)) & UINT32_C(0xedb88320));
    }
    return ~c; /* ~c 반환 */
}
/* 의미상 손상 검사도 CRC를 통과시켜 실제 필드 파서까지 검사합니다. */
static void refresh_crc(char *text) { /* CRC 처리를 갱신함 */
    char *footer = strstr(text, "MAGICCASTLE_CHECKSUM ");
    if (!footer) /* footer 중 0 또는 널인 값이 있는지 확인함 */
        return;
    size_t size = (size_t)(footer - text), available = strlen(footer) + 1;
    uint32_t crc = current_crc(text, size); /* 검사합(crc): 초기값으로 current_crc 반환값 이용 */
    snprintf(footer, available, "MAGICCASTLE_CHECKSUM %020llu %08x\n", (unsigned long long)size,
             (unsigned)crc); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
}

void test_load_rejects_bad_values(void) { /* test_load_rejects_bad_values의 회귀 검증 절차를 정의함 */
    /* 바꿀 문자열 → 기대하는 결과 */
    static const char *const CASES[][2] = {
        {"difficulty=2", "difficulty=3"},
        {"difficulty=2", "difficulty=-1"}, /* {"difficulty: 2", "difficulty=-1"} 저장 */
        {"difficulty=2", "difficulty= 2"},
        {"difficulty=2", "difficulty=2x"},
        {"difficulty=2", "difficulty=99999999999999999999"}, /* {"difficulty: 2", "difficulty=99999999999999999999"} 저장 */
        {"seed=77", "seed=-77"},
        {"keep=80,80", "keep=0,0"},
        {"keep=80,80", "keep=48"}, /* {"keep: 80,80", "keep=48"} 저장 */
        {"tick=", "tick=-"},
        {"capacity=250", "capacity=0"},
        {"gold=12345", "gold=-1"}, /* {"gold: 12345", "gold=-1"} 저장 */
        {"herbs=7", "herbs=1000000001"}, /* 저장 한도를 넘음 → 불변 조건 검사에서 걸림 */
        {"size=160,160", "size=96,95"},
        {"size=160,160", "size=10,10"},
        {"[clock]", "[clock2]"}, /* 순서에 맞춰 {"[clock]", "[clock2]"} 초기 데이터를 배치함 */
        {"[rng]", "[meta]"},
        {"inc=", "inc=zz"},
        {"[end]", "[end]\nextra=1"}, /* {"[end]", "[end]\nextra: 1"} 저장 */
        {"[end]", ""},
        {"name=", "name=\x01"},
        {"name=", "unknown=1\nname="}, /* {"name: ", "unknown=1\nname="} 저장 */
        {"difficulty=2", "difficulty=2\ndifficulty=2"},
        {"row=", "row=?"},
        {"guide=0,0,0", "guide=2,0,0"},  /* 켜짐은 0/1 */
        {"guide=0,0,0", "guide=0,3,0"},  /* 꺼졌는데 단계가 있음 */
        {"guide=0,0,0", "guide=1,99,0"}, /* 없는 단계 */
        {"guide=0,0,0", "guide=1,2,7"},  /* 예약 칸은 0 */
        {"guide=0,0,0", "guide=1,2"},
        {"guide=0,0,0", ""}, /* 스키마 14 의 필수 키 */
    };
    size_t size = 0;
    char *text = make_valid_save_text(&size); /* 문자열(text): 초기값으로 make_valid_save_text 반환값 이용 */
    size_t i;

    CHECK(text != NULL);
    for (i = 0; i < sizeof(CASES) / sizeof(CASES[0]); i++) { /* i = 0부터 i < sizeof(CASES) / sizeof(CASES[0]) 동안 반복함 */
        int32_t line = 0;
        int32_t rc;
        char *changed = replace_once(text, CASES[i][0], CASES[i][1]); /* 변경여부(changed): 초기값으로 replace_once 반환값 이용 */
        if (changed == NULL) {
            fprintf(stderr, "  case %u: pattern not found: %s\n", (unsigned)i, CASES[i][0]);
            CHECK(changed != NULL); /* changed != NULL 조건이 참인지 검사함 */
        }
        refresh_crc(changed);
        rc = load_text(changed, strlen(changed), &line); /* rc: load_text 반환값 저장 */
        if (rc != CORE_ERR_FORMAT) {
            fprintf(stderr, "  case %u (%s -> %s): rc=%d\n", (unsigned)i, CASES[i][0], CASES[i][1], (int)rc); /* 지정 스트림에 서식 문자열을 기록함 */
        }
        free(changed);
        CHECK_EQ(rc, CORE_ERR_FORMAT); /* rc의 기대값 코어 err 서식(CORE_ERR_FORMAT) 일치 여부를 검사함 */
    }
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
}

void test_load_truncated_files(void) { /* test_load_truncated_files의 회귀 검증 절차를 정의함 */
    size_t size = 0; /* 크기(size): 초기값으로 0 이용 */
    char *text = make_valid_save_text(&size);
    size_t length;
    size_t step; /* 단계(step) 저장 공간을 선언함 */
    long baseline = mem_test_live_blocks();

    CHECK(text != NULL);
    step = size / 300 + 1; /* 단계(step): size / 300 + 1 저장 */
    for (length = 0; length < size; length += step) {
        int32_t line = 0;
        int32_t rc = load_text(text, length, &line); /* rc: 초기값으로 load_text 반환값 이용 */
        /* 체크섬 푸터가 조금이라도 잘린 파일은 거부합니다. */
        if (length >= size - 1) {
            CHECK(rc == CORE_ERR_FORMAT);
        } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            CHECK(rc == CORE_ERR_FORMAT);
        }
        CHECK_EQ(mem_test_live_blocks(), baseline); /* mem_test_live_blocks()의 기대값 baseline 일치 여부를 검사함 */
    }
    CHECK_EQ(load_text(text, size - 1, NULL), CORE_ERR_FORMAT);
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
}

void test_load_garbled_files(void) { /* test_load_garbled_files의 회귀 검증 절차를 정의함 */
    size_t size = 0; /* 크기(size): 초기값으로 0 이용 */
    char *text = make_valid_save_text(&size);
    char *copy;
    Rng rng; /* 난수 상태(rng) 저장 공간을 선언함 */
    int round;
    int rejected = 0;
    long baseline = mem_test_live_blocks(); /* baseline: 초기값으로 mem_test_live_blocks 반환값 이용 */

    CHECK(text != NULL);
    copy = (char *)malloc(size);
    CHECK(copy != NULL); /* copy != NULL 조건이 참인지 검사함 */
    rng_seed(&rng, 2026u, 11u);
    for (round = 0; round < 400; round++) {
        int flips = rng_range(&rng, 1, 8); /* flips: 초기값으로 양끝을 포함한 범위 난수 이용 */
        int f;
        int32_t rc;
        memcpy(copy, text, size); /* 문자열(text) 내용을 복사(copy)로 복사함 */
        for (f = 0; f < flips; f++) {
            size_t at = (size_t)rng_range(&rng, 0, (int32_t)size - 1);
            /* 아무 바이트나 넣습니다: '\0', 줄바꿈, 잘못된 UTF-8 까지 */
            copy[at] = (char)rng_range(&rng, 0, 255);
        }
        rc = load_text(copy, size, NULL); /* rc: load_text 반환값 저장 */
        CHECK(rc == CORE_OK || rc == CORE_ERR_FORMAT || rc == CORE_ERR_VERSION);
        if (rc != CORE_OK) {
            rejected++; /* rejected를 1 증가시킴 */
        }
        CHECK_EQ(mem_test_live_blocks(), baseline); /* mem_test_live_blocks()의 기대값 baseline 일치 여부를 검사함 */
    }
    CHECK(rejected > 300); /* 거의 모든 경우가 거부되어야 함 */

    /* 아주 긴 줄 (줄 길이 제한) */
    {
        size_t big = 20000;
        char *line = (char *)malloc(big); /* 줄(line): 초기값으로 할당한 메모리 포인터 이용 */
        CHECK(line != NULL);
        memset(line, 'A', big);
        memcpy(line, "MAGICCASTLE_SAVE 18\nrow=", 23); /* "MAGICCASTLE_SAVE 18\nrow=" 내용을 줄(line)로 복사함 */
        CHECK_EQ(load_text(line, big, NULL), CORE_ERR_FORMAT);
        free(line); /* 줄(line)의 동적 메모리를 해제함 */
    }
    free(copy);
    free(text); /* 문자열(text)의 동적 메모리를 해제함 */
}

void test_load_out_of_memory_is_clean(void) { /* test_load_out_of_memory_is_clean의 회귀 검증 절차를 정의함 */
    const char *path = "oom.sav"; /* 경로(path): 초기값으로 "oom.sav" 이용 */
    CoreWorld *world = make_played_world(9);
    long baseline;
    long fail_after; /* fail 이후(fail_after) 저장 공간을 선언함 */
    int succeeded = 0;

    CHECK(world != NULL);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
    CHECK_EQ(core_save(world, path), CORE_OK);
    baseline = mem_test_live_blocks();
    for (fail_after = 0; fail_after < 50 && !succeeded; fail_after++) { /* fail_after = 0부터 fail_after < 50 && !succeeded 동안 반복함 */
        CoreWorld *loaded = NULL;
        int32_t rc;
        mem_test_fail_after(fail_after); /* 메모리 검사 fail 이후 처리에 mem_test_fail_after 함수를 이용함 */
        rc = core_load(path, NULL, &loaded, NULL);
        mem_test_fail_after(-1);
        if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
            CHECK(hash_of(loaded) == hash_of(world));
            core_destroy(loaded);
            succeeded = 1; /* succeeded: 1 저장 */
        } else {
            CHECK_EQ(rc, CORE_ERR_OUT_OF_MEMORY);
            CHECK(loaded == NULL); /* loaded == NULL 조건이 참인지 검사함 */
        }
        CHECK_EQ(mem_test_live_blocks(), baseline); /* mem_test_live_blocks()의 기대값 baseline 일치 여부를 검사함 */
    }
    CHECK(succeeded);

    /* 저장 중 메모리 부족: 기존 파일은 그대로 */
    mem_test_fail_after(0);
    CHECK_EQ(core_save(world, path), CORE_ERR_OUT_OF_MEMORY);
    mem_test_fail_after(-1); /* 메모리 검사 fail 이후 처리에 mem_test_fail_after 함수를 이용함 */
    {
        CoreWorld *loaded = NULL;
        CHECK_EQ(core_load(path, NULL, &loaded, NULL), CORE_OK); /* core_load(path, NULL, &loaded, NULL)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        core_destroy(loaded);
    }
    core_destroy(world); /* 월드와 소유 메모리를 해제함 */
    remove_save_files(path);
}

void test_save_peek_summarizes_slot(void) { /* test_save_peek_summarizes_slot의 회귀 검증 절차를 정의함 */
    const char *path = "peek_slot.sav";
    CoreWorld *world = make_played_world(41);
    CoreSummaryView summary; /* 월드 요약(summary) 저장 공간을 선언함 */
    CoreSaveInfoView info;

    CHECK(world != NULL);
    CHECK_EQ(world_set_name(world, u8"바람언덕 성채"), CORE_OK); /* world_set_name(world, u8"바람언덕 성채")의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    remove_save_files(path);
    CHECK_EQ(core_save(world, path), CORE_OK);
    CHECK_EQ(core_get_summary(world, &summary), CORE_OK); /* core_get_summary(world, &summary)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */

    CHECK_EQ(core_peek_save(path, NULL, &info), CORE_OK);
    CHECK_EQ(info.result, CORE_OK);
    CHECK_EQ(info.error_line, 0); /* info의 오류 줄(error_line)의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(info.version, CORE_SAVE_VERSION);
    CHECK_EQ(info.seed, summary.seed);
    CHECK_EQ(info.difficulty, CORE_DIFF_HARSH); /* info의 난이도(difficulty)의 기대값 코어 diff harsh(CORE_DIFF_HARSH) 일치 여부를 검사함 */
    CHECK_EQ(info.tick, summary.tick);
    CHECK_EQ(info.day, summary.day);
    CHECK_EQ(info.year, summary.year); /* info의 연도(year)의 기대값 summary의 연도(year) 일치 여부를 검사함 */
    CHECK_EQ(info.season, summary.season);
    CHECK_EQ(info.minute_of_day, summary.minute_of_day);
    CHECK_EQ(info.rank, summary.rank); /* info의 등급(rank)의 기대값 summary의 등급(rank) 일치 여부를 검사함 */
    CHECK_EQ(info.population, summary.population);
    CHECK_EQ(info.outcome, CORE_OUTCOME_NONE);
    CHECK(strcmp(info.castle_name, u8"바람언덕 성채") == 0); /* strcmp(info.castle_name, u8"바람언덕 성채") == 0 조건이 참인지 검사함 */

    /* 요약을 읽어도 파일과 지금 월드는 그대로 */
    CHECK_EQ(core_peek_save(path, NULL, &info), CORE_OK);
    CHECK_EQ(core_validate(world), 0);

    /* 없는 파일, 잘못된 인자 */
    CHECK_EQ(core_peek_save("no_such_slot.sav", NULL, &info), CORE_ERR_FILE_OPEN);
    CHECK_EQ(info.result, CORE_ERR_FILE_OPEN);
    CHECK_EQ(info.version, 0); /* info의 version의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(core_peek_save(path, NULL, NULL), CORE_ERR_NULL_ARG);
    CHECK_EQ(core_peek_save(NULL, NULL, &info), CORE_ERR_NULL_ARG);
    CHECK_EQ(info.result, CORE_ERR_NULL_ARG); /* info의 결과(result)의 기대값 코어 err null arg(CORE_ERR_NULL_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_peek_save("", NULL, &info), CORE_ERR_INVALID_ARG);

    core_destroy(world);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
}

void test_save_peek_broken_offers_backup(void) { /* test_save_peek_broken_offers_backup의 회귀 검증 절차를 정의함 */
    const char *path = "peek_broken.sav"; /* 경로(path): 초기값으로 "peek_broken.sav" 이용 */
    CoreWorld *world = make_played_world(43);
    CoreSaveInfoView info;
    CoreWorld *loaded = NULL; /* 월드(loaded): 초기값으로 널 포인터 이용 */
    size_t size = 0;
    char *text;
    char *changed; /* 변경여부(changed) 저장 공간을 선언함 */
    int32_t line = 0;

    CHECK(world != NULL);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
    CHECK_EQ(core_save(world, path), CORE_OK);
    CHECK_EQ(core_tick(world, 6), CORE_OK);
    CHECK_EQ(core_save(world, path), CORE_OK); /* 두 번째 저장: 첫 저장이 .bak 으로 남음 */

    /* 저장 도중 꺼진 것처럼 파일 뒤쪽 절반을 잃음 → 본 파일은 망가지고 .bak 은 멀쩡함 */
    text = test_read_file(path, &size);
    CHECK(text != NULL);
    CHECK(test_write_file(path, text, size / 2)); /* test_write_file(path, text, size / 2) 조건이 참인지 검사함 */
    CHECK_EQ(core_peek_save(path, NULL, &info), CORE_ERR_FORMAT);
    CHECK_EQ(info.result, CORE_ERR_FORMAT);
    CHECK_EQ(info.version, CORE_SAVE_VERSION); /* 첫 줄은 남아 있음 */
    CHECK(info.error_line >= 1);
    CHECK_EQ(core_load(path, NULL, &loaded, &line), CORE_ERR_FORMAT);
    CHECK(loaded == NULL); /* loaded == NULL 조건이 참인지 검사함 */
    CHECK_EQ(line, info.error_line);

    CHECK_EQ(core_peek_save("peek_broken.sav.bak", NULL, &info), CORE_OK);
    CHECK(info.tick > 0); /* info.tick > 0 조건이 참인지 검사함 */
    CHECK_EQ(core_load("peek_broken.sav.bak", NULL, &loaded, &line), CORE_OK);
    core_destroy(loaded);

    /* 다른 버전의 세이브: 버전 번호를 알려 줌 */
    changed = replace_once(text, "MAGICCASTLE_SAVE 18", "MAGICCASTLE_SAVE 4");
    CHECK(changed != NULL);
    CHECK(test_write_file(path, changed, strlen(changed))); /* test_write_file(path, changed, strlen(changed)) 조건이 참인지 검사함 */
    CHECK_EQ(core_peek_save(path, NULL, &info), CORE_ERR_VERSION);
    CHECK_EQ(info.version, 4);
    CHECK_EQ(info.error_line, 1); /* info의 오류 줄(error_line)의 기대값 1 일치 여부를 검사함 */
    free(changed);

    /* 세이브가 아닌 파일 */
    CHECK(test_write_file(path, "hello\n", 6));
    CHECK_EQ(core_peek_save(path, NULL, &info), CORE_ERR_FORMAT);
    CHECK_EQ(info.version, 0); /* info의 version의 기대값 0 일치 여부를 검사함 */

    free(text);
    core_destroy(world);
    remove_save_files(path); /* 저장 files 처리를 제거함 (remove_save_files) */
}

void test_castle_name_check(void) { /* test_castle_name_check의 회귀 검증 절차를 정의함 */
    char longest[CORE_NAME_BYTES]; /* longest[CORE_NAME_BYTES] 저장 공간을 선언함 */
    char too_long[CORE_NAME_BYTES + 1];
    memset(longest, 'a', sizeof(longest) - 1);
    longest[sizeof(longest) - 1] = '\0'; /* longest[sizeof(longest) - 1]: '\0' 저장 */
    memset(too_long, 'a', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';

    CHECK_EQ(core_check_castle_name(u8"바람언덕 성채"), CORE_OK); /* core_check_castle_name(u8"바람언덕 성채")의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    CHECK_EQ(core_check_castle_name("Castle 7"), CORE_OK);
    CHECK_EQ(core_check_castle_name(longest), CORE_OK);
    CHECK_EQ(core_check_castle_name(too_long), CORE_ERR_INVALID_ARG); /* core_check_castle_name(too_long)의 기대값 코어 err invalid arg(CORE_ERR_INVALID_ARG) 일치 여부를 검사함 */
    CHECK_EQ(core_check_castle_name(""), CORE_ERR_INVALID_ARG);
    CHECK_EQ(core_check_castle_name(u8"두 줄\n이름"), CORE_ERR_INVALID_ARG); /* 세이브는 한 줄에 값 하나 */
    CHECK_EQ(core_check_castle_name("\xff\xfe"), CORE_ERR_INVALID_ARG); /* 잘못된 UTF-8 */
    CHECK_EQ(core_check_castle_name("\xea\xb0"), CORE_ERR_INVALID_ARG); /* 잘린 한글 */
    CHECK_EQ(core_check_castle_name(NULL), CORE_ERR_NULL_ARG);
}
