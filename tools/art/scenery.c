#include "image_ops.h"
#include "pipeline.h"
static void characters(const char *in, const char *out) { /* characters 함수의 처리 범위를 정의함 */
    Image old = art_read_png(out, "../painted/villagers.png"), atlas = GenImageColor(1152, 1152, BLANK);
    if (old.data)
        ImageDraw(&atlas, old, (Rectangle){0, 0, (float)old.width, (float)old.height}, /* 원본 이미지 영역을 대상 이미지에 합성함 */
                  (Rectangle){0, 0, (float)old.width, (float)old.height}, WHITE);
    const char *names[2] = {"villagers_silver.png", "villagers_navy.png"};
    for (int k = 0; k < 2; k++) { /* int k = 0부터 k < 2 동안 반복함 */
        Image src = art_read_png(in, names[k]);
        if (src.data)
            for (int sex = 0; sex < 2; sex++) /* int sex = 0부터 sex < 2 동안 반복함 */
                for (int d = 0; d < 3; d++)
                    art_sequence(&atlas, src, sex * 3 + d, 6, 8 + k * 2 + sex, d * 4, 4, 0);
        UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "villagers_identity.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(old);
}
static void animals(const char *in, const char *out) { /* 동물목록 관련 처리를 수행함 */
    Image old = art_read_png(out, "animal_walk.png"), walk = GenImageColor(384, 2880, BLANK),
          attacks = GenImageColor(384, 2880, BLANK);
    if (old.data) /* old.data 조건에 따라 분기함 */
        ImageDraw(&walk, old, (Rectangle){0, 0, (float)old.width, (float)old.height},
                  (Rectangle){0, 0, (float)old.width, (float)old.height}, WHITE);
    Image fight = art_read_png(in, "animal_attacks.png"), fantasy = art_read_png(in, "fantasy.png"), /* 이미지(fight): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
          raw = art_read_png(in, "livestock_babies.png");
    const int kinds[9] = {11, 12, 13, 14, 15, 16, 17, 19, 20};
    if (fight.data) /* fight.data 조건에 따라 분기함 */
        for (int i = 0; i < 9; i++)
            art_sequence(&attacks, fight, i, 9, kinds[i], 0, 4, 0);
    if (fantasy.data) /* fantasy.data 조건에 따라 분기함 */
        for (int i = 0; i < 6; i++) {
            art_sequence(&walk, fantasy, i, 6, 24 + i, 0, 8, 0);
            art_sequence(&attacks, fantasy, i, 6, 24 + i, 0, 8, 4); /* art_sequence 함수를 호출함 */
        }
    Image babies = GenImageColor(384, 384, BLANK);
    if (raw.data) /* raw.data 조건에 따라 분기함 */
        for (int i = 0; i < 4; i++)
            art_sequence(&babies, raw, i, 4, i, 0, 4, 0);
    art_save_png(out, "animal_walk_identity.png", walk); /* 이미지를 PNG로 저장함 */
    art_save_png(out, "animal_attack_identity.png", attacks);
    art_save_png(out, "animal_babies.png", babies);
    Image icons = GenImageColor(384, 768, BLANK); /* 이미지(icons): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    for (int k = 0; k < 30; k++)
        ImageDraw(&icons, walk, (Rectangle){96, k * 96.0f, 96, 96},
                  (Rectangle){(k % 4) * 96.0f, (k / 4) * 96.0f, 96, 96}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
    art_save_png(out, "animals_identity.png", icons);
    UnloadImage(icons);
    UnloadImage(babies); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(raw);
    UnloadImage(old);
    UnloadImage(walk); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(attacks);
    UnloadImage(fight);
    UnloadImage(fantasy); /* CPU 이미지 메모리를 해제함 */
}
static void raiders(const char *in, const char *out) { /* raiders 함수의 처리 범위를 정의함 */
    const char *names[6] = {"raid_bandits.png", "raid_monsters.png", "raid_undead.png", /* *names[6]: 배열·구조체 초기 항목을 지정함 */
                            "raid_forest.png",  "raid_north.png",    "raid_cult.png"};
    const int counts[6] = {4, 5, 5, 5, 4, 5};
    Image walk = GenImageColor(1536, 2016, BLANK), attack = GenImageColor(1536, 2016, BLANK); /* 이미지(walk): 초기값으로 지정 크기·바탕색의 이미지 이용 */
    int type = 0;
    for (int k = 0; k < 6; k++) {
        Image src = art_read_png(in, names[k]); /* 이미지(src): 초기값으로 RGBA로 읽은 PNG 이미지 이용 */
        if (src.data)
            for (int n = 0; n < counts[k]; n++, type++) {
                Image frames[24]; /* frames[24] 저장 공간을 선언함 */
                int max = 1;
                for (int d = 0; d < 3; d++)
                    for (int f = 0; f < 8; f++) { /* int f = 0부터 f < 8 동안 반복함 */
                        Image im = art_cut(src, f == 7 ? 0 : f, n * 3 + d, 8, counts[k] * 3);
                        frames[d * 8 + f] = im;
                        if (im.width > max) /* im.width > max 조건에 따라 분기함 */
                            max = im.width;
                        if (im.height > max)
                            max = im.height; /* 최댓값(max): im의 높이(height) 저장 */
                    }
                for (int d = 0; d < 3; d++)
                    for (int f = 0; f < 8; f++) /* int f = 0부터 f < 8 동안 반복함 */
                        art_paste(f < 4 ? &walk : &attack, frames[d * 8 + f], (type % 4) * 4 + f % 4,
                                  (type / 4) * 3 + d, 96, 92.0f / max); /* art_paste 호출의 후속 인자를 지정함: (type / 4) * 3 + d, 96, 92.0f / max) */
            }
        UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
    }
    art_save_png(out, "raider_walk.png", walk);
    art_save_png(out, "raider_attack.png", attack); /* 이미지를 PNG로 저장함 */
    UnloadImage(walk);
    UnloadImage(attack); /* CPU 이미지 메모리를 해제함 */
}
/* 각 행의 연결 성분을 분리해 원본의 불균등한 수목 간격도 안전하게 자릅니다. */
static void trees(const char *out) { /* 나무목록 관련 처리를 수행함 */
    Image src = art_read_png(art_input("nature"), "trees.png"), atlas = GenImageColor(640, 512, BLANK);
    if (!src.data) { /* src의 데이터(data) 값이 비어 있는지 확인함 */
        UnloadImage(atlas);
        return; /* 현재 함수 처리를 끝냄 */
    }
    art_clean(&src);
    Color *pixels = src.data; /* 색상(pixels): 초기값으로 src의 데이터(data) 이용 */
    int cells = src.width * src.height;
    int *labels = calloc((size_t)cells, sizeof(int)), *queue = malloc((size_t)cells * sizeof(int));
    if (!labels || !queue) { /* labels·대기열(queue) 중 누락된 인자가 있는지 확인함 */
        art_errors++;
        free(labels);
        free(queue); /* 대기열(queue)의 동적 메모리를 해제함 */
        UnloadImage(src);
        UnloadImage(atlas);
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (int row = 0; row < 4; row++) {
        int top = art_seam(src, row, 4, 0, 0, src.width), bottom = art_seam(src, row + 1, 4, 0, 0, src.width); /* 상단(top): 초기값으로 art_seam 반환값 이용 */
        struct Part {
            int label, area, x0, y0, x1, y1;
        } parts[2048]; /* int top의 초기값·계산식을 이어 구성함 */
        int count = 0;
        for (int y = top; y < bottom; y++)
            for (int x = 0; x < src.width; x++) { /* int x = 0부터 x < src.width 동안 반복함 */
                int p = y * src.width + x;
                if (labels[p] || !pixels[p].a)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (count == 2048) {
                    art_errors++;
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                }
                int head = 0, tail = 1, label = row * 2048 + count + 1;
                queue[0] = p; /* queue[0]: p 저장 */
                labels[p] = label;
                struct Part part = {label, 0, x, y, x, y};
                while (head < tail) { /* head < tail인 동안 반복함 */
                    int q = queue[head++], xx = q % src.width, yy = q / src.width;
                    part.area++;
                    if (xx < part.x0) /* xx < part.x0 조건에 따라 분기함 */
                        part.x0 = xx;
                    if (xx > part.x1)
                        part.x1 = xx; /* part의 x1: 비교가로좌표(xx) 저장 */
                    if (yy < part.y0)
                        part.y0 = yy;
                    if (yy > part.y1) /* yy > part.y1 조건에 따라 분기함 */
                        part.y1 = yy;
                    for (int dy = -1; dy <= 1; dy++)
                        for (int dx = -1; dx <= 1; dx++) { /* int dx = -1부터 dx <= 1 동안 반복함 */
                            int nx = xx + dx, ny = yy + dy;
                            if (nx < 0 || nx >= src.width || ny < top || ny >= bottom)
                                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                            int n = ny * src.width + nx;
                            if (!labels[n] && pixels[n].a) {
                                labels[n] = label; /* labels[n]: 표시문구(label) 저장 */
                                queue[tail++] = n; /* queue[tail++]: n 저장 */
                            }
                        }
                } /* 현재 조건·반복 블록의 처리를 마침 */
                parts[count++] = part;
            }
        if (count < 5) { /* count < 5 조건에 따라 분기함 */
            art_errors++;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        int selected[5];
        for (int c = 0; c < 5; c++) { /* int c = 0부터 c < 5 동안 반복함 */
            int best = -1;
            for (int n = 0; n < count; n++) {
                int used = 0; /* 사용량(used): 초기값으로 0 이용 */
                for (int k = 0; k < c; k++)
                    used |= selected[k] == n;
                if (!used && (best < 0 || parts[n].area > parts[best].area)) /* !used && (best < 0 || parts[n].area > parts[best].area) 조건에 따라 분기함 */
                    best = n;
            }
            selected[c] = best; /* selected[c]: 최선값(best) 저장 */
        }
        for (int a = 0; a < 5; a++)
            for (int b = a + 1; b < 5; b++) /* int b = a + 1부터 b < 5 동안 반복함 */
                if (parts[selected[a]].x0 > parts[selected[b]].x0) {
                    int t = selected[a];
                    selected[a] = selected[b]; /* selected[a]: selected[b] 저장 */
                    selected[b] = t;
                }
        for (int c = 0; c < 5; c++) { /* int c = 0부터 c < 5 동안 반복함 */
            struct Part body = parts[selected[c]];
            Image frame = GenImageColor(src.width, bottom - top, BLANK);
            Color *p = frame.data; /* 색상(p): 초기값으로 frame의 데이터(data) 이용 */
            for (int n = 0; n < count; n++) {
                struct Part f = parts[n];
                int nearest = 0, best = INT32_MAX; /* 최근접대상(nearest): 초기값으로 0, best = INT32_MAX 이용 */
                for (int k = 0; k < 5; k++) {
                    struct Part v = parts[selected[k]];
                    int dx = (f.x0 + f.x1 - v.x0 - v.x1) / 2; /* 가로차이(dx): 초기값으로 (f.x0 + f.x1 - v.x0 - v.x1) / 2 이용 */
                    int d = dx * dx;
                    if (d < best) {
                        best = d; /* 최선값(best): d 저장 */
                        nearest = k; /* 최근접대상(nearest): k 저장 */
                    }
                }
                if (nearest != c || (n != selected[c] && (f.x1 < body.x0 - 24 || f.x0 > body.x1 + 24))) /* nearest != c || (n != selected[c] && (f.x1 < body.x0 - 24 || f.x0 > body.x1 + 24)) 조건에 따라 분기함 */
                    continue;
                for (int y = f.y0; y <= f.y1; y++)
                    for (int x = f.x0; x <= f.x1; x++) /* int x = f.x0부터 x <= f.x1 동안 반복함 */
                        if (labels[y * src.width + x] == f.label)
                            p[(y - top) * src.width + x] = pixels[y * src.width + x]; /* p[(y - top) * src.width + x]: pixels[y * src.width + x] 저장 */
            }
            ImageAlphaCrop(&frame, .1f);
            float scale = 124.0f / (frame.width > frame.height ? frame.width : frame.height); /* 배율(scale): 초기값으로 124.0f / (frame.width > frame.height ? frame.width : frame.height) 이용 */
            art_paste(&atlas, frame, c, row, 128, scale); /* art_paste 함수를 호출함 */
        }
    }
    art_save_png(out, "trees.png", atlas); /* 이미지를 PNG로 저장함 */
    free(labels);
    free(queue);
    UnloadImage(src); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(atlas);
}
static void scenery(const char *in, const char *out) { /* scenery 함수의 처리 범위를 정의함 */
    Image raw = art_read_png(in, "gates.png"), atlas = GenImageColor(512, 512, BLANK);
    if (raw.data)
        for (int r = 0; r < 4; r++) /* int r = 0부터 r < 4 동안 반복함 */
            for (int c = 0; c < 4; c++) {
                Image f = art_cut(raw, c, r, 4, 4);
                float scale = 124.0f / (f.width > f.height ? f.width : f.height); /* 배율(scale): 초기값으로 124.0f / (f.width > f.height ? f.width : f.height) 이용 */
                art_paste(&atlas, f, c, r, 128, scale);
            }
    art_save_png(out, "gates.png", atlas); /* 이미지를 PNG로 저장함 */
    UnloadImage(atlas);
    UnloadImage(raw);
    raw = art_read_png(in, "farms.png"); /* 이미지(raw): RGBA로 읽은 PNG 이미지 저장 */
    atlas = GenImageColor(1024, 1280, BLANK);
    if (raw.data)
        for (int r = 0; r < 5; r++) /* int r = 0부터 r < 5 동안 반복함 */
            for (int c = 0; c < 4; c++) {
                Image f = art_cut(raw, c, r, 4, 5);
                ImageResizeNN(&f, 256, 256); /* 최근접 표본으로 이미지 크기를 맞춤 */
                ImageDraw(&atlas, f, (Rectangle){0, 0, 256, 256},
                          (Rectangle){c * 256.0f, r * 256.0f, 256, 256}, WHITE);
                UnloadImage(f); /* CPU 이미지 메모리를 해제함 */
            }
    art_save_png(out, "farms_planting.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(raw);
    raw = art_read_png(in, "greenhouse_turns.png");
    atlas = GenImageColor(1024, 1024, BLANK); /* 아틀라스(atlas): 지정 크기·바탕색의 이미지 저장 */
    if (raw.data)
        for (int r = 0; r < 4; r++)
            for (int c = 0; c < 4; c++) { /* int c = 0부터 c < 4 동안 반복함 */
                Image f = art_cut(raw, c, r, 4, 4);
                float scale = 252.0f / (f.width > f.height ? f.width : f.height);
                art_paste(&atlas, f, c, r, 256, scale); /* art_paste 함수를 호출함 */
            }
    art_save_png(out, "greenhouse_turns.png", atlas);
    UnloadImage(atlas); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(raw);
}
static void roads(const char *in, const char *out) { /* 도로 관련 처리를 수행함 */
    Image raw = art_read_png(in, "road_surfaces.png"), atlas = GenImageColor(1024, 3072, BLANK);
    if (raw.data)
        for (int type = 0; type < 3; type++) { /* int type = 0부터 type < 3 동안 반복함 */
            Image tile = ImageFromImage(
                raw, (Rectangle){type * (raw.width / 3.0f), 0, raw.width / 3.0f, (float)raw.height});
            ImageResizeNN(&tile, 64, 64); /* 최근접 표본으로 이미지 크기를 맞춤 */
            Color *p = tile.data;
            for (int mask = 0; mask < 256; mask++)
                for (int y = 0; y < 64; y++) /* int y = 0부터 y < 64 동안 반복함 */
                    for (int x = 0; x < 64; x++) {
                        int on = (x >= 8 && x < 56 && y >= 8 && y < 56) ||
                                 ((mask & 1) && y < 32 && x >= 8 && x < 56) || /* for의 조건식에 ((mask & 1) && y < 32 && x >= 8 && x < 56) || 항목을 결합함 */
                                 ((mask & 2) && x >= 32 && y >= 8 && y < 56) ||
                                 ((mask & 4) && y >= 32 && x >= 8 && x < 56) ||
                                 ((mask & 8) && x < 32 && y >= 8 && y < 56); /* for의 조건식에 ((mask & 8) && x < 32 && y >= 8 && y < 56) 항목을 결합함 */
                        if (x >= 56 && y < 8)
                            on = (mask & 19) == 19;
                        if (x >= 56 && y >= 56) /* x >= 56 && y >= 56 조건에 따라 분기함 */
                            on = (mask & 38) == 38;
                        if (x < 8 && y >= 56)
                            on = (mask & 76) == 76; /* on: (mask & 76) == 76 저장 */
                        if (x < 8 && y < 8)
                            on = (mask & 137) == 137;
                        if (type == 2) /* type == 2 조건에 따라 분기함 */
                            on = 1;
                        Color color = p[y * 64 + x];
                        color.a = on ? 255 : 0; /* color의 a: on ? 255 : 0 저장 */
                        ((Color *)
                             atlas.data)[(type * 1024 + (mask / 16) * 64 + y) * 1024 + (mask % 16) * 64 + x] =
                            color; /* atlas.data)[(type * 1024 + (mask / 16) * 64 + y) * 1024 + (mask …의 초기값·계산식을 이어 구성함 */
                    }
            UnloadImage(tile); /* CPU 이미지 메모리를 해제함 */
        }
    art_save_png(out, "road_connections.png", atlas);
    UnloadImage(raw); /* CPU 이미지 메모리를 해제함 */
    UnloadImage(atlas);
}
static void check_assets(const char *dir) { /* 에셋목록 처리를 검사함 */
    const char *names[] = {"villagers_identity.png",
                           "animal_walk_identity.png",
                           "animal_attack_identity.png", /* 이름목록(names)의 순서에 맞춰 "animal_attack_identity.png" 초기 데이터를 배치함 */
                           "animal_babies.png",
                           "animals_identity.png",
                           "raider_walk.png", /* 이름목록(names)의 순서에 맞춰 "raider_walk.png" 초기 데이터를 배치함 */
                           "raider_attack.png",
                           "trees.png",
                           "gates.png", /* 이름목록(names)의 순서에 맞춰 "gates.png" 초기 데이터를 배치함 */
                           "farms_planting.png",
                           "road_connections.png",
                           "greenhouse_turns.png"}; /* 이름목록(names)의 순서에 맞춰 "greenhouse_turns.png"} 초기 데이터를 배치함 */
    const int widths[] = {1152, 384, 384, 384, 384, 1536, 1536, 640, 512, 1024, 1024, 1024},
              heights[] = {1152, 2880, 2880, 384, 768, 2016, 2016, 512, 512, 1280, 3072, 1024};
    for (int i = 0; i < 12; i++) { /* int i = 0부터 i < 12 동안 반복함 */
        Image im = art_read_png(dir, names[i]);
        if (im.data) {
            if (im.width != widths[i] || im.height != heights[i]) /* im.width != widths[i] || im.height != heights[i] 조건에 따라 분기함 */
                art_errors++;
            if (i == 5 || i == 6)
                for (int r = 0; r < 21; r++) /* int r = 0부터 r < 21 동안 반복함 */
                    for (int c = 0; c < 16; c++) {
                        int pixels = 0;
                        for (int y = r * 96; y < (r + 1) * 96; y++) /* int y = r * 96부터 y < (r + 1) * 96 동안 반복함 */
                            for (int x = c * 96; x < (c + 1) * 96; x++)
                                pixels += ((Color *)im.data)[y * im.width + x].a > 0;
                        if (pixels < 50) /* pixels < 50 조건에 따라 분기함 */
                            art_errors++;
                    }
            if (i == 10) { /* i == 10 조건에 따라 분기함 */
                Color *p = im.data;
                if (p[0].a || !p[(15 * 64) * 1024 + 15 * 64].a)
                    art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
                /* 완전 연결 255 마스크는 네 모서리까지 불투명합니다. */
                for (int y = 0; y < 64; y++)
                    for (int x = 0; x < 64; x++)
                        if (!p[(15 * 64 + y) * 1024 + 15 * 64 + x].a) /* !p[(15 * 64 + y) * 1024 + 15 * 64 + x].a 조건에 따라 분기함 */
                            art_errors++; /* 아트도구 오류수(art_errors)를 1 증가시킴 */
            }
        }
        UnloadImage(im); /* CPU 이미지 메모리를 해제함 */
    }
}
int art_stage_scenery(int argc, char **argv) { /* art_stage_scenery 함수의 처리 범위를 정의함 */

    SetTraceLogLevel(LOG_WARNING);
    if (argc != 3) {
        fprintf(stderr, "usage: scenery-stage <sources> <staging-output>\n"); /* 지정 스트림에 서식 문자열을 기록함 */
        return 2;
    }
    if (strcmp(argv[1], "--check") == 0) /* strcmp(argv[1], "--check") == 0 조건에 따라 분기함 */
        check_assets(argv[2]);
    else {
        characters(argv[1], argv[2]); /* characters 함수를 호출함 */
        animals(argv[1], argv[2]);
        raiders(argv[1], argv[2]);
        trees(argv[2]); /* 나무목록 처리에 trees 함수를 이용함 */
        scenery(argv[1], argv[2]);
        roads(argv[1], argv[2]); /* 도로 처리에 roads 함수를 이용함 */
    }

    printf("Art art_errors=%d\n", art_errors);
    return art_errors ? 1 : 0; /* art_errors ? 1 : 0 반환 */
}
