/*
 * main.c — castle_cli 진입점: 명령줄 인자를 해석해서 대화형 메뉴, 시뮬레이터, 소크 테스트 중 하나를
 * 실행합니다.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>

#include "castle_core.h"
#include "commands.h" /* commands.h의 선언을 이용함 */
#include "console.h"
#include "sim.h"
#include "storage.h" /* storage.h의 선언을 이용함 */

static void print_usage(void) { /* print_usage 함수의 처리 범위를 정의함 */
    printf(u8"마법성채 키우기 — 콘솔판\n\n");
    printf(u8"사용법:\n"); /* 콘솔에 서식 문자열을 출력함 */
    printf(u8"  castle_cli                         대화형 메뉴\n");
    printf(u8"  castle_cli --load <파일>           세이브 파일을 불러와 시작\n");
    printf(u8"  castle_cli --simulate <일수> --seed <시드> [--bot <이름>] [--difficulty 0-2] [--out <CSV>] " /* 콘솔에 서식 문자열을 출력함 */
           u8"[--events]\n");
    printf(u8"  castle_cli --soak <일수> --seeds <개수> [--first-seed <시드>]\n");
    printf(u8"  castle_cli --bench <주민 수> [--enemies <적 수>] [--seed <시드>]  틱 하나에 걸리는 시간 " /* 콘솔에 서식 문자열을 출력함 */
           u8"(성능 목표: 150명에서 1 ms 미만)\n");
    printf(u8"  castle_cli --dump-defs <폴더>       내장 기본 정의를 정의 파일로 씀\n");
    printf(u8"  (모든 모드) --data <폴더>           정의 파일 폴더 (기본: 실행 파일 옆 data)\n"); /* 콘솔에 서식 문자열을 출력함 */
    printf("  castle_cli --help\n\n");
    printf(u8"봇:\n");
    sim_print_bots(); /* sim_print_bots 함수를 호출함 */
}

/* 명령줄 숫자 인자 (정확히 정수여야 함) */
static int parse_arg_int(const char *text, int min, int max, int *out) { /* arg int 처리를 분석함 */
    char *end = NULL;
    long value; /* 값(value) 저장 공간을 선언함 */
    errno = 0;
    value = strtol(text, &end, 10);
    if (text[0] == '\0' || end == NULL || *end != '\0' || errno != 0 || value < min || value > max) { /* text[0] == '\0' || end == NULL || *end != '\0' || errno != 0 || value < min || value > max 조건에 따라 분기함 */
        return 0;
    }
    *out = (int)value; /* 출력값(out): (int)value 저장 */
    return 1;
}

typedef enum Mode { MODE_MENU, MODE_SIMULATE, MODE_SOAK, MODE_BENCH, MODE_DUMP_DEFS } Mode; /* Mode 열거형의 멤버 구성을 정의함 */

typedef struct Options {
    Mode mode;
    int days; /* 일수(days) 저장 공간을 선언함 */
    int seed;
    int seeds;
    int first_seed; /* 첫값 시드(first_seed) 저장 공간을 선언함 */
    int difficulty;
    const char *bot;
    const char *csv_path; /* csv 이동경로(csv_path) 저장 공간을 선언함 */
    const char *load_path;
    const char *data_dir;
    const char *dump_dir; /* dump 폴더(dump_dir) 저장 공간을 선언함 */
    int print_events;
    int villagers;
    int enemies; /* 적목록(enemies) 저장 공간을 선언함 */
} Options;

