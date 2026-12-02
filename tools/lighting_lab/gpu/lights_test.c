/* 모든 발광체의 기여·칸별 목록·물 반사와 자원 수명을 실제 GPU에서 대조합니다. */
#include "gpu.h"
#include <stdio.h>
#include <string.h> /* string.h의 선언을 이용함 */
static Image render(CastleGpu *gpu, Texture2D color, Texture2D normal, Texture2D surface, int lamps, /* 렌더링 관련 처리를 수행함 */
                    int distant, int view, int sun, int occluded) {
    CastleGpuFrame frame = {.width = 192, /* 프레임(frame): 배열·구조체 초기 항목을 지정함 */
                            .height = 128,
                            .map_width = 12,
                            .map_height = 8, /* .map_height: 8 저장 */
                            .pixel_scale = 1,
                            .scale = 1,
                            .ambient = .04f, /* .ambient: .04f 저장 */
                            .sun_enabled = sun,
                            .shadows = occluded,
                            .view = view, /* .view: 조회정보(view) 저장 */
                            .sun = {0, -.6f, .8f, 35}};
    if (!castle_gpu_begin(gpu, &frame))
        return (Image){0}; /* (Image){0} 반환 */
    CastleGpuSprite s = {0};
    s.destination[2] = 192;
    s.destination[3] = 128; /* s.destination[3]: 128 저장 */
    s.source[2] = s.source[3] = 1;
    s.normal_source[2] = s.normal_source[3] = 1;
    for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
        s.tint[i] = 1;
    s.tags[1] = view == 5 ? GPU_MATERIAL_WATER : GPU_MATERIAL_GRASS;
    s.tags[2] = 4; /* s.tags[2]: 4 저장 */
    if (!castle_gpu_sprite(gpu, color, normal, surface, &s))
        return (Image){0};
    for (int i = 0; i < lamps + distant; i++) { /* int i = 0부터 i < lamps + distant 동안 반복함 */
        CastleGpuLight light = {{i < lamps ? 96.0f : 3000.0f, i < lamps ? 64.0f : 3000.0f, 12, 50},
                                {1, 1, 1, .005f},
                                {0, 0, 1, 0}}; /* 순서에 맞춰 {0, 0, 1, 0}} 초기 데이터를 배치함 */
        light.tags[3] = (unsigned int)i + 1;
        if (!castle_gpu_light(gpu, &light))
            return (Image){0}; /* (Image){0} 반환 */
    }
    if (occluded) {
        CastleGpuCaster caster = {{96, 64, 64, 0}, {128, 128, 128, 1}, {96, 64, 128, 128}, {1, 0, 0, 1}, {0}}; /* 차폐체(caster): 배열·구조체 초기 항목을 지정함 */
        if (!castle_gpu_caster(gpu, &caster))
            return (Image){0}; /* (Image){0} 반환 */
    }
    if (!castle_gpu_render(gpu))
        return (Image){0}; /* (Image){0} 반환 */
    Image image = LoadImageFromTexture(castle_gpu_output(gpu));
    if (image.data)
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
    return image;
}
static int center(Image image) { return image.data ? ((Color *)image.data)[64 * image.width + 96].r : -1; } /* center: image.data ? ((Color *)image.data)[64 * image.width + 96].r : -1 반환 */
static int total(Image image) { /* 전체 관련 처리를 수행함 */
    int sum = 0;
    if (!image.data) /* image의 데이터(data) 값이 비어 있는지 확인함 */
        return -1;
    for (int i = 0; i < image.width * image.height; i++)
        sum += ((Color *)image.data)[i].r; /* 합계(sum): ((Color *)image.data)[i].r 더함 */
    return sum;
}
int main(void) { /* main 함수의 처리 범위를 정의함 */
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(192, 128, "여러 광원·물 반사 검사"); /* InitWindow 함수를 호출함 */
    CastleGpu *gpu = castle_gpu_create();
    if (!gpu) {
        CloseWindow(); /* CloseWindow 함수를 호출함 */
        return 1;
    }
    Image pixels = GenImageColor(1, 1, (Color){100, 100, 100, 255}), /* 이미지(pixels): 초기값으로 지정 크기·바탕색의 이미지 이용 */
          map = GenImageColor(1, 1, (Color){128, 128, 255, 255}),
          material = GenImageColor(1, 1, (Color){0, 0, 90, 255});
    Texture2D color = LoadTextureFromImage(pixels), normal = LoadTextureFromImage(map), /* 텍스처(color): 초기값으로 이미지에서 생성한 GPU 텍스처 이용 */
              surface = LoadTextureFromImage(material);
    Image few = render(gpu, color, normal, surface, 16, 0, 0, 0, 0),
          many = render(gpu, color, normal, surface, 64, 0, 0, 0, 0), /* many: render 반환값 저장 */
          crowd = render(gpu, color, normal, surface, 512, 0, 0, 0, 0),
          offscreen = render(gpu, color, normal, surface, 512, 512, 0, 0, 0);
    int errors = !few.data || !many.data || !crowd.data || !offscreen.data; /* 오류수(errors): 초기값으로 !few.data || !many.data || !crowd.data || !offscreen.data 이용 */
    errors += center(many) <= center(few) + 8 || center(crowd) <= center(many) + 20;
    if (crowd.data && offscreen.data)
        errors += memcmp(crowd.data, offscreen.data, (size_t)crowd.width * crowd.height * 4) != 0; /* 오류수(errors): memcmp(crowd.data, offscreen.data, (size_t)crowd.width * crowd.height * 4… 더함 */
    errors += castle_gpu_stats(gpu).lights != 1024;
    /* 칸 목록 한도(254)를 넘긴 광원도 전체 순회로 모두 더해집니다. */
    Image limit = render(gpu, color, normal, surface, 254, 0, 0, 0, 0);
    errors += castle_gpu_validate(gpu) || castle_gpu_stats(gpu).light_overflows != 0;
    Image beyond = render(gpu, color, normal, surface, 300, 0, 0, 0, 0); /* 이미지(beyond): 초기값으로 render 반환값 이용 */
    errors += castle_gpu_validate(gpu);
    int overflow_tiles = castle_gpu_stats(gpu).light_overflows;
    errors += overflow_tiles == 0 || center(beyond) <= center(limit); /* 오류수(errors): overflow_tiles == 0 || center(beyond) <= center(limit) 더함 */
    CastleGpuStats before = castle_gpu_stats(gpu);
    Image repeat = render(gpu, color, normal, surface, 512, 512, 0, 0, 0);
    CastleGpuStats after = castle_gpu_stats(gpu); /* 이후(after): 초기값으로 castle_gpu_stats 반환값 이용 */
    errors += before.live_objects != after.live_objects || before.buffer_bytes != after.buffer_bytes ||
              before.texture_bytes != after.texture_bytes;
    Image day = render(gpu, color, normal, surface, 0, 0, 5, 1, 0), /* 이미지(day): 초기값으로 render 반환값 이용 */
          night = render(gpu, color, normal, surface, 0, 0, 5, 0, 0),
          blocked = render(gpu, color, normal, surface, 0, 0, 5, 1, 1);
    errors += !day.data || !night.data || !blocked.data || total(day) < 10000 || total(night) != 0 || /* 오류수(errors): !day.data || !night.data || !blocked.data || total(day) < 10000 || total(… 더함 */
              total(blocked) > total(day) / 100;
    errors += castle_gpu_validate(gpu);
    printf("GPU LIGHTS: 16=%d 64=%d 254=%d 300=%d 512=%d overflow_tiles=%d submitted=%d reflection=%d night=%d " /* 콘솔에 서식 문자열을 출력함 */
           "blocked=%d errors=%d\n",
           center(few), center(many), center(limit), center(beyond), center(crowd), overflow_tiles, 1024,
           total(day), total(night), total(blocked), errors); /* 전체 처리에 total 함수를 이용함 */
    Image images[] = {few, many, crowd, offscreen, repeat, day, night, blocked, pixels, map, material, limit, beyond};
    for (size_t i = 0; i < sizeof(images) / sizeof(images[0]); i++)
        if (images[i].data) /* images[i].data 조건에 따라 분기함 */
            UnloadImage(images[i]);
    UnloadTexture(color);
    UnloadTexture(normal); /* GPU 텍스처를 해제함 */
    UnloadTexture(surface);
    castle_gpu_destroy(gpu);
    errors += castle_gpu_live_objects() != 0; /* 오류수(errors): castle_gpu_live_objects() != 0 더함 */
    CloseWindow();
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
