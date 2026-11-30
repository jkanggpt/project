/* 픽셀 보존·빈 셀·신규 프레임·고정 회전축을 실제 발행 PNG로 검사합니다. */
#include "raylib.h"
#include "storage.h"
#include "sprite_layout.h"
#include <stdint.h>
#include <math.h>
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
static int shore_mask(int neighbors, int corner) {
    static const int bits[4][3] = {{3, 0, 7}, {1, 0, 4}, {1, 2, 5}, {3, 2, 6}};
    int mask = 0;
    for (int k = 0, place = 1; k < 3; k++, place *= 3)
        if (neighbors & (1 << bits[corner][k]))
            mask += 2 * place;
    return mask;
}
static Color shore_pixel(Image im, int biome, int variant, int neighbors, int x, int y) {
    int corner = y < 32 ? (x < 32 ? 0 : 1) : (x < 32 ? 3 : 2);
    int mask = shore_mask(neighbors, corner);
    return ((Color *)im
                .data)[((biome * 4 + corner) * 32 + y % 32) * im.width + (variant * 27 + mask) * 32 + x % 32];
}
static void shoreline_contracts(const char *dir, const char *review_path) {
    Image shore = load(dir, "terrain/shores.png"), tiles = load(dir, "terrain/biomes.png");
    if (!shore.data || !tiles.data)
        return;
    require(shore.width == 3456 && shore.height == 2560, "painted warm/cold shore quarter atlas geometry");
    int cases = 0;
    if (shore.width == 3456 && shore.height == 2560)
        for (int biome = 0; biome < 20; biome++) {
            if (biome % 10 == 7)
                continue;
            for (int variant = 0; variant < 4; variant++)
                for (int neighbors = 0; neighbors < 256; neighbors++) {
                    int water = 0;
                    for (int y = 0; y < 64; y++)
                        for (int x = 0; x < 64; x++)
                            water += shore_pixel(shore, biome, variant, neighbors, x, y).a < 128;
                    require(water > 64 * 6, "painted water rim must leave the central lake surface visible");
                    require(!shore_pixel(shore, biome, variant, neighbors, 32, 32).a,
                            "shore must leave the water center visible");
                    for (int k = 0; k < 64; k++) {
                        require(shore_pixel(shore, biome, variant, neighbors, 31, k).a ==
                                    shore_pixel(shore, biome, variant, neighbors, 32, k).a,
                                "horizontal quarter seam");
                        require(shore_pixel(shore, biome, variant, neighbors, k, 31).a ==
                                    shore_pixel(shore, biome, variant, neighbors, k, 32).a,
                                "vertical quarter seam");
                    }
                    cases++;
                }
        }
    require(shore_pixel(shore, 0, 0, 1 << 7, 0, 0).a > 200 && !shore_pixel(shore, 0, 0, 1 << 7, 14, 14).a,
            "isolated diagonal shoreline is curved");
    /* 서로 다른 두 바이옴이 같은 물 칸을 만날 때도 경계가 비거나 물가 윤곽이 달라지지 않습니다. */
    for (int corner = 0; corner < 4; corner++)
        for (int code = 0; code < 27; code++) {
            int opposite = 0, combined = 0, state = code;
            for (int k = 0, place = 1; k < 3; k++, place *= 3, state /= 3) {
                int digit = state % 3;
                opposite += (digit ? 3 - digit : 0) * place;
                combined += (digit ? 2 : 0) * place;
            }
            for (int y = 0; y < 32; y++)
                for (int x = 0; x < 32; x++) {
                    Color *pixels = shore.data;
                    int base = ((corner * 32 + y) * shore.width + x);
                    int a = pixels[base + code * 32].a, b = pixels[base + opposite * 32].a,
                        all = pixels[base + combined * 32].a;
                    require((a > b ? a : b) == all, "mixed biome shoreline leaves a gap");
                }
        }
    if (review_path) {
        static const int dx[8] = {0, 1, 0, -1, 1, 1, -1, -1}, dy[8] = {-1, 0, 1, 0, -1, 1, 1, -1};
        Image review = GenImageColor(1344, 672, BLANK);
        for (int cold = 0; cold < 2; cold++)
            for (int slot = 0; slot < 9; slot++) {
                int biome = slot < 7 ? slot : slot + 1, land[49] = {0};
                for (int y = 0; y < 7; y++)
                    for (int x = 0; x < 7; x++)
                        land[y * 7 + x] = (x <= 1 && y <= 3) || (x == 2 && y == 2) || (x >= 4 && y >= 4) ||
                                          (x == 3 && y == 5);
                for (int y = 0; y < 7; y++)
                    for (int x = 0; x < 7; x++) {
                        int variant = (x + y) % 4, neighbors = 0;
                        Rectangle dst = {(cold * 672 + slot % 3 * 224 + x * 32.0f),
                                         (slot / 3 * 224 + y * 32.0f), 32, 32};
                        ImageDraw(&review, tiles,
                                  (Rectangle){variant * 64.0f, (land[y * 7 + x] ? biome : 10 + cold) * 64.0f,
                                              64, 64},
                                  dst, WHITE);
                        if (land[y * 7 + x])
                            continue;
                        for (int k = 0; k < 8; k++) {
                            int xx = x + dx[k], yy = y + dy[k];
                            if (xx >= 0 && yy >= 0 && xx < 7 && yy < 7 && land[yy * 7 + xx])
                                neighbors |= 1 << k;
                        }
                        for (int corner = 0; corner < 4; corner++) {
                            int right = corner == 1 || corner == 2, bottom = corner >= 2;
                            ImageDraw(&review, shore,
                                      (Rectangle){(variant * 27 + shore_mask(neighbors, corner)) * 32.0f,
                                                  ((cold * 10 + biome) * 4 + corner) * 32.0f, 32, 32},
                                      (Rectangle){dst.x + right * 16, dst.y + bottom * 16, 16, 16}, WHITE);
                        }
                    }
            }
        int length = 0;
        unsigned char *png = ExportImageToMemory(review, ".png", &length);
        require(png && game_write_bytes(review_path, png, (size_t)length), "shore review export");
        MemFree(png);
        UnloadImage(review);
    }
    printf("SHORELINES: two painted water sets x nine biomes x four textures x 256 neighborhoods = %d\n",
           cases);
    UnloadImage(shore);
    UnloadImage(tiles);
}
static void variant_scale_contracts(const char *dir) {
    Image walk = load(dir, "animals/variants_walk.png"), attack = load(dir, "animals/variants_attack.png");
    if (!walk.data || !attack.data)
        return;
    for (int row = 0; row < 9; row++) {
        int area[2] = {0};
        Image actions[2] = {walk, attack};
        for (int a = 0; a < 2; a++)
            for (int y = row * 96; y < (row + 1) * 96; y++)
                for (int x = 0; x < 384; x++)
                    area[a] += ((Color *)actions[a].data)[y * 384 + x].a >= 128;
        float ratio = area[0] ? (float)area[1] / area[0] : 0;
        printf("VARIANT SCALE: row=%d attack/walk=%.3f\n", row, (double)ratio);
        require(ratio > .92f && ratio < 1.08f, "attack body scale must match walking body scale");
    }
    UnloadImage(walk);
    UnloadImage(attack);
}
static void fishing_net_contracts(const char *dir, const char *review_path) {
    Image review = review_path ? GenImageColor(1152, 1152, (Color){35, 88, 110, 255}) : (Image){0};
    for (int kind = 0; kind < 2; kind++)
        for (int facing = 0; facing < 4; facing++) {
            int row = (int[]){2, 1, 0, 3}[facing];
            char path[96];
            snprintf(path, sizeof(path), "boats/fishing_%s_boat_%d.png", kind ? "large" : "small", row);
            Image boat = load(dir, path);
            snprintf(path, sizeof(path), "boats/%s_net_%d.png", kind ? "large" : "small", row);
            Image nets = load(dir, path);
            if (!boat.data || !nets.data)
                continue;
            Image hull = ImageFromImage(boat, (Rectangle){0, 0, 128, 128});
            Rectangle h = GetImageAlphaBorder(hull, .1f);
            float size = kind ? 42.0f : 34.0f, ns = kind ? 38.0f : 31.0f;
            GameSpriteBox bounds = {h.x * size / 128, h.y * size / 128, h.width * size / 128,
                                    h.height * size / 128};
            for (int frame = 0; frame < 8; frame++) {
                Image cell = ImageFromImage(nets, (Rectangle){frame * 128.0f, 0, 128, 128});
                Rectangle n = GetImageAlphaBorder(cell, .1f);
                GameSpriteBox box = game_boat_net(bounds, facing, n.width * ns / 128, n.height * ns / 128);
                float intersection_w = fminf(bounds.x + bounds.w, box.x + box.w) - fmaxf(bounds.x, box.x),
                      intersection_h = fminf(bounds.y + bounds.h, box.y + box.h) - fmaxf(bounds.y, box.y);
                require(n.width > 0 && n.height > 0, "empty fishing net frame");
                require(intersection_w < .001f || intersection_h < .001f, "net overlaps hull silhouette");
                if (review.data) {
                    float left = fminf(0, box.x), top = fminf(0, box.y), right = fmaxf(size, box.x + box.w),
                          bottom = fmaxf(size, box.y + box.h);
                    float ox = frame * 144.0f + 72 - (left + right) * .675f,
                          oy = (kind * 4 + facing) * 144.0f + 72 - (top + bottom) * .675f;
                    ImageDraw(&review, boat, (Rectangle){0, 0, 128, 128},
                              (Rectangle){ox, oy, size * 1.35f, size * 1.35f}, WHITE);
                    ImageDraw(
                        &review, cell, n,
                        (Rectangle){ox + box.x * 1.35f, oy + box.y * 1.35f, box.w * 1.35f, box.h * 1.35f},
                        WHITE);
                }
                UnloadImage(cell);
            }
            UnloadImage(hull);
            UnloadImage(boat);
            UnloadImage(nets);
        }
    if (review.data) {
        int size = 0;
        unsigned char *png = ExportImageToMemory(review, ".png", &size);
        require(png && game_write_bytes(review_path, png, (size_t)size), "net review export");
        MemFree(png);
        UnloadImage(review);
    }
    puts("FISHING NETS: two boats x four facings x eight actual frames");
}
/* 셰이더 계약만으로 잡히지 않는 클래식 화면 전체의 불투명 안개 덮임을 검사합니다. */
static int classic_scene(const char *path) {
    int size = 0;
    unsigned char *bytes = game_read_bytes(path, &size);
    Image scene = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0};
    free(bytes);
    if (!scene.data)
        return 1;
    ImageFormat(&scene, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int samples = 0, painted = 0, terrain = 0;
    for (int y = 160; y < scene.height - 260; y += 2)
        for (int x = scene.width / 4; x < scene.width - 360; x += 2) {
            Color c = ((Color *)scene.data)[y * scene.width + x];
            painted += abs(c.r - 45) + abs(c.g - 57) + abs(c.b - 65) > 12;
            terrain += c.g > c.r + 4 && c.g > c.b + 4;
            samples++;
        }
    require(samples > 1000 && painted > samples / 2 && terrain > samples / 10,
            "classic world hidden by opaque fallback fog or blank screen");
    printf("CLASSIC SCENE: painted=%d terrain=%d samples=%d errors=%d\n", painted, terrain, samples, errors);
    UnloadImage(scene);
    return errors ? 1 : 0;
}
static int run(int argc, char **argv) {
    SetTraceLogLevel(LOG_WARNING);
    const char *dir = argc > 1 ? argv[1] : "game/assets";
    if (argc > 3 && !strcmp(argv[2], "--classic-scene"))
        return classic_scene(argv[3]);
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
    shoreline_contracts(dir, argc > 3 && !strcmp(argv[2], "--shore-review") ? argv[3] : NULL);
    variant_scale_contracts(dir);
    fishing_net_contracts(dir, argc > 3 && !strcmp(argv[2], "--net-review") ? argv[3] : NULL);
    {
        Image work = load(dir, "effects/work.png");
        require(work.data && work.width == 256 && work.height == 1472, "work effect atlas geometry");
        if (work.data && work.width == 256 && work.height == 1472) {
            for (int kind = 1; kind <= 23; kind++) {
                if (kind == 9)
                    continue;
                uint64_t previous = 0;
                for (int f = 0; f < 4; f++) {
                    Image cell = ImageFromImage(work, (Rectangle){f * 64.0f, (kind - 1) * 64.0f, 64, 64});
                    Rectangle b = GetImageAlphaBorder(cell, .06f);
                    require(b.width > 1 && b.height > 1, "empty work effect frame");
                    require(b.x >= 3 && b.y >= 3 && b.x + b.width <= 61 && b.y + b.height <= 61,
                            "work effect bleeds into neighboring cell");
                    uint64_t now = hash(cell, 0, 0, 64, 64, -1);
                    if (f)
                        require(now != previous, "frozen work effect animation");
                    previous = now;
                    Color *p = cell.data;
                    for (int i = 0; i < 64 * 64; i++)
                        require(p[i].a || (!p[i].r && !p[i].g && !p[i].b),
                                "color remains in transparent work background");
                    UnloadImage(cell);
                }
            }
            puts("WORK EFFECTS: 22 types x four frames, transparent padding and backgrounds checked");
        }
        if (work.data)
            UnloadImage(work);
    }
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
