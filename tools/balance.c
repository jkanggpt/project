/* balance.c — 시드·난이도별 CSV와 승급 중앙값. 시뮬레이터는 같은 프로세스에서 실행합니다. */
#include "castle_core.h"
#include "format.h"
#include "platform.h" /* platform.h의 선언을 이용함 */
#include "sim.h"
#include "storage.h"
#include <errno.h> /* errno.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static int number(const char *text, int min, int max, int *out) { /* number: 텍스트 필드를 정수로 읽음 */
    char *end;
    long value; /* 값(value) 저장 공간을 선언함 */
    errno = 0;
    value = strtol(text, &end, 10);
    if (!*text || *end || errno || value < min || value > max) /* !*text || *end || errno || value < min || value > max 조건에 따라 분기함 */
        return 0;
    *out = (int)value;
    return 1; /* 1 반환 */
}
static int compare(const void *a, const void *b) { /* compare 함수의 처리 범위를 정의함 */
    int x = *(const int *)a, y = *(const int *)b; /* 가로좌표(x): 초기값으로 *(const int *)a, y = *(const int *)b 이용 */
    return (x > y) - (x < y);
}
static int summarize(const char *path, int first[CORE_RANK_COUNT], int *outcome) { /* summarize 함수의 처리 범위를 정의함 */
    FILE *file = platform_fopen_utf8(path, "rb");
    char line[2048], *token;
    int rank_col = -1, outcome_col = -1, day_col = -1, column = 0; /* 등급 열(rank_col): 초기값으로 -1, outcome_col = -1, day_col = -1, column = 0 이용 */
    if (!file)
        return 0;
    memset(first, 0, CORE_RANK_COUNT * sizeof(int)); /* 첫값(first) 메모리를 0으로 채움 */
    *outcome = 0;
    if (!fgets(line, sizeof(line), file)) {
        fclose(file); /* 파일 스트림을 닫음 */
        return 0;
    }
    for (token = strtok(line, ",\r\n"); token; token = strtok(NULL, ",\r\n"), column++) { /* token = strtok(line, ",\r\n")부터 token 동안 반복함 */
        if (strcmp(token, "rank") == 0)
            rank_col = column;
        if (strcmp(token, "outcome") == 0) /* strcmp(token, "outcome") == 0 조건에 따라 분기함 */
            outcome_col = column;
        if (strcmp(token, "day") == 0)
            day_col = column; /* 일 열(day_col): 열(column) 저장 */
    }
    if (rank_col < 0 || outcome_col < 0 || day_col < 0) {
        fclose(file); /* 파일 스트림을 닫음 */
        return 0;
    }
    while (fgets(line, sizeof(line), file)) { /* fgets(line, sizeof(line), file)인 동안 반복함 */
        int rank = 0, day = 0;
        column = 0;
        for (token = strtok(line, ",\r\n"); token; token = strtok(NULL, ",\r\n"), column++) { /* token = strtok(line, ",\r\n")부터 token 동안 반복함 */
            if (column == rank_col && !number(token, 0, CORE_RANK_COUNT - 1, &rank)) {
                fclose(file);
                return 0; /* 0 반환 */
            }
            if (column == day_col && !number(token, 1, 100000, &day)) {
                fclose(file); /* 파일 스트림을 닫음 */
                return 0;
            }
            if (column == outcome_col && !number(token, 0, 2, outcome)) { /* column == outcome_col && !number(token, 0, 2, outcome) 조건에 따라 분기함 */
                fclose(file);
                return 0; /* 0 반환 */
            }
        }
        if (!day) { /* 일자(day) 중 0 또는 널인 값이 있는지 확인함 */
            fclose(file);
            return 0; /* 0 반환 */
        }
        while (rank > 0) {
            if (!first[rank]) /* !first[rank] 조건에 따라 분기함 */
                first[rank] = day;
            rank--; /* rank--를 1 감소시킴 */
        }
    }
    fclose(file); /* 파일 스트림을 닫음 */
    return 1;
}
static int run(int argc, char **argv) { /* run 함수의 처리 범위를 정의함 */
    static const char *const files[CORE_DATA_COUNT] = {"buildings.def", "traits.def",   "names.txt",
                                                       "enemies.def",   "research.def", "ranks.def"};
    int seeds = 16, days = 100, difficulty = -1, i, d, rc = 0; /* seeds: 초기값으로 16, days = 100, difficulty = -1, i, d, rc = 0 이용 */
    const char *data = NULL, *out = "build/reports/balance/overview";
    char exe[GAME_PATH_BYTES], default_data[GAME_PATH_BYTES];
    CoreDefs *defs = NULL; /* 공개 정의 묶음(defs): 초기값으로 널 포인터 이용 */
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--help")) {
            puts("castle_balance [--seeds 16] [--days 100] [--difficulty 0|1|2] [--data dir] [--out dir]"); /* 문자열과 줄바꿈을 콘솔에 출력함 */
            return 0;
        }
        if (i + 1 >= argc) /* i + 1 >= argc 조건에 따라 분기함 */
            return 2;
        if (!strcmp(argv[i], "--seeds")) {
            if (!number(argv[++i], 1, 1000, &seeds)) /* !number(argv[++i], 1, 1000, &seeds) 조건에 따라 분기함 */
                return 2;
        } else if (!strcmp(argv[i], "--days")) {
            if (!number(argv[++i], 1, 100000, &days)) /* !number(argv[++i], 1, 100000, &days) 조건에 따라 분기함 */
                return 2;
        } else if (!strcmp(argv[i], "--difficulty")) {
            if (!number(argv[++i], 0, 2, &difficulty)) /* !number(argv[++i], 0, 2, &difficulty) 조건에 따라 분기함 */
                return 2;
        } else if (!strcmp(argv[i], "--data"))
            data = argv[++i]; /* 데이터(data): argv[++i] 저장 */
        else if (!strcmp(argv[i], "--out"))
            out = argv[++i];
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            return 2;
    }
    if (!data) { /* 데이터(data) 중 0 또는 널인 값이 있는지 확인함 */
        if (!game_executable_directory(exe, sizeof(exe), argv[0]) ||
            !game_join_path(default_data, sizeof(default_data), exe, "data"))
            return 1; /* 1 반환 */
        data = default_data;
    }
    if (!game_make_dirs(out) || core_defs_create(&defs) != CORE_OK) /* !game_make_dirs(out) || core_defs_create(&defs) != CORE_OK 조건에 따라 분기함 */
        return 1;
    for (i = 0; i < CORE_DATA_COUNT; i++) {
        char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
        int32_t line = 0;
        if (!game_join_path(path, sizeof(path), data, files[i]) ||
            core_defs_load_file(defs, i, path, &line) != CORE_OK) { /* 정의묶음 불러오기 파일 처리에 core_defs_load_file 함수를 이용함 */
            fprintf(stderr, u8"정의 파일을 읽지 못했습니다: %s\n", files[i]);
            core_defs_destroy(defs);
            return 1; /* 1 반환 */
        }
    }
    printf(u8"%d시드 × %d일, 봇 reasonable\n", seeds, days); /* 콘솔에 서식 문자열을 출력함 */
    for (d = 0; d < CORE_DIFF_COUNT; d++) {
        int *values, counts[CORE_RANK_COUNT] = {0}, wins = 0, losses = 0, rank;
        if (difficulty >= 0 && difficulty != d) /* difficulty >= 0 && difficulty != d 조건에 따라 분기함 */
            continue;
        values = (int *)calloc((size_t)seeds * CORE_RANK_COUNT, sizeof(int));
        if (!values) { /* 값목록(values) 중 0 또는 널인 값이 있는지 확인함 */
            rc = 1;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        for (i = 0; i < seeds; i++) {
            char path[GAME_PATH_BYTES], name[80]; /* path[GAME_PATH_BYTES]·name[80] 저장 공간을 선언함 */
            int first[CORE_RANK_COUNT], outcome;
            (void)snprintf(name, sizeof(name), "d%d_s%d.csv", d, 1 + i * 2);
            if (!game_join_path(path, sizeof(path), out, name) || /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
                sim_run_simulation(days, 1 + i * 2, d, "reasonable", path, defs, 0) != 0 ||
                !summarize(path, first, &outcome)) {
                rc = 1; /* rc: 1 저장 */
                break;
            }
            wins += outcome == CORE_OUTCOME_WON; /* wins: outcome == CORE_OUTCOME_WON 더함 */
            losses += outcome == CORE_OUTCOME_LOST;
            for (rank = 1; rank < CORE_RANK_COUNT; rank++)
                if (first[rank]) /* first[rank] 조건에 따라 분기함 */
                    values[rank * seeds + counts[rank]++] = first[rank];
        }
        printf(u8"%s: 승리 %d/%d, 패배 %d", fmt_difficulty_name(d), wins, seeds, losses); /* 콘솔에 서식 문자열을 출력함 */
        for (rank = 1; rank < CORE_RANK_COUNT; rank++) {
            int count = counts[rank];
            int *list = &values[rank * seeds]; /* 목록(list): 초기값으로 &values[rank * seeds] 이용 */
            qsort(list, (size_t)count, sizeof(int), compare);
            if (count)
                printf(u8" | %s %.1f일 (%d판)", fmt_rank_name(rank), /* 콘솔에 서식 문자열을 출력함 */
                       (list[(count - 1) / 2] + list[count / 2]) / 2.0, count);
            else
                printf(" | %s -", fmt_rank_name(rank)); /* 콘솔에 서식 문자열을 출력함 */
        }
        puts("");
        free(values); /* 값목록(values)의 동적 메모리를 해제함 */
        if (rc)
            break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    core_defs_destroy(defs);
    return rc; /* rc 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    int result;
    if (!game_arguments(&args, argc, argv))
        return 1; /* 1 반환 */
    result = run(args.count, args.values);
    game_arguments_free(&args);
    return result; /* 결과(result) 반환 */
}
