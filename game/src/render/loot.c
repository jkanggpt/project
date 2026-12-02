/* 실제 확정 보상 아이콘. 화면 밀도 제한이 게임 자원이나 저장 상태에 영향을 주지 않습니다. */
#include "app.h"
#include "gpu_bridge.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <string.h>
void game_loot_event(GameApp *a, int sequence) { /* 전리품 사건 관련 처리를 수행함 */
    if (sequence <= a->loot.last_sequence) /* sequence <= a->loot.last_sequence 조건에 따라 분기함 */
        return;
    a->loot.last_sequence = sequence;
    CoreLootGrantedView loot; /* 전리품(loot) 저장 공간을 선언함 */
    if (core_get_loot_granted(a->session.world, sequence, &loot, sizeof(loot)) != CORE_OK)
        return;
    Vector2 position = GetWorldToScreen2D((Vector2){loot.x_milli * .016f, loot.y_milli * .016f}, /* 2차원 벡터(position): 초기값으로 GetWorldToScreen2D((Vector2){loot.x_milli * .016f, loot.y_milli * .016f} 이용 */
                                         game_gpu_screen_camera(a));
    if (position.x < -100 || position.y < -100 || position.x > GetScreenWidth() + 100 ||
        position.y > GetScreenHeight() + 100) /* if의 조건식에 position.y > GetScreenHeight() + 100) 항목을 결합함 */
        return;
    GameLootFx *slot = NULL;
    for (int i = 0; i < 40; i++) { /* int i = 0부터 i < 40 동안 반복함 */
        GameLootFx *f = &a->loot.bundles[i];
        if (f->active && f->age <= .12f) {
            Vector2 old = GetWorldToScreen2D((Vector2){f->loot.x_milli * .016f, f->loot.y_milli * .016f}, /* 2차원 벡터(old): 초기값으로 GetWorldToScreen2D((Vector2){f->loot.x_milli * .016f, f->loot.y_milli * .… 이용 */
                                              game_gpu_screen_camera(a));
            if (fabsf(position.x - old.x) < 12 && fabsf(position.y - old.y) < 12) {
                for (int r = 0; r < CORE_RES_COUNT; r++) { /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
                    f->loot.amounts[r] += loot.amounts[r];
                    f->loot.stored[r] += loot.stored[r]; /* f->loot.stored[r]: loot.stored[r] 더함 */
                }
                f->loot.heart |= loot.heart;
                return; /* 현재 함수 처리를 끝냄 */
            }
        }
        if (!f->active) /* f의 활성여부(active) 값이 비어 있는지 확인함 */
            slot = f;
    }
    if (!slot) { /* 슬롯(slot) 중 0 또는 널인 값이 있는지 확인함 */
        slot = &a->loot.bundles[0];
        for (int i = 1; i < 40; i++)
            if (a->loot.bundles[i].age > slot->age) /* a->loot.bundles[i].age > slot->age 조건에 따라 분기함 */
                slot = &a->loot.bundles[i];
    }
    *slot = (GameLootFx){1, 0, loot}; /* 슬롯(slot): (GameLootFx){1, 0, loot} 저장 */
}
void game_loot_update(GameApp *a, float delta) { /* 전리품 처리를 갱신함 */
    if (!a->in_game || a->speed <= 0 || a->panel != PANEL_NONE || a->raid_alert_id) /* !a->in_game || a->speed <= 0 || a->panel != PANEL_NONE || a->raid_alert_id 조건에 따라 분기함 */
        return;
    for (int i = 0; i < 40; i++) {
        GameLootFx *f = &a->loot.bundles[i]; /* f: 초기값으로 &a->loot.bundles[i] 이용 */
        if (f->active && (f->age += delta) >= 1.8f)
            f->active = 0; /* f의 활성여부(active): 0 저장 */
    }
}
void game_loot_render(GameApp *a) { /* 전리품 처리를 그림 */
    float old_font = a->ui.font_size;
    a->ui.font_size = 15;
    for (int i = 0; i < 40; i++) { /* int i = 0부터 i < 40 동안 반복함 */
        const GameLootFx *f = &a->loot.bundles[i];
        if (!f->active)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        float alpha = f->age < .15f ? f->age / .15f : f->age < 1.1f ? 1 : (1.8f - f->age) / .7f;
        float rise = f->age < .15f ? 0 : f->age < 1.1f ? (f->age - .15f) / .95f * 8
                                                      : 8 + (f->age - 1.1f) / .7f * 8; /* float rise의 초기값·계산식을 이어 구성함 */
        Vector2 p = GetWorldToScreen2D((Vector2){f->loot.x_milli * .016f, f->loot.y_milli * .016f},
                                      game_gpu_screen_camera(a));
        int count = f->loot.heart; /* 개수(count): 초기값으로 f->loot.heart 이용 */
        for (int r = 0; r < CORE_RES_COUNT; r++) count += f->loot.amounts[r] > 0;
        int columns = count < 4 ? count : 4, slot = 0;
        if (!columns) continue; /* !columns이면 이번 항목을 건너뜀 */
        float x = p.x - columns * 34.0f, y = p.y - 30 - rise;
        for (int order = 0; order < CORE_RES_COUNT; order++) {
            int r = core_expansion_display_resource(order), amount = f->loot.amounts[r]; /* r: 초기값으로 core_expansion_display_resource(order), amount = f->loot.amounts[r] 이용 */
            if (!amount) continue;
            Texture2D icon = a->assets.resources[r];
            float xx = x + slot % 4 * 68, yy = y - slot / 4 * 23; /* 비교가로좌표(xx): 초기값으로 x + slot % 4 * 68, yy = y - slot / 4 * 23 이용 */
            DrawTexturePro(icon, (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                           (Rectangle){xx, yy, 21, 21}, (Vector2){0, 0}, 0, Fade(WHITE, alpha));
            ui_small(&a->ui, xx + 23, yy + 2, Fade(UI_GOOD, alpha), "+%d", amount); /* 작은 글씨로 안내 문구를 표시함 */
            slot++;
        }
        if (f->loot.heart) { /* f->loot.heart 조건에 따라 분기함 */
            float xx = x + slot % 4 * 68, yy = y - slot / 4 * 23;
            if (a->assets.boss_tokens.id)
                DrawTexturePro(a->assets.boss_tokens, (Rectangle){0, 0, 64, 64}, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                               (Rectangle){xx, yy, 21, 21}, (Vector2){0, 0}, 0, Fade(WHITE, alpha));
            ui_small(&a->ui, xx + 23, yy + 2, Fade(UI_GOLD, alpha), "+1"); /* 작은 글씨로 안내 문구를 표시함 */
        }
        int stored = 0;
        for (int r = 0; r < CORE_RES_COUNT; r++) stored |= f->loot.stored[r] > 0; /* int r = 0부터 r < CORE_RES_COUNT 동안 반복함 */
        if (stored) ui_small(&a->ui, x, y + 23, Fade(UI_GOLD, alpha), u8"보관함에 보관됨");
    }
    a->ui.font_size = old_font; /* a->ui.font_size: 이전값 글꼴(old_font) 저장 */
}
