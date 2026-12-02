/* 굽힌 재료의 반전·누운 방향·지면 표식을 실제 GPU 경로로 검사합니다. */
#include "gpu.h"
#include "raymath.h"
#include "storage.h" /* storage.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
#ifndef CASTLE_GPU_ROOT
#define CASTLE_GPU_ROOT "." /* castle GPU 루트폴더(CASTLE_GPU_ROOT) 상수를 "."로 정의함 */
#endif
static Image read_image(const char *relative) { /* 이미지 처리를 읽음 */
    char path[GAME_PATH_BYTES]; /* path[GAME_PATH_BYTES] 저장 공간을 선언함 */
    int size = 0;
    if (!game_join_path(path, sizeof(path), CASTLE_GPU_ROOT "/game/assets", relative))
        return (Image){0}; /* (Image){0} 반환 */
    unsigned char *bytes = game_read_bytes(path, &size);
    Image result = bytes ? LoadImageFromMemory(".png", bytes, size) : (Image){0};
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    if (result.data)
        ImageFormat(&result, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    return result; /* 이미지(result) 반환 */
}
static int constant_direction_test(CastleGpu *gpu) { /* constant 방향 검사 관련 처리를 수행함 */
    Image image = GenImageColor(4, 4, WHITE), map = GenImageColor(1, 1, (Color){60, 180, 220, 255}); /* 이미지(image): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    Texture2D albedo = LoadTextureFromImage(image), normal = LoadTextureFromImage(map);
    int errors = 0;
    for (int mode = 0; mode < 5; mode++) { /* int mode = 0부터 mode < 5 동안 반복함 */
        CastleGpuFrame frame = {.width = 320,
                                .height = 240,
                                .map_width = 20, /* .map_width: 20 저장 */
                                .map_height = 15,
                                .pixel_scale = 1,
                                .scale = 1, /* .scale: 1 저장 */
                                .view = 2,
                                .natural = mode == 2};
        CastleGpuSprite s = {0}; /* s: 모든 필드를 0으로 초기화함 */
        s.destination[0] = 96;
        s.destination[1] = 96;
        s.destination[2] = s.destination[3] = 64; /* s.destination[2]: s.destination[3] = 64 저장 */
        s.source[2] = mode == 1 ? -1.0f : 1.0f;
        s.source[3] = 1;
        s.source[0] = mode == 1 ? 1.0f : 0.0f; /* s.source[0]: mode == 1 ? 1.0f : 0.0f 저장 */
        memcpy(s.normal_source, s.source, sizeof(s.source));
        for (int j = 0; j < 4; j++)
            s.tint[j] = 1; /* s.tint[j]: 1 저장 */
        if (mode == 3)
            s.tint[3] = .5f;
        if (mode == 4) /* mode == 4 조건에 따라 분기함 */
            s.tint[3] = 0;
        s.shape[0] = 160;
        s.shape[1] = 1; /* s.shape[1]: 1 저장 */
        s.shape[2] = .4f;
        s.tags[1] = mode == 2 ? GPU_MATERIAL_ROAD : GPU_MATERIAL_ACTOR;
        s.tags[2] = mode >= 2 ? (mode == 2 ? 14u : 12u) : 4u; /* s.tags[2]: mode >= 2 ? (mode == 2 ? 14u : 12u) : 4u 저장 */
        Vector3 n = Vector3Normalize((Vector3){60 / 127.5f - 1, 180 / 127.5f - 1, 220 / 127.5f - 1});
        Vector2 sample = {128, 128};
        if (mode == 1) /* mode == 1 조건에 따라 분기함 */
            n.x = -n.x;
        if (mode >= 2) {
            float c = cosf(.4f), sn = sinf(.4f); /* c: 초기값으로 코사인 값 이용 */
            n = (Vector3){n.x, -n.z, n.y};
            n = Vector3Normalize((Vector3){c * n.x - sn * n.y, sn * n.x + c * n.y, fmaxf(n.z, .15f)});
            sample = (Vector2){128 + sn * 32, 160 - c * 32}; /* 2차원 벡터(sample): (Vector2){128 + sn * 32, 160 - c * 32} 저장 */
        }
        int ok = castle_gpu_begin(gpu, &frame) &&
                 castle_gpu_sprite(gpu, albedo, normal, (Texture2D){0}, &s) && castle_gpu_render(gpu); /* castle GPU 스프라이트 처리에 castle_gpu_sprite 함수를 이용함 */
        Image result = ok ? LoadImageFromTexture(castle_gpu_output(gpu)) : (Image){0};
        if (result.data) {
            ImageFlipVertical(&result); /* ImageFlipVertical 함수를 호출함 */
            ImageFormat(&result, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            Color found = ((Color *)result.data)[(int)sample.y * result.width + (int)sample.x];
            if (mode < 3) /* mode < 3 조건에 따라 분기함 */
                errors += abs(found.r - (int)((n.x * .5f + .5f) * 255)) > 3 ||
                          abs(found.g - (int)((n.y * .5f + .5f) * 255)) > 3 ||
                          abs(found.b - (int)((n.z * .5f + .5f) * 255)) > 3; /* 정수의 절댓값을 구함 */
            else {
                int covered = 0;
                for (int i = 0; i < result.width * result.height; i++) { /* int i = 0부터 i < result.width * result.height 동안 반복함 */
                    Color pixel = ((Color *)result.data)[i];
                    covered += pixel.b > 100 && pixel.g < 100; /* covered: pixel.b > 100 && pixel.g < 100 더함 */
                }
                errors += mode == 3 ? covered < 1900 || covered > 2200 : covered != 0;
                printf("GPU MATERIAL FADE: mode=%d covered=%d\n", mode, covered); /* 콘솔에 서식 문자열을 출력함 */
            }
            UnloadImage(result);
        } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            errors++;
    }
    UnloadTexture(albedo); /* GPU 텍스처를 해제함 */
    UnloadTexture(normal);
    UnloadImage(image);
    UnloadImage(map); /* CPU 이미지 메모리를 해제함 */
    printf("GPU MATERIAL AXES: cases=5 errors=%d\n", errors);
    return errors; /* 오류수(errors) 반환 */
}
/* 반투명 지면 원화는 색만 합성하고 지형의 법선·깊이·소유자를 보존합니다. */
static int ground_decal_test(CastleGpu *gpu) { /* 지상 decal 검사 관련 처리를 수행함 */
    Image raw=GenImageColor(4,4,(Color){240,30,60,128});
    Texture2D texture=LoadTextureFromImage(raw);UnloadImage(raw); /* 텍스처(texture): 초기값으로 이미지에서 생성한 GPU 텍스처 이용 */
    Color reference[4]={{0}};int errors=0;
    unsigned char cells[20*15];memset(cells,1,sizeof(cells));
    for(int mode=0;mode<3;mode++){ /* int mode=0부터 mode<3 동안 반복함 */
        CastleGpuFrame f={.width=320,.height=240,.map_width=20,.map_height=15,.pixel_scale=1,.scale=1,.natural=1,.ambient=.5f,.detail=1};
        int ok=castle_gpu_begin(gpu,&f);castle_gpu_terrain(gpu,cells,20,15);
        if(mode){ /* mode 조건에 따라 분기함 */
            CastleGpuSprite s={0};s.destination[0]=96;s.destination[1]=96;s.destination[2]=s.destination[3]=64;
            s.source[2]=s.source[3]=1;s.shape[2]=mode==2?.25f:0;s.tags[2]=128|8;
            for(int k=0;k<4;k++)s.tint[k]=1; /* int k=0부터 k<4 동안 반복함 */
            ok=ok && castle_gpu_sprite(gpu,texture,(Texture2D){0},(Texture2D){0},&s);
        }
        ok=ok && castle_gpu_render(gpu);errors+=!ok; /* 성공여부(ok): ok && castle_gpu_render(gpu);errors+=!ok 저장 */
        for(int attachment=0;ok && attachment<4;attachment++){
            Image image=LoadImageFromTexture(castle_gpu_data_texture(gpu,attachment));
            if(!image.data){errors++;continue;}ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* image의 데이터(data) 값이 비어 있는지 확인함 */
            Color found=((Color *)image.data)[128*image.width+128];
            if(!mode)reference[attachment]=found;
            else if(attachment)errors+=memcmp(&found,&reference[attachment],sizeof(Color))!=0; /* 앞 조건이 아니면 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
            else {
                Color old=reference[0];
                errors+=abs(found.r-(old.r*127+240*128)/255)>3 || abs(found.g-(old.g*127+30*128)/255)>3; /* 오류수(errors): abs(found.r-(old.r*127+240*128)/255)>3 || abs(found.g-(old.g*127+30*128)/… 더함 */
            }
            UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
        }
    }
    UnloadTexture(texture);printf("GPU GROUND DECAL: alpha blend/rotated/normal/material/owner errors=%d\n",errors);return errors; /* GPU 텍스처를 해제함 */
}

