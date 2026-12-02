/* 원화·알베도·법선과 네 방향 조명을 동일한 최근접 화소로 비교합니다. */
#include "sprite_materials.h"
#include "assets_index.h"
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#include "storage.h"
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

typedef struct Selection { /* Selection 구조체의 멤버 구성을 정의함 */
    const char *id;
    int x, y, w, h; /* 가로좌표(x)·세로좌표(y)·너비(w)·높이(h) 저장 공간을 선언함 */
} Selection;
static Image read_image(const char *root, const char *relative) { /* 이미지 처리를 읽음 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int size = 0;
    if (!game_join_path(path, sizeof(path), root, relative))
        return (Image){0}; /* (Image){0} 반환 */
    unsigned char *bytes = game_read_bytes(path, &size);
    Image image = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0};
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    if (image.data)
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return image; /* 이미지(image) 반환 */
}
int art_sprite_materials_gallery(const char *runtime, const char *output) { /* 스프라이트 재질목록 화면모음 관련 처리를 수행함 */
    const Selection selections[] = {{"buildings.house.0", 0, 0, 0, 0}, /* selections[]: 배열·구조체 초기 항목을 지정함 */
                                    {"buildings.house.1", 0, 0, 0, 0},
                                    {"buildings.house.2", 0, 0, 0, 0},
                                    {"buildings.house.3", 0, 0, 0, 0}, /* selections의 순서에 맞춰 {"buildings.house.3", 0, 0, 0, 0} 초기 데이터를 배치함 */
                                    {"buildings.keep.0", 0, 0, 0, 0},
                                    {"buildings.keep.1", 0, 0, 0, 0},
                                    {"buildings.keep.2", 0, 0, 0, 0}, /* selections의 순서에 맞춰 {"buildings.keep.2", 0, 0, 0, 0} 초기 데이터를 배치함 */
                                    {"buildings.keep.3", 0, 0, 0, 0},
                                    {"buildings.windmill_blades.0", 768, 0, 256, 256},
                                    {"buildings.farms", 512, 2560, 256, 256}, /* selections의 순서에 맞춰 {"buildings.farms", 512, 2560, 256, 256} 초기 데이터를 배치함 */
                                    {"buildings.observatory_motion", 256, 512, 256, 256},
                                    {"buildings.greenhouse_turns", 512, 256, 256, 256},
                                    {"terrain.trees", 0, 0, 128, 128}, /* selections의 순서에 맞춰 {"terrain.trees", 0, 0, 128, 128} 초기 데이터를 배치함 */
                                    {"terrain.trees", 128, 0, 128, 128},
                                    {"terrain.trees", 256, 0, 128, 128},
                                    {"terrain.trees", 384, 0, 128, 128}, /* selections의 순서에 맞춰 {"terrain.trees", 384, 0, 128, 128} 초기 데이터를 배치함 */
                                    {"terrain.trees", 512, 384, 128, 128},
                                    {"terrain.rocks", 0, 0, 128, 128},
                                    {"terrain.rocks", 128, 256, 128, 128}, /* selections의 순서에 맞춰 {"terrain.rocks", 128, 256, 128, 128} 초기 데이터를 배치함 */
                                    {"terrain.rocks", 256, 512, 128, 128},
                                    {"terrain.props", 0, 0, 256, 256},
                                    {"terrain.props", 256, 256, 256, 256}, /* selections의 순서에 맞춰 {"terrain.props", 256, 256, 256, 256} 초기 데이터를 배치함 */
                                    {"roads.bridges", 128, 128, 128, 128},
                                    {"boats.fishing_large_boat.2", 256, 0, 128, 128},
                                    {"units.villagers", 0, 0, 96, 96}, /* selections의 순서에 맞춰 {"units.villagers", 0, 0, 96, 96} 초기 데이터를 배치함 */
                                    {"units.villagers", 96, 0, 96, 96},
                                    {"units.villagers", 192, 0, 96, 96},
                                    {"units.villagers", 288, 0, 96, 96}, /* selections의 순서에 맞춰 {"units.villagers", 288, 0, 96, 96} 초기 데이터를 배치함 */
                                    {"units.villagers", 1056, 4512, 96, 96},
                                    {"units.uniform_camp", 1632, 1920, 96, 96},
                                    {"units.uniform_lodge", 1632, 1920, 96, 96}, /* selections의 순서에 맞춰 {"units.uniform_lodge", 1632, 1920, 96, 96} 초기 데이터를 배치함 */
                                    {"units.uniform_barracks", 1632, 1920, 96, 96},
                                    {"units.uniform_garrison", 1632, 1920, 96, 96},
                                    {"units.enemies_walk", 480, 576, 96, 96}, /* selections의 순서에 맞춰 {"units.enemies_walk", 480, 576, 96, 96} 초기 데이터를 배치함 */
                                    {"units.enemies_attack", 576, 864, 96, 96},
                                    {"units.merchant", 192, 192, 96, 96},
                                    {"animals.walk", 192, 2112, 96, 96}, /* selections의 순서에 맞춰 {"animals.walk", 192, 2112, 96, 96} 초기 데이터를 배치함 */
                                    {"animals.young", 192, 2112, 96, 96},
                                    {"animals.swim", 192, 2112, 96, 96},
                                    {"animals.attack", 192, 2112, 96, 96}, /* selections의 순서에 맞춰 {"animals.attack", 192, 2112, 96, 96} 초기 데이터를 배치함 */
                                    {"animals.idle", 192, 192, 96, 96},
                                    {"boats.fishing_idle", 128, 128, 128, 128},
                                    {"boats.fishing_small_boat.0", 0, 0, 128, 128}, /* selections의 순서에 맞춰 {"boats.fishing_small_boat.0", 0, 0, 128, 128} 초기 데이터를 배치함 */
                                    {"boats.small_net.0", 384, 0, 128, 128},
                                    {"buildings.manor.3", 0, 0, 0, 0},
                                    {"buildings.manor.5", 0, 0, 0, 0}, /* selections의 순서에 맞춰 {"buildings.manor.5", 0, 0, 0, 0} 초기 데이터를 배치함 */
                                    {"buildings.gates", 256, 128, 128, 128},
                                    {"buildings.wall_links", 512, 128, 128, 128},
                                    {"buildings.farm.0", 0, 0, 0, 0}, /* selections의 순서에 맞춰 {"buildings.farm.0", 0, 0, 0, 0} 초기 데이터를 배치함 */
                                    {"buildings.irrigated_farm.0", 0, 0, 0, 0},
                                    {"buildings.orchard.0", 0, 0, 0, 0},
                                    {"buildings.stone_road.0", 0, 0, 0, 0}}; /* selections의 순서에 맞춰 {"buildings.stone_road.0", 0, 0, 0, 0}} 초기 데이터를 배치함 */
    const Vector3 lights[] = {{-.6f, .2f, .77f}, {.6f, .2f, .77f}, {0, -.7f, .71f}, {0, .7f, .71f}};
    const int count = (int)(sizeof(selections) / sizeof(selections[0])), cell = 112, rows = 12;
    if (!game_make_dirs(output)) /* !game_make_dirs(output) 조건에 따라 분기함 */
        return 1;
    Image sheet = {0};
    for (int i = 0; i < count; i++) { /* int i = 0부터 i < count 동안 반복함 */
        Selection selection = selections[i];
        const CastleAssetRecord *a = NULL;
        for (int j = 0; j < CASTLE_ASSET_COUNT; j++) /* int j = 0부터 j < CASTLE_ASSET_COUNT 동안 반복함 */
            if (!strcmp(CASTLE_ASSETS[j].id, selection.id))
                a = &CASTLE_ASSETS[j];
        if (!a) /* a 중 0 또는 널인 값이 있는지 확인함 */
            return 1;
        if (i % rows == 0)
            sheet = GenImageColor(cell * 7, cell * rows, (Color){40, 43, 49, 255}); /* 이미지(sheet): 지정 크기·바탕색의 이미지 저장 */
        char path[GAME_PATH_BYTES];
        Image original = read_image(runtime, a->path);
        snprintf(path, sizeof(path), "materials/albedo/%s", a->path); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        Image albedo = read_image(runtime, path);
        snprintf(path, sizeof(path), "materials/normals/%s", a->path);
        Image normal = read_image(runtime, path); /* 이미지(normal): 초기값으로 read_image 반환값 이용 */
        if (!original.data || !albedo.data || !normal.data)
            return 1;
        if (!selection.w) { /* selection의 너비(w) 값이 비어 있는지 확인함 */
            selection.w = original.width;
            selection.h = original.height; /* selection의 높이(h): original의 높이(height) 저장 */
        }
        int opaque = 0;
        for (int y = selection.y; y < selection.y + selection.h; y++) /* int y = selection.y부터 y < selection.y + selection.h 동안 반복함 */
            for (int x = selection.x; x < selection.x + selection.w; x++)
                if (x < original.width && y < original.height &&
                    ((Color *)original.data)[y * original.width + x].a >= 128) /* if의 조건식에 ((Color *)original.data)[y * original.width + x].a >= 128) 항목을 결합함 */
                    opaque++;
        /* 새끼 등 일부 동작은 비어 있는 종 칸 대신 실제 첫 프레임을 검수합니다. */
        if (!opaque)
            for (int y = 0; y < original.height && !opaque; y++)
                for (int x = 0; x < original.width && !opaque; x++) /* int x = 0부터 x < original.width && !opaque 동안 반복함 */
                    if (((Color *)original.data)[y * original.width + x].a >= 128) {
                        selection.x = x / selection.w * selection.w;
                        selection.y = y / selection.h * selection.h; /* selection의 세로좌표(y): y / selection.h * selection.h 저장 */
                        opaque = 1;
                    }
        float scale = fminf((cell - 8) / (float)selection.w, (cell - 8) / (float)selection.h); /* 배율(scale): 초기값으로 (cell - 8) / (float)selection.w·(cell - 8) / (float)selection.h 중 작은 값 이용 */
        int width = (int)(selection.w * scale), height = (int)(selection.h * scale), row = i % rows;
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++) { /* int x = 0부터 x < width 동안 반복함 */
                int sx = selection.x + x * selection.w / width, sy = selection.y + y * selection.h / height;
                if (sx >= original.width || sy >= original.height)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                Color before = ((Color *)original.data)[sy * original.width + sx];
                if (before.a < 128)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                Color base = ((Color *)albedo.data)[sy * albedo.width + sx];
                Color encoded = ((Color *)normal.data)[sy * normal.height / original.height * normal.width +
                                                       sx * normal.width / original.width]; /* Color encoded의 초기값·계산식을 이어 구성함 */
                Vector3 n = {encoded.r / 127.5f - 1, encoded.g / 127.5f - 1, encoded.b / 127.5f - 1};
                for (int col = 0; col < 7; col++) {
                    Color color = col == 0 ? before : col == 2 ? encoded : base; /* 색상(color): 초기값으로 col == 0 ? before : col == 2 ? encoded : base 이용 */
                    if (col >= 3) {
                        Vector3 light = lights[col - 3];
                        float gain = .27f + .73f * fmaxf(0, n.x * light.x + n.y * light.y + n.z * light.z); /* gain: 초기값으로 .27f + .73f * fmaxf(0, n.x * light.x + n.y * light.y + n.z * light.z) 이용 */
                        color.r = (unsigned char)(base.r * gain);
                        color.g = (unsigned char)(base.g * gain);
                        color.b = (unsigned char)(base.b * gain); /* color의 b: (unsigned char)(base.b * gain) 저장 */
                    }
                    ((Color *)sheet.data)[(row * cell + cell - height - 4 + y) * sheet.width + col * cell +
                                          (cell - width) / 2 + x] = color; /* (cell - width) / 2 + x]: 색상(color) 저장 */
                }
            }
        printf("GALLERY\t%d\t%d\t%s\t%d,%d,%d,%d\n", i / rows + 1, row + 1, selection.id, selection.x, /* 콘솔에 서식 문자열을 출력함 */
               selection.y, selection.w, selection.h);
        UnloadImage(original);
        UnloadImage(albedo); /* CPU 이미지 메모리를 해제함 */
        UnloadImage(normal);
        if (row == rows - 1 || i == count - 1) {
            snprintf(path, sizeof(path), "%s/gallery_%d.png", output, i / rows + 1); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            int size = 0;
            unsigned char *bytes = ExportImageToMemory(sheet, ".png", &size);
            int ok = bytes && game_write_bytes(path, bytes, (size_t)size); /* 성공여부(ok): 초기값으로 bytes && game_write_bytes(path, bytes, (size_t)size) 이용 */
            MemFree(bytes);
            UnloadImage(sheet);
            if (!ok) /* 성공여부(ok) 중 0 또는 널인 값이 있는지 확인함 */
                return 1; /* 1 반환 */
        }
    }
    return 0; /* 0 반환 */
}
