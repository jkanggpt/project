/* session.h — C 코어의 스냅숏과 실시간 이동·전투를 연결하는 C 실행 계층 */
#ifndef CASTLE_GAME_SESSION_H
#define CASTLE_GAME_SESSION_H
#include "path.h" /* path.h의 선언을 이용함 */
#include <castle_core.h>
#include <castle_expansion.h>
#include <castle_battle.h> /* castle_battle.h의 선언을 이용함 */
#include <castle_pests.h>

#define GAME_MAX_ENEMIES 64
#define GAME_MAX_PROJECTILES 512 /* 게임 최댓값 projectiles(GAME_MAX_PROJECTILES) 상수를 512로 정의함 */
typedef struct GamePoint {
    float x, y; /* 가로좌표(x)·세로좌표(y) 저장 공간을 선언함 */
} GamePoint;
typedef struct GameActor {
    int id, revision, grid_revision, next, target_x, target_y; /* 식별자(id)·개정번호(revision)·격자 개정번호(grid_revision)·다음값(next)·목표가로좌표(target_x)·목표세로좌표(target_y) 저장 공간을 선언함 */
    GamePoint position;
    GamePath path;
    float cooldown, walk_distance; /* 재사용대기시간(cooldown)·걷기 거리(walk_distance) 저장 공간을 선언함 */
    int facing;
    float indoor;
    int indoor_building; /* indoor 건물(indoor_building) 저장 공간을 선언함 */
    int chasing, boat_port;
    GamePoint chase_goal;
    float attack_elapsed; /* 공격력 경과량(attack_elapsed) 저장 공간을 선언함 */
    int attack_serial, attack_applied, attack_kind, attack_target, outfit;
} GameActor;
typedef struct GameEnemy { /* GameEnemy 구조체의 멤버 구성을 정의함 */
    GameActor actor;
    CoreEnemyDefView def;
    int hp, incoming, target_id, target_kind, fleeing, looted; /* 체력(hp)·합류대기(incoming)·목표식별자(target_id)·목표 종류(target_kind)·fleeing·looted 저장 공간을 선언함 */
    float retarget, special_clock, attack_elapsed;
    int attack_serial, attack_applied, attack_kind, attack_target, summoner_id;
    GamePoint attack_to; /* 이동 좌표(attack_to) 저장 공간을 선언함 */
    CoreRaiderInfo info;
    int entry_x, entry_y, inbound_count, inbound[128], retreat_index, retreat_started;
    int pending_spawn; /* 대기항목 spawn(pending_spawn) 저장 공간을 선언함 */
    float stalled;
} GameEnemy;
typedef struct GameProjectile { /* GameProjectile 구조체의 멤버 구성을 정의함 */
    GamePoint from, to;
    float elapsed, duration, radius;
    int raid_id, target_id, target_kind, damage, source_type; /* 습격 식별자(raid_id)·목표식별자(target_id)·목표 종류(target_kind)·피해량(damage)·원본 종류(source_type) 저장 공간을 선언함 */
    int source_id;
} GameProjectile;
typedef struct GameTower { /* GameTower 구조체의 멤버 구성을 정의함 */
    int id;
    float cooldown; /* 재사용대기시간(cooldown) 저장 공간을 선언함 */
} GameTower;
typedef struct GameAnimalActor {
    int id, facing; /* 식별자(id)·facing 저장 공간을 선언함 */
    GamePoint position, goal;
    float remaining, walk_distance; /* 남은량(remaining)·걷기 거리(walk_distance) 저장 공간을 선언함 */
} GameAnimalActor;

