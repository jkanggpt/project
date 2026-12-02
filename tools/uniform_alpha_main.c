#include "art/uniform_alpha.h"
#include "raylib.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <string.h>
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    if (!game_arguments(&args, argc, argv))
        return 2;
    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    int result =
        args.count == 4 && !strcmp(args.values[1], "--review")
            ? art_uniform_alpha_review(args.values[2], args.values[3]) /* int result의 초기값·계산식을 이어 구성함 */
            : art_uniform_alpha(args.count > 1 ? args.values[1] : "build/reports/art-work/settlement",
                                args.count > 2 && !strcmp(args.values[2], "--apply"));
    game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
    return result;
}
