/* 픽셀 보존·빈 셀·신규 프레임·고정 회전축을 실제 발행 PNG로 검사합니다. */
#include "raylib.h"
#include "storage.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fixtures/wildlife_pixels.h"
static int errors;
static Image load(const char *dir, const char *relative) {
    char path[GAME_PATH_BYTES];
    int size = 0;
    Image im = {0};
    if (!game_join_path(path, sizeof(path), dir, relative)) {
        errors++;
        return im;
    }
    unsigned char *bytes = game_read_bytes(path, &size);
    if (bytes) {
        im = LoadImageFromMemory(".png", bytes, size);
        free(bytes);
    }
    if (!im.data) {
        fprintf(stderr, "Missing art: %s\n", path);
        errors++;
    } else
        ImageFormat(&im, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return im;
}
static uint64_t hash(Image im, int x, int y, int w, int h, int skip) {
    uint64_t value = UINT64_C(14695981039346656037);
    Color *p = im.data;
    for (int yy = y; yy < y + h; yy++) {
        if (skip >= 0 && yy / 96 == skip)
            continue;
        for (int xx = x; xx < x + w; xx++) {
            Color c = p[(size_t)yy * im.width + xx];
            unsigned char rgba[4] = {c.r, c.g, c.b, c.a};
            for (int k = 0; k < 4; k++) {
                value ^= rgba[k];
                value *= UINT64_C(1099511628211);
            }
        }
    }
    return value;
}
static void require(int condition, const char *message) {
    if (!condition) {
        fprintf(stderr, "Art contract: %s\n", message);
        errors++;
    }
}
/* 다른 행의 발끝이 공격 자세 위에 얇은 선으로 끼어들지 않아야 합니다. */
static void attack_rows(Image im) {
    Color *pixels = im.data;
    for (int row = 0; row < im.height / 96; row++)
        for (int frame = 0; frame < 4; frame++) {
            int counts[96] = {0};
            for (int y = 0; y < 96; y++)
                for (int x = 0; x < 96; x++)
                    counts[y] += pixels[(size_t)(row * 96 + y) * im.width + frame * 96 + x].a > 0;
            int first = 0, end, next, total = 0;
            while (first < 96 && !counts[first])
                first++;
            end = first;
            while (end < 96 && counts[end])
                total += counts[end++];
            next = end;
            while (next < 96 && !counts[next])
                next++;
            require(!(end - first <= 2 && total <= 64 && next - end >= 8 && next < 96),
                    "neighboring row leaves a floating line above attack");
        }
}
static void frames(Image im, int first, int rows) {
    if (!im.data)
        return;
    for (int r = first; r < first + rows; r++) {
        uint64_t previous = 0;
        for (int f = 0; f < 4; f++) {
            Image cell = ImageFromImage(im, (Rectangle){f * 96.0f, r * 96.0f, 96, 96});
            require(GetImageAlphaBorder(cell, .1f).width > 0, "empty animation cell");
            uint64_t now = hash(cell, 0, 0, 96, 96, -1);
            if (f)
                require(now != previous, "frozen consecutive animation frames");
            previous = now;
            UnloadImage(cell);
        }
    }
}
static void resident_cells(const char *dir) {
    const char *files[5] = {"units/villagers.png", "units/uniform_camp.png", "units/uniform_lodge.png",
                            "units/uniform_barracks.png", "units/uniform_garrison.png"};
    for (int file = 0; file < 5; file++) {
        Image im = load(dir, files[file]);
        if (!im.data)
            continue;
        int columns = file ? 24 : 12;
        require(im.width == columns * 96 && im.height == 48 * 96, "resident atlas geometry");
        Color *pixels = im.data;
        int incomplete = 0, edge = 0, partial = 0, light_gear = 0;
        for (int row = 0; row < 48; row++)
            for (int col = 0; col < columns; col++) {
                int opaque = 0;
                for (int y = 0; y < 96; y++)
                    for (int x = 0; x < 96; x++) {
                        Color c = pixels[(size_t)(row * 96 + y) * im.width + col * 96 + x];
                        opaque += c.a > 0;
                        partial += c.a > 0 && c.a < 255;
                        edge += c.a > 0 && (x < 2 || x >= 94 || y < 2 || y >= 94);
                        light_gear += c.a && c.r > 190 && c.g > 190 && c.b > 190;
                    }
                incomplete += opaque < 100 || opaque > 96 * 96 * 3 / 4;
            }
        require(!incomplete, "missing resident or opaque background rectangle");
        require(!edge, "resident bleeds across cell boundary");
        require(!partial, "resident matte remains semitransparent");
        require(light_gear > 100, "white clothes and metal highlights lost");
        UnloadImage(im);
    }
}
static int run(int argc, char **argv) {
    SetTraceLogLevel(LOG_WARNING);
    const char *dir = argc > 1 ? argv[1] : "game/assets";
    if (argc > 3 && !strcmp(argv[2], "--references")) {
        const int kinds[8] = {15, 12, 37, 11, 4, 14, 13, 0};
        Image walk = load(dir, "animals/walk.png"), attack = load(dir, "animals/attack.png"),
              swim = load(dir, "animals/swim.png");
        if (!walk.data || !attack.data || !swim.data)
            return 1;
        for (int i = 0; i < 8; i++) {
            int kind = kinds[i], rows = kind == 0 ? 1 : kind == 13 ? 3 : 2;
            Image result = GenImageColor(384, 96 * rows, BLANK);
            Image sources[3] = {walk, attack, swim};
            for (int row = 0; row < rows; row++) {
                Color *source = sources[row].data, *destination = result.data;
                memcpy(destination + (size_t)row * 96 * 384, source + (size_t)kind * 96 * 384,
                       (size_t)96 * 384 * sizeof(Color));
            }
            char file[64], path[GAME_PATH_BYTES];
            snprintf(file, sizeof(file), "kind_%d.png", kind);
            game_join_path(path, sizeof(path), argv[3], file);
            int size = 0;
            unsigned char *bytes = ExportImageToMemory(result, ".png", &size);
            if (!bytes || !game_write_bytes(path, bytes, (size_t)size))
                errors++;
            if (bytes)
                MemFree(bytes);
            UnloadImage(result);
        }
        UnloadImage(walk);
        UnloadImage(attack);
        UnloadImage(swim);
        return errors ? 1 : 0;
    }
    const char *files[4] = {"walk.png", "attack.png", "swim.png", "young.png"};
    int record = argc > 2 && !strcmp(argv[2], "--record");
    for (int k = 0; k < 4; k++) {
        char path[80];
        snprintf(path, sizeof(path), record ? "%s" : "animals/%s", files[k]);
        Image im = load(dir, path);
        if (!im.data)
            continue;
        require(im.width == 384 && im.height == (record ? 35 : 39) * 96, "animal atlas geometry");
        if (im.width == 384 && im.height >= (35 * 96)) {
            uint64_t old = hash(im, 0, 0, 384, 35 * 96, k == 1 ? 30 : -1);
            if (record)
                printf("UINT64_C(%llu),\n", (unsigned long long)old);
            else
                require(old == ORIGINAL_PIXELS[k], "original animal pixels changed");
        }
        if (!record) {
            if (k == 0)
                frames(im, 35, 4);
            if (k == 1) {
                frames(im, 30, 1);
                frames(im, 37, 1);
            }
            if (k == 2)
                frames(im, 36, 1);
            if (k == 3) {
                Color *p = im.data;
                for (int i = 35 * 96 * 384; i < 39 * 96 * 384; i++)
                    if (p[i].a) {
                        require(0, "new wild young must stay transparent");
                        break;
                    }
            }
        }
        UnloadImage(im);
    }
    if (record)
        return errors ? 1 : 0;
    resident_cells(dir);
    const char *variants[3] = {"animals/variants_walk.png", "animals/variants_attack.png",
                               "animals/variants_swim.png"};
    const int counts[3] = {10, 9, 1};
    for (int i = 0; i < 3; i++) {
        Image im = load(dir, variants[i]);
        if (im.data) {
            require(im.width == 384 && im.height == counts[i] * 96, "variant geometry");
            frames(im, 0, counts[i]);
            if (i == 1)
                attack_rows(im);
            UnloadImage(im);
        }
    }
    for (int kind = 0; kind < 2; kind++)
        for (int r = 0; r < 4; r++) {
            char path[96];
            snprintf(path, sizeof(path), "buildings/%s_%d.png", kind ? "irrigated_wheel" : "windmill_blades",
                     r);
            Image im = load(dir, path);
            if (!im.data)
                continue;
            int size = kind ? 128 : 256;
            require(im.width == size * 3 && im.height == size, "rotor must have three frames");
            if (im.width == size * 3 && im.height == size) {
                Color *p = im.data;
                Color hub = p[(size_t)(size / 2) * im.width + size / 2];
                uint64_t last = 0;
                int first_height = 0;
                for (int f = 0; f < 3; f++) {
                    Color center = p[(size_t)(size / 2) * im.width + f * size + size / 2];
                    require(!memcmp(&hub, &center, sizeof(hub)) && center.a > 0, "rotor hub drift");
                    uint64_t now = hash(im, f * size, 0, size, size, -1);
                    if (f)
                        require(now != last, "frozen rotor frame");
                    last = now;
                    Image cell =
                        ImageFromImage(im, (Rectangle){f * (float)size, 0, (float)size, (float)size});
                    Rectangle b = GetImageAlphaBorder(cell, .1f);
                    if (!kind && (r & 1)) {
                        require(b.width <= size * .12f + 2, "windmill side is too wide");
                        if (!f)
                            first_height = (int)b.height;
                        else if (f == 1)
                            require((int)b.height != first_height, "windmill side height does not move");
                    }
                    UnloadImage(cell);
                }
            }
            UnloadImage(im);
        }
    printf("ART CONTRACTS: original rows / 108 new cells / 24 rotor frames; errors=%d\n", errors);
    return errors ? 1 : 0;
}
int main(int argc, char **argv) {
    GameArguments args;
    if (!game_arguments(&args, argc, argv))
        return 2;
    int result = run(args.count, args.values);
    game_arguments_free(&args);
    return result;
}
