/* ui_paper_main.c — 양피지 원장 발행 전에 작은 제작 단계만 실행합니다. */
#include "art/ui_paper.h"
#include "raylib.h"
#include "storage.h"
int main(int argc, char **argv) {
    SetTraceLogLevel(LOG_WARNING);
    GameArguments args = {0};
    if (!game_arguments(&args, argc, argv))
        return 2;
    int result = args.count == 3 ? art_ui_paper(args.values[1], args.values[2]) : 2;
    game_arguments_free(&args);
    return result;
}
