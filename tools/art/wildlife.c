/* 기존35행의 픽셀을 보존하고 새 동물·바이옴 아종 원화를 통합합니다. */
#include "image_ops.h"
#include "pipeline.h"
#include "sprite_layout.h"

static Image extend(const char *out, const char *name) {
    Image old = art_read_png(out, name), result = GenImageColor(384, 39 * 96, BLANK);
    if (!old.data || old.width != 384 || (old.height != 35 * 96 && old.height != 39 * 96)) {
        art_errors++;
    } else {
        ImageFormat(&old, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        memcpy(result.data, old.data, (size_t)384 * 35 * 96 * sizeof(Color));
    }
    if (old.data)
        UnloadImage(old);
    return result;
}
static void append(Image *target, Image source, int row, int source_row, int rows, float scale) {
    for (int f = 0; f < 4; f++) {
        /* 생성 원화의 행 경계가 절반에서 조금 벗어나도 다른 자세의 발끝을 섞지 않습니다. */
        Image cell = art_cut(source, f, source_row, 4, rows);
        ImageResizeNN(&cell, (int)(cell.width * scale + .5f), (int)(cell.height * scale + .5f));
        ImageFormat(&cell, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        int x = f * 96 + (96 - cell.width) / 2, y = row * 96 + 94 - cell.height;
        for (int yy = 0; yy < cell.height; yy++)
            memcpy((Color *)target->data + (size_t)(y + yy) * 384 + x,
                   (Color *)cell.data + (size_t)yy * cell.width, (size_t)cell.width * sizeof(Color));
        UnloadImage(cell);
    }
}
/* 열 아종은 모두 별도 생성 원화입니다. 색 필터나 팔레트 치환을 하지 않습니다. */
static void variants(const char *in, const char *out) {
    const char *raw[10] = {"mountain_snake.png",  "mountain_bear.png", "forest_boar.png",
                           "snow_bear.png",       "snow_wolf.png",     "snow_fox.png",
                           "wetland_buffalo.png", "desert_snake.png",  "swamp_crocodile.png",
                           "desert_rabbit.png"};
    char directory[GAME_PATH_BYTES];
    if (!game_join_path(directory, sizeof(directory), in, "variants")) {
        art_errors++;
        return;
    }
    Image sheets[3] = {GenImageColor(384, 960, BLANK), GenImageColor(384, 864, BLANK),
                       GenImageColor(384, 96, BLANK)};
    for (int row = 0; row < 10; row++) {
        Image source = art_read_png(directory, raw[row]);
        if (!source.data) {
            art_errors++;
            continue;
        }
        art_clean(&source);
        int rows = row == 9 ? 1 : row == 8 ? 3 : 2;
        float area[3] = {0}, extent[3] = {0}, factors[3] = {1, 1, 1}, maximum = 1;
        for (int r = 0; r < rows; r++)
            for (int f = 0; f < 4; f++) {
                Image cell = art_cut(source, f, r, 4, rows);
                Rectangle b = GetImageAlphaBorder(cell, .08f);
                extent[r] = fmaxf(extent[r], fmaxf(b.width, b.height));
                const Color *pixels = cell.data;
                for (int i = 0; i < cell.width * cell.height; i++)
                    area[r] += pixels[i].a >= 96;
                UnloadImage(cell);
            }
        /* 원화의 행별 축척 차이는 불투명한 몸체 면적으로 보정합니다. 공격 때 뻗는 꼬리·목의
           길이만으로 체급을 줄이지 않으며, 네 프레임에는 같은 배율을 써 흔들림을 막습니다. */
        for (int r = 0; r < rows; r++) {
            if (r && area[r] > 0)
                factors[r] = sqrtf(area[0] / area[r]);
            maximum = fmaxf(maximum, extent[r] * factors[r]);
        }
        float scale = 88.0f / maximum;
        append(&sheets[0], source, row, 0, rows, scale);
        if (row < 9)
            append(&sheets[1], source, row, 1, rows, scale * factors[1]);
        if (row == 8)
            append(&sheets[2], source, 0, 2, rows, scale * factors[2]);
        UnloadImage(source);
    }
    const char *names[3] = {"animal_variant_walk.png", "animal_variant_attack.png",
                            "animal_variant_swim.png"};
    for (int i = 0; i < 3; i++) {
        art_save_png(out, names[i], sheets[i]);
        UnloadImage(sheets[i]);
    }
}
int art_stage_wildlife(int argc, char **argv) {
    const char *out = argc > 2 ? argv[2] : art_stage_output();
    if (argc > 1 && !strcmp(argv[1], "--check"))
        return 0;
    const char *in = argc > 1 ? argv[1] : art_input("wildlife");
    const char *names[4] = {"animal_walk.png", "animal_attack.png", "animal_swim_all.png",
                            "animal_young.png"};
    Image sheets[4];
    for (int i = 0; i < 4; i++)
        sheets[i] = extend(out, names[i]);
    const char *raw[5] = {"reindeer.png", "turtle.png", "boar.png", "pangolin.png",
                          "zebra_counterattack.png"};
    for (int i = 0; i < 5; i++) {
        Image source = art_read_png(in, raw[i]);
        if (!source.data) {
            art_errors++;
            continue;
        }
        art_clean(&source);
        int rows = i == 1 || i == 2 ? 2 : 1, maximum = 1;
        for (int r = 0; r < rows; r++)
            for (int f = 0; f < 4; f++) {
                Image cell = art_cut(source, f, r, 4, rows);
                Rectangle border = GetImageAlphaBorder(cell, .08f);
                maximum = (int)fmaxf((float)maximum, fmaxf(border.width, border.height));
                UnloadImage(cell);
            }
        float scale = 88.0f / maximum;
        if (i < 4)
            append(&sheets[0], source, 35 + i, 0, rows, scale);
        if (i == 1)
            append(&sheets[2], source, 36, 1, rows, scale);
        if (i == 2)
            append(&sheets[1], source, 37, 1, rows, scale);
        if (i == 4) {
            memset((Color *)sheets[1].data + (size_t)30 * 96 * 384, 0, (size_t)96 * 384 * sizeof(Color));
            append(&sheets[1], source, 30, 0, rows, scale);
        }
        UnloadImage(source);
    }
    variants(in, out);
    for (int i = 0; i < 4; i++) {
        art_save_png(out, names[i], sheets[i]);
        UnloadImage(sheets[i]);
    }
    return art_errors ? 1 : 0;
}
