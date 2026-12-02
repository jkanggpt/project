/* 원본 비교용 시트와 픽셀 조명 자료를 만드는 창 없는 도구입니다. */
#include "lighting_pixels.h"
#include "storage.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <string.h>
static int run(int argc, char **argv) { /* run 함수의 처리 범위를 정의함 */
    if (argc == 3 && !strcmp(argv[1], "--check")) /* argc == 3 && !strcmp(argv[1], "--check") 조건에 따라 분기함 */
        return art_pixel_check(argv[2]);
    if (argc == 4 && !strcmp(argv[1], "--reference"))
        return art_pixel_reference(argv[2], argv[3]); /* art_pixel_reference 반환값 반환 */
    if (argc == 4 && !strcmp(argv[1], "--scene"))
        return art_pixel_scene(argv[2], argv[3]);
    if (argc == 4 && !strcmp(argv[1], "--bake")) { /* argc == 4 && !strcmp(argv[1], "--bake") 조건에 따라 분기함 */
        if (!game_make_dirs(argv[3]))
            return 1;
        return art_pixel_lighting(argv[2], argv[3]); /* art_pixel_lighting 반환값 반환 */
    }
    fprintf(stderr, "Usage: castle_pixel_lighting --reference ROOT OUTPUT | --bake SOURCES OUTPUT | --scene "
                    "ROOT OUTPUT | --check ROOT\n"); /* 순서에 맞춰 "ROOT OUTPUT | --check ROOT\n") 초기 데이터를 배치함 */
    return 2;
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args;
    if (!game_arguments(&args, argc, argv))
        return 2; /* 2 반환 */
    int result = run(args.count, args.values);
    game_arguments_free(&args);
    return result; /* 결과(result) 반환 */
}