/* 성공 1, 잘못된 인자 0 */
static int parse_options(int argc, char **argv, Options *options) { /* 옵션목록 처리를 분석함 */
    int i;
    memset(options, 0, sizeof(*options)); /* 옵션목록(options) 메모리를 0으로 채움 */
    options->mode = MODE_MENU;
    options->seeds = 1;
    options->difficulty = CORE_DIFF_NORMAL; /* options의 난이도(difficulty): 코어 diff 법선(CORE_DIFF_NORMAL) 저장 */
    options->bot = "idle";
    options->data_dir = NULL;

    for (i = 1; i < argc; i++) { /* i = 1부터 i < argc 동안 반복함 */
        const char *arg = argv[i];
        const char *value = (i + 1 < argc) ? argv[i + 1] : NULL;
        int ok = 1; /* 성공여부(ok): 초기값으로 1 이용 */
        if (strcmp(arg, "--simulate") == 0 && value != NULL) {
            options->mode = MODE_SIMULATE;
            ok = parse_arg_int(value, 1, 100000, &options->days); /* 성공여부(ok): parse_arg_int 반환값 저장 */
            i++;
        } else if (strcmp(arg, "--soak") == 0 && value != NULL) {
            options->mode = MODE_SOAK; /* options의 모드(mode): 모드 soak(MODE_SOAK) 저장 */
            ok = parse_arg_int(value, 1, 100000, &options->days);
            i++;
        } else if (strcmp(arg, "--bench") == 0 && value != NULL) { /* 앞 조건이 아니면 strcmp(arg, "--bench") == 0 && value != NULL 조건에 따라 분기함 */
            options->mode = MODE_BENCH;
            ok = parse_arg_int(value, 0, 300, &options->villagers);
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--enemies") == 0 && value != NULL) {
            ok = parse_arg_int(value, 0, 64, &options->enemies);
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--seed") == 0 && value != NULL) {
            ok = parse_arg_int(value, 0, 2147483647, &options->seed);
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--seeds") == 0 && value != NULL) {
            ok = parse_arg_int(value, 1, 100000, &options->seeds);
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--first-seed") == 0 && value != NULL) {
            ok = parse_arg_int(value, 0, 2000000000, &options->first_seed);
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--difficulty") == 0 && value != NULL) {
            ok = parse_arg_int(value, 0, CORE_DIFF_COUNT - 1, &options->difficulty);
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--bot") == 0 && value != NULL) {
            options->bot = value;
            ok = sim_bot_exists(value); /* 성공여부(ok): sim_bot_exists 반환값 저장 */
            i++;
        } else if (strcmp(arg, "--out") == 0 && value != NULL) {
            options->csv_path = value; /* options의 csv 이동경로(csv_path): 값(value) 저장 */
            i++;
        } else if (strcmp(arg, "--load") == 0 && value != NULL) {
            options->load_path = value; /* options의 불러오기 이동경로(load_path): 값(value) 저장 */
            i++;
        } else if (strcmp(arg, "--events") == 0) {
            options->print_events = 1; /* options의 print 사건목록(print_events): 1 저장 */
        } else if (strcmp(arg, "--data") == 0 && value != NULL) {
            options->data_dir = value;
            i++; /* i를 1 증가시킴 */
        } else if (strcmp(arg, "--dump-defs") == 0 && value != NULL) {
            options->mode = MODE_DUMP_DEFS;
            options->dump_dir = value; /* options의 dump 폴더(dump_dir): 값(value) 저장 */
            i++;
        } else {
            ok = 0; /* 성공여부(ok): 0 저장 */
        }
        if (!ok) {
            fprintf(stderr, u8"잘못된 인자입니다: %s%s%s\n", arg, value ? " " : "", value ? value : ""); /* 지정 스트림에 서식 문자열을 기록함 */
            return 0; /* 0 반환 */
        }
    }
    return 1; /* 1 반환 */
}

/* 정의 파일 이름 (순서는 CoreDataFile) */
static const char *const DATA_FILES[CORE_DATA_COUNT] = {"buildings.def", "traits.def",   "names.txt",
                                                        "enemies.def",   "research.def", "ranks.def"};

