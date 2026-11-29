/* 구름이 숨은 칸을 가리고 시드·시간·카메라를 올바르게 따르는지 검사합니다. */
#include "gpu.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

static Image snapshot(CastleGpu *gpu, const unsigned char *visibility, int width, int height) {
    Texture2D texture = castle_gpu_clouds(gpu, visibility, width, height);
    Image image = texture.id ? LoadImageFromTexture(texture) : (Image){0};
    if (image.data) {
        ImageFlipVertical(&image);
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    }
    return image;
}
static int prepare(CastleGpu *gpu, CastleGpuFrame frame) {
    unsigned char cells[12 * 8];
    memset(cells, 1, sizeof(cells));
    if (!castle_gpu_begin(gpu, &frame))
        return 0;
    castle_gpu_terrain(gpu, cells, 12, 8);
    return castle_gpu_render(gpu);
}
static int byte_difference(Image a, Image b) {
    if (!a.data || !b.data || a.width != b.width || a.height != b.height)
        return -1;
    const Color *left = a.data, *right = b.data;
    int different = 0;
    for (int i = 0; i < a.width * a.height; i++)
        different += memcmp(&left[i], &right[i], sizeof(Color)) != 0;
    return different;
}
int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(256, 160, "시야 구름 검사");
    CastleGpu *gpu = castle_gpu_create();
    int errors = !gpu, checks = 0;
    CastleGpuFrame frame = {.width = 192,
                            .height = 128,
                            .map_width = 12,
                            .map_height = 8,
                            .pixel_scale = 1,
                            .scale = 1,
                            .time = 3,
                            .ambient = .5f,
                            .world_seed = 42};
    unsigned char visibility[12 * 8];
    memset(visibility, 0, sizeof(visibility));
    if (gpu && !prepare(gpu, frame))
        errors++;
    Image hidden = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    if (!hidden.data)
        errors++;
    else
        for (int i = 0; i < hidden.width * hidden.height; i++)
            errors += ((Color *)hidden.data)[i].a != 255;
    checks++;
    unsigned int stable = castle_gpu_live_objects();
    Image repeat = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    errors += byte_difference(hidden, repeat) != 0;
    checks++;
    /* 탐험했지만 지금 보이지 않는 칸은 옅은 안개만 덮어 기억한 땅이 보입니다. */
    memset(visibility, 1, sizeof(visibility));
    Image remembered = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int hazy = 0;
    if (!remembered.data)
        errors++;
    else
        /* 지도 밖은 미탐험이므로 가장자리에서 40화소 떨어진 안쪽만 봅니다. */
        for (int y = 40; y < remembered.height - 40; y++)
            for (int x = 40; x < remembered.width - 40; x++) {
                unsigned char a = ((Color *)remembered.data)[y * remembered.width + x].a;
                /* 안개는 52~84%(130~214)로 진하지만 미탐험처럼 완전히 가리지는 않습니다. */
                hazy += a > 100 && a < 230;
                errors += a == 255;
            }
    errors += hazy < (remembered.width - 80) * (remembered.height - 80) / 2;
    checks++;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 12; x++)
            visibility[y * 12 + x] = (unsigned char)(x < 6 ? 2 : 0);
    Image edge = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int feather = 0, clear = 0;
    if (!edge.data)
        errors++;
    else
        for (int y = 24; y < 104; y++)
            for (int x = 16; x < 176; x++) {
                Color c = ((Color *)edge.data)[y * edge.width + x];
                if (x >= 96)
                    errors += c.a != 255;
                /* 구름 덩이가 경계에서 최대 약 40화소까지 밀려 들어오며 풀립니다. */
                if (x >= 48 && x < 96)
                    feather += c.a > 0 && c.a < 255;
                if (x < 36)
                    clear += c.a == 0;
            }
    errors += feather < 100 || clear < 600;
    checks++;
    frame.time = 11;
    if (gpu && !prepare(gpu, frame))
        errors++;
    memset(visibility, 0, sizeof(visibility));
    Image animated = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    errors += byte_difference(hidden, animated) < 100;
    checks++;
    frame.time = 3;
    frame.world_seed = 71;
    if (gpu && !prepare(gpu, frame))
        errors++;
    Image seeded = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    errors += byte_difference(hidden, seeded) < 100;
    checks++;
    frame.world_seed = 42;
    frame.origin[0] = frame.origin[1] = 16;
    if (gpu && !prepare(gpu, frame))
        errors++;
    /* 가림(알파)은 세계에 고정되고, 위층 구름 색은 시차로 다르게 움직입니다. */
    Image shifted = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int parallax = 0;
    if (!shifted.data || !hidden.data)
        errors++;
    else
        for (int y = 0; y < 96; y++)
            for (int x = 0; x < 160; x++) {
                Color s = ((Color *)shifted.data)[y * shifted.width + x],
                      h = ((Color *)hidden.data)[(y + 16) * hidden.width + x + 16];
                errors += s.a != h.a;
                parallax += memcmp(&s, &h, sizeof(Color)) != 0;
            }
    errors += parallax < 100;
    checks++;
    frame.origin[0] = frame.origin[1] = 0;
    frame.ambient = .2f;
    if (gpu && !prepare(gpu, frame))
        errors++;
    Image night = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    unsigned long long day_sum = 0, night_sum = 0;
    if (!night.data || !hidden.data)
        errors++;
    else
        for (int i = 0; i < night.width * night.height; i++) {
            Color a = ((Color *)hidden.data)[i], b = ((Color *)night.data)[i];
            day_sum += (unsigned)a.r + a.g + a.b;
            night_sum += (unsigned)b.r + b.g + b.b;
            errors += b.a != 255;
        }
    errors += night_sum >= day_sum;
    checks++;
    /* 빗줄기는 화면 아래로 떨어집니다. 0.02초 뒤 장면과 가장 잘 맞는 세로 이동이 아래(양수)여야 합니다. */
    frame.ambient = .5f;
    frame.rain = 1;
    memset(visibility, 2, sizeof(visibility));
    frame.time = 3;
    Image before = gpu && prepare(gpu, frame) ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    frame.time = 3.02f;
    Image after = gpu && prepare(gpu, frame) ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int fall = 0;
    if (!before.data || !after.data)
        errors++;
    else {
        /* 정지한 구름·안개는 두 장면에서 같으므로, 한 장면에서만 진한 화소(빗줄기가 있던 자리와 새로 온 자리)를
           뽑아 이전 자리를 얼마나 옮겨야 새 자리와 겹치는지 찾습니다. */
        const Color *b0 = before.data, *b1 = after.data;
        int best = -1;
        for (int dy = -12; dy <= 12; dy++)
            for (int dx = -3; dx <= 3; dx++) {
                int matches = 0;
                for (int y = 16; y < 112; y++)
                    for (int x = 16; x < 176; x++) {
                        int was = b0[y * before.width + x].a > b1[y * before.width + x].a + 15;
                        int q = (y + dy) * after.width + x + dx;
                        int now = b1[q].a > b0[q].a + 15;
                        matches += was && now;
                    }
                if (matches > best) {
                    best = matches;
                    fall = dy;
                }
            }
    }
    errors += fall < 2;
    checks++;
    frame.rain = 0;
    errors += castle_gpu_live_objects() != stable;
    checks++;
    Image *images[] = {&hidden, &repeat, &remembered, &edge, &animated, &seeded, &shifted, &night, &before, &after};
    for (int i = 0; i < 10; i++)
        if (images[i]->data)
            UnloadImage(*images[i]);
    castle_gpu_destroy(gpu);
    errors += castle_gpu_live_objects() != 0;
    CloseWindow();
    printf("GPU CLOUDS: checks=%d feather=%d clear=%d haze=%d parallax=%d rain_fall=%d errors=%d\n", checks, feather,
           clear, hazy, parallax, fall, errors);
    return errors ? 1 : 0;
}
