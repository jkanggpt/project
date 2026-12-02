/* GPU 없이 휴대 등불·고정 불 아틀라스를 재생성하고 칸 규약을 검사합니다.
   사용: castle_carried_art <art/sources> <출력 폴더> | --check <출력 폴더> */
#include "art/carried_lights.h"
#include "raylib.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <string.h>
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    GameArguments args; /* 실행인자(args) 저장 공간을 선언함 */
    if (!game_arguments(&args, argc, argv))
        return 2;
    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    int result = 2;
    if (args.count == 3 && !strcmp(args.values[1], "--check"))
        result = art_carried_lights_check(args.values[2]); /* 결과(result): art_carried_lights_check 반환값 저장 */
    else if (args.count == 3) {
        char carried[GAME_PATH_BYTES], stationary[GAME_PATH_BYTES];
        if (game_join_path(carried, sizeof(carried), args.values[1], /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
                           "graphics_finish_generated/carried_lights_padded.png") &&
            game_join_path(stationary, sizeof(stationary), args.values[1],
                           "graphics_finish_generated/stationary_fires_padded.png")) { /* 순서에 맞춰 "graphics_finish_generated/stationary_fires_padded.png")) { 초기 데이터를 배치함 */
            result = art_carried_lights(carried, stationary, args.values[2]);
            if (!result)
                result = art_carried_lights_check(args.values[2]); /* 결과(result): art_carried_lights_check 반환값 저장 */
        }
    }
    game_arguments_free(&args); /* 해석한 실행 인자용 메모리를 해제함 */
    return result;
}