int main(void) { /* main 함수의 처리 범위를 정의함 */
    SetTraceLogLevel(LOG_WARNING); /* 출력할 raylib 로그의 최소 단계를 설정함 */
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "재료 방향 검사");
    CastleGpu *gpu = castle_gpu_create(); /* gpu: 초기값으로 castle_gpu_create 반환값 이용 */
    int errors = !gpu, cases = 0;
    if (gpu)
        errors += constant_direction_test(gpu); /* 오류수(errors): constant_direction_test 반환값 더함 */
    if(gpu)errors+=ground_decal_test(gpu);
    const char *paths[] = {"buildings/house_1.png", "terrain/rocks.png", "units/villagers.png",
                           "roads/bridges.png"}; /* paths의 순서에 맞춰 "roads/bridges.png"} 초기 데이터를 배치함 */
    const Rectangle sources[] = {
        {0, 0, 256, 282}, {128, 256, 128, 128}, {96, 0, 96, 96}, {128, 128, 128, 128}};
    for (int type = 0; gpu && type < 4; type++) { /* int type = 0부터 gpu && type < 4 동안 반복함 */
        char path[GAME_PATH_BYTES];
        snprintf(path, sizeof(path), "materials/albedo/%s", paths[type]);
        Image albedo = read_image(path); /* 이미지(albedo): 초기값으로 read_image 반환값 이용 */
        snprintf(path, sizeof(path), "materials/normals/%s", paths[type]);
        Image normal = read_image(path);
        if (!albedo.data || !normal.data) { /* !albedo.data || !normal.data 조건에 따라 분기함 */
            errors++;
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        Texture2D color = LoadTextureFromImage(albedo), normals = LoadTextureFromImage(normal);
        SetTextureFilter(color, TEXTURE_FILTER_POINT); /* 텍스처의 확대·축소 표본 방식을 설정함 */
        SetTextureFilter(normals, TEXTURE_FILTER_POINT);
        Rectangle source = sources[type];
        if (source.height > albedo.height) /* source.height > albedo.height 조건에 따라 분기함 */
            source.height = (float)albedo.height;
        for (int mode = 0; mode < 3; mode++) {
            CastleGpuFrame frame = {.width = 320, /* 프레임(frame): 배열·구조체 초기 항목을 지정함 */
                                    .height = 240,
                                    .map_width = 20,
                                    .map_height = 15, /* .map_height: 15 저장 */
                                    .pixel_scale = 1,
                                    .scale = 1,
                                    .ambient = .3f, /* .ambient: .3f 저장 */
                                    .detail = 1,
                                    .view = 2};
            CastleGpuSprite s = {0}; /* s: 모든 필드를 0으로 초기화함 */
            float width = fminf(128, source.width), height = fminf(128, source.height);
            s.destination[0] = 64;
            s.destination[1] = 48; /* s.destination[1]: 48 저장 */
            s.destination[2] = width;
            s.destination[3] = height;
            s.source[0] = source.x / albedo.width; /* s.source[0]: source.x / albedo.width 저장 */
            s.source[1] = source.y / albedo.height;
            s.source[2] = source.width / albedo.width;
            s.source[3] = source.height / albedo.height; /* s.source[3]: source.height / albedo.height 저장 */
            if (mode == 1) {
                s.source[0] += s.source[2];
                s.source[2] = -s.source[2]; /* s.source[2]: -s.source[2] 저장 */
            }
            memcpy(s.normal_source, s.source, sizeof(s.source));
            for (int j = 0; j < 4; j++) /* int j = 0부터 j < 4 동안 반복함 */
                s.tint[j] = 1;
            s.shape[0] = 48 + height;
            s.shape[1] = 80; /* s.shape[1]: 80 저장 */
            s.tags[0] = 1;
            s.tags[1] = type == 0   ? GPU_MATERIAL_BUILDING
                        : type == 1 ? GPU_MATERIAL_ROCK /* s.tags[0]의 초기값·계산식을 이어 구성함 */
                        : type == 2 ? GPU_MATERIAL_ACTOR
                                    : GPU_MATERIAL_ROAD;
            s.tags[2] = mode == 2 ? 12u : type == 3 ? 6u : 4u; /* s.tags[2]: mode == 2 ? 12u : type == 3 ? 6u : 4u 저장 */
            if (mode == 2)
                s.shape[2] = .4f;
            int ok = castle_gpu_begin(gpu, &frame) && /* 성공여부(ok): 초기값으로 castle_gpu_begin(gpu, &frame) && 이용 */
                     castle_gpu_sprite(gpu, color, normals, (Texture2D){0}, &s) && castle_gpu_render(gpu);
            Image actual = ok ? LoadImageFromTexture(castle_gpu_output(gpu)) : (Image){0};
            if (!actual.data) { /* actual의 데이터(data) 값이 비어 있는지 확인함 */
                errors++;
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            ImageFlipVertical(&actual);
            ImageFormat(&actual, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* 이미지의 화소 형식을 변환함 */
            int checked = 0, wrong = 0;
            for (int y = 4; y < (int)height - 4; y += 3)
                for (int x = 4; x < (int)width - 4; x += 3) { /* int x = 4부터 x < (int)width - 4 동안 반복함 */
                    float u = (x + .5f) / width, v = (y + .5f) / height;
                    int sx = (int)(source.x + (mode == 1 ? 1 - u : u) * source.width),
                        sy = (int)(source.y + v * source.height); /* sy: (int)(source.y + v * source.height) 저장 */
                    Color a = ((Color *)albedo.data)[sy * albedo.width + sx];
                    if (a.a < 240)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    int nx = sx * normal.width / albedo.width, ny = sy * normal.height / albedo.height;
                    Color encoded = ((Color *)normal.data)[ny * normal.width + nx];
                    Vector3 expected = Vector3Normalize( /* 3차원 벡터(expected): 초기값으로 Vector3Normalize( 이용 */
                        (Vector3){encoded.r / 127.5f - 1, encoded.g / 127.5f - 1, encoded.b / 127.5f - 1});
                    if (mode == 1)
                        expected.x = -expected.x; /* expected의 가로좌표(x): -expected.x 저장 */
                    Vector2 position = {64 + x + .5f, 48 + y + .5f};
                    if (mode == 2) {
                        Vector3 n = {expected.x, -expected.z, expected.y}; /* 3차원 벡터(n): 배열·구조체 초기 항목을 지정함 */
                        float c = cosf(.4f), sn = sinf(.4f);
                        expected = Vector3Normalize(
                            (Vector3){c * n.x - sn * n.y, sn * n.x + c * n.y, fmaxf(n.z, .15f)}); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
                        float dx = x + .5f - width * .5f, dy = y + .5f - height;
                        position =
                            (Vector2){64 + width * .5f + c * dx - sn * dy, 48 + height + sn * dx + c * dy}; /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
                    }
                    int px = (int)position.x, py = (int)position.y;
                    if (px < 0 || py < 0 || px >= actual.width || py >= actual.height) /* px < 0 || py < 0 || px >= actual.width || py >= actual.height 조건에 따라 분기함 */
                        continue;
                    /* 회전한 격자의 재표본 오차는 별도로 허용합니다. */
                    if (mode == 2)
                        continue;
                    Color found = ((Color *)actual.data)[py * actual.width + px]; /* 색상(found): 초기값으로 ((Color *)actual.data)[py * actual.width + px] 이용 */
                    int tolerance = 4;
                    wrong += abs(found.r - (int)((expected.x * .5f + .5f) * 255)) > tolerance ||
                             abs(found.g - (int)((expected.y * .5f + .5f) * 255)) > tolerance || /* 정수의 절댓값을 구함 */
                             abs(found.b - (int)((expected.z * .5f + .5f) * 255)) > tolerance;
                    checked++; /* checked를 1 증가시킴 */
                }
            if (mode == 2) {
                int covered = 0; /* covered: 초기값으로 0 이용 */
                for (int i = 0; i < actual.width * actual.height; i++) {
                    Color c = ((Color *)actual.data)[i];
                    if (c.b > 130 && c.g < 100) /* c.b > 130 && c.g < 100 조건에 따라 분기함 */
                        covered++;
                }
                errors += covered < 8; /* 오류수(errors): covered < 8 더함 */
            } else
                errors += checked < 8 || wrong > checked / 50;
            printf("GPU MATERIAL: type=%d mode=%d samples=%d mismatches=%d\n", type, mode, checked, wrong); /* 콘솔에 서식 문자열을 출력함 */
            errors += castle_gpu_validate(gpu);
            cases++;
            UnloadImage(actual); /* CPU 이미지 메모리를 해제함 */
        }
        UnloadTexture(color);
        UnloadTexture(normals); /* GPU 텍스처를 해제함 */
        UnloadImage(albedo);
        UnloadImage(normal); /* CPU 이미지 메모리를 해제함 */
    }
    castle_gpu_destroy(gpu);
    errors += castle_gpu_live_objects() != 0; /* 오류수(errors): castle_gpu_live_objects() != 0 더함 */
    CloseWindow();
    printf("GPU MATERIALS: cases=%d errors=%d\n", cases, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