typedef struct GameEffect {
    int id, category, skin, hp, max_hp, facing, seen, dead, attack_tick, owner, visual_biome; /* 식별자(id)·분류(category)·skin·체력(hp)·최대체력(max_hp)·facing·seen·dead·공격력 틱(attack_tick)·owner·visual 바이옴(visual_bio… 저장 공간을 선언함 */
    GamePoint position;
    float hurt_started, hurt_until, bar_until, death_started, attack_started; /* hurt_started·hurt_until·bar_until·사망 started(death_started)·공격력 started(attack_started) 저장 공간을 선언함 */
} GameEffect;
typedef struct GameHitFx {
    GamePoint position; /* 이동 좌표(position) 저장 공간을 선언함 */
    float started, angle;
    int style, active; /* style·활성여부(active) 저장 공간을 선언함 */
} GameHitFx;
typedef void (*GameEventFn)(void *context, const CoreEventView *event);
typedef struct GameSession { /* GameSession 구조체의 멤버 구성을 정의함 */
    CoreWorld *world;
    CoreDefs *defs;
    int defs_borrowed; /* 정의묶음 borrowed(defs_borrowed) 저장 공간을 선언함 */
    CoreConfigView config;
    CoreSummaryView summary;
    CoreBuildingDefView building_defs[CORE_BLD_COUNT]; /* building_defs[CORE_BLD_COUNT] 저장 공간을 선언함 */
    CoreBuildingView *buildings;
    CoreVillagerView *villagers;
    int building_count, building_capacity, villager_count, villager_capacity; /* 건물수(building_count)·건물 용량(building_capacity)·주민수(villager_count)·주민 용량(villager_capacity) 저장 공간을 선언함 */
    uint8_t *terrain, *roads, *cost, *enemy_cost;
    int enemy_cost_revision;
    CoreExpansionTileView *exp_tiles; /* 타일 정보(exp_tiles) 저장 공간을 선언함 */
    uint8_t *visibility;
    CoreAnimalView animals[CORE_EXP_MAX_ANIMALS];
    GameAnimalActor animal_actors[CORE_EXP_MAX_ANIMALS]; /* animal_actors[CORE_EXP_MAX_ANIMALS] 저장 공간을 선언함 */
    int animal_count, ruleset, exp_tick;
    CoreWanderingMerchantView wandering, wandering_previous;
    CoreBoatView boats[CORE_EXP_MAX_BOATS], boats_previous[CORE_EXP_MAX_BOATS]; /* boats[CORE_EXP_MAX_BOATS]·boats_previous[CORE_EXP_MAX_BOATS] 저장 공간을 선언함 */
    int boat_count, boat_previous_count;
    int cells, grid_revision;
    GameActor *actors; /* actors 저장 공간을 선언함 */
    int actor_count, actor_capacity;
    GamePathfinder finder;
    CoreRaidView raid; /* 습격(raid) 저장 공간을 선언함 */
    CoreDragonRaidView dragon;
    CorePestView pests[CORE_MAX_PESTS];
    GameAnimalActor pest_actors[CORE_MAX_PESTS]; /* pest_actors[CORE_MAX_PESTS] 저장 공간을 선언함 */
    CorePestSummaryView pest_summary;
    int pest_count;
    CoreWyvernView wyverns[CORE_MAX_WYVERNS]; /* wyverns[CORE_MAX_WYVERNS] 저장 공간을 선언함 */
    CoreBattleShotView battle_shots[CORE_BATTLE_SHOTS];
    int wyvern_count, battle_shot_count;
    GameEnemy *enemies; /* 적목록(enemies) 저장 공간을 선언함 */
    int enemy_count, enemy_capacity, raid_id;
    int alarm_seen_id;
    float dispatch_delay; /* 실행 delay(dispatch_delay) 저장 공간을 선언함 */
    GameTower *towers;
    int tower_count, tower_capacity;
    GameProjectile projectiles[GAME_MAX_PROJECTILES]; /* projectiles[GAME_MAX_PROJECTILES] 저장 공간을 선언함 */
    int projectile_count;
    float tick_minutes;
    int last_error; /* 마지막값 오류(last_error) 저장 공간을 선언함 */
    unsigned long steps, arrivals, shots, kills, barrier_hits, loots;
    GameEventFn on_event;
    void *event_context; /* 사건 문맥(event_context) 저장 공간을 선언함 */
    GameEffect effects[2048];
    GameHitFx hit_fx[160];
    int hit_cursor; /* hit 커서(hit_cursor) 저장 공간을 선언함 */
    int effect_revision;
    float visual_time; /* visual 시간(visual_time) 저장 공간을 선언함 */
} GameSession;

