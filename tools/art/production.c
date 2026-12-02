#include "image_ops.h"
#include "pipeline.h"
#include "sprite_layout.h" /* sprite_layout.h의 선언을 이용함 */
static Image production_read_png(const char *dir, const char *name) { /* 생산 읽기 png 관련 처리를 수행함 */
    Image im = art_read_png(dir, name);
    if (!im.data) /* im의 데이터(data) 값이 비어 있는지 확인함 */
        fprintf(stderr, "missing %s/%s\n", dir, name);
    return im; /* 이미지(im) 반환 */
}
#include "platform.h"
#include "sprite_layout.h" /* sprite_layout.h의 선언을 이용함 */
#include <castle_expansion.h>

static Image production_cell(Image im, int col, int row, int columns, int rows) { /* 생산 칸 관련 처리를 수행함 */
    Image frame = ImageFromImage( /* 이미지(frame): 초기값으로 ImageFromImage( 이용 */
        im, (Rectangle){col * (float)im.width / (float)columns, row * (float)im.height / (float)rows,
                        (float)im.width / (float)columns, (float)im.height / (float)rows});
    art_clean(&frame); /* 알파 경계를 정리해 배경 잔상을 제거함 */
    return frame;
}
static void production_clear(Image *im, int x, int y, int w, int h) { /* 생산 처리를 초기화함 */
    Color *pixels = im->data;
    for (int yy = y; yy < y + h; yy++)
        memset(pixels + (size_t)yy * im->width + x, 0, (size_t)w * sizeof(Color)); /* pixels + (size_t)yy * im->width + x 메모리를 0으로 채움 */
}
static void production_fit(Image *out, Image frame, int col, int row, int size, int extent, int center) { /* 생산 맞춤 관련 처리를 수행함 */
    if (!frame.data) { /* frame의 데이터(data) 값이 비어 있는지 확인함 */
        art_errors++;
        return; /* 현재 함수 처리를 끝냄 */
    }
    Rectangle bounds = GetImageAlphaBorder(frame, .1f);
    if (bounds.width < 1 || bounds.height < 1) { /* bounds.width < 1 || bounds.height < 1 조건에 따라 분기함 */
        UnloadImage(frame);
        return; /* 현재 함수 처리를 끝냄 */
    }
    ImageAlphaCrop(&frame, .1f);
    float scale = /* ImageAlphaCrop 호출의 후속 인자를 지정함: float scale = */
        extent / (float)((float)frame.width > (float)frame.height ? (float)frame.width : (float)frame.height);
    ImageResizeNN(&frame, (int)((float)frame.width * scale + .5f), (int)((float)frame.height * scale + .5f));
    ImageDraw(out, frame, (Rectangle){0, 0, (float)frame.width, (float)frame.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
              (Rectangle){col * (float)size + (size - (float)frame.width) * .5f,
                          row * (float)size +
                              (center ? (size - (float)frame.height) * .5f : size - (float)frame.height - 2), /* ImageDraw 호출의 후속 인자를 지정함: (center ? (size - (float)frame.height) * .5f : size - (float)frame.he… */
                          (float)frame.width, (float)frame.height},
              WHITE);
    UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
}
static Image production_row(Image input, int source_row, int first, int count, int columns, int rows, /* 생산 행 관련 처리를 수행함 */
                            int size) { /* production_row 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Image out = GenImageColor(size * count, size, BLANK), frames[8];
    int maximum = 1;
    for (int f = 0; f < count; f++) { /* int f = 0부터 f < count 동안 반복함 */
        frames[f] = art_cut(input, first + f, source_row, columns, rows);
        if (frames[f].width > maximum)
            maximum = frames[f].width; /* 최댓값(maximum): frames[f].width 저장 */
        if (frames[f].height > maximum)
            maximum = frames[f].height; /* 최댓값(maximum): frames[f].height 저장 */
    }
    float scale = (size - 4) / (float)maximum;
    for (int f = 0; f < count; f++) { /* int f = 0부터 f < count 동안 반복함 */
        Image frame = frames[f];
        ImageResizeNN(&frame, (int)((float)frame.width * scale + .5f),
                      (int)((float)frame.height * scale + .5f)); /* ImageResizeNN 호출의 후속 인자를 지정함: (int)((float)frame.height * scale + .5f)) */
        ImageDraw(&out, frame, (Rectangle){0, 0, (float)frame.width, (float)frame.height},
                  (Rectangle){f * (float)size + (size - (float)frame.width) * .5f,
                              size - (float)frame.height - 2.0f, (float)frame.width, (float)frame.height}, /* ImageDraw 호출의 후속 인자를 지정함: size - (float)frame.height - 2.0f, (float)frame.width, (float)frame.h… */
                  WHITE);
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
    }
    return out; /* 이미지(out) 반환 */
}
static void production_paste_row(Image *out, Image row, int index) { /* 생산 paste 행 관련 처리를 수행함 */
    ImageDraw(out, row, (Rectangle){0, 0, (float)row.width, (float)row.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
              (Rectangle){0, index * (float)(float)row.height, (float)row.width, (float)row.height}, WHITE);
}
static void production_animation(const char *in, const char *out, const char *raw, const char *key, int rows, /* 생산 애니메이션 관련 처리를 수행함 */
                                 int first_row, int frames, int size, int centered) {
    Image source = production_read_png(in, raw);
    if (!source.data) /* source의 데이터(data) 값이 비어 있는지 확인함 */
        return;
    for (int r = 0; r < rows; r++) {
        Image strip = GenImageColor(size * frames, size, BLANK); /* 이미지(strip): 초기값으로 지정 크기·바탕색의 이미지 이용 */
        for (int f = 0; f < frames; f++) {
            Image cell = production_cell(source, f, first_row + r, frames, rows + first_row);
            if (centered) { /* centered 조건에 따라 분기함 */
                float scale = fminf(size / (float)(float)cell.width, size / (float)(float)cell.height);
                ImageResizeNN(&cell, (int)((float)cell.width * scale + .5f),
                              (int)((float)cell.height * scale + .5f)); /* ImageResizeNN 호출의 후속 인자를 지정함: (int)((float)cell.height * scale + .5f)) */
                ImageDraw(&strip, cell, (Rectangle){0, 0, (float)cell.width, (float)cell.height},
                          (Rectangle){f * (float)size + (size - (float)cell.width) * .5f,
                                      (size - (float)cell.height) * .5f, (float)cell.width, /* ImageDraw 호출의 후속 인자를 지정함: (size - (float)cell.height) * .5f, (float)cell.width */
                                      (float)cell.height},
                          WHITE);
                UnloadImage(cell); /* CPU 이미지 메모리를 해제함 */
            } else
                production_fit(&strip, cell, f, 0, size, size - 4, 1); /* 생산 맞춤 처리에 production_fit 함수를 이용함 */
        }
        char name[120];
        snprintf(name, sizeof(name), "%s_%d.png", key, r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        art_save_png(out, name, strip);
        UnloadImage(strip); /* CPU 이미지 메모리를 해제함 */
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
/* 생성 원화의 황동 허브를 고정하고 정확한30°/15° 위상을 최근접 표본으로 굽습니다. */
static void production_rotor(const char *in, const char *out, const char *raw, const char *key, int size) { /* 생산 rotor 관련 처리를 수행함 */
    Image source = production_read_png(in, raw);
    if (!source.data) /* source의 데이터(data) 값이 비어 있는지 확인함 */
        return;
    int wind = !strcmp(key, "windmill_blades");
    for (int row = 0; row < 4; row++) { /* int row = 0부터 row < 4 동안 반복함 */
        /* 측면은 고정된 수직 회전면의 투영입니다. 카메라/원근을 프레임마다 바꾸지 않습니다. */
        int source_row = wind ? (row < 2 ? 0 : 2) : (row < 2 ? 1 : 3);
        Image cell = production_cell(source, 0, source_row, 3, 4);
        ImageFormat(&cell, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
        int cw = cell.width, ch = cell.height;
        Color *pixels = cell.data;
        Rectangle b = GetImageAlphaBorder(cell, .1f); /* 사각형(b): 초기값으로 유효 알파 화소를 감싼 사각형 이용 */
        /* 정면의 대칭 외곽 중심이 실제 축입니다. 밝은 목재를 황동으로 오인해 축이 흔들리지 않게 합니다. */
        float hx = b.x + b.width * .5f, hy = b.y + b.height * .5f;
        float radius = fmaxf(fmaxf(hx - b.x, b.x + b.width - hx), fmaxf(hy - b.y, b.y + b.height - hy));
        float scale = size * .46f / fmaxf(1, radius); /* 배율(scale): 초기값으로 size * .46f / fmaxf(1, radius) 이용 */
        float projection = wind ? ((row & 1) ? .10f : 1.0f) : ((row & 1) ? 1.0f : .36f);
        Image strip = GenImageColor(size * GAME_ROTOR_FRAMES, size, BLANK);
        Color *dst = strip.data; /* 색상(dst): 초기값으로 strip의 데이터(data) 이용 */
        for (int f = 0; f < GAME_ROTOR_FRAMES; f++) {
            float angle = f * (wind ? 30.0f : 15.0f) * DEG2RAD, cs = cosf(angle), sn = sinf(angle);
            for (int y = 0; y < size; y++) /* int y = 0부터 y < size 동안 반복함 */
                for (int x = 0; x < size; x++) {
                    float dx = (x - size * .5f) / (scale * projection), dy = (y - size * .5f) / scale;
                    int xx = (int)roundf(hx + dx * cs + dy * sn), yy = (int)roundf(hy - dx * sn + dy * cs); /* 비교가로좌표(xx): 초기값으로 roundf 반환값 이용 */
                    if (xx >= 0 && xx < cw && yy >= 0 && yy < ch)
                        dst[(size_t)y * size * GAME_ROTOR_FRAMES + f * size + x] =
                            pixels[(size_t)yy * cw + xx]; /* dst[(size_t)y * size * GAME_ROTOR_FRAMES + f * size + x]의 초기값·계산식을 이어 구성함 */
                }
        }
        char name[128]; /* name[128] 저장 공간을 선언함 */
        snprintf(name, sizeof(name), "%s_%d.png", key, row);
        art_save_png(out, name, strip);
        UnloadImage(strip); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(cell);
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
static void production_buildings(const char *in, const char *out) { /* 생산 건물목록 관련 처리를 수행함 */
    const char *keys[3] = {"clinic", "lighthouse", "windmill"}; /* *keys[3]: 배열·구조체 초기 항목을 지정함 */
    const char *raws[3] = {"clinic_alpha.png", "lighthouse.png", "windmill_base.png"};
    char name[128];
    for (int k = 0; k < 3; k++) { /* int k = 0부터 k < 3 동안 반복함 */
        Image source = production_read_png(in, raws[k]);
        if (!source.data)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        for (int r = 0; r < 4; r++) {
            Image frame = art_cut(source, r % 2, r / 2, 2, 2);
            if (k == 2) { /* k == 2 조건에 따라 분기함 */
                Image canvas = GenImageColor(384, 512, BLANK);
                production_fit(&canvas, frame, 0, 0, 384, 374, 0);
                /* 본체를 384×512 가상 캔버스의 발밑에 정렬합니다. */
                Image expanded = GenImageColor(384, 512, BLANK);
                ImageDraw(&expanded, canvas, (Rectangle){0, 0, 384, 384}, (Rectangle){0, 128, 384, 384},
                          WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
                UnloadImage(canvas);
                frame = expanded;
            } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                float scale = 384.0f / ((float)frame.width > (float)frame.height ? (float)frame.width
                                                                                 : (float)frame.height);
                ImageResizeNN(&frame, (int)((float)frame.width * scale + .5f), /* 최근접 표본으로 이미지 크기를 맞춤 */
                              (int)((float)frame.height * scale + .5f));
            }
            snprintf(name, sizeof(name), "%s_%d.png", keys[k], r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            art_save_png(out, name, frame);
            UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
        }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    production_rotor(in, out, "windmill_blades.png", "windmill_blades", 256);
    production_rotor(in, out, "irrigated_wheel.png", "irrigated_wheel", 128); /* 생산 rotor 처리에 production_rotor 함수를 이용함 */
    /* 조명 원화의 앞 네 행/뒤 네 행은 같은 축을 유지하는 서로 다른 레이어입니다. */
    Image lights = production_read_png(in, "lighthouse_lighting.png");
    if (lights.data)
        for (int r = 0; r < 4; r++) /* int r = 0부터 r < 4 동안 반복함 */
            for (int layer = 0; layer < 2; layer++) {
                Image strip = GenImageColor(1024, 128, BLANK);
                for (int f = 0; f < 8; f++) { /* int f = 0부터 f < 8 동안 반복함 */
                    Image cell = production_cell(lights, f, r + layer * 4, 8, 8);
                    ImageResizeNN(&cell, 128, 128);
                    ImageDraw(&strip, cell, (Rectangle){0, 0, 128, 128}, (Rectangle){f * 128.0f, 0, 128, 128}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                              WHITE);
                    UnloadImage(cell); /* CPU 이미지 메모리를 해제함 */
                }
                snprintf(name, sizeof(name), "lighthouse_%s_%d.png", layer ? "glow" : "lamp", r);
                art_save_png(out, name, strip); /* 이미지를 PNG로 저장함 */
                UnloadImage(strip);
            }
    UnloadImage(lights); /* CPU 이미지 메모리를 해제함 */
    for (int r = 0; r < 4; r++) {
        snprintf(name, sizeof(name), "windmill_%d.png", r);
        Image base = production_read_png(out, name); /* 이미지(base): 초기값으로 production_read_png 반환값 이용 */
        snprintf(name, sizeof(name), "windmill_blades_%d.png", r);
        Image blades = production_read_png(out, name);
        if (base.data && blades.data) { /* base.data && blades.data 조건에 따라 분기함 */
            GameSpriteBox b = game_building_attachment(CORE_BLD_WINDMILL, r);
            ImageDraw(&base, blades, (Rectangle){0, 0, 256, 256},
                      (Rectangle){b.x * base.width, b.y * base.height, b.w * base.width, b.h * base.height}, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                      WHITE);
            snprintf(name, sizeof(name), "windmill_preview_%d.png", r);
            art_save_png(out, name, base); /* 이미지를 PNG로 저장함 */
        }
        UnloadImage(base);
        UnloadImage(blades); /* CPU 이미지 메모리를 해제함 */
    }
    Image farms = production_read_png(out, "farms_seasons.png"),
          source = production_read_png(in, "irrigated_base.png"), previews = GenImageColor(1024, 1024, BLANK); /* 이미지(source): production_read_png 반환값 저장 */
    if (farms.data && source.data)
        for (int season = 0; season < 4; season++)
            for (int r = 0; r < 4; r++) { /* int r = 0부터 r < 4 동안 반복함 */
                Image frame = art_cut(source, r, season, 4, 4), base = ImageCopy(frame),
                      cell = GenImageColor(256, 256, BLANK);
                production_fit(&cell, base, 0, 0, 256, 252, 0); /* 생산 맞춤 처리에 production_fit 함수를 이용함 */
                production_clear(&farms, r * 256, (8 + season) * 256, 256, 256);
                ImageDraw(&farms, cell, (Rectangle){0, 0, 256, 256},
                          (Rectangle){r * 256.0f, (8 + season) * 256.0f, 256, 256}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                UnloadImage(cell);
                snprintf(name, sizeof(name), "irrigated_wheel_%d.png", r);
                Image wheel = production_read_png(out, name); /* 이미지(wheel): 초기값으로 production_read_png 반환값 이용 */
                GameSpriteBox b = game_building_attachment(CORE_BLD_IRRIGATED_FARM, r);
                ImageDraw(&frame, wheel, (Rectangle){0, 0, 128, 128},
                          (Rectangle){b.x * (float)frame.width, b.y * (float)frame.height, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                                      b.w * (float)frame.width, b.h * (float)frame.height},
                          WHITE);
                if (!season) { /* 계절(season) 중 누락된 인자가 있는지 확인함 */
                    snprintf(name, sizeof(name), "irrigated_farm_%d.png", r);
                    art_save_png(out, name, frame); /* 이미지를 PNG로 저장함 */
                }
                production_fit(&previews, frame, r, season, 256, 252, 0);
                UnloadImage(wheel); /* CPU 이미지 메모리를 해제함 */
            }
    if (farms.data)
        art_save_png(out, "farms.png", farms); /* 이미지를 PNG로 저장함 */
    art_save_png(out, "irrigated_previews.png", previews);
    UnloadImage(previews);
    UnloadImage(farms); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(source);
}
static Image production_four(Image source, int row, int first, int step, int columns, int rows) { /* 생산 four 관련 처리를 수행함 */
    Image out = GenImageColor(384, 96, BLANK);
    Image frames[4];
    int extent = 1; /* 범위(extent): 초기값으로 1 이용 */
    for (int f = 0; f < 4; f++) {
        frames[f] = art_cut(source, first + f * step, row, columns, rows);
        if (frames[f].width > extent) /* frames[f].width > extent 조건에 따라 분기함 */
            extent = frames[f].width;
        if (frames[f].height > extent)
            extent = frames[f].height; /* 범위(extent): frames[f].height 저장 */
    }
    float scale = 92.0f / extent;
    for (int f = 0; f < 4; f++) { /* int f = 0부터 f < 4 동안 반복함 */
        Image *im = &frames[f];
        ImageResizeNN(im, (int)(im->width * scale + .5f), (int)(im->height * scale + .5f));
        ImageDraw(&out, *im, (Rectangle){0, 0, (float)im->width, (float)im->height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                  (Rectangle){f * 96.0f + (96 - im->width) * .5f, 94.0f - im->height, (float)im->width,
                              (float)im->height},
                  WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
        UnloadImage(*im);
    }
    return out; /* 이미지(out) 반환 */
}
static void production_animals(const char *in, const char *out) { /* 생산 동물목록 관련 처리를 수행함 */
    Image old_walk = production_read_png(out, "animal_walk_fantasy.png"), /* 이미지(old_walk): 초기값으로 production_read_png 반환값 이용 */
          old_attack = production_read_png(out, "animal_attack_fantasy.png"),
          old_swim = production_read_png(out, "animal_swim.png"),
          old_babies = production_read_png(out, "animal_babies.png"); /* 이전값 babies(old_babies): production_read_png 반환값 저장 */
    Image walks = GenImageColor(384, 3360, BLANK), attacks = GenImageColor(384, 3360, BLANK),
          swims = GenImageColor(384, 3360, BLANK), babies = GenImageColor(384, 3360, BLANK),
          idle = GenImageColor(576, 576, BLANK); /* idle: 지정 크기·바탕색의 이미지 저장 */
    Image added_attack = production_read_png(in, "animal_attacks_additional.png");
    const char *new_names[5] = {"zebra.png", "capybara.png", "goat.png", "alpaca.png", "turkey.png"},
               *pets[7] = {"cow", "sheep", "pig", "chicken", "goat", "alpaca", "turkey"}; /* *pets[7]: 배열·구조체 초기 항목을 지정함 */
    /* 이 단계의 원본 시트는35행입니다. 뒤 단계가 새 동물 행을 무손실로 덧붙입니다. */
    for (int kind = 0; kind < 35; kind++) {
        CoreAnimalInfo info;
        core_expansion_animal_info(kind, &info); /* 동물종의 이름·생태·전투 기본값을 조회함 */
        Image walk = {0}, attack = GenImageColor(384, 96, BLANK), swim = GenImageColor(384, 96, BLANK),
              baby = GenImageColor(384, 96, BLANK);
        if (kind < 30) { /* kind < 30 조건에 따라 분기함 */
            walk = ImageFromImage(old_walk, (Rectangle){0, kind * 96.0f, 384, 96});
            ImageDraw(&attack, old_attack, (Rectangle){0, kind * 96.0f, 384, 96}, (Rectangle){0, 0, 384, 96},
                      WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
            if (info.swim_milli)
                ImageDraw(&swim, old_swim, (Rectangle){0, kind * 96.0f, 384, 96}, (Rectangle){0, 0, 384, 96},
                          WHITE); /* ImageDraw 호출의 후속 인자를 지정함: WHITE) */
            if (info.livestock)
                ImageDraw(&baby, old_babies, (Rectangle){0, (kind - 7) * 96.0f, 384, 96},
                          (Rectangle){0, 0, 384, 96}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        } else {
            Image source = production_read_png(in, new_names[kind - 30]);
            walk = production_four(source, 0, 0, 2, 8, 3); /* 이미지(walk): production_four 반환값 저장 */
            if (info.livestock) {
                UnloadImage(baby);
                baby = production_four(source, 2, 0, 1, 8, 3); /* baby: production_four 반환값 저장 */
            }
            if (info.swim_milli) {
                UnloadImage(swim); /* CPU 이미지 메모리를 해제함 */
                swim = production_four(source, 2, 0, 2, 8, 3);
            }
            UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
        }
        if (kind == 2 || kind == 4 || kind == 15 || kind == 22) {
            int row = kind == 2 ? 0 : kind == 4 ? 1 : kind == 15 ? 2 : 3; /* 이미지(row): 초기값으로 kind == 2 ? 0 : kind == 4 ? 1 : kind == 15 ? 2 : 3 이용 */
            UnloadImage(attack);
            attack = production_row(added_attack, row, 0, 4, 4, 4, 96); /* 공격력(attack): production_row 반환값 저장 */
        }
        /* 사용하지 않는 공격 칸은 비워 두고 실제 공격종만 등록합니다. */
        if (info.attack && GetImageAlphaBorder(attack, .1f).width < 1) {
            UnloadImage(attack);
            attack = ImageCopy(walk); /* 공격력(attack): ImageCopy 반환값 저장 */
        }
        char name[128], file[160];
        if (info.livestock) /* info.livestock 조건에 따라 분기함 */
            snprintf(name, sizeof(name), "livestock_%s", pets[kind <= 10 ? kind - 7 : kind - 28]);
        else if (kind == 30 || kind == 31)
            snprintf(name, sizeof(name), "%s", kind == 30 ? "animal_zebra" : "animal_capybara"); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        else
            snprintf(name, sizeof(name), "animal_kind%d", kind);
        const char *states[4] = {"walk", "attack", "swim", "baby"}; /* *states[4]: 배열·구조체 초기 항목을 지정함 */
        Image images[4] = {walk, attack, swim, baby};
        for (int s = 0; s < 4; s++)
            if (s == 0 || (s == 1 && info.attack) || (s == 2 && info.swim_milli) || /* s == 0 || (s == 1 && info.attack) || (s == 2 && info.swim_milli) || 조건에 따라 분기함 */
                (s == 3 && info.livestock)) {
                snprintf(file, sizeof(file), "%s_%s.png", name, states[s]);
                art_save_png(out, file, images[s]); /* 이미지를 PNG로 저장함 */
            }
        production_paste_row(&walks, walk, kind);
        production_paste_row(&attacks, attack, kind); /* 생산 paste 행 처리에 production_paste_row 함수를 이용함 */
        production_paste_row(&swims, swim, kind);
        production_paste_row(&babies, baby, kind);
        ImageDraw(&idle, walk, (Rectangle){96, 0, 96, 96}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                  (Rectangle){kind % 6 * 96.0f, kind / 6 * 96.0f, 96, 96}, WHITE);
        for (int s = 0; s < 4; s++)
            UnloadImage(images[s]); /* CPU 이미지 메모리를 해제함 */
    }
    Image alpaca = production_read_png(art_input("settlement"), "animal_walk_1.png");
    if (alpaca.data) { /* alpaca.data 조건에 따라 분기함 */
        Image original = art_cut(alpaca, 0, 1, 4, 4), cell = GenImageColor(96, 96, BLANK);
        production_fit(&cell, original, 0, 0, 96, 92, 0);
        production_clear(&idle, 288, 480, 96, 96); /* 생산 처리를 초기화함 (production_clear) */
        ImageDraw(&idle, cell, (Rectangle){0, 0, 96, 96}, (Rectangle){288, 480, 96, 96}, WHITE);
        UnloadImage(cell); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "animals.png", idle);
    art_save_png(out, "animal_walk.png", walks); /* 이미지를 PNG로 저장함 */
    art_save_png(out, "animal_attack.png", attacks);
    art_save_png(out, "animal_swim_all.png", swims);
    art_save_png(out, "animal_young.png", babies); /* 이미지를 PNG로 저장함 */
    UnloadImage(alpaca);
    UnloadImage(idle);
    UnloadImage(walks); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(attacks);
    UnloadImage(swims);
    UnloadImage(babies); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(added_attack);
    UnloadImage(old_walk);
    UnloadImage(old_attack); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(old_swim);
    UnloadImage(old_babies); /* CPU 이미지 메모리를 해제함 */
}
static int production_road_pixel(int mask, int x, int y) { /* 생산 도로 화소 관련 처리를 수행함 */
    int west = x < 8, east = x >= 56, north = y < 8, south = y >= 56; /* west: 초기값으로 x < 8, east = x >= 56, north = y < 8, south = y >= 56 이용 */
    if (!west && !east && !north && !south)
        return 1;
    if (north && !west && !east) /* north && !west && !east 조건에 따라 분기함 */
        return mask & 1;
    if (east && !north && !south)
        return mask & 2; /* mask & 2 반환 */
    if (south && !west && !east)
        return mask & 4;
    if (west && !north && !south) /* west && !north && !south 조건에 따라 분기함 */
        return mask & 8;
    if (north && east)
        return (mask & 1) && (mask & 2) && (mask & 16); /* (mask & 1) && (mask & 2) && (mask & 16) 반환 */
    if (south && east)
        return (mask & 2) && (mask & 4) && (mask & 32);
    if (south && west) /* south && west 조건에 따라 분기함 */
        return (mask & 4) && (mask & 8) && (mask & 64);
    return (mask & 8) && (mask & 1) && (mask & 128); /* (mask & 8) && (mask & 1) && (mask & 128) 반환 */
}
static void production_roads(const char *in, const char *out) { /* 생산 도로 관련 처리를 수행함 */
    Image base_roads = production_read_png(out, "road_connections.png"), /* 이미지(base_roads): 초기값으로 production_read_png 반환값 이용 */
          connected = GenImageColor(1024, 3072, BLANK);
    if (base_roads.data)
        ImageDraw(&connected, base_roads, (Rectangle){0, 0, 1024, 1024}, (Rectangle){0, 0, 1024, 1024}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                  WHITE);
    const char *keys[2] = {"gravel", "paved"};
    for (int t = 0; t < 2; t++) { /* int t = 0부터 t < 2 동안 반복함 */
        char name[128];
        snprintf(name, sizeof(name), "%s_roads.png", keys[t]);
        Image source = production_read_png(in, name); /* 이미지(source): 초기값으로 production_read_png 반환값 이용 */
        Image material = ImageFromImage(source, (Rectangle){source.width * .825f, source.height * .825f,
                                                            source.width * .1f, source.height * .1f});
        ImageResizeNN(&material, 64, 64); /* 최근접 표본으로 이미지 크기를 맞춤 */
        Image tiles = GenImageColor(256, 256, BLANK), edges = GenImageColor(256, 256, BLANK);
        Color *m = material.data, *pixels = connected.data, *main = tiles.data, *edge = edges.data;
        for (int mask = 0; mask < 256; mask++) /* int mask = 0부터 mask < 256 동안 반복함 */
            for (int y = 0; y < 64; y++)
                for (int x = 0; x < 64; x++)
                    if (production_road_pixel(mask, x, y)) { /* production_road_pixel(mask, x, y) 조건에 따라 분기함 */
                        Color color = m[y * 64 + x];
                        color.a = 255;
                        pixels[((t + 1) * 1024 + (mask / 16) * 64 + y) * 1024 + mask % 16 * 64 + x] = color; /* pixels[((t + 1) * 1024 + (mask / 16) * 64 + y) * 1024 + mas…: 색상(color) 저장 */
                        if (mask < 16) {
                            int p = (mask / 4 * 64 + y) * 256 + mask % 4 * 64 + x;
                            main[p] = color; /* main[p]: 색상(color) 저장 */
                            if (!production_road_pixel(mask, x - 1, y) ||
                                !production_road_pixel(mask, x + 1, y) ||
                                !production_road_pixel(mask, x, y - 1) || /* if의 조건식에 !production_road_pixel(mask, x, y - 1) || 항목을 결합함 */
                                !production_road_pixel(mask, x, y + 1)) {
                                color.a = 120;
                                edge[p] = color; /* edge[p]: 색상(color) 저장 */
                            }
                        }
                    } /* 현재 조건·반복 블록의 처리를 마침 */
        snprintf(name, sizeof(name), "%s_road_tiles.png", keys[t]);
        art_save_png(out, name, tiles);
        snprintf(name, sizeof(name), "%s_road_edges.png", keys[t]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        art_save_png(out, name, edges);
        UnloadImage(source);
        UnloadImage(material); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(tiles);
        UnloadImage(edges); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "road_connections_all.png", connected);
    UnloadImage(connected); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(base_roads);
}
static void production_boats(const char *in, const char *out) { /* 생산 배목록 관련 처리를 수행함 */
    const char *raw[2] = {"fishing_boats.png", "fishing_large.png"};
    for (int k = 0; k < 2; k++) {
        Image source = production_read_png(k ? in : art_input("services"), raw[k]); /* 이미지(source): 초기값으로 production_read_png 반환값 이용 */
        for (int r = 0; r < 4; r++) {
            int source_row = k ? r : (int[]){0, 3, 2, 1}[r];
            Image strip = GenImageColor(512, 128, BLANK); /* 이미지(strip): 초기값으로 지정 크기·바탕색의 이미지 이용 */
            for (int f = 0; f < 4; f++)
                production_fit(&strip, art_cut(source, f, source_row, 4, 4), f, 0, 128, 120, 1);
            char name[128]; /* name[128] 저장 공간을 선언함 */
            snprintf(name, sizeof(name), "fishing_%s_boat_%d.png", k ? "large" : "small", r);
            art_save_png(out, name, strip);
            UnloadImage(strip); /* CPU 이미지 메모리를 해제함 */
        }
        UnloadImage(source);
        char raw_net[64]; /* raw_net[64] 저장 공간을 선언함 */
        snprintf(raw_net, sizeof(raw_net), "%s_nets.png", k ? "large" : "small");
        Image nets = production_read_png(in, raw_net);
        if (nets.data) { /* nets.data 조건에 따라 분기함 */
            /* 원화의 여덟 열 중 양 끝은 여백입니다. 실제 여섯 자세를 펼침·회수8단계로 배치합니다. */
            static const int poses[8] = {1, 2, 3, 4, 4, 5, 6, 6};
            for (int r = 0; r < 4; r++) {
                Image strip = GenImageColor(1024, 128, BLANK); /* 이미지(strip): 초기값으로 지정 크기·바탕색의 이미지 이용 */
                for (int f = 0; f < 8; f++) {
                    Image pose = production_cell(nets, poses[f], r, 8, 4);
                    /* 큰 배 정면 원화의 매듭이 거꾸로 있던 것을 고물 방향에 맞춥니다. */
                    if (k && !r)
                        ImageRotate(&pose, 180);
                    ImageResizeNN(&pose, 128, 128); /* 최근접 표본으로 이미지 크기를 맞춤 */
                    ImageDraw(&strip, pose, (Rectangle){0, 0, 128, 128}, (Rectangle){f * 128.0f, 0, 128, 128},
                              WHITE);
                    UnloadImage(pose); /* CPU 이미지 메모리를 해제함 */
                }
                char name[96];
                snprintf(name, sizeof(name), "%s_net_%d.png", k ? "large" : "small", r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                art_save_png(out, name, strip);
                UnloadImage(strip); /* CPU 이미지 메모리를 해제함 */
            }
            UnloadImage(nets); /* CPU 이미지 메모리를 해제함 */
        }
    }
    /* 항적의 첫 네 행과 마지막 아이콘 행은 별도로 분리합니다. */
    Image source = production_read_png(in, "boat_wake.png");
    if (source.data) {
        for (int r = 0; r < 4; r++) { /* int r = 0부터 r < 4 동안 반복함 */
            Image strip = GenImageColor(384, 96, BLANK);
            for (int f = 0; f < 4; f++)
                production_fit(&strip, production_cell(source, f, r, 4, 5), f, 0, 96, 92, 1); /* 생산 맞춤 처리에 production_fit 함수를 이용함 */
            char name[96];
            snprintf(name, sizeof(name), "boat_wake_%d.png", r);
            art_save_png(out, name, strip); /* 이미지를 PNG로 저장함 */
            UnloadImage(strip);
        }
        Image icons = GenImageColor(256, 64, BLANK); /* 이미지(icons): 초기값으로 지정 크기·바탕색의 이미지 이용 */
        for (int f = 0; f < 4; f++)
            production_fit(&icons, production_cell(source, f, 4, 4, 5), f, 0, 64, 60, 1);
        art_save_png(out, "icon_fishing_states.png", icons); /* 이미지를 PNG로 저장함 */
        Image light = ImageFromImage(icons, (Rectangle){192, 0, 64, 64});
        art_save_png(out, "icon_lighthouse.png", light);
        UnloadImage(light); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(icons);
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    for (int r = 0; r < 4; r++) {
        char name[128], text[512];
        snprintf(name, sizeof(name), "fishing_passenger_offsets_%d.json", r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        GameSpriteBox s0 = game_boat_seat(0, r, 0), s1 = game_boat_seat(0, r, 1),
                      l0 = game_boat_seat(1, r, 0), l1 = game_boat_seat(1, r, 1);
        int n = snprintf( /* n: 초기값으로 snprintf( 이용 */
            text, sizeof(text),
            "{\"direction\":%d,\"small\":[[%.3f,%.3f],[%.3f,%.3f]],\"large\":[[%.3f,%.3f],[%.3f,%.3f]]}\n", r,
            s0.x, s0.y, s1.x, s1.y, l0.x, l0.y, l1.x, l1.y); /* int n의 초기값·계산식을 이어 구성함 */
        char path[GAME_PATH_BYTES];
        if (!game_join_path(path, sizeof(path), out, name) || !game_write_bytes(path, text, (size_t)n))
            art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
    }
}
static void production_extras(const char *in, const char *out) { /* 생산 extras 관련 처리를 수행함 */
    Image paved = production_read_png(out, "paved_road_tiles.png");
    for (int r = 0; r < 4; r++) {
        Image tile = ImageFromImage(paved, (Rectangle){192, 192, 64, 64}); /* 이미지(tile): 초기값으로 ImageFromImage 반환값 이용 */
        char name[80];
        snprintf(name, sizeof(name), "paved_road_%d.png", r);
        art_save_png(out, name, tile); /* 이미지를 PNG로 저장함 */
        UnloadImage(tile);
    }
    UnloadImage(paved); /* CPU 이미지 메모리를 해제함 */
    Image raw = production_read_png(in, "harvest.png"), atlas = production_row(raw, 0, 0, 6, 6, 1, 128);
    art_save_png(out, "field_harvest_phases.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(raw);
    const char *base[2] = {"manor_0.png", "clinic_0.png"},
               *keys[2] = {"icon_territory.png", "icon_clinic.png"}; /* *keys[2]: 배열·구조체 초기 항목을 지정함 */
    for (int k = 0; k < 2; k++) {
        Image source = production_read_png(out, base[k]), icon = GenImageColor(64, 64, BLANK);
        production_fit(&icon, source, 0, 0, 64, 60, 1); /* 생산 맞춤 처리에 production_fit 함수를 이용함 */
        art_save_png(out, keys[k], icon);
        UnloadImage(icon); /* CPU 이미지 메모리를 해제함 */
    }
}

static void production_check(const char *out) { /* 생산 처리를 검사함 */
    const char *names[5] = {"animals.png", "animal_walk.png", "animal_attack.png", "animal_swim_all.png",
                            "animal_young.png"};
    for (int k = 0; k < 5; k++) { /* int k = 0부터 k < 5 동안 반복함 */
        Image im = production_read_png(out, names[k]);
        if (!im.data)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (im.width != (k ? 384 : 576) || im.height != (k ? 3360 : 576))
            art_errors++;
        if (k == 1) /* k == 1 조건에 따라 분기함 */
            for (int row = 0; row < 35; row++)
                for (int f = 0; f < 4; f++) {
                    Image part = ImageFromImage(im, (Rectangle){f * 96.0f, row * 96.0f, 96, 96}); /* 이미지(part): 초기값으로 ImageFromImage 반환값 이용 */
                    if (GetImageAlphaBorder(part, .1f).width < 1)
                        art_errors++;
                    UnloadImage(part); /* CPU 이미지 메모리를 해제함 */
                }
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
    const char *keys[10] = {"clinic",          "lighthouse",      "windmill_blades",    "irrigated_wheel",
                            "lighthouse_lamp", "lighthouse_glow", "fishing_small_boat", "fishing_large_boat", /* keys의 순서에 맞춰 "lighthouse_lamp", "lighthouse_glow", "fishing_small_boat", "fishing_large_boat" 초기 데이터를 배치함 */
                            "small_net",       "large_net"};
    for (int k = 0; k < 10; k++)
        for (int r = 0; r < 4; r++) { /* int r = 0부터 r < 4 동안 반복함 */
            char name[128];
            snprintf(name, sizeof(name), "%s_%d.png", keys[k], r);
            Image im = production_read_png(out, name); /* 이미지(im): 초기값으로 production_read_png 반환값 이용 */
            if (!im.data)
                continue;
            if (GetImageAlphaBorder(im, .1f).width < 1) /* GetImageAlphaBorder(im, .1f).width < 1 조건에 따라 분기함 */
                art_errors++;
            UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
        }
}
int art_stage_production(int argc, char **argv) { /* stage 생산 관련 처리를 수행함 */

    SetTraceLogLevel(LOG_WARNING);
    const char *out = argc > 2 ? argv[2] : art_stage_output();
    if (argc > 1 && !strcmp(argv[1], "--check")) { /* argc > 1 && !strcmp(argv[1], "--check") 조건에 따라 분기함 */
        production_check(out);
    } else if (argc > 1 && !strcmp(argv[1], "--boats")) {
        production_boats(art_input("production"), out); /* 생산 배목록 처리에 production_boats 함수를 이용함 */
    } else {
        const char *in = argc > 1 ? argv[1] : art_input("production");
        production_buildings(in, out); /* 생산 건물목록 처리에 production_buildings 함수를 이용함 */
        fprintf(stderr, "stage art_errors=%d\n", art_errors);
        production_animals(in, out);
        fprintf(stderr, "stage art_errors=%d\n", art_errors); /* 지정 스트림에 서식 문자열을 기록함 */
        production_roads(in, out);
        fprintf(stderr, "stage art_errors=%d\n", art_errors);
        production_boats(in, out); /* 생산 배목록 처리에 production_boats 함수를 이용함 */
        fprintf(stderr, "stage art_errors=%d\n", art_errors);
        production_extras(in, out);
        fprintf(stderr, "stage art_errors=%d\n", art_errors); /* 지정 스트림에 서식 문자열을 기록함 */
    }

    printf("Art art_errors=%d\n", art_errors);
    return art_errors ? 1 : 0; /* art_errors ? 1 : 0 반환 */
}
