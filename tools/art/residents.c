#include "image_ops.h"
#include "pipeline.h"

static const char *const hair_names[6] = {"brown", "blond", "black", "red", "silver", "navy"}; /* static const char *const hair_names[6]: 배열·구조체 초기 항목을 지정함 */
static const char *const outfit_names[4] = {"camp", "lodge", "barracks", "garrison"};
/* 낮은 신뢰도의 반투명 배경을 이진 알파로 굳히기 전에 버립니다. 색상은 바꾸지 않습니다. */
static void resident_alpha(Image *image, const char *name) { /* 거주민 투명도 관련 처리를 수행함 */
    if (!image->data)
        return; /* 현재 함수 처리를 끝냄 */
    Color *pixels = image->data;
    int discarded = 0, retained = 0;
    for (int i = 0; i < image->width * image->height; i++) { /* int i = 0부터 i < image->width * image->height 동안 반복함 */
        if (pixels[i].a < 232) {
            discarded += pixels[i].a >= 96;
            pixels[i].a = 0; /* pixels[i].a: 0 저장 */
        } else
            retained++; /* retained를 1 증가시킴 */
    }
    printf("RESIDENT_ALPHA\t%s\t%d\t%d\n", name, discarded, retained); /* 콘솔에 서식 문자열을 출력함 */
}
static int appearance_id(int hair, int variant, int sex) { /* appearance 식별자 관련 처리를 수행함 */
    return variant == 1 ? hair * 2 + sex : 12 + hair * 6 + (variant - 2) * 2 + sex; /* variant == 1 ? hair * 2 + sex : 12 + hair * 6 + (variant - 2) * 2 + sex 반환 */
}
static void padded_paste(Image *atlas, Image frame, int col, int row, int size, float scale) { /* padded_paste 함수의 처리 범위를 정의함 */
    int width = (int)(frame.width * scale + .5f), height = (int)(frame.height * scale + .5f); /* 너비(width): 초기값으로 (int)(frame.width * scale + .5f), height = (int)(frame.height * scale + .… 이용 */
    if (width < 1 || height < 1 || width > size - 4 || height > size - 4) {
        art_errors++;
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    ImageResizeNN(&frame, width, height); /* 최근접 표본으로 이미지 크기를 맞춤 */
    ImageDraw(atlas, frame, (Rectangle){0, 0, (float)width, (float)height},
              (Rectangle){col * (float)size + (size - width) / 2.0f, (row + 1) * (float)size - 2 - height,
                          (float)width, (float)height}, /* ImageDraw 호출의 후속 인자를 지정함: (float)width, (float)height} */
              WHITE);
    UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
}
static void pair_frames(Image *atlas, Image source, int hair, int variant, int action, int uniform) { /* pair_frames 함수의 처리 범위를 정의함 */
    for (int sex = 0; sex < 2; sex++) { /* int sex = 0부터 sex < 2 동안 반복함 */
        Image frames[12];
        int maximum = 1;
        for (int d = 0; d < 3; d++) /* int d = 0부터 d < 3 동안 반복함 */
            for (int f = 0; f < 4; f++) {
                Image im = art_cut(source, f, sex * 3 + d, 4, 6);
                frames[d * 4 + f] = im; /* frames[d * 4 + f]: 이미지(im) 저장 */
                if (im.width > maximum)
                    maximum = im.width;
                if (im.height > maximum) /* im.height > maximum 조건에 따라 분기함 */
                    maximum = im.height;
            }
        for (int d = 0; d < 3; d++) /* int d = 0부터 d < 3 동안 반복함 */
            for (int f = 0; f < 4; f++)
                padded_paste(atlas, frames[d * 4 + f], d * (uniform ? 8 : 4) + action * 4 + f,
                             appearance_id(hair, variant, sex), 96, 92.0f / maximum); /* appearance 식별자 처리에 appearance_id 함수를 이용함 */
    }
}
static void resident_atlas(const char *in, const char *out) { /* 거주민 아틀라스 관련 처리를 수행함 */
    Image atlas = GenImageColor(1152, 4608, BLANK), old = art_read_png(out, "villagers_identity.png");
    /* 기존 12종의 픽셀 원화를 사용하고 셀 가장자리 여백만 확보합니다. */
    if (old.data)
        for (int r = 0; r < 12; r++)
            for (int c = 0; c < 12; c++) { /* int c = 0부터 c < 12 동안 반복함 */
                Image im = ImageFromImage(old, (Rectangle){c * 96.0f, r * 96.0f, 96, 96});
                art_clean(&im);
                ImageAlphaCrop(&im, .1f); /* 알파 기준으로 투명 여백을 잘라냄 */
                int maximum = im.width > im.height ? im.width : im.height;
                padded_paste(&atlas, im, c, r, 96, maximum > 92 ? 92.0f / maximum : 1.0f); /* padded_paste 함수를 호출함 */
            }
    UnloadImage(old);
    for (int hair = 0; hair < 6; hair++) /* int hair = 0부터 hair < 6 동안 반복함 */
        for (int v = 2; v <= 4; v++) {
            char name[96];
            snprintf(name, sizeof(name), "villagers_%s_%d.png", hair_names[hair], v); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            Image source = art_read_png(in, name);
            resident_alpha(&source, name);
            if (source.data) /* source.data 조건에 따라 분기함 */
                pair_frames(&atlas, source, hair, v, 0, 0);
            UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
        }
    art_save_png(out, "villagers.png", atlas);
    Image preview = GenImageColor(576, 768, (Color){28, 38, 37, 255}); /* 이미지(preview): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    for (int i = 0; i < 48; i++)
        ImageDraw(&preview, atlas, (Rectangle){0, i * 96.0f, 96, 96},
                  (Rectangle){(i % 6) * 96.0f, (i / 6) * 96.0f, 96, 96}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
    art_save_png(art_stage_output(), "residents_preview.png", preview);
    UnloadImage(preview);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
}
static void uniform_atlases(const char *in, const char *out) { /* 근무복 atlases 관련 처리를 수행함 */
    for (int outfit = 0; outfit < 4; outfit++) { /* int outfit = 0부터 outfit < 4 동안 반복함 */
        Image atlas = GenImageColor(2304, 4608, BLANK);
        char name[128];
        for (int hair = 0; hair < 6; hair++) /* int hair = 0부터 hair < 6 동안 반복함 */
            for (int v = 1; v <= 4; v++)
                for (int action = 0; action < 2; action++) {
                    snprintf(name, sizeof(name), "uniform_%s_%s_%d_%s.png", outfit_names[outfit], /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                             hair_names[hair], v, action ? "attack" : "walk");
                    Image source = art_read_png(in, name);
                    resident_alpha(&source, name); /* 거주민 투명도 처리에 resident_alpha 함수를 이용함 */
                    if (source.data)
                        pair_frames(&atlas, source, hair, v, action, 1);
                    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
                }
        snprintf(name, sizeof(name), "uniform_%s.png", outfit_names[outfit]);
        art_save_png(out, name, atlas); /* 이미지를 PNG로 저장함 */
        Image preview = GenImageColor(1152, 768, (Color){28, 38, 37, 255});
        for (int i = 0; i < 48; i++)
            for (int action = 0; action < 2; action++) /* int action = 0부터 action < 2 동안 반복함 */
                ImageDraw(&preview, atlas, (Rectangle){action * 576.0f, i * 96.0f, 96, 96},
                          (Rectangle){((i % 6) * 2 + action) * 96.0f, (i / 6) * 96.0f, 96, 96}, WHITE);
        snprintf(name, sizeof(name), "uniform_%s_preview.png", outfit_names[outfit]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        art_save_png(art_stage_output(), name, preview);
        UnloadImage(preview);
        UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    }
}
static void scenery_frames(const char *in, const char *out, const char *raw, const char *key, int columns, /* scenery_frames 함수의 처리 범위를 정의함 */
                           int rows, int size) {
    Image source = art_read_png(in, raw);
    if (!source.data) /* source의 데이터(data) 값이 비어 있는지 확인함 */
        return;
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < columns; c++) { /* int c = 0부터 c < columns 동안 반복함 */
            Image im = art_cut(source, c, r, columns, rows);
            char name[96];
            int maximum = im.width > im.height ? im.width : im.height; /* 최댓값(maximum): 초기값으로 im.width > im.height ? im.width : im.height 이용 */
            float scale = (size - 4.0f) / maximum;
            ImageResizeNN(&im, (int)(im.width * scale + .5f), (int)(im.height * scale + .5f));
            snprintf(name, sizeof(name), "%s_%d.png", key, r * columns + c); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            art_save_png(out, name, im);
            UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
static void farm_atlas(const char *in, const char *out) { /* 농장 아틀라스 관련 처리를 수행함 */
    const char *const names[5] = {"cropland.png", "farm.png", "irrigated.png", "orchard.png", "garden.png"}; /* const char *const names[5]: 배열·구조체 초기 항목을 지정함 */
    Image atlas = GenImageColor(1024, 5376, BLANK);
    for (int type = 0; type < 5; type++) {
        Image source = art_read_png(in, names[type]); /* 이미지(source): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
        if (!source.data)
            continue;
        int rows = type == 3 ? 5 : 4; /* 행수(rows): 초기값으로 type == 3 ? 5 : 4 이용 */
        for (int row = 0; row < rows; row++)
            for (int rot = 0; rot < 4; rot++) {
                Image im = art_cut(source, rot, row, 4, rows); /* 이미지(im): 초기값으로 시트에서 분리한 셀 이미지 이용 */
                int maximum = im.width > im.height ? im.width : im.height;
                int target = type == 3 ? (row ? type * 4 + row - 1 : 20) : type * 4 + row;
                padded_paste(&atlas, im, rot, target, 256, 252.0f / maximum); /* padded_paste 함수를 호출함 */
            }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "farms_seasons.png", atlas);
    Image preview = GenImageColor(512, 768, (Color){28, 38, 37, 255}); /* 이미지(preview): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 4; c++) {
            Image im = /* for의 조건식에 Image im = 항목을 결합함 */
                ImageFromImage(atlas, (Rectangle){c * 256.0f, (r == 5 ? 20 : r * 4 + 1) * 256.0f, 256, 256});
            ImageResizeNN(&im, 128, 128);
            ImageDraw(&preview, im, (Rectangle){0, 0, 128, 128}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                      (Rectangle){c * 128.0f, r * 128.0f, 128, 128}, WHITE);
            UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        }
    art_save_png(art_stage_output(), "farms_preview.png", preview);
    UnloadImage(preview); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(atlas);
}
static void small_atlas(const char *in, const char *out, const char *name, int columns, int rows, int size) { /* small 아틀라스 관련 처리를 수행함 */
    Image source = art_read_png(in, name), atlas = GenImageColor(columns * size, rows * size, BLANK);
    if (source.data)
        for (int row = 0; row < rows; row++) /* int row = 0부터 row < rows 동안 반복함 */
            for (int col = 0; col < columns; col++) {
                Image im = art_cut(source, col, row, columns, rows);
                int maximum = im.width > im.height ? im.width : im.height; /* 최댓값(maximum): 초기값으로 im.width > im.height ? im.width : im.height 이용 */
                padded_paste(&atlas, im, col, row, size, (size - 4.0f) / maximum);
            }
    art_save_png(out, name, atlas); /* 이미지를 PNG로 저장함 */
    UnloadImage(source);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
}
static void changed_animals(const char *in, const char *out) { /* 변경여부 동물목록 관련 처리를 수행함 */
    Image source = art_read_png(in, "fantasy.png"), walk = art_read_png(out, "animal_walk_identity.png"), /* 이미지(source): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
          attack = art_read_png(out, "animal_attack_identity.png");
    const int source_rows[2] = {1, 4}, target_rows[2] = {25, 28};
    if (source.data && walk.data && attack.data) /* source.data && walk.data && attack.data 조건에 따라 분기함 */
        for (int i = 0; i < 2; i++)
            for (int action = 0; action < 2; action++) {
                Image *atlas = action ? &attack : &walk; /* 이미지(atlas): 초기값으로 action ? &attack : &walk 이용 */
                ImageDrawRectangle(atlas, 0, target_rows[i] * 96, 384, 96, BLANK);
                Image frames[4];
                int maximum = 1; /* 최댓값(maximum): 초기값으로 1 이용 */
                for (int f = 0; f < 4; f++) {
                    frames[f] = art_cut(source, action * 4 + f, source_rows[i], 8, 6);
                    if (frames[f].width > maximum) /* frames[f].width > maximum 조건에 따라 분기함 */
                        maximum = frames[f].width;
                    if (frames[f].height > maximum)
                        maximum = frames[f].height; /* 최댓값(maximum): frames[f].height 저장 */
                }
                for (int f = 0; f < 4; f++)
                    padded_paste(atlas, frames[f], f, target_rows[i], 96, 92.0f / maximum); /* padded_paste 함수를 호출함 */
            }
    art_save_png(out, "animal_walk_fantasy.png", walk);
    art_save_png(out, "animal_attack_fantasy.png", attack); /* 이미지를 PNG로 저장함 */
    Image icons = art_read_png(out, "animals_identity.png");
    if (icons.data && walk.data)
        for (int i = 0; i < 2; i++) { /* int i = 0부터 i < 2 동안 반복함 */
            int k = target_rows[i];
            ImageDrawRectangle(&icons, (k % 4) * 96, (k / 4) * 96, 96, 96, BLANK);
            ImageDraw(&icons, walk, (Rectangle){96, k * 96.0f, 96, 96}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                      (Rectangle){(k % 4) * 96.0f, (k / 4) * 96.0f, 96, 96}, WHITE);
        }
    art_save_png(out, "animals_fantasy.png", icons); /* 이미지를 PNG로 저장함 */
    UnloadImage(icons);
    UnloadImage(source);
    UnloadImage(walk); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(attack);
}
static void changed_cult(const char *in, const char *out) { /* 변경여부 cult 관련 처리를 수행함 */
    Image source = art_read_png(in, "raid_cult.png"), walk = art_read_png(out, "raider_walk.png"),
          attack = art_read_png(out, "raider_attack.png");
    if (source.data && walk.data && attack.data) /* source.data && walk.data && attack.data 조건에 따라 분기함 */
        for (int i = 0; i < 5; i++) {
            Image frames[24];
            int maximum = 1, type = 23 + i; /* 최댓값(maximum): 초기값으로 1, type = 23 + i 이용 */
            for (int d = 0; d < 3; d++)
                for (int f = 0; f < 8; f++) {
                    Image im = art_cut(source, f, i * 3 + d, 8, 15); /* 이미지(im): 초기값으로 시트에서 분리한 셀 이미지 이용 */
                    frames[d * 8 + f] = im;
                    if (im.width > maximum)
                        maximum = im.width; /* 최댓값(maximum): im의 너비(width) 저장 */
                    if (im.height > maximum)
                        maximum = im.height; /* 최댓값(maximum): im의 높이(height) 저장 */
                }
            for (int d = 0; d < 3; d++)
                for (int f = 0; f < 8; f++) { /* int f = 0부터 f < 8 동안 반복함 */
                    Image *atlas = f < 4 ? &walk : &attack;
                    int col = (type % 4) * 4 + f % 4, row = (type / 4) * 3 + d;
                    ImageDrawRectangle(atlas, col * 96, row * 96, 96, 96, BLANK); /* ImageDrawRectangle 함수를 호출함 */
                    padded_paste(atlas, frames[d * 8 + f], col, row, 96, 92.0f / maximum); /* padded_paste 함수를 호출함 */
                }
        }
    art_save_png(out, "enemies_walk.png", walk); /* 이미지를 PNG로 저장함 */
    art_save_png(out, "enemies_attack.png", attack);
    UnloadImage(source);
    UnloadImage(walk); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(attack);
}
static void sprite_manifest(const char *out) { /* 스프라이트 원장 관련 처리를 수행함 */
    char path[GAME_PATH_BYTES];
    size_t capacity = 1024 * 1024, used = 0;
    char *csv = malloc(capacity); /* csv: 초기값으로 할당한 메모리 포인터 이용 */
    if (!csv) {
        art_errors++;
        return; /* 현재 함수 처리를 끝냄 */
    }
    used += (size_t)snprintf(csv, capacity,
                             "appearance,outfit,direction,action,frame,x,y,width,height,pivot_x,pivot_y\n"); /* 원본 행수(source_rows)의 순서에 맞춰 "appearance,outfit,direction,action,frame,x,y,width,height,pivot_x,pivot_y\n") 초기 데이터를 배치함 */
    for (int person = 0; person < 48; person++)
        for (int outfit = 0; outfit < 5; outfit++)
            for (int d = 0; d < 3; d++) /* int d = 0부터 d < 3 동안 반복함 */
                for (int action = 0; action < (outfit ? 2 : 1); action++)
                    for (int f = 0; f < 4; f++) {
                        int col = d * (outfit ? 8 : 4) + action * 4 + f; /* 열(col): 초기값으로 d * (outfit ? 8 : 4) + action * 4 + f 이용 */
                        used += (size_t)snprintf(csv + used, capacity - used,
                                                 "%d,%d,%d,%d,%d,%d,%d,96,96,48,94\n", person, outfit, d,
                                                 action, f, col * 96, person * 96); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                    }
    if (!game_join_path(path, sizeof(path), out, "sprites_layout.csv") || !game_write_bytes(path, csv, used))
        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
    free(csv);
}
static void check_cells(const char *out, const char *name, int columns, int rows, int size) { /* 전체칸수 처리를 검사함 */
    Image im = art_read_png(out, name);
    if (!im.data)
        return; /* 현재 함수 처리를 끝냄 */
    if (im.width != columns * size || im.height != rows * size) {
        fprintf(stderr, u8"잘못된 크기: %s\n", name);
        art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
        UnloadImage(im);
        return; /* 현재 함수 처리를 끝냄 */
    }
    Color *pixels = im.data;
    for (int row = 0; row < rows; row++) /* int row = 0부터 row < rows 동안 반복함 */
        for (int col = 0; col < columns; col++) {
            int count = 0, border = 0, white = 0;
            int optional = 0, margin = 2; /* optional: 초기값으로 0, margin = 2 이용 */
            /* 기존 프레임의 발밑은 보존하고 새 프레임에2픽셀 여백을 요구합니다. */
            if (!strncmp(name, "raider_", 7) || !strncmp(name, "enemies_", 8)) {
                int type = row / 3 * 4 + col / 4;
                if (type < 23) /* type < 23 조건에 따라 분기함 */
                    margin = 0;
            }
            if (!strncmp(name, "animal_", 7) && row != 25 && row != 28) /* !strncmp(name, "animal_", 7) && row != 25 && row != 28 조건에 따라 분기함 */
                margin = 0;
            if (!strcmp(name, "animal_attack_fantasy.png")) {
                CoreAnimalInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
                core_expansion_animal_info(row, &info);
                optional = !info.attack || row == 2 || row == 4 || row == 5 || row == 15 || row == 22; /* optional: !info.attack || row == 2 || row == 4 || row == 5 || row == 15 || row == 22 저장 */
            }
            for (int y = 0; y < size; y++)
                for (int x = 0; x < size; x++) /* int x = 0부터 x < size 동안 반복함 */
                    if (pixels[(row * size + y) * im.width + col * size + x].a) {
                        Color c = pixels[(row * size + y) * im.width + col * size + x];
                        white += c.a >= 128 && c.r > 225 && c.g > 225 && c.b > 225; /* white: c.a >= 128 && c.r > 225 && c.g > 225 && c.b > 225 더함 */
                        count++;
                        if (x < margin || x >= size - margin || y < margin || y >= size - margin)
                            border++; /* border를 1 증가시킴 */
                    }
            int character = !strncmp(name, "uniform_", 8) || !strcmp(name, "villagers.png");
            if ((!count && !optional) || border || (character && white > size * size / 3)) { /* (!count && !optional) || border || (character && white > size * size / 3) 조건에 따라 분기함 */
                fprintf(stderr, u8"잘못된 셀: %s %d,%d (픽셀 %d, 여백 침범 %d)\n", name, col, row, count,
                        border);
                art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
            }
        }
    UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
}
int art_stage_residents(int argc, char **argv) { /* stage 거주정원 관련 처리를 수행함 */

    const char *in = art_input("residents"), *out = art_stage_output(); /* in: 초기값으로 art_input 반환값 이용 */
    SetTraceLogLevel(LOG_WARNING);
    if (argc > 1 && !strcmp(argv[1], "--check")) {
        if (argc > 2) /* argc > 2 조건에 따라 분기함 */
            out = argv[2];
        check_cells(out, "villagers.png", 12, 48, 96);
        for (int i = 0; i < 4; i++) { /* int i = 0부터 i < 4 동안 반복함 */
            char name[64];
            snprintf(name, sizeof(name), "uniform_%s.png", outfit_names[i]);
            check_cells(out, name, 24, 48, 96); /* 전체칸수 처리를 검사함 (check_cells) */
        }
        check_cells(out, "enemies_walk.png", 16, 21, 96);
        check_cells(out, "enemies_attack.png", 16, 21, 96); /* 전체칸수 처리를 검사함 (check_cells) */
        check_cells(out, "animal_walk_fantasy.png", 4, 30, 96);
        check_cells(out, "animal_attack_fantasy.png", 4, 30, 96);
        check_cells(out, "farms_seasons.png", 4, 21, 256); /* 전체칸수 처리를 검사함 (check_cells) */
        check_cells(out, "life_icons.png", 5, 1, 64);
        check_cells(out, "rocks.png", 3, 5, 128);
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        int base = argc > 1 && !strcmp(argv[1], "--base"), scene = argc > 1 && !strcmp(argv[1], "--scenery"),
            uniform = argc > 1 && !strcmp(argv[1], "--uniform");
        if (base || (!scene && !uniform)) /* base || (!scene && !uniform) 조건에 따라 분기함 */
            resident_atlas(in, out);
        if (uniform || (!base && !scene))
            uniform_atlases(in, out); /* 근무복 atlases 처리에 uniform_atlases 함수를 이용함 */
        if (scene || (!base && !uniform)) {
            farm_atlas(in, out);
            scenery_frames(in, out, "manors.png", "manor", 3, 2, 384); /* scenery_frames 함수를 호출함 */
            scenery_frames(in, out, "gatherer.png", "gatherer", 4, 1, 256);
            scenery_frames(in, out, "garrison.png", "garrison", 4, 1, 384);
            small_atlas(in, out, "rocks.png", 3, 5, 128); /* small 아틀라스 처리에 small_atlas 함수를 이용함 */
            small_atlas(in, out, "life_icons.png", 5, 1, 64);
            changed_animals(in, out);
            changed_cult(in, out); /* 변경여부 cult 처리에 changed_cult 함수를 이용함 */
        }
        if (!base && !scene)
            sprite_manifest(out); /* 스프라이트 원장 처리에 sprite_manifest 함수를 이용함 */
    }

    if (art_errors)
        fprintf(stderr, u8"원화 처리 오류: %d\n", art_errors); /* 지정 스트림에 서식 문자열을 기록함 */
    return art_errors ? 1 : 0;
}
