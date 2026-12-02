/* GPU 없이 재료를 제작·검사하는 개발 도구입니다. */
#include "art/sprite_materials.h"
#include "raylib.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <string.h>
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    if (!game_arguments(&args, argc, argv))
        return 2;
    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    int result = 2;
    if (args.count == 2 && !strcmp(args.values[1], "--test"))
        result = art_sprite_materials_test(); /* 결과(result): art_sprite_materials_test 반환값 저장 */
    else if (args.count == 5 && !strcmp(args.values[1], "--bake"))
        result = art_sprite_materials(args.values[2], args.values[3], args.values[4], 0);
    else if (args.count == 4 && !strcmp(args.values[1], "--check")) /* 앞 조건이 아니면 args.count == 4 && !strcmp(args.values[1], "--check") 조건에 따라 분기함 */
        result = art_sprite_materials_check(args.values[2], args.values[3]);
    else if (args.count == 4 && !strcmp(args.values[1], "--gallery"))
        result = art_sprite_materials_gallery(args.values[2], args.values[3]); /* 결과(result): art_sprite_materials_gallery 반환값 저장 */
    game_arguments_free(&args);
    return result; /* 결과(result) 반환 */
}
