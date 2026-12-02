/* 구름이 숨은 칸을 가리고 시드·시간·카메라를 올바르게 따르는지 검사합니다. */
#include "gpu.h"
#include "raylib.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <string.h>

static Image snapshot(CastleGpu *gpu, const unsigned char *visibility, int width, int height) { /* snapshot 함수의 처리 범위를 정의함 */
    Texture2D texture = castle_gpu_clouds(gpu, visibility, width, height); /* 텍스처(texture): 초기값으로 castle_gpu_clouds 반환값 이용 */
    Image image = texture.id ? LoadImageFromTexture(texture) : (Image){0};
    if (image.data) {
        ImageFlipVertical(&image); /* ImageFlipVertical 함수를 호출함 */
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    }
    return image; /* 이미지(image) 반환 */
}
static int prepare(CastleGpu *gpu, CastleGpuFrame frame) { /* 준비 관련 처리를 수행함 */
    unsigned char cells[12 * 8]; /* cells[12 * 8] 저장 공간을 선언함 */
    memset(cells, 1, sizeof(cells));
    if (!castle_gpu_begin(gpu, &frame))
        return 0; /* 0 반환 */
    castle_gpu_terrain(gpu, cells, 12, 8);
    return castle_gpu_render(gpu); /* castle_gpu_render 반환값 반환 */
}
static int byte_difference(Image a, Image b) { /* byte_difference 함수의 처리 범위를 정의함 */
    if (!a.data || !b.data || a.width != b.width || a.height != b.height) /* !a.data || !b.data || a.width != b.width || a.height != b.height 조건에 따라 분기함 */
        return -1;
    const Color *left = a.data, *right = b.data;
    int different = 0; /* different: 초기값으로 0 이용 */
    for (int i = 0; i < a.width * a.height; i++)
        different += memcmp(&left[i], &right[i], sizeof(Color)) != 0;
    return different; /* different 반환 */
}
int main(void) { /* main 함수의 처리 범위를 정의함 */
    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(256, 160, "시야 구름 검사");
    CastleGpu *gpu = castle_gpu_create(); /* gpu: 초기값으로 castle_gpu_create 반환값 이용 */
    int errors = !gpu, checks = 0;
    CastleGpuFrame frame = {.width = 192,
                            .height = 128, /* .height: 128 저장 */
                            .map_width = 12,
                            .map_height = 8,
                            .pixel_scale = 1, /* .pixel_scale: 1 저장 */
                            .scale = 1,
                            .time = 3,
                            .ambient = .5f, /* .ambient: .5f 저장 */
                            .world_seed = 42};
    unsigned char visibility[12 * 8];
    memset(visibility, 0, sizeof(visibility)); /* 가시도(visibility) 메모리를 0으로 채움 */
    if (gpu && !prepare(gpu, frame))
        errors++;
    Image hidden = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0}; /* 이미지(hidden): 초기값으로 gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0} 이용 */
    if (!hidden.data)
        errors++;
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        for (int i = 0; i < hidden.width * hidden.height; i++)
            errors += ((Color *)hidden.data)[i].a != 255;
    checks++; /* checks를 1 증가시킴 */
    unsigned int stable = castle_gpu_live_objects();
    Image repeat = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    errors += byte_difference(hidden, repeat) != 0; /* 오류수(errors): byte_difference(hidden, repeat) != 0 더함 */
    checks++;
    /* 탐험했지만 지금 보이지 않는 칸은 옅은 안개만 덮어 기억한 땅이 보입니다. */
    memset(visibility, 1, sizeof(visibility));
    Image remembered = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int hazy = 0; /* hazy: 초기값으로 0 이용 */
    if (!remembered.data)
        errors++;
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        /* 지도 밖은 미탐험이므로 가장자리에서 40화소 떨어진 안쪽만 봅니다. */
        for (int y = 40; y < remembered.height - 40; y++)
            for (int x = 40; x < remembered.width - 40; x++) {
                unsigned char a = ((Color *)remembered.data)[y * remembered.width + x].a; /* 이미지(a): 초기값으로 ((Color *)remembered.data)[y * remembered.width + x].a 이용 */
                /* 안개는 52~84%(130~214)로 진하지만 미탐험처럼 완전히 가리지는 않습니다. */
                hazy += a > 100 && a < 230;
                errors += a == 255; /* 오류수(errors): a == 255 더함 */
            }
    errors += hazy < (remembered.width - 80) * (remembered.height - 80) / 2;
    checks++; /* checks를 1 증가시킴 */
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 12; x++)
            visibility[y * 12 + x] = (unsigned char)(x < 6 ? 2 : 0); /* visibility[y * 12 + x]: (unsigned char)(x < 6 ? 2 : 0) 저장 */
    Image edge = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int feather = 0, clear = 0;
    if (!edge.data) /* edge의 데이터(data) 값이 비어 있는지 확인함 */
        errors++;
    else
        for (int y = 24; y < 104; y++) /* int y = 24부터 y < 104 동안 반복함 */
            for (int x = 16; x < 176; x++) {
                Color c = ((Color *)edge.data)[y * edge.width + x];
                if (x >= 96) /* x >= 96 조건에 따라 분기함 */
                    errors += c.a != 255;
                /* 구름 덩이가 경계에서 최대 약 40화소까지 밀려 들어오며 풀립니다. */
                if (x >= 48 && x < 96)
                    feather += c.a > 0 && c.a < 255;
                if (x < 36) /* x < 36 조건에 따라 분기함 */
                    clear += c.a == 0;
            }
    errors += feather < 100 || clear < 600; /* 오류수(errors): feather < 100 || clear < 600 더함 */
    checks++;
    frame.time = 11;
    if (gpu && !prepare(gpu, frame)) /* gpu && !prepare(gpu, frame) 조건에 따라 분기함 */
        errors++;
    memset(visibility, 0, sizeof(visibility));
    Image animated = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0}; /* 이미지(animated): 초기값으로 gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0} 이용 */
    errors += byte_difference(hidden, animated) < 100;
    checks++;
    frame.time = 3; /* frame의 시간(time): 3 저장 */
    frame.world_seed = 71;
    if (gpu && !prepare(gpu, frame))
        errors++; /* 오류수(errors)를 1 증가시킴 */
    Image seeded = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    errors += byte_difference(hidden, seeded) < 100;
    checks++; /* checks를 1 증가시킴 */
    frame.world_seed = 42;
    frame.origin[0] = frame.origin[1] = 16;
    if (gpu && !prepare(gpu, frame)) /* gpu && !prepare(gpu, frame) 조건에 따라 분기함 */
        errors++;
    /* 가림(알파)은 세계에 고정되고, 위층 구름 색은 시차로 다르게 움직입니다. */
    Image shifted = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int parallax = 0;
    if (!shifted.data || !hidden.data) /* !shifted.data || !hidden.data 조건에 따라 분기함 */
        errors++;
    else
        for (int y = 0; y < 96; y++) /* int y = 0부터 y < 96 동안 반복함 */
            for (int x = 0; x < 160; x++) {
                Color s = ((Color *)shifted.data)[y * shifted.width + x],
                      h = ((Color *)hidden.data)[(y + 16) * hidden.width + x + 16]; /* 높이(h): ((Color *)hidden.data)[(y + 16) * hidden.width + x + 16] 저장 */
                errors += s.a != h.a;
                parallax += memcmp(&s, &h, sizeof(Color)) != 0; /* parallax: memcmp(&s, &h, sizeof(Color)) != 0 더함 */
            }
    errors += parallax < 100;
    checks++; /* checks를 1 증가시킴 */
    frame.origin[0] = frame.origin[1] = 0;
    frame.ambient = .2f;
    if (gpu && !prepare(gpu, frame)) /* gpu && !prepare(gpu, frame) 조건에 따라 분기함 */
        errors++;
    Image night = gpu ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    unsigned long long day_sum = 0, night_sum = 0; /* unsigned long long day_sum: 0, night_sum = 0 저장 */
    if (!night.data || !hidden.data)
        errors++;
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        for (int i = 0; i < night.width * night.height; i++) {
            Color a = ((Color *)hidden.data)[i], b = ((Color *)night.data)[i];
            day_sum += (unsigned)a.r + a.g + a.b; /* 일 합계(day_sum): (unsigned)a.r + a.g + a.b 더함 */
            night_sum += (unsigned)b.r + b.g + b.b;
            errors += b.a != 255; /* 오류수(errors): b.a != 255 더함 */
        }
    errors += night_sum >= day_sum;
    checks++; /* checks를 1 증가시킴 */
    /* 빗줄기는 화면 아래로 떨어집니다. 0.02초 뒤 장면과 가장 잘 맞는 세로 이동이 아래(양수)여야 합니다. */
    frame.ambient = .5f;
    frame.rain = 1;
    memset(visibility, 2, sizeof(visibility)); /* 가시도(visibility) 메모리를 2으로 채움 */
    frame.time = 3;
    Image before = gpu && prepare(gpu, frame) ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    frame.time = 3.02f; /* frame의 시간(time): 3.02f 저장 */
    Image after = gpu && prepare(gpu, frame) ? snapshot(gpu, visibility, 12, 8) : (Image){0};
    int fall = 0;
    if (!before.data || !after.data) /* !before.data || !after.data 조건에 따라 분기함 */
        errors++;
    else {
        /* 정지한 구름·안개는 두 장면에서 같으므로, 한 장면에서만 진한 화소(빗줄기가 있던 자리와 새로 온 자리)를
           뽑아 이전 자리를 얼마나 옮겨야 새 자리와 겹치는지 찾습니다. */
        const Color *b0 = before.data, *b1 = after.data;
        int best = -1;
        for (int dy = -12; dy <= 12; dy++) /* int dy = -12부터 dy <= 12 동안 반복함 */
            for (int dx = -3; dx <= 3; dx++) {
                int matches = 0;
                for (int y = 16; y < 112; y++) /* int y = 16부터 y < 112 동안 반복함 */
                    for (int x = 16; x < 176; x++) {
                        int was = b0[y * before.width + x].a > b1[y * before.width + x].a + 15;
                        int q = (y + dy) * after.width + x + dx; /* q: 초기값으로 (y + dy) * after.width + x + dx 이용 */
                        int now = b1[q].a > b0[q].a + 15;
                        matches += was && now; /* matches: was && now 더함 */
                    }
                if (matches > best) {
                    best = matches; /* 최선값(best): matches 저장 */
                    fall = dy; /* fall: 세로차이(dy) 저장 */
                }
            }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    errors += fall < 2;
    checks++;
    frame.rain = 0; /* frame의 비(rain): 0 저장 */
    errors += castle_gpu_live_objects() != stable;
    checks++;
    Image *images[] = {&hidden, &repeat, &remembered, &edge, &animated, &seeded, &shifted, &night, &before, &after}; /* *images[]: 배열·구조체 초기 항목을 지정함 */
    for (int i = 0; i < 10; i++)
        if (images[i]->data)
            UnloadImage(*images[i]); /* CPU 이미지 메모리를 해제함 */
    castle_gpu_destroy(gpu);
    errors += castle_gpu_live_objects() != 0;
    CloseWindow(); /* CloseWindow 함수를 호출함 */
    printf("GPU CLOUDS: checks=%d feather=%d clear=%d haze=%d parallax=%d rain_fall=%d errors=%d\n", checks, feather,
           clear, hazy, parallax, fall, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