int game_session_init(GameSession *s, const char *data_dir); /* game_session_init: 그래픽과 콘솔이 공유하는 게임 세션을 생성함 */
int game_session_init_shared(GameSession *s, const CoreDefs *defs); /* game_session_init_shared 함수의 인자·반환형을 선언함 */
void game_session_free(GameSession *s); /* game_session_free: 세션 소유 객체와 월드를 해제함 */
int game_session_new(GameSession *s, const char *name, int seed, int difficulty); /* game_session_new: 설정에 맞는 새 월드와 실행 세션을 생성함 */
int game_session_load(GameSession *s, const char *path, int *error_line); /* game_session_load 함수의 인자·반환형을 선언함 */
int game_session_checkpoint(GameSession *s, int restore); /* game_session_checkpoint 함수의 인자·반환형을 선언함 */
int game_session_refresh(GameSession *s); /* game_session_refresh: 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
/* 게임 속 분 단위. 프레임과 무관하게 최대 2분씩 잘라 이동·전투를 풉니다. */
int game_session_step(GameSession *s, float minutes); /* game_session_step: 입력 경과 시간만큼 고정 틱과 이동·전투를 진행함 */
void game_session_events(GameSession *s); /* game_session_events 함수의 인자·반환형을 선언함 */
CoreBuildingView *game_building(GameSession *s, int id); /* game_building 함수의 인자·반환형을 선언함 */
CoreVillagerView *game_villager(GameSession *s, int id); /* game_villager 함수의 인자·반환형을 선언함 */
GameActor *game_actor(GameSession *s, int id); /* game_actor 함수의 인자·반환형을 선언함 */
GameEnemy *game_enemy(GameSession *s, int id); /* game_enemy 함수의 인자·반환형을 선언함 */
int game_building_at(const GameSession *s, int x, int y); /* game_building_at 함수의 인자·반환형을 선언함 */
float game_distance(GamePoint a, GamePoint b); /* game_distance: 실제 이동 좌표 사이의 거리를 구함 */
int game_actor_plan(GameSession *s, GameActor *actor, int x, int y, int enemy); /* game_actor_plan 함수의 인자·반환형을 선언함 */
int game_actor_walk(GameSession *s, GameActor *actor, float tiles, int enemy, int *barrier_id); /* game_actor_walk 함수의 인자·반환형을 선언함 */
void game_combat_clear(GameSession *s); /* game_combat_clear 함수의 인자·반환형을 선언함 */
int game_combat_sync(GameSession *s); /* game_combat_sync 함수의 인자·반환형을 선언함 */
void game_combat_step(GameSession *s, float minutes); /* game_combat_step 함수의 인자·반환형을 선언함 */
typedef struct GamePersonCombat {
    int damage, range, cooldown; /* 피해량(damage)·사거리(range)·재사용대기시간(cooldown) 저장 공간을 선언함 */
} GamePersonCombat;
GamePersonCombat game_person_combat(const CoreVillagerView *person, int workplace_type); /* game_person_combat 함수의 인자·반환형을 선언함 */
int game_enemy_damage(const GameSession *s, const GameEnemy *enemy, const CoreBuildingView *target); /* game_enemy_damage 함수의 인자·반환형을 선언함 */
GameEffect *game_effect(GameSession *s, int category, int id); /* game_effect 함수의 인자·반환형을 선언함 */
void game_effects_sync(GameSession *s); /* game_effects_sync 함수의 인자·반환형을 선언함 */
void game_effects_event(GameSession *s, const CoreEventView *event); /* game_effects_event 함수의 인자·반환형을 선언함 */
void game_hit_fx(GameSession *s, GamePoint position, int style); /* game_hit_fx 함수의 인자·반환형을 선언함 */
void game_hit_fx_direction(GameSession *s, GamePoint origin, GamePoint position, int style); /* game_hit_fx_direction 함수의 인자·반환형을 선언함 */
int game_hit_style(int source); /* game_hit_style 함수의 인자·반환형을 선언함 */
#endif
