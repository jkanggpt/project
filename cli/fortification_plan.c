/* fortification_plan.c — 누적합으로 물을 피해 성채를 감싸는 폐곡선을 고릅니다. */
#include "fortification_plan.h"
#include "castle_core.h"
#include <limits.h> /* limits.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>
static int sum(const int *p, int stride, int x, int y, int xx, int yy) { /* 합계 관련 처리를 수행함 */
    return p[(yy + 1) * stride + xx + 1] - p[y * stride + xx + 1] - p[(yy + 1) * stride + x] +
           p[y * stride + x]; /* sum 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
static int select_rect(const int *prefix, int width, int height, int cx, int cy, int minimum, int radius, /* 사각형 처리를 선택함 */
                       const int *inner, int out[4]) { /* select_rect 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int l, r, t, b, best = INT_MAX, found = 0, stride = width + 1;
    /* 첫 경계는 성채·문·주거 공간을 품고 시작 우물(cx+4,cy+2)을 피합니다. */
    int ml = inner ? cx - inner[0] + 5 : 6, mr = inner ? inner[2] - cx + 5 : 6;
    int mt = inner ? cy - inner[1] + 5 : 6, mb = inner ? inner[3] - cy + 5 : 6;
    for (l = ml; l <= radius; l++) /* l = ml부터 l <= radius 동안 반복함 */
        for (r = mr; r <= radius; r++)
            for (t = mt; t <= radius; t++)
                for (b = mb; b <= radius; b++) { /* b = mb부터 b <= radius 동안 반복함 */
                    int x = cx - l, y = cy - t, xx = cx + r, yy = cy + b, score;
                    if ((!inner && r == 4) || x < 2 || y < 2 || xx >= width - 2 || yy >= height - 2 ||
                        (l + r - 1) * (t + b - 1) < minimum) /* if의 조건식에 (l + r - 1) * (t + b - 1) < minimum) 항목을 결합함 */
                        continue;
                    score = (l + r + t + b) * 100 + abs(l - r) * 3 + abs(t - b) * 3 + abs(l + r - t - b);
                    if (score >= best) /* score >= best 조건에 따라 분기함 */
                        continue;
                    if (sum(prefix, stride, x, y, xx, y) || sum(prefix, stride, x, yy, xx, yy) ||
                        sum(prefix, stride, x, y, x, yy) || sum(prefix, stride, xx, y, xx, yy)) /* 합계 처리에 sum 함수를 이용함 */
                        continue;
                    out[0] = x;
                    out[1] = y; /* out[1]: 세로좌표(y) 저장 */
                    out[2] = xx;
                    out[3] = yy;
                    best = score; /* 최선값(best): 점수(score) 저장 */
                    found = 1;
                }
    return found; /* 발견여부(found) 반환 */
}
int bot_fortification_plan(const uint8_t *terrain, int width, int height, int cx, int cy, /* bot 성벽계획 계획 관련 처리를 수행함 */
                           BotFortificationPlan *out) { /* bot_fortification_plan 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int *p, x, y, stride = width + 1;
    if (!terrain || !out || width < 16 || height < 16)
        return 0; /* 0 반환 */
    memset(out, 0, sizeof(*out));
    p = (int *)calloc((size_t)(width + 1) * (height + 1), sizeof(int));
    if (!p) /* p 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++) /* x = 0부터 x < width 동안 반복함 */
            p[(y + 1) * stride + x + 1] = (terrain[y * width + x] == CORE_TERRAIN_WATER) +
                                          p[y * stride + x + 1] + p[(y + 1) * stride + x] - p[y * stride + x];
    out->valid[0] = select_rect(p, width, height, cx, cy, 25, 11, NULL, out->bounds[0]); /* out->valid[0]: select_rect 반환값 저장 */
    for (int ring = 1; ring < 4 && out->valid[ring - 1]; ring++) {
        int excluded = 0;
        static const int goals[4] = {25, 120, 300, 600}; /* goals[4]: 배열·구조체 초기 항목을 지정함 */
        for (int n = 0; n < ring; n++) {
            const int *b = out->bounds[n];
            excluded += 2 * (b[2] - b[0] + b[3] - b[1]); /* excluded: 2 * (b[2] - b[0] + b[3] - b[1]) 더함 */
        }
        out->valid[ring] = select_rect(p, width, height, cx, cy, goals[ring] + excluded, 25,
                                       out->bounds[ring - 1], out->bounds[ring]); /* out->valid[ring]의 초기값·계산식을 이어 구성함 */
    }
    free(p);
    return out->valid[0]; /* out->valid[0] 반환 */
}
int bot_fortification_boundary(const BotFortificationPlan *p, int x, int y, int ring) { /* bot 성벽계획 boundary 관련 처리를 수행함 */
    const int *b; /* b 저장 공간을 선언함 */
    if (ring < 0 || ring > 3 || !p->valid[ring])
        return 0;
    b = p->bounds[ring]; /* b: p->bounds[ring] 저장 */
    return x >= b[0] && x <= b[2] && y >= b[1] && y <= b[3] &&
           (x == b[0] || x == b[2] || y == b[1] || y == b[3]); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
}
int bot_fortification_reserved(const BotFortificationPlan *p, int x, int y, int width, int height) { /* bot 성벽계획 reserved 관련 처리를 수행함 */
    int r, xx, yy; /* r·비교가로좌표(xx)·비교세로좌표(yy) 저장 공간을 선언함 */
    for (r = 0; r < 4; r++)
        for (yy = y; yy < y + height; yy++)
            for (xx = x; xx < x + width; xx++) /* xx = x부터 xx < x + width 동안 반복함 */
                if (bot_fortification_boundary(p, xx, yy, r))
                    return 1;
    return 0; /* 0 반환 */
}
int bot_fortification_inside(const BotFortificationPlan *p, int x, int y, int width, int height, int ring) { /* bot 성벽계획 inside 관련 처리를 수행함 */
    const int *b; /* b 저장 공간을 선언함 */
    if (ring < 0 || ring > 3 || !p->valid[ring])
        return 0;
    b = p->bounds[ring]; /* b: p->bounds[ring] 저장 */
    return x > b[0] && y > b[1] && x + width - 1 < b[2] && y + height - 1 < b[3];
}
