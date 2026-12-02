/* test_native.c — 실제 C 길찾기·이동·전투·설정·저장 교체를 화면 없이 검사합니다. */
#include "expansion.h"
#include "fortification_plan.h"
#include "format.h" /* format.h의 선언을 이용함 */
#include "platform.h"
#include "session.h"
#include "sim.h" /* sim.h의 선언을 이용함 */
#include "sprite_layout.h"
#include "storage.h"
#include "realtime.h" /* realtime.h의 선언을 이용함 */
#include "render/sky.h"
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

static int failed = 0; /* failed: 초기값으로 0 이용 */
#define EXPECT(x)                                                                                            \
    do {                                                                                                     \
        if (!(x)) { /* !(x) 조건에 따라 분기함 */ \
            fprintf(stderr, "native FAIL %s:%d: %s\n", __FILE__, __LINE__, #x);                              \
            failed++;                                                                                        \
        } /* 현재 조건·반복 블록의 처리를 마침 */ \
    } while (0)
static void combat_numbers(void) { /* 교전 numbers 관련 처리를 수행함 */
    CoreNewGameParams params = {0}; /* 새 게임 설정(params): 모든 필드를 0으로 초기화함 */
    params.ruleset = 1;
    params.seed = 42;
    strcpy(params.castle_name, u8"수치 안내 검사"); /* 널 문자를 포함해 문자열을 복사함 */
    World *world = NULL;
    EXPECT(core_create(&params, NULL, &world) == CORE_OK);
    if (world) { /* world 조건에 따라 분기함 */
        char description[512];
        fmt_building_description(world, CORE_BLD_TOWER, description, sizeof(description));
        EXPECT(strstr(description, u8"공격 8/") && strstr(description, u8"시야12")); /* 검사 조건의 성공·실패를 기록함 */
        world->research.done |= (1u << 8) | (1u << 9) | (1u << 10) | (1u << 13);
        expansion_apply_research(world);
        uint64_t before, after; /* 이전(before)·이후(after) 저장 공간을 선언함 */
        core_state_hash(world, &before);
        fmt_building_description(world, CORE_BLD_TOWER, description, sizeof(description));
        EXPECT(strstr(description, u8"공격 9/") && strstr(description, u8"시야14")); /* 검사 조건의 성공·실패를 기록함 */
        fmt_building_description(world, CORE_BLD_HUNTING_LODGE, description, sizeof(description));
        EXPECT(strstr(description, u8"반경15") && strstr(description, u8"시야12"));
        fmt_building_description(world, CORE_BLD_WALL, description, sizeof(description)); /* fmt 건물 설명 처리에 fmt_building_description 함수를 이용함 */
        EXPECT(strstr(description, u8"체력450"));
        fmt_building_description(world, CORE_BLD_GATE, description, sizeof(description));
        EXPECT(strstr(description, u8"체력516")); /* 검사 조건의 성공·실패를 기록함 */
        core_state_hash(world, &after);
        EXPECT(before == after);
        core_destroy(world); /* 월드와 소유 메모리를 해제함 */
    }
    CoreVillagerView person = {0};
    person.work_efficiency = 100; /* person의 근무능률(work_efficiency): 100 저장 */
    GamePersonCombat c = game_person_combat(&person, CORE_BLD_BARRACKS);
    EXPECT(c.damage == 10 && c.range == 1 && c.cooldown == 15);
    c = game_person_combat(&person, CORE_BLD_GARRISON); /* c: game_person_combat 반환값 저장 */
    EXPECT(c.damage == 13);
    person.work_efficiency = 750;
    c = game_person_combat(&person, CORE_BLD_BARRACKS); /* c: game_person_combat 반환값 저장 */
    EXPECT(c.damage == 30 && c.cooldown == 9);
    person.work_efficiency = 25;
    c = game_person_combat(&person, CORE_BLD_HUNTER_CAMP); /* c: game_person_combat 반환값 저장 */
    EXPECT(c.damage == 3 && c.range == 3 && c.cooldown == 30);
    c = game_person_combat(&person, CORE_BLD_HUNTING_LODGE);
    EXPECT(c.damage == 6 && c.range == 4 && c.cooldown == 25); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_person_combat(&person, CORE_BLD_HOUSE).damage == 0);
    GameSession *s = calloc(1, sizeof(*s));
    GameEnemy enemies[2] = {0}; /* enemies[2]: 모든 필드를 0으로 초기화함 */
    s->enemies = enemies;
    s->enemy_count = 2;
    enemies[0].def.damage = 20; /* enemies[0].def.damage: 20 저장 */
    enemies[0].info.faction = 0;
    enemies[1].def.type = 3;
    enemies[1].hp = 100; /* enemies[1].hp: 100 저장 */
    enemies[1].actor.position.x = 5;
    EXPECT(game_enemy_damage(s, &enemies[0], NULL) == 22);
    enemies[1].pending_spawn = 1; /* enemies[1].pending_spawn: 1 저장 */
    EXPECT(game_enemy_damage(s, &enemies[0], NULL) == 20);
    CoreBuildingView wall = {0};
    wall.kind_flags = CORE_EXP_GATE; /* wall의 종류 표식(kind_flags): 코어 exp 성문(CORE_EXP_GATE) 저장 */
    enemies[0].info.ability = 2;
    EXPECT(game_enemy_damage(s, &enemies[0], &wall) == 40);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
}
static void paths(void) { /* paths 함수의 처리 범위를 정의함 */
    uint8_t cost[25]; /* cost[25] 저장 공간을 선언함 */
    GamePathfinder finder = {0};
    GamePath path = {0};
    int i; /* i 저장 공간을 선언함 */
    memset(cost, 10, sizeof(cost));
    for (i = 0; i < 5; i++)
        cost[2 + i * 5] = CORE_COST_WALL; /* cost[2 + i * 5]: 코어 비용 성벽(CORE_COST_WALL) 저장 */
    EXPECT(game_path_find(&finder, cost, 5, 5, 0, 2, 4, 2, 0, &path) == 0);
    EXPECT(game_path_find(&finder, cost, 5, 5, 0, 2, 4, 2, 1, &path) == 1);
    EXPECT(path.count == 5); /* 검사 조건의 성공·실패를 기록함 */
    cost[12] = CORE_COST_GATE;
    EXPECT(game_path_find(&finder, cost, 5, 5, 0, 2, 4, 2, 0, &path) == 1);
    EXPECT(game_path_find(&finder, cost, 5, 5, -1, 0, 1, 1, 0, &path) == 0); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_path_find(&finder, cost, 5, 5, 0, 0, 0, 0, 0, &path) == 1 && path.count == 1);
    memset(cost, 10, sizeof(cost));
    cost[1] = 30; /* cost[1]: 30 저장 */
    cost[6] = 30;
    EXPECT(game_path_find(&finder, cost, 5, 5, 0, 0, 4, 0, 0, &path) == 1);
    EXPECT(path.count == 5); /* 일곱 칸 우회보다 네 번 움직이는 길이 쌉니다. */
    memset(cost, 10, sizeof(cost));
    cost[7] = cost[11] = cost[13] = CORE_COST_WALL;
    EXPECT(game_path_find(&finder, cost, 5, 5, 2, 2, -1, -1, 3, &path) == 1); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(path.count >= 3 && path.cells[path.count - 1] / 5 == 4);
    cost[17] = CORE_COST_WALL;
    EXPECT(game_path_find(&finder, cost, 5, 5, 2, 2, -1, -1, 3, &path) == 0); /* 검사 조건의 성공·실패를 기록함 */
    game_path_free(&path);
    game_pathfinder_free(&finder); /* pathfinder 처리를 해제함 (game_pathfinder_free) */
}
static void settings(void) { /* settings 함수의 처리 범위를 정의함 */
    GameSettings a, b; /* a·b 저장 공간을 선언함 */
    const char *path = "native_settings.cfg";
    game_settings_default(&a);
    a.sfx_volume = 0.25f; /* a의 sfx_volume: 0.25f 저장 */
    a.fullscreen = 1;
    a.ui_scale = 2;
    EXPECT(game_settings_save(&a, path)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_settings_load(&b, path));
    EXPECT(fabsf(b.sfx_volume - 0.25f) < 0.001f && b.fullscreen == 1 && b.ui_scale == 2);
    EXPECT(game_write_bytes(path, "master=nan\nsfx=4\nui_scale=999\n", /* 검사 조건의 성공·실패를 기록함 */
                            strlen("master=nan\nsfx=4\nui_scale=999\n")));
    EXPECT(game_settings_load(&b, path));
    EXPECT(b.master_volume == 0.8f && b.sfx_volume == 0.8f && b.ui_scale == 1); /* 검사 조건의 성공·실패를 기록함 */
    /* 클래식에서는 효과 설정이 저장되어 있어도 적용할 수 없습니다. */
    game_settings_default(&a);
    EXPECT(game_settings_graphics_level(&a) == 0 && !a.gfx_enhanced && !a.gfx_lights && !a.show_fps);
    game_settings_graphics_preset(&b, 2); /* game_settings_graphics_preset 함수를 호출함 */
    EXPECT(game_settings_graphics_level(&b) == 2 && b.gfx_enhanced && b.gfx_shadows == 1 && !b.gfx_grass &&
           b.gfx_water);
    game_settings_graphics_preset(&a, 3); /* game_settings_graphics_preset 함수를 호출함 */
    a.gfx_water = 0;
    a.show_fps = 1;
    EXPECT(game_settings_graphics_level(&a) == -1); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_settings_save(&a, path));
    EXPECT(game_settings_load(&b, path));
    EXPECT(b.gfx_water == 0 && b.gfx_shadows == 2 && b.show_fps == 1 && b.gfx_enhanced && /* 검사 조건의 성공·실패를 기록함 */
           game_settings_graphics_level(&b) == -1);
    a.gfx_enhanced = 0;
    EXPECT(game_settings_save(&a, path) && game_settings_load(&b, path)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(!b.gfx_enhanced && !b.gfx_shadows && !b.gfx_lights && game_settings_graphics_level(&b) == 0 &&
           b.show_fps);
    game_settings_graphics_preset(&a, 0); /* game_settings_graphics_preset 함수를 호출함 */
    EXPECT(game_settings_graphics_level(&a) == 0 && !a.gfx_shadows && !a.gfx_lights && a.low_effects);
    /* 예전 설정도 클래식 기본으로 시작하며 모드를 켠 파일에서만 효과를 복원합니다. */
    EXPECT(game_write_bytes(path, "low_effects=1\n", strlen("low_effects=1\n")));
    EXPECT(game_settings_load(&b, path));
    EXPECT(game_settings_graphics_level(&b) == 0 && b.low_effects == 1); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_write_bytes(path, "gfx_lights=1\ngfx_shadows=2\n", strlen("gfx_lights=1\ngfx_shadows=2\n")));
    EXPECT(game_settings_load(&b, path));
    EXPECT(!b.gfx_enhanced && !b.gfx_lights && !b.gfx_shadows); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_write_bytes(path, "gfx_enhanced=1\ngfx_lights=1\ngfx_shadows=2\n",
                            strlen("gfx_enhanced=1\ngfx_lights=1\ngfx_shadows=2\n")));
    EXPECT(game_settings_load(&b, path)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(b.gfx_enhanced && b.gfx_lights && b.gfx_shadows == 2);
    (void)platform_remove_file(path); /* 한글 경로의 파일을 제거함 */
}
static void session(const char *data) { /* 게임세션 관련 처리를 수행함 */
    GameSession *s = (GameSession *)calloc(1, sizeof(*s)); /* 게임 세션(s): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    uint64_t before = 0, after = 0;
    int line = 0, i;
    EXPECT(s != NULL); /* 검사 조건의 성공·실패를 기록함 */
    if (!s)
        return;
    EXPECT(game_session_init(s, data) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_new(s, u8"한글 성채", 42, CORE_DIFF_NORMAL) == CORE_OK);
    EXPECT(s->summary.population == 4 && s->cells == 160 * 160);
    EXPECT(game_session_step(s, 60) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(s->arrivals > 0 && core_validate(s->world) == 0);
    EXPECT(core_state_hash(s->world, &before) == CORE_OK);
    EXPECT(core_save(s->world, "native_roundtrip.sav") == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_load(s, "native_missing.sav", &line) == CORE_ERR_FILE_OPEN);
    EXPECT(core_state_hash(s->world, &after) == CORE_OK && before == after);
    EXPECT(game_session_load(s, "native_roundtrip.sav", &line) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(core_state_hash(s->world, &after) == CORE_OK && before == after);
    EXPECT(game_session_step(s, NAN) == CORE_ERR_INVALID_ARG);
    EXPECT(core_debug_stress(s->world, 20, 2) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_refresh(s) == CORE_OK && s->enemy_count >= 2);
    expansion_raid_discover(s->world);
    EXPECT(core_save(s->world, "native_raid.sav") == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    for (i = 0; i < s->enemy_count; i++) {
        s->enemies[i].actor.position = (GamePoint){s->summary.keep_x + 0.5f, s->summary.keep_y + 3.5f};
        s->enemies[i].hp = 1; /* s->enemies[i].hp: 1 저장 */
    }
    EXPECT(game_session_step(s, 100) == CORE_OK);
    EXPECT(s->shots > 0 && s->kills > 0); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(core_validate(s->world) == 0);
    game_session_free(s);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
    (void)platform_remove_file("native_roundtrip.sav");
}
static void sprite_layout(void) { /* 스프라이트 layout 관련 처리를 수행함 */
    GameSpriteBox actor = game_actor_sprite(120, 160, GAME_ACTOR_HEIGHT);
    GameSpriteBox keep = game_building_sprite(CORE_BLD_KEEP, 10, 10, 3, 3, 256, 256);
    GameSpriteBox tower = game_building_sprite(CORE_BLD_TOWER, 10, 10, 1, 1, 128, 256); /* 탑(tower): 초기값으로 game_building_sprite 반환값 이용 */
    GameDrawItem order[4] = {{209, DRAW_VILLAGER, 0, 5},
                             {208, DRAW_BUILDING, 0, 1},
                             {150, DRAW_VILLAGER, 1, 2}, /* order의 순서에 맞춰 {150, DRAW_VILLAGER, 1, 2} 초기 데이터를 배치함 */
                             {160, DRAW_PROP, 0, 0}};
    EXPECT(actor.h == 1.5f * GAME_TILE_SIZE && actor.y + actor.h == 160);
    EXPECT(keep.y < 10 * GAME_TILE_SIZE && keep.y + keep.h == 13 * GAME_TILE_SIZE); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(fabsf((keep.x + keep.w / 2) - 11.5f * GAME_TILE_SIZE) < 0.001f);
    EXPECT(fabsf(keep.w / keep.h - 1) < 0.001f);
    EXPECT(tower.h >= 3 * GAME_TILE_SIZE && tower.y + tower.h == 11 * GAME_TILE_SIZE); /* 검사 조건의 성공·실패를 기록함 */
    qsort(order, 4, sizeof(order[0]), game_draw_compare);
    /* 뒤 주민 → 나무 → 건물 → 앞 주민: 큰 지붕에도 점유·정렬 기준은 발밑입니다. */
    EXPECT(order[0].key == 2 && order[1].kind == DRAW_PROP && order[2].kind == DRAW_BUILDING &&
           order[3].key == 5);
    { /* order의 순서에 맞춰 { 초기 데이터를 배치함 */
        int i, seen = 0;
        for (i = 1; i <= 12; i++)
            seen |= 1 << game_villager_art(i); /* seen: 1 << game_villager_art(i) 비트 표식을 합침 */
        EXPECT(seen == 4095 && game_villager_art(49) == game_villager_art(1));
        EXPECT(game_villager_art(-1) == 0); /* 검사 조건의 성공·실패를 기록함 */
    }
    EXPECT(game_walk_facing(0, 0, FACE_UP) == FACE_UP);
    { /* order의 순서에 맞춰 { 초기 데이터를 배치함 */
        CoreBuildingView rotor={0};rotor.type=CORE_BLD_WINDMILL;rotor.state=CORE_BSTATE_ACTIVE;
        /* 가동비 정산 전·직원0명에도 회전하고, 미완공/폐허에서는 회전 부품이 없습니다. */
        EXPECT(game_building_rotor_frame(&rotor,0)==0);
        EXPECT(game_building_rotor_frame(&rotor,1.7)==1 && game_building_rotor_frame(&rotor,3.3)==2);
        EXPECT(game_building_rotor_frame(&rotor,4.9)==0); /* 검사 조건의 성공·실패를 기록함 */
        rotor.type=CORE_BLD_IRRIGATED_FARM;
        EXPECT(game_building_rotor_frame(&rotor,2.5)==1 && game_building_rotor_frame(&rotor,5)==2);
        EXPECT(game_rotor_frame(100,rotor.type,0)==0); /* 검사 조건의 성공·실패를 기록함 */
        rotor.state=CORE_BSTATE_CONSTRUCTING;EXPECT(game_building_rotor_frame(&rotor,5)==-1);
        rotor.state=CORE_BSTATE_RUINED;EXPECT(game_building_rotor_frame(&rotor,5)==-1);
        uint8_t roads[25]={0},cost[25]={0}; /* roads[25]: 배열·구조체 초기 항목을 지정함 */
        const int neighbor[8]={7,13,17,11,8,18,16,6};
        for(int mask=0;mask<256;mask++) {
            memset(roads,0,sizeof(roads));memset(cost,0,sizeof(cost)); /* 도로목록(roads) 메모리를 0으로 채움 */
            for(int k=0;k<8;k++)if(mask&(1<<k)){if(k&1)cost[neighbor[k]]=CORE_COST_GATE;else roads[neighbor[k]]=2;}
            EXPECT(game_road_mask(roads,cost,5,5,2,2)==mask); /* 검사 조건의 성공·실패를 기록함 */
        }
    }
    unsigned work_kinds = 0; /* 작업 kinds(work_kinds): 초기값으로 0 이용 */
    for (int type = 0; type < CORE_BLD_COUNT; type++) {
        int kind = game_work_effect_kind(type);
        EXPECT(kind >= 0 && kind <= 23); /* 검사 조건의 성공·실패를 기록함 */
        if (kind)
            work_kinds |= 1u << kind; /* 작업 kinds(work_kinds): 1u << kind 비트 표식을 합침 */
    }
    EXPECT(work_kinds == 0xFFFFFEu);
    EXPECT(game_work_effect_kind(CORE_BLD_PORT) == 0 && game_work_effect_kind(CORE_BLD_FISHING_SPOT) == 0); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_work_effect_kind(CORE_BLD_WELL) == 0 && game_work_effect_kind(CORE_BLD_LIGHTHOUSE) == 0);
    EXPECT(game_animal_variant(37, CORE_BIOME_FOREST) == 2 && game_animal_variant(37, CORE_BIOME_TAIGA) == 2);
    EXPECT(game_animal_variant(13, CORE_BIOME_SWAMP) == 8 && game_animal_variant(13, CORE_BIOME_LAKE) == -1); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_walk_facing(-1, 0, FACE_DOWN) == FACE_LEFT);
    EXPECT(game_walk_facing(0, -1, FACE_DOWN) == FACE_UP);
    EXPECT(game_walk_facing(0, 1, FACE_UP) == FACE_DOWN); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_walk_frame(0.45f, 1) == 2 && game_walk_frame(0.45f, 0) == 1);
    {
        GameSpriteFrame right = game_villager_frame(8, FACE_RIGHT, 0.45f, 1); /* 오른쪽(right): 초기값으로 game_villager_frame 반환값 이용 */
        GameSpriteFrame left = game_villager_frame(8, FACE_LEFT, 0.45f, 1);
        GameSpriteFrame back = game_villager_frame(8, FACE_UP, 0, 0);
        EXPECT(right.column == 6 && right.row == 7 && !right.flip); /* 검사 조건의 성공·실패를 기록함 */
        EXPECT(left.column == right.column && left.row == right.row && left.flip);
        EXPECT(back.column == 9 && back.row == 7); /* 검사 조건의 성공·실패를 기록함 */
    }
}
static void walking_direction(void) { /* walking 방향 관련 처리를 수행함 */
    uint8_t cost[25];
    int cells[3] = {12, 13, 8}, barrier = 0;
    GameSession s = {0}; /* 게임 세션(s): 모든 필드를 0으로 초기화함 */
    GameActor actor = {0};
    float held;
    /* 현재 영지의 보통 통행 비용은 100입니다. */
    memset(cost, 100, sizeof(cost));
    s.summary.ruleset = 1;
    s.cost = cost; /* s의 비용(cost): 비용(cost) 저장 */
    s.summary.map_width = 5;
    actor.position = (GamePoint){2.5f, 2.5f};
    actor.path.cells = cells; /* actor.path.cells: 전체칸수(cells) 저장 */
    actor.path.count = 3;
    actor.next = 1;
    EXPECT(!game_actor_walk(&s, &actor, 0.5f, 0, &barrier)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(actor.facing == FACE_RIGHT && fabsf(actor.position.x - 3.0f) < 0.001f);
    EXPECT(actor.walk_distance > 0 && game_walk_frame(actor.walk_distance, 1) == 2);
    EXPECT(!game_actor_walk(&s, &actor, 0.5f, 0, &barrier)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(!game_actor_walk(&s, &actor, 0.5f, 0, &barrier));
    EXPECT(actor.facing == FACE_UP && fabsf(actor.position.y - 2.0f) < 0.001f);
    held = actor.walk_distance; /* held: actor의 걷기 거리(walk_distance) 저장 */
    EXPECT(!game_actor_walk(&s, &actor, 0, 0, &barrier));
    EXPECT(actor.facing == FACE_UP && actor.walk_distance == held);
    cost[8] = CORE_COST_BLOCKED; /* cost[8]: 코어 비용 막힘(CORE_COST_BLOCKED) 저장 */
    EXPECT(!game_actor_walk(&s, &actor, 1, 0, &barrier));
    EXPECT(actor.facing == FACE_UP && actor.walk_distance == held); /* 검사 조건의 성공·실패를 기록함 */
}
static void indoor_transition(const char *data) { /* indoor 전환 관련 처리를 수행함 */
    GameSession *s = (GameSession *)calloc(1, sizeof(*s)); /* 게임 세션(s): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    Villager *v;
    GameActor *a;
    Building *keep; /* 건물(keep) 저장 공간을 선언함 */
    EXPECT(s != NULL);
    if (!s)
        return; /* 현재 함수 처리를 끝냄 */
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1;
    EXPECT(game_session_new(s, u8"실내 시험", 17, 1) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    v = s->world->villagers[0];
    keep = world_keep(s->world);
    a = game_actor(s, v->id); /* a: 식별자에 해당하는 이동 객체 저장 */
    v->target = keep;
    v->at_target = 1;
    v->inside_building = keep->id; /* v의 실내건물(inside_building): keep의 식별자(id) 저장 */
    a->indoor = 0;
    EXPECT(game_session_refresh(s) == CORE_OK);
    EXPECT(game_session_step(s, 2) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(a->indoor > 0 && a->indoor < 1 && a->facing == FACE_UP);
    EXPECT(game_session_step(s, 3) == CORE_OK);
    EXPECT(a->indoor == 1); /* 검사 조건의 성공·실패를 기록함 */
    v->inside_building = 0;
    EXPECT(game_session_refresh(s) == CORE_OK);
    EXPECT(game_session_step(s, 2) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(a->indoor > 0 && a->indoor < 1 && a->facing == FACE_DOWN);
    game_session_free(s);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
}
static void fortification_plan(void) { /* 성벽계획 계획 관련 처리를 수행함 */
    uint8_t terrain[64 * 64] = {0}; /* terrain[64 * 64]: 모든 필드를 0으로 초기화함 */
    BotFortificationPlan plan;
    int x, y, r, mask;
    for (y = 12; y <= 50; y++) /* y = 12부터 y <= 50 동안 반복함 */
        for (x = 40; x <= 42; x++)
            terrain[y * 64 + x] = CORE_TERRAIN_WATER;
    EXPECT(bot_fortification_plan(terrain, 64, 64, 32, 32, &plan)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(plan.valid[0] && plan.valid[1]);
    for (r = 0; r < 2; r++)
        for (y = 0; y < 64; y++) /* y = 0부터 y < 64 동안 반복함 */
            for (x = 0; x < 64; x++)
                if (bot_fortification_boundary(&plan, x, y, r)) {
                    EXPECT(terrain[y * 64 + x] != CORE_TERRAIN_WATER); /* 검사 조건의 성공·실패를 기록함 */
                    EXPECT(bot_fortification_reserved(&plan, x, y, 1, 1));
                }
    EXPECT(bot_fortification_inside(&plan, 31, 31, 3, 3, 0)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(!bot_fortification_reserved(&plan, 36, 34, 1, 1));
    EXPECT(bot_fortification_inside(&plan, 32, 34, 1, 1, 0));
    for (mask = 0; mask < 16; mask++) { /* mask = 0부터 mask < 16 동안 반복함 */
        uint8_t cost[9] = {10, 10, 10, 10, 10, 10, 10, 10, 10};
        if (mask & 1)
            cost[1] = CORE_COST_WALL; /* cost[1]: 코어 비용 성벽(CORE_COST_WALL) 저장 */
        if (mask & 2)
            cost[5] = CORE_COST_GATE;
        if (mask & 4) /* mask & 4 조건에 따라 분기함 */
            cost[7] = CORE_COST_WALL;
        if (mask & 8)
            cost[3] = CORE_COST_WALL; /* cost[3]: 코어 비용 성벽(CORE_COST_WALL) 저장 */
        EXPECT(game_wall_mask(cost, 3, 3, 1, 1) == mask);
    }
    { /* 비용(cost)의 순서에 맞춰 { 초기 데이터를 배치함 */
        CoreBuildingView b = {0};
        GameSpriteBox box;
        b.type = CORE_BLD_KEEP; /* b의 종류(type): 코어 bld 영주관(CORE_BLD_KEEP) 저장 */
        b.x = b.y = 10;
        b.w = b.h = 3;
        box = game_expansion_building_sprite(&b, 512, 256); /* 영역(box): game_expansion_building_sprite 반환값 저장 */
        EXPECT(box.w <= 3 * 16 * 1.10f + 4.01f && box.w >= 3 * 16);
        EXPECT(box.h >= 3 * 16 && box.h <= 3 * 16 + 24 && box.y + box.h == 13 * 16); /* 검사 조건의 성공·실패를 기록함 */
        b.type=CORE_BLD_WINDMILL; /* 풍차는 몸통 너비가 점유 3칸이 되어야 함 */
        box=game_expansion_building_sprite(&b,280,380);
        EXPECT(fabsf(box.w*.66f-48)<.01f && box.h>=72 && box.y+box.h==208);
        for(int rot=0;rot<4;rot++) { /* 네 방향 부품 좌표의 원본·크롭 변환을 검증함 */
            GameSpriteBox crop={50,130,280,380},canvas=game_building_canvas(box,crop,384,512);
            EXPECT(fabsf(canvas.x+crop.x*canvas.w/384-box.x)<.01f);
            EXPECT(fabsf(canvas.y+crop.y*canvas.h/512-box.y)<.01f); /* 검사 조건의 성공·실패를 기록함 */
            GameSpriteBox attach=game_building_attachment(CORE_BLD_WINDMILL,rot); /* 부착점의 유한성 확인 */
            EXPECT(isfinite(canvas.x+canvas.w*attach.x) && canvas.w*attach.w>0);
        }
        b.type=CORE_BLD_LOGGING_BASE;b.worker_slots=4; /* 벌목기지 높이와 발밑을 확인함 */
        box=game_expansion_building_sprite(&b,244,244);
        EXPECT(box.h>=72 && box.y+box.h==208); /* 검사 조건의 성공·실패를 기록함 */
    }
}
static void boat_net_layout(void) { /* 배 그물 layout 관련 처리를 수행함 */
    unsigned char terrain[100], roads[100] = {0};
    memset(terrain, CORE_TERRAIN_WATER, sizeof(terrain));
    GameSpriteBox area = {32, 32, 40, 31}; /* area: 배열·구조체 초기 항목을 지정함 */
    EXPECT(game_boat_net_on_water(area, terrain, roads, 10, 10));
    terrain[3 * 10 + 4] = CORE_TERRAIN_GRASS;
    EXPECT(!game_boat_net_on_water(area, terrain, roads, 10, 10)); /* 검사 조건의 성공·실패를 기록함 */
    terrain[3 * 10 + 4] = CORE_TERRAIN_WATER;
    roads[3 * 10 + 4] = 3;
    EXPECT(!game_boat_net_on_water(area, terrain, roads, 10, 10)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(!game_boat_net_on_water((GameSpriteBox){-1, 2, 10, 10}, terrain, roads, 10, 10));
    for (int kind = 0; kind < 2; kind++)
        for (int facing = 0; facing < 4; facing++) /* int facing = 0부터 facing < 4 동안 반복함 */
            for (int frame = 0; frame < 8; frame++) {
                GameSpriteBox hull = {100, 150, kind ? 39.0f : 31.0f, kind ? 30.0f : 25.0f};
                float w = 12 + frame * 2.0f, h = 9 + frame * 3.0f; /* 너비(w): 초기값으로 12 + frame * 2.0f, h = 9 + frame * 3.0f 이용 */
                GameSpriteBox net = game_boat_net(hull, facing, w, h);
                EXPECT(net.w == w && net.h == h);
                EXPECT(net.x + net.w <= hull.x || net.x >= hull.x + hull.w || net.y + net.h <= hull.y || /* 검사 조건의 성공·실패를 기록함 */
                       net.y >= hull.y + hull.h);
                if (facing % 2 == 0)
                    EXPECT(fabsf(net.x + w / 2 - hull.x - hull.w / 2) < .001f); /* 검사 조건의 성공·실패를 기록함 */
                else
                    EXPECT(fabsf(net.y + h / 2 - hull.y - hull.h / 2) < .001f); /* 검사 조건의 성공·실패를 기록함 */
            }
}
static void animal_movement(const char *data) { /* 동물 movement 관련 처리를 수행함 */
    boat_net_layout();
    GameSession *s = (GameSession *)calloc(1, sizeof(*s));
    float before, held; /* 이전(before)·held 저장 공간을 선언함 */
    EXPECT(s != NULL);
    if (!s)
        return; /* 현재 함수 처리를 끝냄 */
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1;
    EXPECT(game_session_new(s, u8"동물 걷기", 17, 1) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    before = s->animal_actors[0].position.x;
    s->world->expansion->animals[0].x_milli += 1000;
    s->exp_tick = -1; /* s의 exp 틱(exp_tick): -1 저장 */
    EXPECT(game_session_refresh(s) == CORE_OK);
    EXPECT(game_session_step(s, 2) == CORE_OK);
    EXPECT(s->animal_actors[0].position.x > before && s->animal_actors[0].position.x < before + 1); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(s->animal_actors[0].walk_distance > 0);
    held = s->animal_actors[0].position.x;
    EXPECT(game_session_step(s, 0) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(s->animal_actors[0].position.x == held);
    s->world->expansion->animals[0].x_milli -= 1000;
    s->exp_tick = -1; /* s의 exp 틱(exp_tick): -1 저장 */
    EXPECT(game_session_refresh(s) == CORE_OK);
    EXPECT(game_session_step(s, 2) == CORE_OK);
    EXPECT(s->animal_actors[0].facing == -1); /* 검사 조건의 성공·실패를 기록함 */
    {
        int id = s->villagers[0].id, x = s->summary.keep_x * 1000 + 250,
            y = (s->summary.keep_y + 4) * 1000 + 750; /* 세로좌표(y): (s->summary.keep_y + 4) * 1000 + 750 저장 */
        EXPECT(core_expansion_report_position(s->world, id, x, y) == CORE_OK);
        EXPECT(core_save(s->world, "native_position.sav") == CORE_OK);
        EXPECT(game_session_load(s, "native_position.sav", NULL) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
        GameActor *actor = game_actor(s, id);
        EXPECT(actor && fabsf(actor->position.x - x / 1000.0f) < .00001f &&
               fabsf(actor->position.y - y / 1000.0f) < .00001f); /* 단정도 실수의 절댓값을 구함 */
        (void)platform_remove_file("native_position.sav");
        (void)platform_remove_file("native_position.sav.bak"); /* 한글 경로의 파일을 제거함 */
    }
    game_session_free(s);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
}
static void raid_attack_frames(const char *data) { /* 습격 공격력 frames 관련 처리를 수행함 */
    GameSession *s = calloc(1, sizeof(*s)); /* 게임 세션(s): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    EXPECT(s != NULL);
    if (!s)
        return; /* 현재 함수 처리를 끝냄 */
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1;
    EXPECT(game_session_new(s, u8"공격 프레임", 42, 1) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(threat_debug_raid(s->world, CORE_THREAT_BANDITS, CORE_DIR_NORTH, 3) == CORE_OK);
    EXPECT(game_session_refresh(s) == CORE_OK);
    for (int i = 0; i < s->world->villager_count; i++) /* int i = 0부터 i < s->world->villager_count 동안 반복함 */
        s->world->villagers[i]->inside_building = world_keep(s->world)->id;
    Villager *v = s->world->villagers[0];
    v->inside_building = 0; /* v의 실내건물(inside_building): 0 저장 */
    v->health = 100;
    v->state = CORE_VS_IDLE;
    v->at_target = 1; /* v의 at 목표(at_target): 1 저장 */
    GameActor *a = game_actor(s, v->id);
    a->position = (GamePoint){100.5f, 100.5f};
    v->current_x_milli = 100500; /* v의 현재 가로좌표 천분단위(current_x_milli): 100500 저장 */
    v->current_y_milli = 100500;
    for (int i = 0; i < s->enemy_count; i++)
        s->enemies[i].actor.position = (GamePoint){160.5f, 160.5f}; /* s->enemies[i].actor.position: (GamePoint){160.5f, 160.5f} 저장 */
    s->enemies[0].actor.position = (GamePoint){101.0f, 100.5f};
    EXPECT(game_session_step(s, 1.2f) == CORE_OK);
    EXPECT(v->health == 100); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_step(s, 1.2f) == CORE_OK);
    EXPECT(v->health == 100);
    EXPECT(game_session_step(s, 1.2f) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(v->health == 95);
    EXPECT(game_session_step(s, 1.2f) == CORE_OK);
    EXPECT(v->health == 95); /* 검사 조건의 성공·실패를 기록함 */
    Building *keep = world_keep(s->world);
    uint64_t before = 0, after = 0;
    EXPECT(core_report_building_damage(s->world, s->raid_id, keep->id, 100000) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_step(s, 10) == CORE_OK);
    EXPECT(s->summary.outcome == CORE_OUTCOME_LOST);
    EXPECT(core_state_hash(s->world, &before) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(core_save(s->world, "native_defeat.sav") == CORE_OK);
    {
        CoreWorld *copy = NULL; /* 월드(copy): 초기값으로 널 포인터 이용 */
        EXPECT(core_load("native_defeat.sav", NULL, &copy, NULL) == CORE_OK);
        if (copy) {
            uint64_t copied = 0; /* copied: 초기값으로 0 이용 */
            core_state_hash(copy, &copied);
            EXPECT(copied == before);
            int differences = 0; /* differences: 초기값으로 0 이용 */
            for (int p = 0; p < s->cells; p++)
                if (s->world->grid.cost[p] != copy->grid.cost[p]) {
                    if (differences++ < 4) /* differences++ < 4 조건에 따라 분기함 */
                        fprintf(stderr, "defeat cost mismatch at %d: %d != %d\n", p, s->world->grid.cost[p],
                                copy->grid.cost[p]); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                }
            EXPECT(differences == 0);
            core_destroy(copy); /* 월드와 소유 메모리를 해제함 */
        }
    }
    EXPECT(game_session_load(s, "native_defeat.sav", NULL) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(core_state_hash(s->world, &after) == CORE_OK);
    EXPECT(before == after);
    (void)platform_remove_file("native_defeat.sav"); /* 한글 경로의 파일을 제거함 */
    (void)platform_remove_file("native_defeat.sav.bak");
    game_session_free(s);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
}
static void bot_trade_recovery(const char *data) { /* bot 거래 recovery 관련 처리를 수행함 */
    GameSession *s = calloc(1, sizeof(*s)); /* 게임 세션(s): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    EXPECT(s != NULL);
    if (!s)
        return; /* 현재 함수 처리를 끝냄 */
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1;
    EXPECT(game_session_new(s, u8"거래 시설 복구", 42, 1) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    CoreExpansionBuildingInfo info;
    core_expansion_building_info(CORE_BLD_STALL, &info);
    Building *b = entity_add_building(s->world, CORE_BLD_STALL); /* 건물(b): 초기값으로 entity_add_building 반환값 이용 */
    EXPECT(b != NULL);
    if (b) {
        b->x = 110; /* b의 가로좌표(x): 110 저장 */
        b->y = 110;
        b->w = info.w;
        b->h = info.h; /* b의 높이(h): info의 높이(h) 저장 */
        b->door_x = b->x + b->w / 2;
        b->door_y = b->y + b->h;
        b->state = CORE_BSTATE_RUINED; /* b의 상태(state): 코어 bstate ruined(CORE_BSTATE_RUINED) 저장 */
        b->hp = 0;
        for (int r = 0; r < 15; r++)
            s->world->bank.amount[r] = 100; /* s->world->bank.amount[r]: 100 저장 */
        s->world->bank.amount[CORE_RES_GOLD] = 1000;
        expansion_rebuild(s->world);
        EXPECT(core_validate(s->world) == 0); /* 검사 조건의 성공·실패를 기록함 */
        EXPECT(sim_bot_daily(s->world, "reasonable") == CORE_OK);
        EXPECT(b->state == CORE_BSTATE_ACTIVE);
        EXPECT(b->hp == info.hp); /* 검사 조건의 성공·실패를 기록함 */
        int trade = 0;
        for (int i = 0; i < s->world->building_count; i++)
            trade += s->world->buildings[i]->type == CORE_BLD_STALL || /* 거래(trade): s->world->buildings[i]->type == CORE_BLD_STALL || 더함 */
                     s->world->buildings[i]->type == CORE_BLD_MARKET ||
                     s->world->buildings[i]->type == CORE_BLD_TRADING_POST;
        EXPECT(trade == 1); /* 검사 조건의 성공·실패를 기록함 */
        EXPECT(core_validate(s->world) == 0);
    }
    game_session_free(s); /* 세션 소유 객체와 월드를 해제함 */
    free(s);
}
static void ability_during_attack(const char *data) { /* ability during 공격력 관련 처리를 수행함 */
    for (int kind = 0; kind < 2; kind++) {
        GameSession *s = calloc(1, sizeof(*s));
        EXPECT(s != NULL); /* 검사 조건의 성공·실패를 기록함 */
        if (!s)
            return;
        EXPECT(game_session_init(s, data) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
        s->ruleset = 1;
        EXPECT(game_session_new(s, u8"공격 중 주기 능력", 42, 1) == CORE_OK);
        EXPECT(threat_debug_raid(s->world, CORE_THREAT_MONSTERS, CORE_DIR_NORTH, 3) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
        s->world->threat.raid.enemies[0].type = kind ? 16 : 13;
        EXPECT(game_session_refresh(s) == CORE_OK);
        GameEnemy *caster = &s->enemies[0], *ally = &s->enemies[1]; /* 차폐체(caster): 초기값으로 &s->enemies[0], *ally = &s->enemies[1] 이용 */
        caster->actor.position = (GamePoint){100.5f, 100.5f};
        ally->actor.position = (GamePoint){101.0f, 100.5f};
        caster->special_clock = 119; /* caster의 special 시계(special_clock): 119 저장 */
        caster->attack_serial = 1;
        caster->attack_elapsed = 0;
        ally->pending_spawn = 0; /* ally의 대기항목 spawn(pending_spawn): 0 저장 */
        int before = s->world->expansion->summons_total, hp = ally->def.hp - 20;
        ally->hp = hp;
        EXPECT(game_session_step(s, 1) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
        if (kind)
            EXPECT(s->enemies[1].hp == hp + 15);
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            EXPECT(s->world->expansion->summons_total == before + 1);
        game_session_free(s);
        free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
    }
}
static void actual_retreat(const char *data) { /* 실제값 퇴각 관련 처리를 수행함 */
    GameSession *s = calloc(1, sizeof(*s));
    EXPECT(s != NULL);
    if (!s) /* 게임 세션(s) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1; /* s의 ruleset: 1 저장 */
    EXPECT(game_session_new(s, u8"철수 우회 검사", 42, 0) == CORE_OK);
    EXPECT(threat_debug_raid(s->world, CORE_THREAT_BANDITS, CORE_DIR_EAST, 1) == CORE_OK);
    EXPECT(game_session_refresh(s) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    GameEnemy *e = &s->enemies[0];
    int x = s->summary.keep_x + 14, y = s->summary.keep_y + 14;
    while (x < s->summary.map_width - 2 && !game_path_cost(s->cost[y * s->summary.map_width + x], 3)) /* x < s->summary.map_width - 2 && !game_path_cost(s->cost[y * s->summary.map_width + x], 3)인 동안 반복함 */
        x++;
    e->actor.position = (GamePoint){x + .5f, y + .5f};
    e->actor.grid_revision = -1; /* e->actor.grid_revision: -1 저장 */
    e->entry_x = s->summary.map_width - 1;
    e->entry_y = y;
    e->inbound_count = 1; /* e의 inbound 개수(inbound_count): 1 저장 */
    e->inbound[0] = s->summary.keep_x;
    e->inbound[1] = s->summary.keep_y;
    s->world->threat.raid.phase = CORE_RAID_ASSAULT; /* s->world->threat.raid.phase: 코어 습격 assault(CORE_RAID_ASSAULT) 저장 */
    s->world->threat.raid.first_discovered = 1;
    s->world->threat.raid.started_tick = 0;
    s->world->threat.raid.assault_end_tick = 1; /* s->world->threat.raid.assault_end_tick: 1 저장 */
    EXPECT(core_tick(s->world, 1) == CORE_OK);
    EXPECT(s->world->threat.raid.phase == CORE_RAID_RETREAT);
    EXPECT(core_expansion_build_locked(s->world)); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_refresh(s) == CORE_OK);
    float before = e->actor.position.x;
    GamePoint retreat_from = e->actor.position; /* 이동 좌표(retreat_from): 초기값으로 e->actor.position 이용 */
    e->retarget = 30;
    memset(s->visibility, 2, (size_t)s->cells);
    EXPECT(game_session_step(s, 1) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(e->actor.position.x < before + 2);
    EXPECT(game_distance(e->actor.position, retreat_from) > .001f);
    EXPECT(s->raid_id != 0); /* 검사 조건의 성공·실패를 기록함 */
    memset(s->visibility, 0, (size_t)s->cells);
    EXPECT(game_session_step(s, 1) == CORE_OK);
    EXPECT(s->raid_id == 0); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(!core_expansion_build_locked(s->world));
    EXPECT(s->world->threat.raid.escaped == 1);
    EXPECT(s->world->threat.raid.killed == 0); /* 검사 조건의 성공·실패를 기록함 */
    GameActor *resident = game_actor(s, s->villagers[0].id);
    EXPECT(resident != NULL);
    if (resident) { /* resident 조건에 따라 분기함 */
        resident->chasing = 1;
        resident->attack_serial = 7;
        resident->attack_elapsed = 1; /* resident의 공격력 경과량(attack_elapsed): 1 저장 */
        resident->outfit = 4;
        EXPECT(game_session_step(s, 1) == CORE_OK);
        EXPECT(!resident->chasing && !resident->attack_serial && !resident->outfit); /* 검사 조건의 성공·실패를 기록함 */
    }
    EXPECT(core_validate(s->world) == 0);
    game_session_free(s); /* 세션 소유 객체와 월드를 해제함 */
    free(s);
}
static void blocked_raid_target(const char *data) { /* 막힘 습격 목표 관련 처리를 수행함 */
    GameSession *s = calloc(1, sizeof(*s));
    EXPECT(s != NULL);
    if (!s) /* 게임 세션(s) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1; /* s의 ruleset: 1 저장 */
    EXPECT(game_session_new(s, u8"막힌 목표와 지속 공격", 42, 0) == CORE_OK);
    Building *keep = world_keep(s->world), *pocket = entity_add_building(s->world, CORE_BLD_WAREHOUSE);
    EXPECT(pocket != NULL); /* 검사 조건의 성공·실패를 기록함 */
    if (!pocket) {
        game_session_free(s);
        free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
        return;
    }
    pocket->x = keep->x - 5; /* pocket의 가로좌표(x): keep->x - 5 저장 */
    pocket->y = keep->y;
    pocket->w = pocket->h = 1;
    pocket->door_x = pocket->x; /* pocket의 door 가로좌표(door_x): pocket의 가로좌표(x) 저장 */
    pocket->door_y = pocket->y + 1;
    pocket->hp = 200;
    pocket->state = CORE_BSTATE_ACTIVE; /* pocket의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    expansion_rebuild(s->world);
    EXPECT(threat_debug_raid(s->world, CORE_THREAT_BANDITS, CORE_DIR_WEST, 1) == CORE_OK);
    expansion_raid_discover(s->world); /* 습격 discover 처리에 expansion_raid_discover 함수를 이용함 */
    EXPECT(game_session_refresh(s) == CORE_OK);
    memset(s->cost, 100, (size_t)s->cells);
    for (int y = keep->y; y < keep->y + keep->h; y++) /* int y = keep->y부터 y < keep->y + keep->h 동안 반복함 */
        for (int x = keep->x; x < keep->x + keep->w; x++)
            s->cost[y * s->summary.map_width + x] = 0;
    for (int y = pocket->y - 2; y <= pocket->y + 2; y++) /* int y = pocket->y - 2부터 y <= pocket->y + 2 동안 반복함 */
        for (int x = pocket->x - 2; x <= pocket->x + 2; x++)
            s->cost[y * s->summary.map_width + x] = 0;
    s->enemy_cost_revision = -1; /* s의 적 비용 개정번호(enemy_cost_revision): -1 저장 */
    for (int v = 0; v < s->villager_count; v++)
        s->villagers[v].inside_building = keep->id;
    GameEnemy *e = &s->enemies[0]; /* e: 초기값으로 &s->enemies[0] 이용 */
    e->actor.position = (GamePoint){keep->x - 9.5f, keep->y + .5f};
    e->hp = 100000;
    e->def.damage = 1; /* e->def.damage: 1 저장 */
    e->def.range = 1;
    e->def.cooldown = 20;
    e->def.speed = 1000; /* e->def.speed: 1000 저장 */
    e->def.behavior = CORE_BEHAVIOR_MONSTER;
    int hp = keep->hp;
    for (int n = 0; n < 240; n++) /* int n = 0부터 n < 240 동안 반복함 */
        game_combat_step(s, 2);
    if (keep->hp == hp || e->attack_serial < 4)
        fprintf(stderr, /* 지정 스트림에 서식 문자열을 기록함 */
                "blocked attack: hp=%d/%d pos=%.2f,%.2f target=%d/%d path=%d/%d goal=%d,%d cd=%.1f "
                "retarget=%.1f range=%d pocket_hp=%d raid=%d\n",
                keep->hp, hp, e->actor.position.x, e->actor.position.y, e->target_kind, e->target_id, /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
                e->actor.next, e->actor.path.count, e->actor.target_x, e->actor.target_y, e->actor.cooldown,
                e->retarget, e->def.range, pocket->hp, s->raid_id);
    EXPECT(keep->hp < hp); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(e->attack_serial >= 4);
    EXPECT(e->target_id != pocket->id);
    GamePoint hit = {(float)keep->x + 1, (float)keep->y + 1}; /* 이동 좌표(hit): 배열·구조체 초기 항목을 지정함 */
    s->visibility[((int)hit.y) * s->summary.map_width + (int)hit.x] = 2;
    game_hit_fx_direction(s, (GamePoint){hit.x, hit.y + 1}, hit, 0);
    GameHitFx *fx = &s->hit_fx[(s->hit_cursor + 159) % 160]; /* fx: 초기값으로 &s->hit_fx[(s->hit_cursor + 159) % 160] 이용 */
    EXPECT(fx->active);
    EXPECT(fabsf(fx->angle + 90) < .01f);
    GameDrawItem depth[2] = {{97 * 16, DRAW_VILLAGER, 0, 1}, {96 * 16, DRAW_HIT_FX, 0, 2}}; /* depth[2]: 배열·구조체 초기 항목을 지정함 */
    qsort(depth, 2, sizeof(*depth), game_draw_compare);
    EXPECT(depth[0].kind == DRAW_HIT_FX);
    game_session_free(s); /* 세션 소유 객체와 월드를 해제함 */
    free(s);
}
static void enclosed_enemy_keeps_attacking(const char *data) { /* enclosed 적 keeps attacking 관련 처리를 수행함 */
    GameSession *s = calloc(1, sizeof(*s));
    EXPECT(s != NULL);
    if (!s) /* 게임 세션(s) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1; /* s의 ruleset: 1 저장 */
    EXPECT(game_session_new(s, u8"공사 완성 위치에 갇힌 적", 42, 0) == CORE_OK);
    Building *b = entity_add_building(s->world, CORE_BLD_WAREHOUSE);
    EXPECT(b != NULL); /* 검사 조건의 성공·실패를 기록함 */
    if (!b) {
        game_session_free(s);
        free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
        return;
    }
    b->x = 70; /* b의 가로좌표(x): 70 저장 */
    b->y = 70;
    b->w = b->h = 3;
    b->door_x = 71; /* b의 door 가로좌표(door_x): 71 저장 */
    b->door_y = 73;
    b->hp = 500;
    b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
    expansion_rebuild(s->world);
    EXPECT(threat_debug_raid(s->world, CORE_THREAT_MONSTERS, CORE_DIR_EAST, 1) == CORE_OK);
    expansion_raid_discover(s->world); /* 습격 discover 처리에 expansion_raid_discover 함수를 이용함 */
    EXPECT(game_session_refresh(s) == CORE_OK);
    memset(s->cost, 100, (size_t)s->cells);
    for (int y = b->y; y < b->y + b->h; y++) /* int y = b->y부터 y < b->y + b->h 동안 반복함 */
        for (int x = b->x; x < b->x + b->w; x++)
            s->cost[y * s->summary.map_width + x] = 0;
    s->enemy_cost_revision = -1; /* s의 적 비용 개정번호(enemy_cost_revision): -1 저장 */
    for (int i = 0; i < s->villager_count; i++)
        s->villagers[i].inside_building = s->world->keep_id;
    CoreVillagerView *v = &s->villagers[0]; /* 주민 조회값(v): 초기값으로 &s->villagers[0] 이용 */
    v->inside_building = 0;
    v->state = CORE_VS_GUARD_POST;
    GameActor *a = game_actor(s, v->id); /* a: 초기값으로 식별자에 해당하는 이동 객체 이용 */
    a->position = (GamePoint){75.5f, 71.5f};
    GameEnemy *e = &s->enemies[0];
    e->actor.position = (GamePoint){71.5f, 71.5f}; /* e->actor.position: (GamePoint){71.5f, 71.5f} 저장 */
    e->def.speed = 1000;
    e->def.range = 1;
    e->def.damage = 1; /* e->def.damage: 1 저장 */
    e->def.cooldown = 20;
    e->def.behavior = CORE_BEHAVIOR_MONSTER;
    for (int i = 0; i < 90; i++) /* int i = 0부터 i < 90 동안 반복함 */
        game_combat_step(s, 2);
    EXPECT(b->hp < 500);
    EXPECT(e->attack_serial >= 4); /* 검사 조건의 성공·실패를 기록함 */
    game_session_free(s);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
}
static void dispersed_raid_and_global_dispatch(const char *data) { /* dispersed 습격 and global 실행 관련 처리를 수행함 */
    GameSession *s = calloc(1, sizeof(*s)); /* 게임 세션(s): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    EXPECT(s != NULL);
    if (!s)
        return; /* 현재 함수 처리를 끝냄 */
    EXPECT(game_session_init(s, data) == CORE_OK);
    s->ruleset = 1;
    EXPECT(game_session_new(s, u8"분산 습격과 전역 출동", 42, 0) == CORE_OK); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(threat_debug_raid(s->world, CORE_THREAT_BANDITS, CORE_DIR_EAST, 8) == CORE_OK);
    EXPECT(game_session_refresh(s) == CORE_OK);
    int pending = 0, different = 0; /* 대기항목(pending): 초기값으로 0, different = 0 이용 */
    for (int i = 0; i < s->enemy_count; i++) {
        pending += s->enemies[i].pending_spawn;
        different += game_distance(s->enemies[0].actor.position, s->enemies[i].actor.position) > .5f; /* different: game_distance(s->enemies[0].actor.position, s->enemies[i].actor.position)… 더함 */
    }
    EXPECT(pending == 7);
    EXPECT(different >= 4); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_enemy(s, 2) == NULL);
    EXPECT(game_session_step(s, 2) == CORE_OK);
    EXPECT(s->enemies[1].pending_spawn); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(core_save(s->world, "native_spawn_queue.sav") == CORE_OK);
    EXPECT(game_session_load(s, "native_spawn_queue.sav", NULL) == CORE_OK);
    EXPECT(s->enemies[1].pending_spawn); /* 검사 조건의 성공·실패를 기록함 */
    EXPECT(game_session_step(s, 3) == CORE_OK);
    EXPECT(!s->enemies[1].pending_spawn);
    EXPECT(s->enemies[2].pending_spawn); /* 검사 조건의 성공·실패를 기록함 */
    for (int i = 1; i < s->enemy_count; i++) {
        s->enemies[i].hp = 0;
        core_report_enemy_escaped(s->world, s->raid_id, s->enemies[i].actor.id); /* 보고서 적 escaped 처리에 core_report_enemy_escaped 함수를 이용함 */
    }
    Building *b = entity_add_building(s->world, CORE_BLD_BARRACKS);
    EXPECT(b != NULL); /* 검사 조건의 성공·실패를 기록함 */
    if (b) {
        b->x = s->summary.keep_x + 7;
        b->y = s->summary.keep_y; /* b의 세로좌표(y): s->summary.keep_y 저장 */
        b->w = 3;
        b->h = 3;
        b->door_x = b->x + 1; /* b의 door 가로좌표(door_x): b->x + 1 저장 */
        b->door_y = b->y + 3;
        b->hp = 300;
        b->state = CORE_BSTATE_ACTIVE; /* b의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
        Villager *v = s->world->villagers[0];
        EXPECT(entity_link_worker(b, v, 4) == CORE_OK);
        v->state = CORE_VS_GUARD_POST; /* v의 상태(state): 코어 vs guard post(CORE_VS_GUARD_POST) 저장 */
        v->mission = CORE_MISSION_COMBAT;
        v->mission_target = b->id;
        v->inside_building = 0; /* v의 실내건물(inside_building): 0 저장 */
        v->current_x_milli = b->door_x * 1000 + 500;
        v->current_y_milli = b->door_y * 1000 + 500;
        expansion_raid_discover(s->world); /* 습격 discover 처리에 expansion_raid_discover 함수를 이용함 */
        expansion_rebuild(s->world);
        EXPECT(game_session_refresh(s) == CORE_OK);
        memset(s->cost, 100, (size_t)s->cells); /* s의 비용(cost) 메모리를 100으로 채움 */
        s->enemy_cost_revision = -1;
        GameActor *a = game_actor(s, v->id);
        a->position = (GamePoint){b->door_x + .5f, b->door_y + .5f}; /* a의 위치(position): (GamePoint){b->door_x + .5f, b->door_y + .5f} 저장 */
        a->outfit = 3;
        GameEnemy *e = &s->enemies[0];
        e->pending_spawn = 0; /* e의 대기항목 spawn(pending_spawn): 0 저장 */
        e->actor.position = (GamePoint){a->position.x + 14, a->position.y};
        e->def.speed = 0;
        memset(s->visibility, 0, (size_t)s->cells); /* s의 가시도(visibility) 메모리를 0으로 채움 */
        s->visibility[(int)e->actor.position.y * s->summary.map_width + (int)e->actor.position.x] = 2;
        s->alarm_seen_id = s->summary.raid_id;
        s->dispatch_delay = 0; /* s의 실행 delay(dispatch_delay): 0 저장 */
        GamePoint before = a->position;
        game_combat_step(s, 2);
        EXPECT(a->chasing); /* 검사 조건의 성공·실패를 기록함 */
        EXPECT(game_distance(before, a->position) > .001f);
        /* 같은 좌표에 있던 적도 통행 가능한 칸 안에서 서로 떨어집니다. */
        s->enemies[1].hp = 100;
        s->enemies[1].pending_spawn = 0;
        s->enemies[1].actor.position = e->actor.position; /* s->enemies[1].actor.position: e->actor.position 저장 */
        s->enemies[1].def.speed = 0;
        game_combat_step(s, 2);
        EXPECT(game_distance(e->actor.position, s->enemies[1].actor.position) > .01f); /* 검사 조건의 성공·실패를 기록함 */
    }
    (void)platform_remove_file("native_spawn_queue.sav");
    (void)platform_remove_file("native_spawn_queue.sav.bak"); /* 한글 경로의 파일을 제거함 */
    game_session_free(s);
    free(s); /* 게임 세션(s)의 동적 메모리를 해제함 */
}
static void rock_density(void) { /* rock 밀도 관련 처리를 수행함 */
    CoreNewGameParams p = {0}; /* 새 게임 설정(p): 모든 필드를 0으로 초기화함 */
    World *w = NULL;
    strcpy(p.castle_name, u8"바위 표시 검사");
    p.ruleset = 1; /* p의 ruleset: 1 저장 */
    p.seed = 42;
    EXPECT(core_create(&p, NULL, &w) == CORE_OK);
    if (!w) /* 월드(w) 중 0 또는 널인 값이 있는지 확인함 */
        return;
    int before = 0, after = 0, seen[15] = {0};
    uint64_t a, b; /* a·건물(b) 저장 공간을 선언함 */
    core_state_hash(w, &a);
    for (int y = 0; y < w->grid.height; y++)
        for (int x = 0; x < w->grid.width; x++) { /* int x = 0부터 x < w->grid.width 동안 반복함 */
            int q = grid_index(&w->grid, x, y);
            const CoreExpansionTileView *tile = &w->expansion->tiles[q];
            if (w->grid.terrain[q] == CORE_TERRAIN_WATER) /* w->grid.terrain[q] == CORE_TERRAIN_WATER 조건에 따라 분기함 */
                continue;
            before += tile->rock_variant > 0 && (tile->stone_milli > 0 || tile->ore_milli > 0);
            if (game_rock_marker(w->expansion->tiles, w->grid.road, NULL, w->grid.width, w->grid.height, x, /* game_rock_marker(w->expansion->tiles, w->grid.road, NULL, w->grid.width, w->grid.height, x 조건에 따라 분기함 */
                                 y)) {
                after++;
                seen[tile->ore_milli > 0 ? tile->ore_kind : CORE_RES_STONE]++; /* if의 조건식에 seen[tile->ore_milli > 0 ? tile->ore_kind : CORE_RES_STONE]++ 항목을 결합함 */
            }
        }
    core_state_hash(w, &b); /* 현재 월드의 의미 상태 해시를 계산함 */
    EXPECT(a == b);
    EXPECT(after > 0 && after * 2 < before);
    EXPECT(seen[CORE_RES_GOLD_ORE] > 0 && seen[CORE_RES_MANA] > 0); /* 검사 조건의 성공·실패를 기록함 */
    printf("ROCK_MARKERS: seed=42 before=%d after=%d reduction=%.1f%% resources_preserved=%d\n", before,
           after, 100.0 * (before - after) / before, a == b);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
/* 긴 실행과 배속 전환에서 프레임별 반올림 잔여가 사라지지 않아야 합니다. */
static void real_clock_contract(void) { /* real 시계 contract 관련 처리를 수행함 */
    for (int speed = 1; speed <= 3; speed++) {
        GameRealClock clock = {0}; /* 시계(clock): 모든 필드를 0으로 초기화함 */
        int64_t elapsed = 0;
        int frames = 7200 / speed;
        for (int frame = 0; frame < frames; frame++) /* int frame = 0부터 frame < frames 동안 반복함 */
            elapsed += (int64_t)llround(game_real_clock_minutes(&clock, 1.0 / 60, speed, 1) * 1000);
        EXPECT(llabs(elapsed - 1440000) <= 1);
        int64_t previous = clock.remainder; /* 이전값(previous): 초기값으로 clock의 remainder 이용 */
        EXPECT(game_real_clock_minutes(&clock, 60, 0, 1) == 0);
        EXPECT(previous == clock.remainder); /* 검사 조건의 성공·실패를 기록함 */
    }
    GameRealClock clock = {0};
    int64_t actual = 0, expected = 0; /* 실제값(actual): 초기값으로 0, expected = 0 이용 */
    for (int frame = 0; frame < 1000000; frame++) {
        int speed = frame % 3 + 1;
        actual += (int64_t)llround(game_real_clock_minutes(&clock, .0167, speed, 1) * 1000); /* 실제값(actual): llround 반환값 더함 */
        expected += 16700 * 12 * speed;
    }
    EXPECT(llabs(actual - expected / 1000) <= 1); /* 검사 조건의 성공·실패를 기록함 */
}
int main(int argc, char **argv) { /* main 함수의 처리 범위를 정의함 */
    if (argc != 2) /* argc != 2 조건에 따라 분기함 */
        return 2;
    const int minutes[]={0,299,300,360,420,1020,1140,1260,1439};
    const float light[]={.42f,.42f,.42f,.72f,1,1,.68f,.42f,.42f}; /* light[]: 배열·구조체 초기 항목을 지정함 */
    for(int i=0;i<9;i++)EXPECT(fabsf(game_light_multiplier((float)minutes[i])-light[i])<.00001f);
    for(int m=0;m<1440;m++)EXPECT(fabsf(game_light_multiplier((float)m+.01f)-game_light_multiplier((float)m))<.001f);
    paths(); /* paths 함수를 호출함 */
    real_clock_contract();
    combat_numbers();
    rock_density(); /* rock 밀도 처리에 rock_density 함수를 이용함 */
    settings();
    sprite_layout();
    walking_direction(); /* walking 방향 처리에 walking_direction 함수를 이용함 */
    session(argv[1]);
    indoor_transition(argv[1]);
    fortification_plan(); /* 성벽계획 계획 처리에 fortification_plan 함수를 이용함 */
    animal_movement(argv[1]);
    raid_attack_frames(argv[1]);
    bot_trade_recovery(argv[1]); /* bot 거래 recovery 처리에 bot_trade_recovery 함수를 이용함 */
    ability_during_attack(argv[1]);
    actual_retreat(argv[1]);
    blocked_raid_target(argv[1]); /* 막힘 습격 목표 처리에 blocked_raid_target 함수를 이용함 */
    dispersed_raid_and_global_dispatch(argv[1]);
    enclosed_enemy_keeps_attacking(argv[1]);
    if (!failed) /* failed 중 0 또는 널인 값이 있는지 확인함 */
        puts("C native runtime tests passed");
    return failed ? 1 : 0; /* failed ? 1 : 0 반환 */
}