/* data 폴더의 정의 파일을 읽습니다. 없거나 망가진 파일은 기본값을 쓰고 알려 줍니다 */
static void load_defs(CoreDefs *defs, const char *data_dir, int quiet) { /* 정의묶음 처리를 불러옴 */
    int32_t file;
    for (file = 0; file < CORE_DATA_COUNT; file++) { /* file = 0부터 file < CORE_DATA_COUNT 동안 반복함 */
        char path[GAME_PATH_BYTES];
        int32_t line = 0;
        int32_t rc; /* rc 저장 공간을 선언함 */
        if (!game_join_path(path, sizeof(path), data_dir, DATA_FILES[file])) {
            fprintf(stderr, u8"정의 파일 경로가 너무 깁니다.\n");
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        rc = core_defs_load_file(defs, file, path, &line);
        if (rc == CORE_ERR_FILE_OPEN && !quiet) { /* rc == CORE_ERR_FILE_OPEN && !quiet 조건에 따라 분기함 */
            printf(u8"정의 파일이 없어 기본값을 씁니다: %s\n", path);
        } else if (rc == CORE_ERR_FORMAT) {
            printf(u8"정의 파일 %s 의 %d번째 줄이 잘못되어 기본값을 씁니다.\n", path, (int)line); /* 콘솔에 서식 문자열을 출력함 */
        } else if (rc != CORE_OK && rc != CORE_ERR_FILE_OPEN) {
            printf(u8"정의 파일을 읽지 못했습니다: %s (%s)\n", path, core_result_name(rc)); /* 콘솔에 서식 문자열을 출력함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

static int dump_defs(const CoreDefs *defs, const char *dir) { /* dump 정의묶음 관련 처리를 수행함 */
    int32_t file;
    for (file = 0; file < CORE_DATA_COUNT; file++) { /* file = 0부터 file < CORE_DATA_COUNT 동안 반복함 */
        char path[GAME_PATH_BYTES];
        int32_t rc;
        if (!game_join_path(path, sizeof(path), dir, DATA_FILES[file])) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
            fprintf(stderr, u8"정의 파일 경로가 너무 깁니다.\n");
            return 1; /* 1 반환 */
        }
        rc = core_defs_save_file(defs, file, path);
        if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
            fprintf(stderr, u8"쓸 수 없습니다: %s (%s)\n", path, core_result_name(rc));
            return 1; /* 1 반환 */
        }
        printf(u8"썼습니다: %s\n", path); /* 콘솔에 서식 문자열을 출력함 */
    }
    return 0; /* 0 반환 */
}

static int cli_main(int argc, char **argv) { /* 콘솔 main 관련 처리를 수행함 */
    CoreDefs *defs = NULL; /* 공개 정의 묶음(defs): 초기값으로 널 포인터 이용 */
    int status;
    Options options;
    CliContext context; /* 문맥(context) 저장 공간을 선언함 */
    char executable_directory[GAME_PATH_BYTES], data_directory[GAME_PATH_BYTES];

    console_init();
    if (argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) { /* argc > 1 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) 조건에 따라 분기함 */
        print_usage();
        return 0; /* 0 반환 */
    }
    if (!parse_options(argc, argv, &options)) {
        print_usage(); /* print_usage 함수를 호출함 */
        return 2;
    }
    if (core_defs_create(&defs) != CORE_OK) { /* core_defs_create(&defs) != CORE_OK 조건에 따라 분기함 */
        fprintf(stderr, u8"메모리가 부족합니다.\n");
        return 1; /* 1 반환 */
    }
    if (options.mode == MODE_DUMP_DEFS) {
        status = dump_defs(defs, options.dump_dir); /* 내장 기본값 그대로 씀 */
        core_defs_destroy(defs);
        return status; /* 처리상태(status) 반환 */
    }
    if (!options.data_dir) {
        if (!game_executable_directory(executable_directory, sizeof(executable_directory), argv[0]) || /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
            !game_join_path(data_directory, sizeof(data_directory), executable_directory, "data")) {
            core_defs_destroy(defs);
            return 1; /* 1 반환 */
        }
        options.data_dir = data_directory; /* options의 데이터 폴더(data_dir): 데이터 폴더(data_directory) 저장 */
    }
    load_defs(defs, options.data_dir, options.mode != MODE_MENU);
    if (options.mode == MODE_SIMULATE) { /* options.mode == MODE_SIMULATE 조건에 따라 분기함 */
        status = sim_run_simulation(options.days, options.seed, options.difficulty, options.bot,
                                    options.csv_path, defs, options.print_events);
        core_defs_destroy(defs); /* 정의묶음 처리를 해제함 (core_defs_destroy) */
        return status;
    }
    if (options.mode == MODE_BENCH) { /* options.mode == MODE_BENCH 조건에 따라 분기함 */
        status = sim_run_bench(options.villagers, options.enemies, options.seed, defs);
        core_defs_destroy(defs);
        return status; /* 처리상태(status) 반환 */
    }
    if (options.mode == MODE_SOAK) {
        status = sim_run_soak(options.days, options.seeds, options.first_seed, defs); /* 처리상태(status): sim_run_soak 반환값 저장 */
        core_defs_destroy(defs);
        return status; /* 처리상태(status) 반환 */
    }

    memset(&context, 0, sizeof(context));
    context.defs = defs; /* context의 공개 정의 묶음(defs): 공개 정의 묶음(defs) 저장 */
    context.session = (GameSession *)calloc(1, sizeof(*context.session));
    if (!context.session || game_session_init_shared(context.session, defs) != CORE_OK) {
        free(context.session); /* context의 게임세션(session)의 동적 메모리를 해제함 */
        core_defs_destroy(defs);
        return 1; /* 1 반환 */
    }
    strcpy(context.save_path, "castle.sav");
    printf(u8"마법성채 키우기 — 콘솔판 (코어 ABI %d)\n", (int)core_abi_version()); /* 콘솔에 서식 문자열을 출력함 */
    if (options.load_path != NULL && !cli_load_game(&context, options.load_path)) {
        printf(u8"새 게임을 시작하거나 다른 파일을 불러오세요.\n"); /* 콘솔에 서식 문자열을 출력함 */
    }
    cli_run_menu(&context);
    game_session_free(context.session); /* 세션 소유 객체와 월드를 해제함 */
    free(context.session);
    core_defs_destroy(defs);
    printf(u8"안녕히 가세요.\n"); /* 콘솔에 서식 문자열을 출력함 */
    return 0;
}

int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args;
    if (!game_arguments(&args, argc, argv))
        return 2; /* 2 반환 */
    int rc = cli_main(args.count, args.values);
    game_arguments_free(&args);
    return rc; /* rc 반환 */
}
