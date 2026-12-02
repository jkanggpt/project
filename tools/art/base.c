#include "pipeline.h"
/* base — 현재 아트 파이프라인 단계 */
#include "raylib.h"
#include "storage.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static int failures; /* failures 저장 공간을 선언함 */
static const char *const names[16] = {
    "keep",   "house",    "farm",  "gatherer", "lumber", "quarry", "mana_mine",  "warehouse",
    "market", "barracks", "tower", "wall",     "gate",   "healer", "mage_tower", "construction"}; /* 이름목록(names)의 순서에 맞춰 "market", "barracks", "tower", "wall", "gate", "healer", "mage_tower", "construction… 초기 데이터를 배치함 */
static const char *const resources[6] = {"gold", "mana", "food", "wood", "stone", "herbs"};
static Image read_image(const char *dir, const char *name) { /* 이미지 처리를 읽음 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int n = 0;
    unsigned char *bytes;
    Image result = {0}; /* 이미지(result): 모든 필드를 0으로 초기화함 */
    if (!game_join_path(path, sizeof(path), dir, name))
        return result;
    bytes = game_read_bytes(path, &n); /* 바이트수(bytes): game_read_bytes 반환값 저장 */
    if (bytes) {
        result = LoadImageFromMemory(".png", bytes, n);
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    }
    if (!result.data) {
        fprintf(stderr, "Missing image: %s\n", path); /* 지정 스트림에 서식 문자열을 기록함 */
        failures++;
    } else
        ImageFormat(&result, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    return result;
}
static void write_image(const char *dir, const char *name, Image image) { /* 이미지 처리를 기록함 */
    char path[GAME_PATH_BYTES];
    int n = 0;
    unsigned char *bytes = ExportImageToMemory(image, ".png", &n); /* 바이트수(bytes): 초기값으로 ExportImageToMemory 반환값 이용 */
    if (!bytes || !game_join_path(path, sizeof(path), dir, name) ||
        !game_write_bytes(path, bytes, (size_t)n)) {
        fprintf(stderr, "Cannot export: %s\n", name); /* 지정 스트림에 서식 문자열을 기록함 */
        failures++;
    }
    if (bytes) /* bytes 조건에 따라 분기함 */
        MemFree(bytes);
}
static Image cell(Image source, int col, int row, int cols, int rows) { /* 칸 관련 처리를 수행함 */
    int x = col * source.width / cols, y = row * source.height / rows;
    return ImageFromImage(source,
                          (Rectangle){(float)x, (float)y, (float)((col + 1) * source.width / cols - x), /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                                      (float)((row + 1) * source.height / rows - y)});
}
static void trim(Image *image) { /* 공백제거 관련 처리를 수행함 */
    Color *pixels = (Color *)image->data;
    int i;
    /* 생성기의 아주 옅은 외곽 광택을 지워 픽셀 경계와 투명 여백을 일정하게 합니다. */
    for (i = 0; i < image->width * image->height; i++) {
        if (pixels[i].a < 96)
            pixels[i] = (Color){0, 0, 0, 0}; /* pixels[i]: (Color){0, 0, 0, 0} 저장 */
        else
            pixels[i].a = 255; /* pixels[i].a: 255 저장 */
    }
    ImageAlphaCrop(image, 0.1f); /* 알파 기준으로 투명 여백을 잘라냄 */
}
static void fit(Image *image, int width, int height) { /* 맞춤 관련 처리를 수행함 */
    float scale = (float)width / image->width, vertical = (float)height / image->height; /* 배율(scale): 초기값으로 (float)width / image->width, vertical = (float)height / image->height 이용 */
    int w, h;
    if (vertical < scale)
        scale = vertical; /* 배율(scale): 세로방향(vertical) 저장 */
    w = (int)(image->width * scale + 0.5f);
    h = (int)(image->height * scale + 0.5f);
    ImageResizeNN(image, w > 0 ? w : 1, h > 0 ? h : 1); /* 최근접 표본으로 이미지 크기를 맞춤 */
}
static void paste(Image *target, Image image, int x, int y) { /* paste 함수의 처리 범위를 정의함 */
    ImageDraw(target, image, (Rectangle){0, 0, (float)image.width, (float)image.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
              (Rectangle){(float)x, (float)y, (float)image.width, (float)image.height}, WHITE);
}
static void characters(const char *in, const char *out, const char *name, int rows) { /* characters 함수의 처리 범위를 정의함 */
    Image source = read_image(in, name), atlas = GenImageColor(4 * 96, rows * 96, BLANK);
    int x, y;
    if (!source.data) { /* source의 데이터(data) 값이 비어 있는지 확인함 */
        UnloadImage(atlas);
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (y = 0; y < rows; y++)
        for (x = 0; x < 4; x++) { /* x = 0부터 x < 4 동안 반복함 */
            Image frame = cell(source, x, y, 4, rows);
            trim(&frame);
            fit(&frame, 96, 96); /* 맞춤 처리에 fit 함수를 이용함 */
            paste(&atlas, frame, x * 96 + (96 - frame.width) / 2, (y + 1) * 96 - frame.height);
            UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
        }
    write_image(out, name, atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(source);
}
static void buildings(const char *in, const char *out) { /* 건물목록 관련 처리를 수행함 */
    Image source = read_image(in, "buildings_overhead.png");
    int i;
    if (!source.data) /* source의 데이터(data) 값이 비어 있는지 확인함 */
        return;
    for (i = 0; i < 16; i++) {
        Image frame = cell(source, i % 4, i / 4, 4, 4); /* 이미지(frame): 초기값으로 cell 반환값 이용 */
        char name[64];
        trim(&frame);
        /* 넓은 견본 성벽의 가운데를 한 칸짜리 세로 벽체로 사용합니다. */
        if (i == 11) {
            ImageCrop(&frame, (Rectangle){frame.width * 0.25f, 0, frame.width * 0.5f, (float)frame.height});
            trim(&frame); /* 공백제거 처리에 trim 함수를 이용함 */
        }
        fit(&frame, 256, 384);
        (void)snprintf(name, sizeof(name), "%s.png", names[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        write_image(out, name, frame);
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
static void villagers(const char *in, const char *out) { /* 주민목록 관련 처리를 수행함 */
    static const char *const sources[4] = {"villagers_brown.png", "villagers_blond.png", /* static const char *const sources[4]: 배열·구조체 초기 항목을 지정함 */
                                           "villagers_black.png", "villagers_red.png"};
    Image atlas = GenImageColor(3 * 4 * 96, 8 * 96, BLANK);
    int group, row, col; /* 묶음(group)·행(row)·열(col) 저장 공간을 선언함 */
    for (group = 0; group < 4; group++) {
        Image source = read_image(in, sources[group]);
        if (!source.data) /* source의 데이터(data) 값이 비어 있는지 확인함 */
            continue;
        for (row = 0; row < 6; row++)
            for (col = 0; col < 4; col++) { /* col = 0부터 col < 4 동안 반복함 */
                Image frame = cell(source, col, row, 4, 6);
                trim(&frame);
                fit(&frame, 96, 96); /* 맞춤 처리에 fit 함수를 이용함 */
                int appearance = group * 2 + row / 3, direction = row % 3;
                paste(&atlas, frame, (direction * 4 + col) * 96 + (96 - frame.width) / 2,
                      (appearance + 1) * 96 - frame.height); /* paste 호출의 후속 인자를 지정함: (appearance + 1) * 96 - frame.height) */
                UnloadImage(frame);
            }
        UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
    }
    write_image(out, "villagers.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
}
static void props(const char *in, const char *out) { /* props 함수의 처리 범위를 정의함 */
    Image source = read_image(in, "props_overhead.png"), atlas = GenImageColor(4 * 256, 3 * 256, BLANK); /* 이미지(source): 초기값으로 read_image 반환값 이용 */
    int i;
    if (!source.data) {
        UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    for (i = 0; i < 12; i++) { /* i = 0부터 i < 12 동안 반복함 */
        Image frame = cell(source, i % 4, i / 4, 4, 3);
        trim(&frame);
        fit(&frame, 256, 256); /* 맞춤 처리에 fit 함수를 이용함 */
        paste(&atlas, frame, i % 4 * 256 + (256 - frame.width) / 2, (i / 4 + 1) * 256 - frame.height);
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
    }
    write_image(out, "props.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(source);
}
static void ground(const char *in, const char *out) { /* 지상 관련 처리를 수행함 */
    Image source = read_image(in, "ground.png"), atlas = GenImageColor(256, 320, BLANK),
          snow = GenImageColor(256, 64, BLANK);
    int x, y; /* 가로좌표(x)·세로좌표(y) 저장 공간을 선언함 */
    if (!source.data) {
        UnloadImage(atlas);
        UnloadImage(snow); /* CPU 이미지 메모리를 해제함 */
        return;
    }
    for (y = 0; y < 6; y++) /* y = 0부터 y < 6 동안 반복함 */
        for (x = 0; x < 4; x++) {
            Image tile = cell(source, x, y, 4, 6);
            ImageResizeNN(&tile, 64, 64); /* 최근접 표본으로 이미지 크기를 맞춤 */
            if (y < 5)
                paste(&atlas, tile, x * 64, y * 64);
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                paste(&snow, tile, x * 64, 0);
            UnloadImage(tile); /* CPU 이미지 메모리를 해제함 */
        }
    write_image(out, "terrain.png", atlas);
    write_image(out, "snow.png", snow); /* 이미지 처리를 기록함 (write_image) */
    UnloadImage(atlas);
    UnloadImage(snow);
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
static void icons(const char *in, const char *out) { /* icons 함수의 처리 범위를 정의함 */
    Image source = read_image(in, "icons.png"); /* 이미지(source): 초기값으로 read_image 반환값 이용 */
    int i;
    if (!source.data)
        return; /* 현재 함수 처리를 끝냄 */
    for (i = 0; i < 7; i++) {
        Image frame = cell(source, i % 4, i / 4, 4, 2);
        char name[64]; /* name[64] 저장 공간을 선언함 */
        trim(&frame);
        fit(&frame, i == 6 ? 96 : 64, i == 6 ? 32 : 64);
        (void)snprintf(name, sizeof(name), i == 6 ? "arrow.png" : "res_%s.png", i == 6 ? "" : resources[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        write_image(out, name, frame);
        UnloadImage(frame); /* CPU 이미지 메모리를 해제함 */
    }
    {
        Image path = cell(source, 3, 1, 4, 2), atlas = GenImageColor(128, 64, BLANK); /* 이미지(path): 초기값으로 cell 반환값 이용 */
        /* 가장자리 투명 장식 대신 가운데의 연속 포장면을 타일로 사용합니다. */
        ImageCrop(&path,
                  (Rectangle){path.width * 0.1f, path.height * 0.1f, path.width * 0.8f, path.height * 0.8f});
        ImageResizeNN(&path, 64, 64); /* 최근접 표본으로 이미지 크기를 맞춤 */
        paste(&atlas, path, 0, 0);
        ImageFlipHorizontal(&path);
        paste(&atlas, path, 64, 0); /* paste 함수를 호출함 */
        write_image(out, "roads.png", atlas);
        UnloadImage(path);
        UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    }
    UnloadImage(source); /* CPU 이미지 메모리를 해제함 */
}
static void check_file(const char *dir, const char *name, int width, int height, int transparent) { /* 파일 처리를 검사함 */
    Image image = read_image(dir, name); /* 이미지(image): 초기값으로 read_image 반환값 이용 */
    int i, visible = 0, clear = 0;
    Color *pixels;
    if (!image.data) /* image의 데이터(data) 값이 비어 있는지 확인함 */
        return;
    if ((width && image.width != width) || (height && image.height != height)) {
        fprintf(stderr, "Wrong atlas size: %s\n", name); /* 지정 스트림에 서식 문자열을 기록함 */
        failures++;
    }
    pixels = (Color *)image.data; /* 색상(pixels): (Color *)image.data 저장 */
    for (i = 0; i < image.width * image.height; i++) {
        if (pixels[i].a)
            visible++; /* 현재시야(visible)를 1 증가시킴 */
        else
            clear++; /* 초기화(clear)를 1 증가시킴 */
    }
    if (!visible || (transparent && !clear) || (!transparent && clear)) {
        fprintf(stderr, "Wrong alpha: %s\n", name); /* 지정 스트림에 서식 문자열을 기록함 */
        failures++;
    }
    UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
}
static void check(const char *dir) { /* 검사 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    char name[64];
    check_file(dir, "villagers.png", 1152, 768, 1);
    check_file(dir, "enemies.png", 384, 576, 1); /* 파일 처리를 검사함 (check_file) */
    check_file(dir, "props.png", 1024, 768, 1);
    check_file(dir, "terrain.png", 256, 320, 0);
    check_file(dir, "snow.png", 256, 64, 0); /* 파일 처리를 검사함 (check_file) */
    check_file(dir, "roads.png", 128, 64, 0);
    for (i = 0; i < 16; i++) {
        (void)snprintf(name, sizeof(name), "%s.png", names[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        check_file(dir, name, 0, 0, 1);
    }
    for (i = 0; i < 6; i++) { /* i = 0부터 i < 6 동안 반복함 */
        (void)snprintf(name, sizeof(name), "res_%s.png", resources[i]);
        check_file(dir, name, 0, 0, 1); /* 파일 처리를 검사함 (check_file) */
    }
    check_file(dir, "arrow.png", 0, 0, 1);
    { /* sources의 순서에 맞춰 { 초기 데이터를 배치함 */
        Image image = read_image(dir, "villagers.png");
        int row, direction, frame, x, y;
        if (image.data && image.width == 1152 && image.height == 768) { /* image.data && image.width == 1152 && image.height == 768 조건에 따라 분기함 */
            Color *pixels = (Color *)image.data;
            for (row = 0; row < 8; row++)
                for (direction = 0; direction < 3; direction++) { /* direction = 0부터 direction < 3 동안 반복함 */
                    unsigned first = 0;
                    int distinct = 0;
                    for (frame = 0; frame < 4; frame++) { /* frame = 0부터 frame < 4 동안 반복함 */
                        int visible = 0, feet = 0;
                        unsigned hash = 2166136261u;
                        for (y = 0; y < 96; y++) /* y = 0부터 y < 96 동안 반복함 */
                            for (x = 0; x < 96; x++) {
                                Color c =
                                    pixels[(row * 96 + y) * image.width + (direction * 4 + frame) * 96 + x]; /* Color c의 초기값·계산식을 이어 구성함 */
                                hash = (hash ^ ColorToInt(c)) * 16777619u;
                                if (c.a) {
                                    visible++; /* 현재시야(visible)를 1 증가시킴 */
                                    if (y == 95)
                                        feet++; /* feet를 1 증가시킴 */
                                }
                            }
                        if (visible < 384 || !feet) { /* visible < 384 || !feet 조건에 따라 분기함 */
                            fprintf(stderr, "Empty or misaligned villager frame: %d/%d/%d\n", row, direction,
                                    frame);
                            failures++; /* failures를 1 증가시킴 */
                        }
                        if (!frame)
                            first = hash; /* 첫값(first): 해시(hash) 저장 */
                        else if (hash != first)
                            distinct = 1; /* distinct: 1 저장 */
                    }
                    if (!distinct) {
                        fprintf(stderr, "No walking animation: %d/%d\n", row, direction); /* 지정 스트림에 서식 문자열을 기록함 */
                        failures++; /* failures를 1 증가시킴 */
                    }
                }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        if (image.data)
            UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
    }
}
int art_stage_base(int argc, char **argv) { /* stage 기준값 관련 처리를 수행함 */
    int result;

    SetTraceLogLevel(LOG_WARNING);
    if (argc != 3) { /* argc != 3 조건에 따라 분기함 */
        fprintf(stderr, "castle_art <source> <output> | --check <output>\n");
        return 2; /* 2 반환 */
    }
    if (!strcmp(argv[1], "--check"))
        check(argv[2]); /* 검사 처리에 check 함수를 이용함 */
    else if (game_make_dirs(argv[2])) {
        villagers(argv[1], argv[2]);
        characters(argv[1], argv[2], "enemies.png", 6); /* characters 함수를 호출함 */
        buildings(argv[1], argv[2]);
        props(argv[1], argv[2]);
        ground(argv[1], argv[2]); /* 지상 처리에 ground 함수를 이용함 */
        icons(argv[1], argv[2]);
        check(argv[2]);
    } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        failures++;
    result = failures ? 1 : 0;
    if (!result) /* 결과 코드(result) 중 0 또는 널인 값이 있는지 확인함 */
        puts("ART PASS: 29 PNG assets, atlas dimensions and alpha checked");
    return result; /* 결과 코드(result) 반환 */
}
