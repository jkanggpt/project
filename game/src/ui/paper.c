/* paper.c — 크기에 관계없이 결의 픽셀 밀도를 유지하는 공용 양피지 재료 */
#include "ui.h"
#include <math.h>

static Texture2D material;
static int unit = 2, quiet, contrast;

void ui_paper_bind(Texture2D paper, int pixels, int low_grain, int high_contrast) {
    material = paper;
    unit = pixels > 0 ? pixels : 2;
    quiet = low_grain;
    contrast = high_contrast;
}

static void fill(Rectangle r, Color tint) {
    if (r.width <= 0 || r.height <= 0)
        return;
    if (material.id && !quiet)
        DrawTexturePro(material, (Rectangle){0, 0, r.width / unit, r.height / unit}, r, (Vector2){0, 0}, 0,
                       tint);
    else
        DrawRectangleRec(r, (Color){(unsigned char)(234 * tint.r / 255), (unsigned char)(205 * tint.g / 255),
                                    (unsigned char)(150 * tint.b / 255), tint.a});
}

void ui_box(Rectangle r, Color color) {
    float p = (float)unit;
    r.x = floorf(r.x / p) * p;
    r.y = floorf(r.y / p) * p;
    r.width = floorf(r.width / p) * p;
    r.height = floorf(r.height / p) * p;
    if (r.width < p * 4 || r.height < p * 4) {
        DrawRectangleRec(r, color);
        return;
    }
    Color border = contrast ? (Color){38, 25, 15, color.a} : UI_EDGE;
    Color tint = color;
    /* 색 인자는 종이의 바탕 농도를 뜻하며 상태 강조는 테두리에서 따로 그립니다. */
    tint.r = (unsigned char)(218 + color.r * 37 / 255);
    tint.g = (unsigned char)(218 + color.g * 37 / 255);
    tint.b = (unsigned char)(218 + color.b * 37 / 255);
    DrawRectangleRec((Rectangle){r.x + p, r.y + 2 * p, r.width - p, r.height},
                     (Color){65, 38, 22, (unsigned char)(color.a * .65f)});
    DrawRectangleRec((Rectangle){r.x + p, r.y, r.width - 2 * p, r.height}, border);
    DrawRectangleRec((Rectangle){r.x, r.y + p, r.width, r.height - 2 * p}, border);
    fill((Rectangle){r.x + p, r.y + p, r.width - 2 * p, r.height - 2 * p}, tint);
    DrawRectangleRec((Rectangle){r.x + 2 * p, r.y + p, r.width - 4 * p, p}, (Color){255, 237, 190, color.a});
    DrawRectangleRec((Rectangle){r.x + p, r.y + r.height - 2 * p, r.width - 2 * p, p},
                     (Color){172, 125, 76, color.a});
}
