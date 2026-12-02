/* assets.h — 새 픽셀아트 PNG·한국어 TTF·OGG 리소스 관리자 */
#ifndef CASTLE_GAME_ASSETS_H
#define CASTLE_GAME_ASSETS_H
#include "raylib.h" /* raylib.h의 선언을 이용함 */
#include "storage.h"
#include <castle_core.h>
enum GameSound { /* GameSound 열거형의 멤버 구성을 정의함 */
    SND_CLICK,
    SND_PLACE,
    SND_DENIED, /* SND_DENIED 열거 항목을 정의함 */
    SND_ALARM,
    SND_ARROW,
    SND_HIT, /* SND_HIT 열거 항목을 정의함 */
    SND_DONE,
    SND_FANFARE,
    SND_RAIN, /* SND_RAIN 열거 항목을 정의함 */
    SND_THUNDER,
    SND_COUNT /* SND_COUNT 열거 항목을 정의함 */
};
typedef struct GameAlphaMask {
    unsigned int texture_id; /* 텍스처 식별자(texture_id) 저장 공간을 선언함 */
    int width, height;
    unsigned char *bits; /* 비트목록(bits) 저장 공간을 선언함 */
} GameAlphaMask;
typedef struct GameMaterialBinding {
    unsigned int texture_id; /* 텍스처 식별자(texture_id) 저장 공간을 선언함 */
    const char *albedo, *normal, *surface, *mode;
    int divisor; /* divisor 저장 공간을 선언함 */
} GameMaterialBinding;
typedef struct GameAssets {
    Font font; /* 글꼴(font) 저장 공간을 선언함 */
    GameAlphaMask alpha[512];
    int alpha_count;
    GameMaterialBinding materials[512]; /* materials[512] 저장 공간을 선언함 */
    int material_count;
    /* GL 텍스처 번호 → 재료 번호+1. 원화마다 재료 목록을 선형 탐색하지 않습니다. */
    unsigned short material_by_texture[4096];
    Texture2D carried_lights, stationary_fires;
    Texture2D work_effects; /* 텍스처(work_effects) 저장 공간을 선언함 */
    Texture2D curved_shores[2], land_shore, biome_detail;
    Texture2D dragon[3][8], wyvern, boss_fx, boss_tokens;
    Texture2D rat_idle, rat_walk, rat_variant_idle, rat_variant_walk, rat_remove, dragon_shadow, dragon_ground_fx[3], pest_icons[5]; /* 텍스처(rat_idle)·rat 걷기(rat_walk)·rat_variant_idle·rat variant 걷기(rat_variant_walk)·rat 제거(rat_remove)·드래곤 그림자(d… 저장 공간을 선언함 */
    int dragon_skin;
    char directory[GAME_PATH_BYTES];
    Texture2D terrain, roads, snow, props, villagers, enemies, arrow, construction; /* 텍스처(terrain)·도로목록(roads)·눈(snow)·props·주민목록(villagers)·적목록(enemies)·arrow·건설(construction) 저장 공간을 선언함 */
    Texture2D buildings[CORE_BLD_COUNT], resources[CORE_RES_COUNT];
    Texture2D turns[CORE_BLD_COUNT][4], status_icons, animals, biomes, animal_walk, wall_links;
    Texture2D gates, farms, greenhouse_turns, raider_attack, animal_babies; /* 텍스처(gates)·farms·greenhouse_turns·raider 공격력(raider_attack)·동물 babies(animal_babies) 저장 공간을 선언함 */
    Texture2D life_icons, rocks, uniforms[5];
    Texture2D windmill_blades[4], windmill_previews[4], irrigated_wheel[4], irrigated_previews;
    Texture2D lighthouse_lamp[4], lighthouse_glow[4], boats[2][4], nets[2][4], boat_wake[4]; /* lighthouse_lamp[4]·lighthouse_glow[4]·boats[2][4]·nets[2][4]·boat_wake[4] 저장 공간을 선언함 */
    Texture2D harvest_phases, territory_icon, clinic_icon, fishing_icons;
    Texture2D livestock_portraits, dragon_medals, dragon_raid_icon; /* 텍스처(livestock_portraits)·드래곤 medals(dragon_medals)·드래곤 습격 icon(dragon_raid_icon) 저장 공간을 선언함 */
    Texture2D portraits, combat_fx, factions, merchant, fishing_boats, bridge_parts, ore_soil,
        observatory_motion, soil_markers, merchant_portrait;
    Rectangle settlement_sources[CORE_BLD_COUNT-CORE_BLD_GREAT_MANOR][4]; /* Rectangle settlement_sources[CORE_BLD_COUNT-CORE_BLD_GREAT_MANOR][4] 식의 인자·연산을 이어 구성함 */
    Rectangle observatory_sources[64];
    Rectangle farm_sources[84];
    Rectangle greenhouse_sources[16]; /* greenhouse_sources[16] 저장 공간을 선언함 */
    Rectangle windmill_preview_sources[4], irrigated_preview_sources[16];
    Rectangle boat_sources[2][4][4], net_sources[2][4][8];
    Texture2D trees, manors[6], biome_edges, road_tiles, animal_swim, animal_attack; /* 텍스처(trees)·manors[6]·바이옴 edges(biome_edges)·도로 타일목록(road_tiles)·동물 수영(animal_swim)·동물 공격력(animal_attack) 저장 공간을 선언함 */
    Texture2D animal_variant_walk, animal_variant_attack, animal_variant_swim;
    Sound sounds[SND_COUNT];
    double last_sound[SND_COUNT]; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    int audio_ready, missing;
} GameAssets;
int game_texture_hit(const GameAssets *assets, Texture2D texture, Rectangle source, float u, float v); /* game_texture_hit 함수의 인자·반환형을 선언함 */
const GameMaterialBinding *game_assets_material(const GameAssets *assets, Texture2D texture); /* game_assets_material 함수의 인자·반환형을 선언함 */
int game_assets_load(GameAssets *a, const char *directory, int audio); /* game_assets_load: 실행 에셋과 텍스처를 불러옴 */
int game_assets_dragon(GameAssets *a, int skin); /* game_assets_dragon 함수의 인자·반환형을 선언함 */
void game_assets_free(GameAssets *a); /* game_assets_free: 불러온 텍스처와 음원을 해제함 */
void game_sound(GameAssets *a, int sound, float volume); /* game_sound 함수의 인자·반환형을 선언함 */
int game_screenshot(const char *path); /* game_screenshot 함수의 인자·반환형을 선언함 */
#endif
