/* 기존35행의 픽셀을 보존하고 새 동물·바이옴 아종 원화를 통합합니다. */
#include "image_ops.h"
#include "pipeline.h"
#include "sprite_layout.h" /* sprite_layout.h의 선언을 이용함 */

static Image extend(const char *out, const char *name) { /* extend 함수의 처리 범위를 정의함 */
    Image old = art_read_png(out, name), result = GenImageColor(384, 39 * 96, BLANK);
    if (!old.data || old.width != 384 || (old.height != 35 * 96 && old.height != 39 * 96)) { /* !old.data || old.width != 384 || (old.height != 35 * 96 && old.height != 39 * 96) 조건에 따라 분기함 */
        art_errors++;
    } else {
        ImageFormat(&old, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
        memcpy(result.data, old.data, (size_t)384 * 35 * 96 * sizeof(Color));
    }
    if (old.data) /* old.data 조건에 따라 분기함 */
        UnloadImage(old);
    return result; /* 결과(result) 반환 */
}
static void append(Image *target, Image source, int row, int source_row, int rows, float scale) { /* append 함수의 처리 범위를 정의함 */
    for (int f = 0; f < 4; f++) { /* int f = 0부터 f < 4 동안 반복함 */
        /* 생성 원화의 행 경계가 절반에서 조금 벗어나도 다른 자세의 발끝을 섞지 않습니다. */
        Image cell = art_cut(source, f, source_row, 4, rows);
        ImageResizeNN(&cell, (int)(cell.width * scale + .5f), (int)(cell.height * scale + .5f));
        ImageFormat(&cell, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
        int x = f * 96 + (96 - cell.width) / 2, y = row * 96 + 94 - cell.height;
        for (int yy = 0; yy < cell.height; yy++)
            memcpy((Color *)target->data + (size_t)(y + yy) * 384 + x, /* 겹치지 않는 메모리 범위를 복사함 */
                   (Color *)cell.data + (size_t)yy * cell.width, (size_t)cell.width * sizeof(Color));
        UnloadImage(cell); /* CPU 이미지 메모리를 해제함 */
    }
}
/* 열 아종은 모두 별도 생성 원화입니다. 색 필터나 팔레트 치환을 하지 않습니다. */
static void variants(const char *in, const char *out) { /* variants 함수의 처리 범위를 정의함 */
    const char *raw[10] = {"mountain_snake.png",  "mountain_bear.png", "forest_boar.png",
                           "snow_bear.png",       "snow_wolf.png",     "snow_fox.png", /* raw의 순서에 맞춰 "snow_bear.png", "snow_wolf.png", "snow_fox.png" 초기 데이터를 배치함 */
                           "wetland_buffalo.png", "desert_snake.png",  "swamp_crocodile.png",
                           "desert_rabbit.png"};
    char directory[GAME_PATH_BYTES]; /* directory[GAME_PATH_BYTES] 저장 공간을 선언함 */
    if (!game_join_path(directory, sizeof(directory), in, "variants")) {
        art_errors++;
        return; /* 현재 함수 처리를 끝냄 */
    }
    Image sheets[3] = {GenImageColor(384, 960, BLANK), GenImageColor(384, 864, BLANK),
                       GenImageColor(384, 96, BLANK)}; /* 지정 크기와 바탕색의 이미지를 생성함 */
    for (int row = 0; row < 10; row++) {
        Image source = art_read_png(directory, raw[row]);
        if (!source.data) { /* source의 데이터(data) 값이 비어 있는지 확인함 */
            art_errors++;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        art_clean(&source);
        int rows = row == 9 ? 1 : row == 8 ? 3 : 2; /* 행수(rows): 초기값으로 row == 9 ? 1 : row == 8 ? 3 : 2 이용 */
        float area[3] = {0}, extent[3] = {0}, factors[3] = {1, 1, 1}, maximum = 1;
        for (int r = 0; r < rows; r++)
            for (int f = 0; f < 4; f++) { /* int f = 0부터 f < 4 동안 반복함 */
                Image cell = art_cut(source, f, r, 4, rows);
                Rectangle b = GetImageAlphaBorder(cell, .08f);
                extent[r] = fmaxf(extent[r], fmaxf(b.width, b.height)); /* extent[r]: extent[r]·fmaxf(b.width, b.height) 중 큰 값 저장 */
                const Color *pixels = cell.data;
                for (int i = 0; i < cell.width * cell.height; i++)
                    area[r] += pixels[i].a >= 96; /* area[r]: pixels[i].a >= 96 더함 */
                UnloadImage(cell);
            }
        /* 원화의 행별 축척 차이는 불투명한 몸체 면적으로 보정합니다. 공격 때 뻗는 꼬리·목의
           길이만으로 체급을 줄이지 않으며, 네 프레임에는 같은 배율을 써 흔들림을 막습니다. */
        for (int r = 0; r < rows; r++) {
            if (r && area[r] > 0)
                factors[r] = sqrtf(area[0] / area[r]); /* factors[r]: 단정도 제곱근 저장 */
            maximum = fmaxf(maximum, extent[r] * factors[r]);
        }
        float scale = 88.0f / maximum; /* 배율(scale): 초기값으로 88.0f / maximum 이용 */
        append(&sheets[0], source, row, 0, rows, scale);
        if (row < 9)
            append(&sheets[1], source, row, 1, rows, scale * factors[1]); /* append 함수를 호출함 */
        if (row == 8)
            append(&sheets[2], source, 0, 2, rows, scale * factors[2]);
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    const char *names[3] = {"animal_variant_walk.png", "animal_variant_attack.png",
                            "animal_variant_swim.png"}; /* 이름목록(names)의 순서에 맞춰 "animal_variant_swim.png"} 초기 데이터를 배치함 */
    for (int i = 0; i < 3; i++) {
        art_save_png(out, names[i], sheets[i]);
        UnloadImage(sheets[i]); /* CPU 이미지 메모리를 해제함 */
    }
}
int art_stage_wildlife(int argc, char **argv) { /* art_stage_wildlife 함수의 처리 범위를 정의함 */
    const char *out = argc > 2 ? argv[2] : art_stage_output();
    if (argc > 1 && !strcmp(argv[1], "--check"))
        return 0; /* 0 반환 */
    const char *in = argc > 1 ? argv[1] : art_input("wildlife");
    const char *names[4] = {"animal_walk.png", "animal_attack.png", "animal_swim_all.png",
                            "animal_young.png"}; /* 이름목록(names)의 순서에 맞춰 "animal_young.png"} 초기 데이터를 배치함 */
    Image sheets[4];
    for (int i = 0; i < 4; i++)
        sheets[i] = extend(out, names[i]); /* sheets[i]: extend 반환값 저장 */
    const char *raw[5] = {"reindeer.png", "turtle.png", "boar.png", "pangolin.png",
                          "zebra_counterattack.png"};
    for (int i = 0; i < 5; i++) { /* int i = 0부터 i < 5 동안 반복함 */
        Image source = art_read_png(in, raw[i]);
        if (!source.data) {
            art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
            continue;
        }
        art_clean(&source); /* 알파 경계를 정리해 배경 잔상을 제거함 */
        int rows = i == 1 || i == 2 ? 2 : 1, maximum = 1;
        for (int r = 0; r < rows; r++)
            for (int f = 0; f < 4; f++) { /* int f = 0부터 f < 4 동안 반복함 */
                Image cell = art_cut(source, f, r, 4, rows);
                Rectangle border = GetImageAlphaBorder(cell, .08f);
                maximum = (int)fmaxf((float)maximum, fmaxf(border.width, border.height)); /* 최댓값(maximum): (float)maximum·fmaxf(border.width, border.heigh… 중 큰 값 저장 */
                UnloadImage(cell);
            }
        float scale = 88.0f / maximum; /* 배율(scale): 초기값으로 88.0f / maximum 이용 */
        if (i < 4)
            append(&sheets[0], source, 35 + i, 0, rows, scale);
        if (i == 1) /* i == 1 조건에 따라 분기함 */
            append(&sheets[2], source, 36, 1, rows, scale);
        if (i == 2)
            append(&sheets[1], source, 37, 1, rows, scale); /* append 함수를 호출함 */
        if (i == 4) {
            memset((Color *)sheets[1].data + (size_t)30 * 96 * 384, 0, (size_t)96 * 384 * sizeof(Color));
            append(&sheets[1], source, 30, 0, rows, scale); /* append 함수를 호출함 */
        }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    variants(in, out);
    for (int i = 0; i < 4; i++) { /* int i = 0부터 i < 4 동안 반복함 */
        art_save_png(out, names[i], sheets[i]);
        UnloadImage(sheets[i]); /* CPU 이미지 메모리를 해제함 */
    }
    return art_errors ? 1 : 0; /* art_errors ? 1 : 0 반환 */
}
