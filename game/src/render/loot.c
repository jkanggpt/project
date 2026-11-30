/* 실제 확정 보상 아이콘. 화면 밀도 제한이 게임 자원이나 저장 상태에 영향을 주지 않습니다. */
#include "app.h"
#include "gpu_bridge.h"
#include <math.h>
#include <string.h>
void game_loot_event(GameApp *a, int sequence) {
    if (sequence <= a->loot.last_sequence)
        return;
    a->loot.last_sequence = sequence;
    CoreLootGrantedView loot;
    if (core_get_loot_granted(a->session.world, sequence, &loot, sizeof(loot)) != CORE_OK)
        return;
    Vector2 position = GetWorldToScreen2D((Vector2){loot.x_milli * .016f, loot.y_milli * .016f},
                                         game_gpu_screen_camera(a));
    if (position.x < -100 || position.y < -100 || position.x > GetScreenWidth() + 100 ||
        position.y > GetScreenHeight() + 100)
        return;
    GameLootFx *slot = NULL;
    for (int i = 0; i < 40; i++) {
        GameLootFx *f = &a->loot.bundles[i];
        if (f->active && f->age <= .12f) {
            Vector2 old = GetWorldToScreen2D((Vector2){f->loot.x_milli * .016f, f->loot.y_milli * .016f},
                                              game_gpu_screen_camera(a));
            if (fabsf(position.x - old.x) < 12 && fabsf(position.y - old.y) < 12) {
                for (int r = 0; r < CORE_RES_COUNT; r++) {
                    f->loot.amounts[r] += loot.amounts[r];
                    f->loot.stored[r] += loot.stored[r];
                }
                f->loot.heart |= loot.heart;
                return;
            }
        }
        if (!f->active)
            slot = f;
    }
    if (!slot) {
        slot = &a->loot.bundles[0];
        for (int i = 1; i < 40; i++)
            if (a->loot.bundles[i].age > slot->age)
                slot = &a->loot.bundles[i];
    }
    *slot = (GameLootFx){1, 0, loot};
}
void game_loot_update(GameApp *a, float delta) {
    if (!a->in_game || a->speed <= 0 || a->panel != PANEL_NONE || a->raid_alert_id)
        return;
    for (int i = 0; i < 40; i++) {
        GameLootFx *f = &a->loot.bundles[i];
        if (f->active && (f->age += delta) >= 1.8f)
            f->active = 0;
    }
}
void game_loot_render(GameApp *a) {
    float old_font = a->ui.font_size;
    a->ui.font_size = 15;
    for (int i = 0; i < 40; i++) {
        const GameLootFx *f = &a->loot.bundles[i];
        if (!f->active)
            continue;
        float alpha = f->age < .15f ? f->age / .15f : f->age < 1.1f ? 1 : (1.8f - f->age) / .7f;
        float rise = f->age < .15f ? 0 : f->age < 1.1f ? (f->age - .15f) / .95f * 8
                                                      : 8 + (f->age - 1.1f) / .7f * 8;
        Vector2 p = GetWorldToScreen2D((Vector2){f->loot.x_milli * .016f, f->loot.y_milli * .016f},
                                      game_gpu_screen_camera(a));
        int count = f->loot.heart;
        for (int r = 0; r < CORE_RES_COUNT; r++) count += f->loot.amounts[r] > 0;
        int columns = count < 4 ? count : 4, slot = 0;
        if (!columns) continue;
        float x = p.x - columns * 34.0f, y = p.y - 30 - rise;
        for (int order = 0; order < CORE_RES_COUNT; order++) {
            int r = core_expansion_display_resource(order), amount = f->loot.amounts[r];
            if (!amount) continue;
            Texture2D icon = a->assets.resources[r];
            float xx = x + slot % 4 * 68, yy = y - slot / 4 * 23;
            DrawTexturePro(icon, (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                           (Rectangle){xx, yy, 21, 21}, (Vector2){0, 0}, 0, Fade(WHITE, alpha));
            ui_small(&a->ui, xx + 23, yy + 2, Fade(UI_GOOD, alpha), "+%d", amount);
            slot++;
        }
        if (f->loot.heart) {
            float xx = x + slot % 4 * 68, yy = y - slot / 4 * 23;
            if (a->assets.boss_tokens.id)
                DrawTexturePro(a->assets.boss_tokens, (Rectangle){0, 0, 64, 64},
                               (Rectangle){xx, yy, 21, 21}, (Vector2){0, 0}, 0, Fade(WHITE, alpha));
            ui_small(&a->ui, xx + 23, yy + 2, Fade(UI_GOLD, alpha), "+1");
        }
        int stored = 0;
        for (int r = 0; r < CORE_RES_COUNT; r++) stored |= f->loot.stored[r] > 0;
        if (stored) ui_small(&a->ui, x, y + 23, Fade(UI_GOLD, alpha), u8"보관함에 보관됨");
    }
    a->ui.font_size = old_font;
}
