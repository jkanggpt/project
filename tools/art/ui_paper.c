/* ui_paper.c — 정수 잡음과 작은 색 묶음으로 반복 가능한 종이결을 만듭니다. */
#include "ui_paper.h"
#include "raylib.h"
#include "pipeline.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t grain(uint32_t x) {
    x ^= x >> 16;
    x *= UINT32_C(2146121005);
    x ^= x >> 15;
    x *= UINT32_C(2221713035);
    return x ^ (x >> 16);
}

int art_ui_paper(const char *recipe, const char *output) {
    unsigned int seed;
    Color colors[7];
    int length = 0, consumed = 0;
    unsigned char *source = game_read_bytes(recipe, &length);
    if (!source)
        return 1;
    char *text = malloc((size_t)length + 1);
    if (!text) {
        free(source);
        return 1;
    }
    memcpy(text, source, (size_t)length);
    text[length] = 0;
    free(source);
    if (sscanf(text, "seed %u palette %n", &seed, &consumed) != 1 || consumed == 0) {
        free(text);
        return 1;
    }
    int offset = consumed;
    for (int i = 0; i < 7; i++) {
        unsigned int r, g, b;
        consumed = 0;
        if (sscanf(text + offset, "%u %u %u %n", &r, &g, &b, &consumed) != 3 || r > 255 || g > 255 ||
            b > 255 || consumed == 0) {
            free(text);
            return 1;
        }
        offset += consumed;
        colors[i] = (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
    }
    free(text);
    Image image = GenImageColor(64, 64, colors[2]);
    if (!image.data)
        return 1;
    Color *pixels = image.data;
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            uint32_t block = grain(seed + (unsigned int)(x / 5) * 71u + (unsigned int)(y / 4) * 977u);
            uint32_t fine = grain(seed + (unsigned int)x * 491u + (unsigned int)y * 1871u);
            int shade = 1 + (int)(block % 3);
            if (fine % 23 == 0)
                shade++;
            if (fine % 67 == 0)
                shade += 2;
            if (fine % 19 == 0)
                shade--;
            pixels[y * 64 + x] = colors[shade < 0 ? 0 : shade > 6 ? 6 : shade];
        }
    length = 0;
    unsigned char *bytes = ExportImageToMemory(image, ".png", &length);
    int okay = bytes && length > 0 && game_write_bytes(output, bytes, (size_t)length);
    MemFree(bytes);
    UnloadImage(image);
    return okay ? 0 : 1;
}
