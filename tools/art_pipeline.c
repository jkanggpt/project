/* art_pipeline.c — 원본에서 현재 런타임 에셋만 발행하는 단일 진입점 */
#include "art/image_ops.h"
#include "art/pipeline.h"
#include "art/sprite_materials.h" /* art/sprite_materials.h의 선언을 이용함 */
#include "art/uniform_alpha.h"
#include "art/carried_lights.h"
#include "assets_index.h" /* assets_index.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
#ifndef CASTLE_SOURCE_DIR
#define CASTLE_SOURCE_DIR "."
#endif /* 전처리 조건·헤더 보호 범위를 마침 */
static char sources[GAME_PATH_BYTES], work[GAME_PATH_BYTES], painted[GAME_PATH_BYTES],
    settlement[GAME_PATH_BYTES];
static char paths[128][GAME_PATH_BYTES], keys[128][256]; /* static char paths[128][GAME_PATH_BYTES], keys[128][256] 식의 인자·연산을 이어 구성함 */
static int path_count;
const char *art_input(const char *relative) { /* 입력 관련 처리를 수행함 */
    for (int i = 0; i < path_count; i++) /* int i = 0부터 i < path_count 동안 반복함 */
        if (!strcmp(keys[i], relative))
            return paths[i];
    if (path_count >= 128 || strlen(relative) >= sizeof(keys[0])) /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        return "";
    int i = path_count++;
    strcpy(keys[i], relative); /* 널 문자를 포함해 문자열을 복사함 */
    if (!game_join_path(paths[i], sizeof(paths[i]), sources, relative))
        return "";
    return paths[i]; /* paths[i] 반환 */
}
const char *art_stage_output(void) { return settlement; } /* art_stage_output: settlement 반환 */
const char *art_painted_output(void) { return painted; } /* art_painted_output: painted 반환 */
const char *art_stage_file(const char *relative) { /* stage 파일 관련 처리를 수행함 */
    static char path[GAME_PATH_BYTES];
    if (!game_join_path(path, sizeof(path), settlement, relative)) /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        return "";
    return path; /* 경로(path) 반환 */
}
static int stage(int (*run)(int, char **), const char *input, const char *output) { /* stage 함수의 처리 범위를 정의함 */
    char *args[3] = {"art-stage", (char *)input, (char *)output}; /* *args[3]: 배열·구조체 초기 항목을 지정함 */
    int result = run(3, args);
    art_image_reset();
    /* 부분 재생성은 최종 자산 검사기를 사용합니다. 확장된 동물을 이전 단계 규격으로 검사하지 않습니다. */
    if (!result && strcmp(input, "--shore") && strcmp(input, "--boats")) {
        args[1] = "--check";
        result = run(3, args); /* 결과(result): run 반환값 저장 */
        art_image_reset();
    }
    return result; /* 결과(result) 반환 */
}
static int copy_file(const char *source, const char *destination) { /* 파일 처리를 복사함 */
    int size = 0; /* 크기(size): 초기값으로 0 이용 */
    unsigned char *bytes = game_read_bytes(source, &size);
    if (!bytes) {
        fprintf(stderr, "Missing art input: %s\n", source); /* 지정 스트림에 서식 문자열을 기록함 */
        return 0;
    }
    char parent[GAME_PATH_BYTES]; /* parent[GAME_PATH_BYTES] 저장 공간을 선언함 */
    snprintf(parent, sizeof(parent), "%s", destination);
    char *slash = strrchr(parent, '/'), *back = strrchr(parent, '\\');
    if (back && (!slash || back > slash)) /* back && (!slash || back > slash) 조건에 따라 분기함 */
        slash = back;
    if (slash) {
        *slash = 0; /* slash: 0 저장 */
        if (!game_make_dirs(parent)) {
            free(bytes);
            return 0; /* 0 반환 */
        }
    }
    int ok = game_write_bytes(destination, bytes, (size_t)size); /* 성공여부(ok): 초기값으로 game_write_bytes 반환값 이용 */
    free(bytes);
    return ok; /* 성공여부(ok) 반환 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    if (!game_arguments(&args, argc, argv))
        return 2;
    const char *output = "game/assets"; /* 출력(output): 초기값으로 "game/assets" 이용 */
    int wildlife_only = 0;
    snprintf(sources, sizeof(sources), "%s/art/sources", CASTLE_SOURCE_DIR);
    snprintf(work, sizeof(work), "build/art-work"); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    for (int i = 1; i < args.count; i++) {
        if (i + 1 >= args.count) {
            game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
            return 2;
        }
        const char *option = args.values[i++], *value = args.values[i]; /* option: 초기값으로 args.values[i++], *value = args.values[i] 이용 */
        if (!strcmp(option, "--sources"))
            snprintf(sources, sizeof(sources), "%s", value);
        else if (!strcmp(option, "--output")) /* 앞 조건이 아니면 !strcmp(option, "--output") 조건에 따라 분기함 */
            output = value;
        else if (!strcmp(option, "--work"))
            snprintf(work, sizeof(work), "%s", value); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        else if (!strcmp(option, "--stage") && !strcmp(value, "wildlife"))
            wildlife_only = 1;
        else if (!strcmp(option, "--stage") && !strcmp(value, "residents")) /* 앞 조건이 아니면 !strcmp(option, "--stage") && !strcmp(value, "residents") 조건에 따라 분기함 */
            wildlife_only = 2;
        else if (!strcmp(option, "--stage") && !strcmp(value, "shoreline"))
            wildlife_only = 3; /* wildlife_only: 3 저장 */
        else if (!strcmp(option, "--stage") && !strcmp(value, "boats"))
            wildlife_only = 4;
        else if (!strcmp(option, "--stage") && !strcmp(value, "curved")) /* 앞 조건이 아니면 !strcmp(option, "--stage") && !strcmp(value, "curved") 조건에 따라 분기함 */
            wildlife_only = 7;
        else if (!strcmp(option, "--stage") && !strcmp(value, "settlement_buildings"))
            wildlife_only = 8; /* wildlife_only: 8 저장 */
        else if (!strcmp(option, "--stage") && !strcmp(value, "pest_effects"))
            wildlife_only = 11;
        else if (!strcmp(option, "--stage") && !strcmp(value, "production_update")) /* 앞 조건이 아니면 !strcmp(option, "--stage") && !strcmp(value, "production_update") 조건에 따라 분기함 */
            wildlife_only = 13;
        else if (!strcmp(option, "--stage") && !strcmp(value, "land_blend"))
            wildlife_only = 12; /* wildlife_only: 12 저장 */
        else if (!strcmp(option, "--stage") && !strcmp(value, "pest_uniform"))
            wildlife_only = 10;
        else if (!strcmp(option, "--stage") && !strcmp(value, "dragons")) /* 앞 조건이 아니면 !strcmp(option, "--stage") && !strcmp(value, "dragons") 조건에 따라 분기함 */
            wildlife_only = 9;
        else if (!strcmp(option, "--stage") && !strcmp(value, "boss"))
            wildlife_only = 6; /* wildlife_only: 6 저장 */
        else if (!strcmp(option, "--stage") && !strcmp(value, "work"))
            wildlife_only = 5;
        else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            game_arguments_free(&args);
            return 2; /* 2 반환 */
        }
    }
    if (!game_join_path(painted, sizeof(painted), work, "painted") || /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        !game_join_path(settlement, sizeof(settlement), work, "settlement") || !game_make_dirs(painted) ||
        !game_make_dirs(settlement)) {
        game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
        return 1;
    }
    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    int failed = 0;
    if (wildlife_only == 3)
        failed = stage(art_stage_nature, "--shore", settlement); /* failed: stage 반환값 저장 */
    if (wildlife_only == 4)
        failed = stage(art_stage_production, "--boats", settlement);
    if (wildlife_only == 2) { /* wildlife_only == 2 조건에 따라 분기함 */
        failed = stage(art_stage_residents, "--base", settlement) ||
                 stage(art_stage_residents, "--uniform", settlement) || art_uniform_alpha(settlement, 1);
        printf("RESIDENT STAGE: failed=%d\n", failed); /* 콘솔에 서식 문자열을 출력함 */
        game_arguments_free(&args);
        return failed ? 1 : 0; /* failed ? 1 : 0 반환 */
    }
    if (!wildlife_only)
        failed = stage(art_stage_base, art_input("base"), painted) || /* failed: stage(art_stage_base, art_input("base"), painted) || 저장 */
                 stage(art_stage_buildings, art_input("settlement"), settlement) ||
                 stage(art_stage_nature, art_input("nature"), settlement) ||
                 stage(art_stage_scenery, art_input("scenery"), settlement) || /* stage 함수를 호출함 */
                 stage(art_stage_residents, art_input("residents"), settlement) ||
                 art_uniform_alpha(settlement, 1) || stage(art_stage_interface, "--effects", settlement) ||
                 stage(art_stage_interface, "--manor", settlement) || /* stage 함수를 호출함 */
                 stage(art_stage_services, art_input("services"), settlement) ||
                 stage(art_stage_production, art_input("production"), settlement);
    if(wildlife_only==13){failed=art_production_update(art_input("production_update"),settlement);game_arguments_free(&args);return failed;} /* wildlife_only==13 조건에 따라 분기함 */
    if(wildlife_only==12){failed=art_land_blend(art_input("settlement"),settlement);game_arguments_free(&args);return failed;}
    if (wildlife_only == 8 || wildlife_only == 9 || wildlife_only == 10 || wildlife_only == 11) {
        failed = art_settlement(art_input("settlement"), settlement, wildlife_only == 8 ? 1 : wildlife_only == 9 ? 2 : wildlife_only == 10 ? 4 : 8); /* failed: art_settlement 반환값 저장 */
        game_arguments_free(&args);
        return failed; /* failed 반환 */
    }
    if (wildlife_only == 7) {
        failed = art_curved_shore(art_input("nature"), settlement); /* failed: art_curved_shore 반환값 저장 */
        game_arguments_free(&args);
        return failed; /* failed 반환 */
    }
    if (wildlife_only == 6) {
        failed = art_boss(art_input("boss"), settlement); /* failed: art_boss 반환값 저장 */
        game_arguments_free(&args);
        return failed; /* failed 반환 */
    }
    if (!failed && !wildlife_only) failed = art_settlement(art_input("settlement"), settlement, 15) || art_land_blend(art_input("settlement"),settlement);
    if (!failed && !wildlife_only) failed=art_production_update(art_input("production_update"),settlement); /* !failed && !wildlife_only 조건에 따라 분기함 */
    if (!failed && !wildlife_only) failed = art_boss(art_input("boss"), settlement) || art_curved_shore(art_input("nature"), settlement);
    if (wildlife_only == 5)
        failed = art_work_effects(art_input("work_effects"), settlement); /* failed: art_work_effects 반환값 저장 */
    if (!failed && wildlife_only != 5)
        failed = stage(art_stage_wildlife, art_input("wildlife"), settlement) ||
                 art_carried_lights(art_input("graphics_finish_generated/carried_lights_padded.png"), /* carried 광원목록 처리에 art_carried_lights 함수를 이용함 */
                                    art_input("graphics_finish_generated/stationary_fires_padded.png"),
                                    settlement) ||
                 art_work_effects(art_input("work_effects"), settlement) || /* 작업 효과목록 처리에 art_work_effects 함수를 이용함 */
                 art_sprite_materials(sources, work, work, 1);
    for (int i = 0; !failed && i < CASTLE_ASSET_COUNT; i++) {
        const CastleAssetRecord *record = &CASTLE_ASSETS[i]; /* 기록(record): 초기값으로 &CASTLE_ASSETS[i] 이용 */
        char from[GAME_PATH_BYTES], to[GAME_PATH_BYTES];
        if (!strcmp(record->kind, "texture")) {
            if (!game_join_path(from, sizeof(from), work, record->stage_file)) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
                failed = 1;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        } else {
            const char *source = record->source; /* 원본(source): 초기값으로 record의 원본(source) 이용 */
            const char *prefix = "art/sources/";
            if (strncmp(source, prefix, strlen(prefix))) {
                fprintf(stderr, "Invalid input recipe: %s\n", source); /* 지정 스트림에 서식 문자열을 기록함 */
                failed = 1;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
            snprintf(from, sizeof(from), "%s", art_input(source + strlen(prefix))); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        }
        if (!game_join_path(to, sizeof(to), output, record->path) || !copy_file(from, to))
            failed = 1; /* failed: 1 저장 */
    }
    if (!failed) {
        char from[GAME_PATH_BYTES], to[GAME_PATH_BYTES]; /* from[GAME_PATH_BYTES]·to[GAME_PATH_BYTES] 저장 공간을 선언함 */
        snprintf(from, sizeof(from), "%s/game/assets/assets_manifest.json", CASTLE_SOURCE_DIR);
        if (!game_join_path(to, sizeof(to), output, "assets_manifest.json") || !copy_file(from, to))
            failed = 1; /* failed: 1 저장 */
    }
    printf("ART PIPELINE: assets=%d failed=%d\n", CASTLE_ASSET_COUNT, failed);
    game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
    return failed ? 1 : 0;
}
