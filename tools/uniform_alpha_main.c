#include "art/uniform_alpha.h"
#include "raylib.h"
#include "storage.h"
#include <string.h>
int main(int argc, char **argv) {
    GameArguments args;
    if (!game_arguments(&args, argc, argv))
        return 2;
    SetTraceLogLevel(LOG_WARNING);
    int result =
        args.count == 4 && !strcmp(args.values[1], "--review")
            ? art_uniform_alpha_review(args.values[2], args.values[3])
            : art_uniform_alpha(args.count > 1 ? args.values[1] : "build/reports/art-work/settlement",
                                args.count > 2 && !strcmp(args.values[2], "--apply"));
    game_arguments_free(&args);
    return result;
}
