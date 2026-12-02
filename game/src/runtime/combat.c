/* combat.c — 적·경비병·감시탑·투사체. 규칙의 적용은 반드시 공개 보고 API를 거칩니다. */
#include "session.h"
#include "sprite_layout.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

enum { TARGET_NONE = 0, TARGET_ENEMY = 1, TARGET_BUILDING = 2, TARGET_VILLAGER = 3, TARGET_ANIMAL = 4, /* 열거형의 멤버 구성을 정의함 */
       TARGET_WYVERN = 5, TARGET_DRAGON = 6 };
static int researched(const GameSession *s, int index) { /* researched 함수의 처리 범위를 정의함 */
    CoreResearchView view; /* 조회정보(view) 저장 공간을 선언함 */
    return core_get_research(s->world, index, &view) == CORE_OK && view.state == CORE_RSTATE_DONE;
}
void game_combat_clear(GameSession *s) { /* 교전 처리를 초기화함 */
    int i;
    for (i = 0; i < s->enemy_count; i++)
        game_path_free(&s->enemies[i].actor.path); /* 이동경로 처리를 해제함 (game_path_free) */
    s->enemy_count = 0;
    s->projectile_count = 0;
    s->raid_id = 0; /* s의 습격 식별자(raid_id): 0 저장 */
    s->tower_count = 0;
    memset(&s->raid, 0, sizeof(s->raid)); /* &s의 습격(raid) 메모리를 0으로 채움 */
}
static void spread_entry(GameSession *s, GameEnemy *e, int index) { /* spread_entry 함수의 처리 범위를 정의함 */
    int w = s->summary.map_width, h = s->summary.map_height; /* 너비(w): 초기값으로 s->summary.map_width, h = s->summary.map_height 이용 */
    int vertical = s->raid.spawn_x == 0 || s->raid.spawn_x == w - 1;
    int along = vertical ? s->raid.spawn_y : s->raid.spawn_x;
    for (int attempt = 0; attempt < 25; attempt++) { /* int attempt = 0부터 attempt < 25 동안 반복함 */
        int offset = ((index * 7 + attempt * 5) % 25) - 12;
        int v = along + offset;
        if (v < 1 || v >= (vertical ? h : w) - 1) /* v < 1 || v >= (vertical ? h : w) - 1 조건에 따라 분기함 */
            continue;
        int x = vertical ? s->raid.spawn_x : v, y = vertical ? v : s->raid.spawn_y;
        if (!game_path_cost(s->cost[y * w + x], 1)) /* !game_path_cost(s->cost[y * w + x], 1) 조건에 따라 분기함 */
            continue;
        GamePoint original = e->actor.position;
        e->actor.position = (GamePoint){x + .5f, y + .5f}; /* e->actor.position: (GamePoint){x + .5f, y + .5f} 저장 */
        int keep = game_building_at(s, s->summary.keep_x, s->summary.keep_y);
        CoreBuildingView *manor = game_building(s, keep);
        if (manor && game_actor_plan(s, &e->actor, manor->door_x, manor->door_y, 1) <= 0) { /* manor && game_actor_plan(s, &e->actor, manor->door_x, manor->door_y, 1) <= 0 조건에 따라 분기함 */
            e->actor.position = original;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        e->entry_x = x;
        e->entry_y = y; /* e의 entry 세로좌표(entry_y): 세로좌표(y) 저장 */
        break;
    }
    e->pending_spawn = index > 0; /* e의 대기항목 spawn(pending_spawn): index > 0 저장 */
    e->retarget = index * 4.0f;
}
int game_combat_sync(GameSession *s) { /* 교전 동기화 관련 처리를 수행함 */
    CoreEnemyView *views = NULL;
    int32_t count = 0;
    int i, rc; /* i·rc 저장 공간을 선언함 */
    rc = core_get_raid(s->world, &s->raid);
    if (rc != CORE_OK)
        return rc; /* rc 반환 */
    if (s->raid.id != s->raid_id) {
        CoreRaidView raid = s->raid;
        game_combat_clear(s); /* 교전 처리를 초기화함 (game_combat_clear) */
        for (int k = 0; k < 2048; k++)
            if (s->effects[k].category == 2)
                memset(&s->effects[k], 0, sizeof(s->effects[k])); /* &s->effects[k] 메모리를 0으로 채움 */
        s->raid = raid;
        s->raid_id = raid.id; /* s의 습격 식별자(raid_id): raid의 식별자(id) 저장 */
    }
    if (!s->raid_id)
        return CORE_OK; /* 성공 코드를 반환함 */
    count = s->raid.enemy_count;
    views = malloc((size_t)count * sizeof(*views));
    if (!views) /* 적 정보(views) 중 0 또는 널인 값이 있는지 확인함 */
        return CORE_ERR_OUT_OF_MEMORY;
    if (count > s->enemy_capacity) {
        int capacity = count < 64 ? 64 : count * 2; /* 용량(capacity): 초기값으로 count < 64 ? 64 : count * 2 이용 */
        GameEnemy *grown = realloc(s->enemies, (size_t)capacity * sizeof(*grown));
        if (!grown) {
            free(views); /* 적 정보(views)의 동적 메모리를 해제함 */
            return CORE_ERR_OUT_OF_MEMORY;
        }
        s->enemies = grown; /* s의 적목록(enemies): grown 저장 */
        s->enemy_capacity = capacity;
    }
    rc = core_copy_enemies(s->world, views, count, &count); /* rc: core_copy_enemies 반환값 저장 */
    if (rc != CORE_OK) {
        free(views);
        return rc; /* rc 반환 */
    }
    for (i = 0; i < count; i++) {
        int j; /* j 저장 공간을 선언함 */
        GameEnemy *enemy = NULL;
        for (j = 0; j < s->enemy_count; j++)
            if (s->enemies[j].actor.id == views[i].id) { /* s->enemies[j].actor.id == views[i].id 조건에 따라 분기함 */
                enemy = &s->enemies[j];
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
        if (views[i].state != CORE_ENEMY_ALIVE) {
            if (enemy) /* enemy 조건에 따라 분기함 */
                enemy->hp = 0;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        if (!enemy) {

            enemy = &s->enemies[s->enemy_count++]; /* 적(enemy): &s->enemies[s->enemy_count++] 저장 */
            memset(enemy, 0, sizeof(*enemy));
            rc = core_get_enemy_def(s->world, views[i].type, &enemy->def);
            if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
                free(views);
                return rc; /* rc 반환 */
            }
            enemy->summoner_id = views[i].summoner_id;
            (void)core_expansion_raider_info(views[i].type, &enemy->info); /* raider 정보 처리에 core_expansion_raider_info 함수를 이용함 */
            if (enemy->summoner_id) {
                enemy->def.hp = 40;
                enemy->def.damage = 5; /* enemy->def.damage: 5 저장 */
            }
            enemy->actor.id = views[i].id;
            enemy->hp = enemy->def.hp; /* enemy의 체력(hp): enemy->def.hp 저장 */
            enemy->actor.grid_revision = -1;
            enemy->actor.position = (GamePoint){s->raid.spawn_x + 0.5f, s->raid.spawn_y + 0.5f};
            enemy->entry_x = s->raid.spawn_x; /* enemy의 entry 가로좌표(entry_x): s->raid.spawn_x 저장 */
            enemy->entry_y = s->raid.spawn_y;
            if (!enemy->summoner_id)
                spread_entry(s, enemy, i); /* spread_entry 함수를 호출함 */
            if (enemy->summoner_id) {
                GameEnemy *parent = game_enemy(s, enemy->summoner_id);
                if (parent) /* parent 조건에 따라 분기함 */
                    enemy->actor.position = parent->actor.position;
            }
            const CoreEnemyRuntime *r = &views[i].runtime; /* r: 초기값으로 &views[i].runtime 이용 */
            if (r->valid) {
                enemy->pending_spawn = r->valid == 2;
                enemy->hp = r->hp; /* enemy의 체력(hp): r의 체력(hp) 저장 */
                enemy->actor.position = (GamePoint){r->x_milli / 1000.0f, r->y_milli / 1000.0f};
                enemy->entry_x = r->entry_x;
                enemy->entry_y = r->entry_y; /* enemy의 entry 세로좌표(entry_y): r의 entry 세로좌표(entry_y) 저장 */
                enemy->actor.cooldown = r->cooldown_milli / 1000.0f;
                enemy->special_clock = r->special_milli / 1000.0f;
                enemy->attack_elapsed = r->attack_elapsed_milli / 1000.0f; /* enemy의 공격력 경과량(attack_elapsed): r->attack_elapsed_milli / 1000.0f 저장 */
                enemy->attack_serial = r->attack_serial;
                enemy->attack_applied = r->attack_applied;
                enemy->attack_kind = r->attack_kind; /* enemy의 공격력 종류(attack_kind): r의 공격력 종류(attack_kind) 저장 */
                enemy->attack_target = r->attack_target;
                enemy->attack_to = (GamePoint){r->attack_x_milli / 1000.0f, r->attack_y_milli / 1000.0f};
                enemy->retarget = r->retarget_milli / 1000.0f; /* enemy의 retarget: r->retarget_milli / 1000.0f 저장 */
                enemy->fleeing = r->fleeing;
                enemy->retreat_index = r->retreat_index;
                enemy->inbound_count = r->inbound_count; /* enemy의 inbound 개수(inbound_count): r의 inbound 개수(inbound_count) 저장 */
                memcpy(enemy->inbound, r->inbound, sizeof(enemy->inbound));
                enemy->retreat_started = enemy->fleeing; /* enemy의 퇴각 started(retreat_started): enemy의 fleeing 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    free(views);
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int guard(const CoreVillagerView *v) { /* guard 함수의 처리 범위를 정의함 */
    return v->state == CORE_VS_GUARD_POST && !v->inside_building && v->health > 0; /* v->state == CORE_VS_GUARD_POST && !v->inside_building && v->health > 0 반환 */
}
GamePersonCombat game_person_combat(const CoreVillagerView *v, int type) { /* 주민 교전 관련 처리를 수행함 */
    GamePersonCombat result = {0}; /* 결과(result): 모든 필드를 0으로 초기화함 */
    int hunting = type == CORE_BLD_HUNTER_CAMP || type == CORE_BLD_HUNTING_LODGE;
    if (!v || (!hunting && type != CORE_BLD_BARRACKS && type != CORE_BLD_GARRISON))
        return result; /* 결과(result) 반환 */
    CorePersonCombatView numbers;
    if (core_person_combat(v, type, &numbers, sizeof(numbers)) != CORE_OK)
        return result; /* 결과(result) 반환 */
    result.damage = numbers.damage;
    result.range = numbers.range;
    result.cooldown = numbers.cooldown_minutes; /* result의 재사용대기시간(cooldown): numbers의 재사용대기 게임분(cooldown_minutes) 저장 */
    return result;
}
static int exposed(const CoreVillagerView *v) { /* exposed 함수의 처리 범위를 정의함 */
    return v->health > 0 && !v->inside_building && !v->incoming && v->state != CORE_VS_LEAVING;
}
static GamePoint center(const CoreBuildingView *b) { /* 중심 관련 처리를 수행함 */
    return (GamePoint){b->x + b->w * 0.5f, b->y + b->h * 0.5f};
}
static float building_radius(GamePoint p, const CoreBuildingView *b) { /* 건물 반경 관련 처리를 수행함 */
    int x = (int)p.x, y = (int)p.y, lx = b->x + (b->w - 1) / 2, rx = b->x + b->w / 2,
        ty = b->y + (b->h - 1) / 2, by = b->y + b->h / 2;
    return (float)((x < lx ? lx - x : x > rx ? x - rx : 0) + (y < ty ? ty - y : y > by ? y - by : 0)); /* (float)((x < lx ? lx - x : x > rx ? x - rx : 0) + (y < ty ? ty - y : y > … 반환 */
}
static float building_distance(GamePoint p, const CoreBuildingView *b) { /* 드래곤과 건물 사이의 거리를 구함 */
    float dx = fmaxf(fmaxf(b->x - p.x, 0), p.x - (b->x + b->w)); /* 가로차이(dx): 초기값으로 fmaxf(b->x - p.x, 0)·p.x - (b->x + b->w) 중 큰 값 이용 */
    float dy = fmaxf(fmaxf(b->y - p.y, 0), p.y - (b->y + b->h));
    return sqrtf(dx * dx + dy * dy); /* 단정도 제곱근 반환 */
}
static void hostile_area(GameSession *s, GamePoint p, float radius, int damage, int exclude_kind, /* hostile_area 함수의 처리 범위를 정의함 */
                         int exclude_id, int source_id); /* exclude 식별자(exclude_id)·int source_id) 저장 공간을 선언함 */
static void hurt_enemy(GameSession *s, int id, int damage, int style, GamePoint from) { /* hurt 적 관련 처리를 수행함 */
    GameEnemy *e = game_enemy(s, id);
    if (!e) /* e 중 0 또는 널인 값이 있는지 확인함 */
        return;
    e->hp -= damage;
    game_hit_fx_direction(s, from, e->actor.position, style); /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
    if (e->hp <= 0) {
        e->hp = 0;
        if (e->info.ability == 9 && !e->summoner_id) /* e->info.ability == 9 && !e->summoner_id 조건에 따라 분기함 */
            hostile_area(s, e->actor.position, 1.5f, 10, TARGET_NONE, 0, e->actor.id);
        if (core_report_enemy_killed_at(s->world, s->raid_id, id, (int)lroundf(e->actor.position.x * 1000),
                                        (int)lroundf(e->actor.position.y * 1000)) == CORE_OK) /* if의 조건식에 (int)lroundf(e->actor.position.y * 1000)) == CORE_OK) 항목을 결합함 */
            s->kills++; /* s의 kills를 1 증가시킴 */
    }
}
static void impact(GameSession *s, const GameProjectile *p) { /* impact 함수의 처리 범위를 정의함 */
    if (p->target_kind != TARGET_ANIMAL && p->raid_id != s->raid_id)
        return;
    if (p->target_kind == TARGET_ENEMY) { /* p->target_kind == TARGET_ENEMY 조건에 따라 분기함 */
        GameEnemy *e = game_enemy(s, p->target_id);
        GamePoint where = e ? e->actor.position : p->to;
        int i; /* i 저장 공간을 선언함 */
        if (e) {
            e->incoming -= p->damage;
            if (e->incoming < 0) /* e->incoming < 0 조건으로 합류 대기·이탈 여부를 구분함 */
                e->incoming = 0;
        }
        hurt_enemy(s, p->target_id, p->damage, game_hit_style(p->source_type), p->from); /* hurt 적 처리에 hurt_enemy 함수를 이용함 */
        if (p->radius > 0)
            for (i = 0; i < s->enemy_count; i++)
                if (s->enemies[i].actor.id != p->target_id && s->enemies[i].hp > 0 && /* s->enemies[i].actor.id != p->target_id && s->enemies[i].hp > 0 && 조건에 따라 분기함 */
                    game_distance(where, s->enemies[i].actor.position) <= p->radius)
                    hurt_enemy(s, s->enemies[i].actor.id, p->damage, game_hit_style(p->source_type), p->from);
    } else if (p->target_kind == TARGET_BUILDING) { /* 앞 조건이 아니면 p->target_kind == TARGET_BUILDING 조건에 따라 분기함 */
        CoreBuildingView *b = game_building(s, p->target_id);
        int hit = core_expansion_building_hit(s->world, p->target_id, p->damage, 1, p->source_id);
        if (hit == CORE_OK && b && b->hp > 0) /* hit == CORE_OK && b && b->hp > 0 조건에 따라 분기함 */
            game_hit_fx_direction(s, p->from, center(b), game_hit_style(p->source_type));
        if (p->radius > 0 && p->source_type == 27)
            hostile_area(s, p->to, p->radius, p->damage, TARGET_BUILDING, p->target_id, p->source_id); /* hostile_area 함수를 호출함 */
    } else if (p->target_kind == TARGET_VILLAGER) {
        int applied = core_expansion_person_hit(s->world, p->target_id, p->damage, 1, p->source_id);
        if (applied == CORE_OK) { /* applied == CORE_OK 조건에 따라 분기함 */
            GameActor *a = game_actor(s, p->target_id);
            if (a)
                game_hit_fx_direction(s, p->from, a->position, game_hit_style(p->source_type)); /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
        }
        if (applied == CORE_OK && p->source_type == 21)
            (void)core_expansion_slow(s->world, p->target_id); /* core_expansion_slow 함수를 호출함 */
        if (p->radius > 0 && p->source_type == 27)
            hostile_area(s, p->to, p->radius, p->damage, TARGET_VILLAGER, p->target_id, p->source_id);
    } else if (p->target_kind == TARGET_ANIMAL) { /* 앞 조건이 아니면 p->target_kind == TARGET_ANIMAL 조건에 따라 분기함 */
        int i;
        if (core_expansion_hit_animal(s->world, p->target_id, p->damage, p->source_type >= 100 ? 1 : 2,
                                      p->source_id) == CORE_OK) /* if의 조건식에 p->source_id) == CORE_OK) 항목을 결합함 */
            for (i = 0; i < s->animal_count; i++)
                if (s->animals[i].id == p->target_id) {
                    game_hit_fx_direction( /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
                        s, p->from,
                        (GamePoint){s->animals[i].x_milli / 1000.0f, s->animals[i].y_milli / 1000.0f},
                        game_hit_style(p->source_type)); /* style 처리를 타격함 (game_hit_style) */
                    s->animals[i].hp -= p->damage;
                    if (s->animals[i].hp <= 0)
                        s->animals[i].alive = 0; /* s->animals[i].alive: 0 저장 */
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static void fire(GameSession *s, GamePoint from, GamePoint to, int kind, int id, int damage, float radius, /* 불꽃 관련 처리를 수행함 */
                 int source, int source_id) {
    GameProjectile p = {0}; /* 이동 좌표(p): 모든 필드를 0으로 초기화함 */
    p.source_type = source;
    p.source_id = source_id;
    p.from = from; /* p의 이동 좌표(from): 이동 좌표(from) 저장 */
    p.to = to;
    p.elapsed = 0;
    p.duration = fmaxf(0.5f, game_distance(from, to)); /* p의 기간(duration): 0.5f·game_distance(from, to) 중 큰 값 저장 */
    p.raid_id = s->raid_id;
    p.target_kind = kind;
    p.target_id = id; /* p의 목표식별자(target_id): 식별자(id) 저장 */
    p.damage = damage;
    p.radius = radius;
    if (s->projectile_count == GAME_MAX_PROJECTILES) { /* s->projectile_count == GAME_MAX_PROJECTILES 조건에 따라 분기함 */
        impact(s, &p);
        return; /* 현재 함수 처리를 끝냄 */
    }
    s->projectiles[s->projectile_count++] = p;
    s->shots++; /* s의 발사체목록(shots)를 1 증가시킴 */
    if (kind == TARGET_ENEMY) {
        GameEnemy *e = game_enemy(s, id);
        if (e) /* e 조건에 따라 분기함 */
            e->incoming += damage; /* e의 합류대기(incoming): 피해량(damage) 더함 */
    }
}
static void projectiles_step(GameSession *s, float minutes) { /* projectiles 단계 관련 처리를 수행함 */
    int i = 0;
    while (i < s->projectile_count) {
        GameProjectile *p = &s->projectiles[i]; /* 이동 좌표(p): 초기값으로 &s->projectiles[i] 이용 */
        p->elapsed += minutes;
        if (p->elapsed >= p->duration) {
            GameProjectile finished = *p; /* finished: 초기값으로 이동 좌표(p) 이용 */
            s->projectiles[i] = s->projectiles[--s->projectile_count];
            impact(s, &finished);
        } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            i++; /* i를 1 증가시킴 */
    }
}
static GameEnemy *nearest_enemy(GameSession *s, GamePoint position, float range, int incoming, /* 최근접대상 적 관련 처리를 수행함 */
                                const CoreBuildingView *source) {
    GameEnemy *best = NULL;
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->enemy_count; i++) {
        GameEnemy *e = &s->enemies[i];
        float distance; /* 거리(distance) 저장 공간을 선언함 */
        if (e->hp <= 0 || e->pending_spawn || (incoming && e->incoming >= e->hp))
            continue;
        if (s->visibility) { /* s->visibility 조건에 따라 분기함 */
            int x = (int)e->actor.position.x, y = (int)e->actor.position.y;
            if (x < 0 || y < 0 || x >= s->summary.map_width || y >= s->summary.map_height ||
                s->visibility[y * s->summary.map_width + x] < 2) /* if의 조건식에 s->visibility[y * s->summary.map_width + x] < 2) 항목을 결합함 */
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        distance =
            source ? building_radius(e->actor.position, source) : game_distance(position, e->actor.position); /* distance의 초기값·계산식을 이어 구성함 */
        if (distance <= range) {
            range = distance;
            best = e; /* 최선값(best): e 저장 */
        }
    }
    return best; /* 최선값(best) 반환 */
}
static CoreAnimalView *nearest_animal(GameSession *s, GamePoint position, float range, /* 최근접대상 동물 관련 처리를 수행함 */
                                      const CoreBuildingView *source) { /* nearest_animal 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    CoreAnimalView *best = NULL;
    int i;
    if (!s->visibility) /* s의 가시도(visibility) 값이 비어 있는지 확인함 */
        return NULL;
    for (i = 0; i < s->animal_count; i++) {
        CoreAnimalView *a = &s->animals[i]; /* 동물(a): 초기값으로 &s->animals[i] 이용 */
        int x = a->x_milli / 1000, y = a->y_milli / 1000;
        float distance;
        CoreAnimalInfo species; /* 동물종 정보(species) 저장 공간을 선언함 */
        core_expansion_animal_info(a->kind, &species);
        if (!a->alive || a->owner || (species.behavior != 2 && a->threat_until_tick <= s->summary.tick) ||
            s->visibility[y * s->summary.map_width + x] < 2) /* if의 조건식에 s->visibility[y * s->summary.map_width + x] < 2) 항목을 결합함 */
            continue;
        GamePoint point = {a->x_milli / 1000.0f, a->y_milli / 1000.0f};
        distance = source ? building_radius(point, source) : game_distance(position, point); /* 거리(distance): source ? building_radius(point, source) : game_distance(position, point) 저장 */
        if (distance <= range) {
            best = a;
            range = distance; /* 사거리(range): 거리(distance) 저장 */
        }
    }
    return best; /* 동물(best) 반환 */
}
static GameTower *tower_state(GameSession *s, int id) { /* 탑 상태 관련 처리를 수행함 */
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->tower_count; i++)
        if (s->towers[i].id == id)
            return &s->towers[i]; /* &s->towers[i] 반환 */
    if (s->tower_count == s->tower_capacity) {
        int cap = s->tower_capacity ? s->tower_capacity * 2 : 32;
        GameTower *p = (GameTower *)realloc(s->towers, (size_t)cap * sizeof(*p)); /* 이동 좌표(p): 초기값으로 크기를 바꾼 메모리 포인터 이용 */
        if (!p) {
            s->last_error = CORE_ERR_OUT_OF_MEMORY;
            return NULL; /* 널 포인터 반환 */
        }
        s->towers = p;
        s->tower_capacity = cap; /* s의 탑 용량(tower_capacity): cap 저장 */
    }
    s->towers[s->tower_count] = (GameTower){id, 0};
    return &s->towers[s->tower_count++]; /* &s->towers[s->tower_count++] 반환 */
}
static CoreAnimalView *hunt_target(GameSession *s, const CoreVillagerView *v, const CoreBuildingView *base, /* hunt 목표 관련 처리를 수행함 */
                                   GamePoint position, float range) { /* hunt_target 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    CoreAnimalView *best = NULL;
    float nearest = range;
    for (int i = 0; i < s->animal_count; i++) { /* int i = 0부터 i < s->animal_count 동안 반복함 */
        CoreAnimalView *a = &s->animals[i];
        CoreAnimalInfo info;
        core_expansion_animal_info(a->kind, &info); /* 동물종의 이름·생태·전투 기본값을 조회함 */
        if (!a->alive || a->owner)
            continue;
        if (v && abs(a->x_milli / 1000 - (int)position.x) + abs(a->y_milli / 1000 - (int)position.y) > 4) /* v && abs(a->x_milli / 1000 - (int)position.x) + abs(a->y_milli / 1000 - (int)position.y) > 4 조건에 따라 분기함 */
            continue;
        float distance = game_distance(position, (GamePoint){a->x_milli / 1000.0f, a->y_milli / 1000.0f});
        float radius = base->type == CORE_BLD_HUNTER_CAMP ? 8.0f : 15.0f; /* 반경(radius): 초기값으로 base->type == CORE_BLD_HUNTER_CAMP ? 8.0f : 15.0f 이용 */
        if (building_radius((GamePoint){a->x_milli / 1000.0f, a->y_milli / 1000.0f}, base) > radius)
            continue;
        if (base->type == CORE_BLD_HUNTER_CAMP && info.biomass > 4 && /* base->type == CORE_BLD_HUNTER_CAMP && info.biomass > 4 && 조건에 따라 분기함 */
            a->attacker_id != (v ? v->id : base->id))
            continue;
        int cell = a->y_milli / 1000 * s->summary.map_width + a->x_milli / 1000; /* 칸(cell): 초기값으로 a->y_milli / 1000 * s->summary.map_width + a->x_milli / 1000 이용 */
        if (s->visibility && s->visibility[cell] < 2)
            continue;
        if (distance <= nearest) { /* distance <= nearest 조건에 따라 분기함 */
            nearest = distance;
            best = a; /* 동물(best): 동물(a) 저장 */
        }
    }
    return best; /* 동물(best) 반환 */
}
static CoreWyvernView *nearest_wyvern(GameSession *s, GamePoint position, float range) { /* 최근접대상 와이번 관련 처리를 수행함 */
    CoreWyvernView *found = NULL; /* 발견여부(found): 초기값으로 널 포인터 이용 */
    for (int i = 0; i < s->wyvern_count; i++) {
        CoreWyvernView *v = &s->wyverns[i];
        if (!v->alive) continue; /* !v->alive이면 이번 항목을 건너뜀 */
        int x = v->x_milli / 1000, y = v->y_milli / 1000;
        if (x < 0 || y < 0 || x >= s->summary.map_width || y >= s->summary.map_height ||
            (s->visibility && s->visibility[y * s->summary.map_width + x] < 2)) continue; /* if의 조건식에 (s->visibility && s->visibility[y * s->summary.map_width + x] < 2)) contin… 항목을 결합함 */
        float distance = game_distance(position, (GamePoint){v->x_milli / 1000.0f, v->y_milli / 1000.0f});
        if (distance <= range) { found = v; range = distance; } /* distance <= range 조건에 따라 분기함 */
    }
    return found; /* 발견여부(found) 반환 */
}
static int tower_battle_target(GameSession *s, CoreBuildingView *b, int range) { /* 탑 전투 목표 관련 처리를 수행함 */
    if (s->dragon.state != CORE_DRAGON_ACTIVE) /* s->dragon.state != CORE_DRAGON_ACTIVE 조건에 따라 분기함 */
        return 0;
    GamePoint from = center(b);
    CoreWyvernView *wyvern = nearest_wyvern(s, from, (float)range); /* 와이번(wyvern): 초기값으로 nearest_wyvern 반환값 이용 */
    int target = CORE_BATTLE_WYVERN, id = wyvern ? wyvern->id : 0;
    float ground = wyvern ? game_distance(from, (GamePoint){wyvern->x_milli / 1000.0f, wyvern->y_milli / 1000.0f})
                          : 1e9f; /* float ground의 초기값·계산식을 이어 구성함 */
    float air = game_distance(from, (GamePoint){s->dragon.x_milli / 1000.0f, s->dragon.y_milli / 1000.0f});
    if (core_battle_dragon_targetable(s->world, CORE_BATTLE_BUILDING, b->id) == 1 && air <= range && air <= ground) {
        target = CORE_BATTLE_DRAGON; /* 목표(target): 코어 전투 드래곤(CORE_BATTLE_DRAGON) 저장 */
        id = CORE_DRAGON_ENTITY_ID;
    }
    if (!id || core_battle_attack(s->world, CORE_BATTLE_BUILDING, b->id, target, id) != CORE_OK) /* !id || core_battle_attack(s->world, CORE_BATTLE_BUILDING, b->id, target, id) != CORE_OK 조건에 따라 분기함 */
        return 0;
    s->shots++;
    return 1; /* 1 반환 */
}
static void towers_step(GameSession *s, float minutes) { /* 방어탑 단계 관련 처리를 수행함 */
    for (int i = 0; i < s->building_count; i++) { /* int i = 0부터 i < s->building_count 동안 반복함 */
        CoreBuildingView *b = &s->buildings[i];
        CoreBuildingDefView *d = &s->building_defs[b->type];
        int manor = b->type == CORE_BLD_KEEP; /* 영주관 여부(manor): 초기값으로 b->type == CORE_BLD_KEEP 이용 */
        int hunting = (b->type == CORE_BLD_HUNTER_CAMP || b->type == CORE_BLD_HUNTING_LODGE);
        if (b->state != CORE_BSTATE_ACTIVE)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (!manor && (!b->working_now || (!hunting && d->category != CORE_CAT_TOWERS)))
            continue;
        CoreKeepStatsView keep_stats = {0}; /* 영주관 능력치목록(keep_stats): 모든 필드를 0으로 초기화함 */
        if (manor)
            (void)core_get_effective_keep_stats(s->world, &keep_stats, sizeof(keep_stats));
        int damage = manor     ? keep_stats.attack /* 피해량(damage): 초기값으로 manor ? keep_stats.attack 이용 */
                     : hunting ? (b->type == CORE_BLD_HUNTER_CAMP ? 2 : 4)
                               : d->attack;
        int range = manor     ? keep_stats.range /* 사거리(range): 초기값으로 manor ? keep_stats.range 이용 */
                    : hunting ? (b->type == CORE_BLD_HUNTER_CAMP ? 3 : 4)
                              : d->attack_range;
        int cooldown = manor     ? keep_stats.cooldown_minutes /* 재사용대기시간(cooldown): 초기값으로 manor ? keep_stats.cooldown_minutes 이용 */
                       : hunting ? (b->type == CORE_BLD_HUNTER_CAMP ? 30 : 25)
                                 : d->attack_cooldown;
        GameTower *state = tower_state(s, b->id); /* 상태(state): 초기값으로 tower_state 반환값 이용 */
        if (!state)
            return;
        state->cooldown = fmaxf(0, state->cooldown) - minutes; /* state의 재사용대기시간(cooldown): fmaxf(0, state->cooldown) - minutes 저장 */
        if (state->cooldown > 0)
            continue;
        if (!hunting && tower_battle_target(s, b, range)) { /* !hunting && tower_battle_target(s, b, range) 조건에 따라 분기함 */
            state->cooldown += cooldown;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        GameEnemy *enemy = hunting ? NULL : nearest_enemy(s, center(b), (float)range, 1, b);
        CoreAnimalView *animal = enemy     ? NULL /* 동물(animal): 초기값으로 enemy ? NULL 이용 */
                                 : hunting ? hunt_target(s, NULL, b, center(b), (float)range)
                                           : nearest_animal(s, center(b), (float)range, b);
        if (!enemy && !animal) /* !enemy && !animal 조건에 따라 분기함 */
            continue;
        if (!hunting && core_expansion_fire(s->world, b->id) != CORE_OK)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        state->cooldown += cooldown;
        if (enemy)
            fire(s, center(b), enemy->actor.position, TARGET_ENEMY, enemy->actor.id, damage, /* 불꽃 처리에 fire 함수를 이용함 */
                 b->type == CORE_BLD_CANNON_TOWER ? 1.0f : 0, 100 + b->type, b->id);
        else
            fire(s, center(b), (GamePoint){animal->x_milli / 1000.0f, animal->y_milli / 1000.0f}, /* 불꽃 처리에 fire 함수를 이용함 */
                 TARGET_ANIMAL, animal->id, damage, 0, 100 + b->type, b->id); /* TARGET_ANIMAL, animal->id, damage, 0, 100 + b->type, b->id) 열거 항목을 정의함 */
    }
}
static void guards_step(GameSession *s, float minutes) { /* guards 단계 관련 처리를 수행함 */
    for (int i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i];
        CoreBuildingView *base = game_building(s, v->workplace_id); /* 건물 조회값(base): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
        GameActor *a = game_actor(s, v->id);
        if (a)
            a->cooldown = fmaxf(0, a->cooldown) - minutes; /* a의 재사용대기시간(cooldown): fmaxf(0, a->cooldown) - minutes 저장 */
        if (!a || !base || !guard(v) || v->mission == CORE_MISSION_RETURN) {
            if (a) {
                a->chasing = 0; /* a의 chasing: 0 저장 */
                a->attack_serial = 0;
                a->attack_applied = 1;
                a->attack_elapsed = 4.8f; /* a의 공격력 경과량(attack_elapsed): 4.8f 저장 */
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        int hunting = base->type == CORE_BLD_HUNTER_CAMP || base->type == CORE_BLD_HUNTING_LODGE;
        if (!hunting && base->type != CORE_BLD_BARRACKS && base->type != CORE_BLD_GARRISON) /* !hunting && base->type != CORE_BLD_BARRACKS && base->type != CORE_BLD_GARRISON 조건에 따라 분기함 */
            continue;
        if (!a->outfit) {
            a->chasing = 0; /* a의 chasing: 0 저장 */
            continue;
        }
        GamePersonCombat stats = game_person_combat(v, base->type); /* 능력치목록(stats): 초기값으로 game_person_combat 반환값 이용 */
        float sight = 4.0f, range = (float)stats.range;
        if (a->attack_serial && a->attack_elapsed < 4.8f) {
            a->attack_elapsed += minutes; /* a의 공격력 경과량(attack_elapsed): 게임분(minutes) 더함 */
            if (!a->attack_applied && a->attack_elapsed >= 2.4f) {
                a->attack_applied = 1;
                int damage = stats.damage; /* 피해량(damage): 초기값으로 stats의 피해량(damage) 이용 */
                if (a->attack_kind == TARGET_ENEMY) {
                    GameEnemy *e = game_enemy(s, a->attack_target);
                    if (e && e->hp > 0 && game_distance(a->position, e->actor.position) <= range) /* e && e->hp > 0 && game_distance(a->position, e->actor.position) <= range 조건에 따라 분기함 */
                        hurt_enemy(s, e->actor.id, damage, 0, a->position);
                } else if (a->attack_kind == TARGET_WYVERN) {
                    for (int j = 0; j < s->wyvern_count; j++) /* int j = 0부터 j < s->wyvern_count 동안 반복함 */
                        if (s->wyverns[j].id == a->attack_target) {
                            GamePoint to = {s->wyverns[j].x_milli / 1000.0f, s->wyverns[j].y_milli / 1000.0f};
                            if (game_distance(a->position, to) <= range) /* game_distance(a->position, to) <= range 조건에 따라 분기함 */
                                game_hit_fx_direction(s, a->position, to, 0);
                            break; /* 현재 반복 또는 선택 분기를 종료함 */
                        }
                } else
                    for (int j = 0; j < s->animal_count; j++) { /* int j = 0부터 j < s->animal_count 동안 반복함 */
                        CoreAnimalView *animal = &s->animals[j];
                        if (animal->id != a->attack_target || !animal->alive)
                            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                        GamePoint to = {animal->x_milli / 1000.0f, animal->y_milli / 1000.0f};
                        if (game_distance(a->position, to) <= range) {
                            if (hunting) /* hunting 조건에 따라 분기함 */
                                fire(s, a->position, to, TARGET_ANIMAL, animal->id, damage, 0, 50, v->id);
                            else if (core_expansion_hit_animal(s->world, animal->id, damage, 2, v->id) ==
                                     CORE_OK) /* fire 호출의 후속 인자를 지정함: CORE_OK) */
                                game_hit_fx_direction(s, a->position, to, 0);
                        }
                        break; /* 현재 반복 또는 선택 분기를 종료함 */
                    }
            }
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        GameEnemy *enemy = hunting ? NULL : nearest_enemy(s, a->position, 1e9f, 0, NULL);
        CoreWyvernView *wyvern = hunting || enemy || s->dragon.state != CORE_DRAGON_ACTIVE /* 와이번(wyvern): 초기값으로 hunting || enemy || s->dragon.state != CORE_DRAGON_ACTIVE 이용 */
                                    ? NULL : nearest_wyvern(s, a->position, 1e9f);
        int dragon = !hunting && !enemy && !wyvern &&
                     core_battle_dragon_targetable(s->world, CORE_BATTLE_RESIDENT, v->id) == 1; /* 현재 공중·지상 상태에서 드래곤을 공격할 수 있는지 확인함 */
        CoreAnimalView *animal = enemy || wyvern || dragon ? NULL
                                 : hunting ? hunt_target(s, v, base, a->position, sight)
                                           : nearest_animal(s, a->position, sight, NULL); /* CoreAnimalView *animal의 초기값·계산식을 이어 구성함 */
        GamePoint goal = dragon ? (GamePoint){s->dragon.x_milli / 1000.0f, s->dragon.y_milli / 1000.0f}
                         : enemy    ? enemy->actor.position
                         : wyvern ? (GamePoint){wyvern->x_milli / 1000.0f, wyvern->y_milli / 1000.0f} /* GamePoint goal의 초기값·계산식을 이어 구성함 */
                         : animal ? (GamePoint){animal->x_milli / 1000.0f, animal->y_milli / 1000.0f}
                                  : (GamePoint){v->target_x + .5f, v->target_y + .5f};
        int kind = dragon ? TARGET_DRAGON : enemy    ? TARGET_ENEMY /* 종류(kind): 초기값으로 dragon ? TARGET_DRAGON : enemy ? TARGET_ENEMY 이용 */
                   : wyvern ? TARGET_WYVERN
                   : animal ? TARGET_ANIMAL
                            : TARGET_NONE, /* int kind의 초기값·계산식을 이어 구성함 */
            id = dragon ? CORE_DRAGON_ENTITY_ID : enemy    ? enemy->actor.id
                 : wyvern ? wyvern->id
                 : animal ? animal->id /* id의 초기값·계산식을 이어 구성함 */
                          : 0;
        if (!kind || (!hunting && s->dispatch_delay > 0)) {
            a->chasing = 0; /* a의 chasing: 0 저장 */
            continue;
        }
        a->chasing = 1; /* a의 chasing: 1 저장 */
        a->facing = game_walk_facing(goal.x - a->position.x, goal.y - a->position.y, a->facing);
        if (game_distance(a->position, goal) <= range) {
            if (a->cooldown <= 0) { /* a->cooldown <= 0 조건에 따라 분기함 */
                if (kind == TARGET_WYVERN &&
                    core_battle_attack(s->world, CORE_BATTLE_RESIDENT, v->id, CORE_BATTLE_WYVERN, id) != CORE_OK)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                if (kind == TARGET_DRAGON &&
                    core_battle_attack(s->world, CORE_BATTLE_RESIDENT, v->id, CORE_BATTLE_DRAGON, id) != CORE_OK)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                a->cooldown += (float)stats.cooldown;
                a->attack_serial++;
                a->attack_elapsed = 0; /* a의 공격력 경과량(attack_elapsed): 0 저장 */
                a->attack_applied = 0;
                a->attack_kind = kind;
                a->attack_target = id; /* a의 공격력 목표(attack_target): 식별자(id) 저장 */
            }
        } else {
            int barrier; /* barrier 저장 공간을 선언함 */
            if (a->target_x != (int)goal.x || a->target_y != (int)goal.y ||
                a->grid_revision != s->grid_revision || !a->path.count)
                (void)game_actor_plan(s, a, (int)goal.x, (int)goal.y, 0); /* actor 계획 처리에 game_actor_plan 함수를 이용함 */
            (void)game_actor_walk(s, a, minutes * v->walk_speed / 1000.0f / s->config.minutes_per_tick, 0,
                                  &barrier);
            (void)core_expansion_report_position(s->world, v->id, (int)(a->position.x * 1000), /* 보고서 위치 처리에 core_expansion_report_position 함수를 이용함 */
                                                 (int)(a->position.y * 1000)); /* core_expansion_report_position 호출의 후속 인자를 지정함: (int)(a->position.y * 1000)) */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

static int target_valid(GameSession *s, const GameEnemy *e) { /* 목표 유효성 관련 처리를 수행함 */
    if (e->target_kind == TARGET_VILLAGER) {
        CoreVillagerView *v = game_villager(s, e->target_id); /* 주민 조회값(v): 초기값으로 game_villager 반환값 이용 */
        return v && exposed(v);
    }
    if (e->target_kind == TARGET_BUILDING) { /* e->target_kind == TARGET_BUILDING 조건에 따라 분기함 */
        CoreBuildingView *b = game_building(s, e->target_id);
        return b && b->hp > 0 && b->state == CORE_BSTATE_ACTIVE; /* b && b->hp > 0 && b->state == CORE_BSTATE_ACTIVE 반환 */
    }
    return 0; /* 0 반환 */
}
static void choose_target(GameSession *s, GameEnemy *e) { /* 목표 처리를 선택함 */
    float best = 8; /* 선택 기준값(best): 초기값으로 8 이용 */
    int i;
    e->target_kind = TARGET_NONE;
    e->target_id = 0; /* e의 목표식별자(target_id): 0 저장 */
    for (i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i];
        GameActor *a = game_actor(s, v->id); /* 동물(a): 초기값으로 식별자에 해당하는 이동 객체 이용 */
        float distance;
        if (!a || !exposed(v) || (!guard(v) && e->def.behavior != CORE_BEHAVIOR_MONSTER))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        distance = game_distance(e->actor.position, a->position);
        if (distance <= best) {
            best = distance; /* 선택 기준값(best): 거리(distance) 저장 */
            e->target_kind = TARGET_VILLAGER;
            e->target_id = v->id; /* e의 목표식별자(target_id): v의 식별자(id) 저장 */
        }
    }
    if (e->target_kind != TARGET_NONE) /* e->target_kind != TARGET_NONE 조건에 따라 분기함 */
        return;
    best = 1e9f;
    for (i = 0; i < s->building_count; i++) { /* i = 0부터 i < s->building_count 동안 반복함 */
        CoreBuildingView *b = &s->buildings[i];
        float distance;
        if (b->hp <= 0 || b->state != CORE_BSTATE_ACTIVE || b->type == CORE_BLD_WALL || /* b->hp <= 0 || b->state != CORE_BSTATE_ACTIVE || b->type == CORE_BLD_WALL || 조건으로 완공·가동 상태를 구분함 */
            b->type == CORE_BLD_GATE)
            continue;
        if (e->def.behavior == CORE_BEHAVIOR_THIEF && b->type != CORE_BLD_KEEP && /* e->def.behavior == CORE_BEHAVIOR_THIEF && b->type != CORE_BLD_KEEP && 조건에 따라 분기함 */
            b->type != CORE_BLD_WAREHOUSE)
            continue;
        distance = game_distance(e->actor.position, center(b)); /* 거리(distance): 이동 좌표 간 거리 저장 */
        if (e->def.behavior == CORE_BEHAVIOR_RAIDER)
            distance +=
                game_distance(center(b), (GamePoint){s->summary.keep_x + 0.5f, s->summary.keep_y + 0.5f}) * /* 실제 이동 좌표 사이의 거리를 구함 */
                0.3f;
        if (e->def.behavior == CORE_BEHAVIOR_MONSTER && b->type == CORE_BLD_HOUSE)
            distance *= 0.7f; /* 거리(distance): 0.7f 곱함 */
        if (distance < best) {
            best = distance;
            e->target_kind = TARGET_BUILDING; /* e의 목표 종류(target_kind): 목표 건물(TARGET_BUILDING) 저장 */
            e->target_id = b->id; /* e의 목표식별자(target_id): b의 식별자(id) 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static GamePoint building_approach(const GameSession *s, const CoreBuildingView *b, GamePoint from) { /* 건물 접근 관련 처리를 수행함 */
    GamePoint best = {b->door_x + 0.5f, b->door_y + 0.5f};
    float distance = 1e9f; /* 거리(distance): 초기값으로 1e9f 이용 */
    int x, y, w = s->summary.map_width, h = s->summary.map_height;
    for (y = b->y - 1; y <= b->y + b->h; y++)
        for (x = b->x - 1; x <= b->x + b->w; x++) { /* x = b->x - 1부터 x <= b->x + b->w 동안 반복함 */
            GamePoint p = {x + 0.5f, y + 0.5f};
            float d;
            if (x < 0 || y < 0 || x >= w || y >= h || /* x < 0 || y < 0 || x >= w || y >= h || 조건에 따라 분기함 */
                (x >= b->x && y >= b->y && x < b->x + b->w && y < b->y + b->h))
                continue;
            if (!game_path_cost(s->cost[y * w + x], 1)) /* !game_path_cost(s->cost[y * w + x], 1) 조건에 따라 분기함 */
                continue;
            d = game_distance(from, p);
            if (d < distance) { /* d < distance 조건에 따라 분기함 */
                best = p;
                distance = d; /* 거리(distance): d 저장 */
            }
        }
    return best; /* 이동 좌표(best) 반환 */
}
static int plan_building_side(GameSession *s, GameEnemy *e, const CoreBuildingView *b, int mode) { /* 계획 건물 side 관련 처리를 수행함 */
    int width = s->summary.map_width, height = s->summary.map_height; /* 너비(width): 초기값으로 s->summary.map_width, height = s->summary.map_height 이용 */
    for (int y = b->y - 1; y <= b->y + b->h; y++)
        for (int x = b->x - 1; x <= b->x + b->w; x++) {
            if (x < 0 || y < 0 || x >= width || y >= height || /* x < 0 || y < 0 || x >= width || y >= height || 조건에 따라 분기함 */
                (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h))
                continue;
            if (!game_path_cost(s->cost[y * width + x], mode)) /* !game_path_cost(s->cost[y * width + x], mode) 조건에 따라 분기함 */
                continue;
            if (game_actor_plan(s, &e->actor, x, y, mode) > 0)
                return 1; /* 1 반환 */
        }
    return 0; /* 0 반환 */
}
static int plan_attack_alternative(GameSession *s, GameEnemy *e, int mode) { /* 계획 공격력 alternative 관련 처리를 수행함 */
    /* 가장 가까운 면이 막혔다면 다른 면, 그 다음 실제로 접근 가능한 시설을 공략합니다. */
    int previous = e->target_kind == TARGET_BUILDING ? e->target_id : 0;
    CoreBuildingView *target = game_building(s, previous);
    if (target && building_distance(e->actor.position, target) <= fmaxf(1, (float)e->def.range)) { /* target && building_distance(e->actor.position, target) <= fmaxf(1, (float)e->def.range) 조건에 따라 분기함 */
        e->target_kind = TARGET_BUILDING;
        e->target_id = target->id;
        e->retarget = 30; /* e의 retarget: 30 저장 */
        return 2;
    }
    if (target && plan_building_side(s, e, target, mode)) /* target && plan_building_side(s, e, target, mode) 조건에 따라 분기함 */
        return 1;
    float minimum = -1;
    int previous_id = 0; /* 이전값 식별자(previous_id): 초기값으로 0 이용 */
    for (int attempt = 0; attempt < s->building_count; attempt++) {
        CoreBuildingView *candidate = NULL;
        float best = 1e9f; /* 선택 기준값(best): 초기값으로 1e9f 이용 */
        for (int i = 0; i < s->building_count; i++) {
            CoreBuildingView *b = &s->buildings[i];
            if (b->id == previous || b->hp <= 0 || b->state != CORE_BSTATE_ACTIVE || /* b->id == previous || b->hp <= 0 || b->state != CORE_BSTATE_ACTIVE || 조건으로 완공·가동 상태를 구분함 */
                (b->kind_flags & CORE_EXP_ROAD))
                continue;
            float score = game_distance(e->actor.position, center(b)); /* 점수(score): 초기값으로 이동 좌표 간 거리 이용 */
            if (score < minimum || (score == minimum && b->id <= previous_id))
                continue;
            if (!candidate || score < best || (score == best && b->id < candidate->id)) { /* !candidate || score < best || (score == best && b->id < candidate->id) 조건에 따라 분기함 */
                candidate = b;
                best = score; /* 선택 기준값(best): 점수(score) 저장 */
            }
        }
        if (!candidate) /* 건물 조회값(candidate) 중 0 또는 널인 값이 있는지 확인함 */
            break;
        minimum = best;
        previous_id = candidate->id; /* 이전값 식별자(previous_id): candidate의 식별자(id) 저장 */
        if (building_distance(e->actor.position, candidate) <= fmaxf(1, (float)e->def.range)) {
            e->target_kind = TARGET_BUILDING;
            e->target_id = candidate->id; /* e의 목표식별자(target_id): candidate의 식별자(id) 저장 */
            e->retarget = 30;
            return 2; /* 2 반환 */
        }
        if (plan_building_side(s, e, candidate, mode)) {
            e->target_kind = TARGET_BUILDING; /* e의 목표 종류(target_kind): 목표 건물(TARGET_BUILDING) 저장 */
            e->target_id = candidate->id;
            e->retarget = 30;
            return 1; /* 1 반환 */
        }
    }
    e->retarget = 2; /* e의 retarget: 2 저장 */
    return 0;
}
static void hostile_area(GameSession *s, GamePoint p, float radius, int damage, int exclude_kind, /* hostile_area 함수의 처리 범위를 정의함 */
                         int exclude_id, int source_id) {
    for (int i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i]; /* 주민 조회값(v): 초기값으로 &s->villagers[i] 이용 */
        GameActor *a = game_actor(s, v->id);
        if (a && exposed(v) && !(exclude_kind == TARGET_VILLAGER && exclude_id == v->id) &&
            game_distance(a->position, p) <= radius) { /* 실제 이동 좌표 사이의 거리를 구함 */
            int rc = core_expansion_person_hit(s->world, v->id, damage, 1, source_id);
            if (rc == CORE_OK)
                game_hit_fx_direction(s, p, a->position, 7); /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
        }
    }
    for (int i = 0; i < s->building_count; i++) { /* int i = 0부터 i < s->building_count 동안 반복함 */
        CoreBuildingView *b = &s->buildings[i];
        if (b->state == CORE_BSTATE_ACTIVE && !(exclude_kind == TARGET_BUILDING && exclude_id == b->id) &&
            building_distance(p, b) <= radius) { /* 건물 거리 처리에 building_distance 함수를 이용함 */
            int rc = core_expansion_building_hit(s->world, b->id, damage, 1, source_id);
            if (rc == CORE_OK)
                game_hit_fx_direction(s, p, center(b), 7); /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
int game_enemy_damage(const GameSession *s, const GameEnemy *e, const CoreBuildingView *b) { /* 적 처리를 피해를 적용함 */
    int damage = e->def.damage;
    if (e->info.faction == 0 && e->def.type != 3) /* e->info.faction == 0 && e->def.type != 3 조건에 따라 분기함 */
        for (int i = 0; i < s->enemy_count; i++)
            if (s->enemies[i].hp > 0 && !s->enemies[i].pending_spawn && s->enemies[i].def.type == 3 &&
                game_distance(e->actor.position, s->enemies[i].actor.position) <= 5) { /* 실제 이동 좌표 사이의 거리를 구함 */
                damage = (damage * 110 + 50) / 100;
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
    if (b && (b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE))) {
        if (e->info.ability == 2) /* e->info.ability == 2 조건에 따라 분기함 */
            damage *= 2;
        if (e->info.ability == 6)
            damage = damage * 3 / 2; /* 피해량(damage): damage * 3 / 2 저장 */
    }
    return damage; /* 피해량(damage) 반환 */
}
static void attack_impact(GameSession *s, GameEnemy *e) { /* 공격력 impact 관련 처리를 수행함 */
    int kind = e->attack_kind, id = e->attack_target; /* 종류(kind): 초기값으로 e->attack_kind, id = e->attack_target 이용 */
    CoreBuildingView *b = kind == TARGET_BUILDING ? game_building(s, id) : NULL;
    int damage = game_enemy_damage(s, e, b);
    if (e->def.range > 1) { /* e->def.range > 1 조건에 따라 분기함 */
        fire(s, e->actor.position, e->attack_to, kind, id, damage, e->info.ability == 10 ? 1.0f : 0.0f,
             e->def.type, e->actor.id);
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        int rc;
        if (kind == TARGET_BUILDING)
            rc = core_expansion_building_hit(s->world, id, damage, 1, e->actor.id); /* rc: core_expansion_building_hit 반환값 저장 */
        else
            rc = core_expansion_person_hit(s->world, id, damage, 1, e->actor.id);
        if (rc == CORE_OK) /* rc == CORE_OK 조건에 따라 분기함 */
            game_hit_fx_direction(s, e->actor.position, e->attack_to,
                                  e->info.ability == 2 || e->info.ability == 6 || e->info.ability == 8 ? 2
                                                                                                       : 0); /* game_hit_fx_direction 호출의 후속 인자를 지정함: : 0) */
        if (e->info.ability == 8)
            hostile_area(s, e->attack_to, 1.5f, damage / 2, kind, id, e->actor.id); /* hostile_area 함수를 호출함 */
    }
}
static void attack(GameSession *s, GameEnemy *e, int kind, int id, GamePoint to) { /* 공격력 관련 처리를 수행함 */
    if (e->actor.cooldown > 0)
        return;
    (void)core_expansion_engaged(s->world, e->actor.id); /* core_expansion_engaged 함수를 호출함 */
    e->actor.cooldown += (float)e->def.cooldown;
    e->attack_elapsed = 0;
    e->attack_serial++; /* e의 공격력 일련번호(attack_serial)를 1 증가시킴 */
    e->attack_applied = 0;
    e->attack_kind = kind;
    e->attack_target = id; /* e의 공격력 목표(attack_target): 식별자(id) 저장 */
    e->attack_to = to;
    e->actor.facing =
        game_walk_facing(to.x - e->actor.position.x, to.y - e->actor.position.y, e->actor.facing); /* 걷기 facing 처리에 game_walk_facing 함수를 이용함 */
}
static void enemy_step(GameSession *s, GameEnemy *e, float minutes) { /* 적 단계 관련 처리를 수행함 */
    GamePoint goal = e->actor.position; /* 이동 좌표(goal): 초기값으로 e->actor.position 이용 */
    float distance = 1e9f;
    int barrier = 0, arrived;
    if (e->pending_spawn) { /* e->pending_spawn 조건에 따라 분기함 */
        if (s->raid.phase == CORE_RAID_RETREAT) {
            (void)core_report_enemy_escaped(s->world, s->raid_id, e->actor.id);
            e->hp = 0; /* e의 체력(hp): 0 저장 */
            return;
        }
        e->retarget -= minutes; /* e의 retarget: 게임분(minutes) 뺌 */
        if (e->retarget > 0)
            return;
        e->pending_spawn = 0; /* e의 대기항목 spawn(pending_spawn): 0 저장 */
        e->retarget = 0;
    }
    e->actor.cooldown = fmaxf(0, e->actor.cooldown) - minutes; /* e->actor.cooldown: fmaxf(0, e->actor.cooldown) - minutes 저장 */
    if (s->raid.phase == CORE_RAID_RETREAT) {
        if (!e->retreat_started) {
            e->retreat_started = 1; /* e의 퇴각 started(retreat_started): 1 저장 */
            e->fleeing = 1;
            e->retreat_index = e->inbound_count - 1;
            e->retarget = 0; /* e의 retarget: 0 저장 */
            e->attack_serial = 0;
            e->target_kind = TARGET_NONE;
            e->actor.grid_revision = -1; /* e->actor.grid_revision: -1 저장 */
        }
    }
    /* 주기 능력은 공격 자세를 재생하는 시간에도 같은 게임 시계를 사용합니다. */
    e->special_clock += minutes;
    if (!e->fleeing && e->special_clock >= 120) {
        if (e->info.ability == 4) { /* e->info.ability == 4 조건에 따라 분기함 */
            int32_t id = 0;
            if (core_expansion_summon(s->world, e->actor.id, &id) != CORE_OK)
                e->special_clock = 118; /* e의 special 시계(special_clock): 118 저장 */
        }
        if (e->info.ability == 5) {
            for (int i = 0; i < s->enemy_count; i++) { /* int i = 0부터 i < s->enemy_count 동안 반복함 */
                GameEnemy *other = &s->enemies[i];
                if (other != e && other->hp > 0 && !other->pending_spawn && other->hp < other->def.hp &&
                    game_distance(e->actor.position, other->actor.position) <= 5) { /* 실제 이동 좌표 사이의 거리를 구함 */
                    other->hp += 15;
                    if (other->hp > other->def.hp)
                        other->hp = other->def.hp; /* other의 체력(hp): other->def.hp 저장 */
                    break; /* 현재 반복 또는 선택 분기를 종료함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        if (e->special_clock >= 120)
            e->special_clock -= 120; /* e의 special 시계(special_clock): 120 뺌 */
    }
    if (e->attack_serial && e->attack_elapsed < 4.8f) {
        e->attack_elapsed += minutes; /* e의 공격력 경과량(attack_elapsed): 게임분(minutes) 더함 */
        if (!e->attack_applied && e->attack_elapsed >= 2.4f) {
            e->attack_applied = 1;
            attack_impact(s, e); /* 공격력 impact 처리에 attack_impact 함수를 이용함 */
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    e->retarget -= minutes;
    if (e->fleeing) { /* e->fleeing 조건에 따라 분기함 */
        goal = (GamePoint){e->entry_x + .5f, e->entry_y + .5f};
        while (e->retreat_index >= 0) {
            GamePoint waypoint = {e->inbound[e->retreat_index * 2] + .5f, /* 이동 좌표(waypoint): 배열·구조체 초기 항목을 지정함 */
                                  e->inbound[e->retreat_index * 2 + 1] + .5f};
            if (game_distance(e->actor.position, waypoint) < .7f) {
                e->retreat_index--; /* e->retreat_index--를 1 감소시킴 */
                continue;
            }
            goal = waypoint; /* 이동 좌표(goal): 이동 좌표(waypoint) 저장 */
            break;
        }
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        if (!target_valid(s, e) || e->retarget <= 0) {
            int previous_id = e->target_id, previous_kind = e->target_kind;
            choose_target(s, e); /* 목표 처리를 선택함 (choose_target) */
            if (previous_id != e->target_id || previous_kind != e->target_kind)
                e->actor.grid_revision = -1;
            e->retarget = 30; /* e의 retarget: 30 저장 */
        }
        if (e->target_kind == TARGET_VILLAGER) {
            GameActor *v = game_actor(s, e->target_id); /* 주민 조회값(v): 초기값으로 식별자에 해당하는 이동 객체 이용 */
            if (!v)
                return;
            goal = v->position; /* 이동 좌표(goal): v의 이동 좌표(position) 저장 */
            distance = game_distance(e->actor.position, goal);
        } else if (e->target_kind == TARGET_BUILDING) {
            CoreBuildingView *b = game_building(s, e->target_id); /* 건물 조회값(b): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
            if (!b)
                return;
            goal = e->actor.grid_revision == s->grid_revision && e->actor.next < e->actor.path.count /* 이동 좌표(goal): e->actor.grid_revision == s->grid_revision && e->actor.next < e->actor.pa… 저장 */
                       ? (GamePoint){e->actor.target_x + .5f, e->actor.target_y + .5f}
                       : building_approach(s, b, e->actor.position);
            distance = building_distance(e->actor.position, b); /* 거리(distance): building_distance 반환값 저장 */
            if (!e->looted && e->def.loot_amount > 0 && e->def.behavior != CORE_BEHAVIOR_RAIDER &&
                (b->type == CORE_BLD_KEEP || b->type == CORE_BLD_WAREHOUSE) && distance <= 1.0f) {
                int32_t amount = 0; /* 수량(amount): 초기값으로 0 이용 */
                if (core_report_loot(s->world, s->raid_id, e->actor.id, b->id, &amount) == CORE_OK) {
                    e->looted = 1;
                    e->fleeing = 1; /* e의 fleeing: 1 저장 */
                    e->actor.grid_revision = -1;
                    s->loots++;
                    return; /* 현재 함수 처리를 끝냄 */
                }
            }
        } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            return;
        if (distance <= fmaxf(1, (float)e->def.range)) {
            CoreBuildingView *b = e->target_kind == TARGET_BUILDING ? game_building(s, e->target_id) : NULL; /* 건물 조회값(b): 초기값으로 e->target_kind == TARGET_BUILDING ? game_building(s, e->target_id) : NULL 이용 */
            attack(s, e, e->target_kind, e->target_id, b ? center(b) : goal);
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    if (e->actor.grid_revision != s->grid_revision || e->actor.target_x != (int)goal.x || /* e->actor.grid_revision != s->grid_revision || e->actor.target_x != (int)goal.x || 조건에 따라 분기함 */
        e->actor.target_y != (int)goal.y || !e->actor.path.count || e->actor.next >= e->actor.path.count) {
        if (e->fleeing && e->retarget > 0)
            return; /* 현재 함수 처리를 끝냄 */
        int mode = e->info.ability == 3 ? 2 : e->fleeing ? 3 : 1;
        if (game_actor_plan(s, &e->actor, (int)goal.x, (int)goal.y, mode) <= 0) {
            if (!e->fleeing) { /* e의 fleeing 값이 비어 있는지 확인함 */
                int alternative = plan_attack_alternative(s, e, mode);
                if (!alternative)
                    return; /* 현재 함수 처리를 끝냄 */
                if (alternative == 2) {
                    CoreBuildingView *b = game_building(s, e->target_id);
                    if (b) /* b 조건에 따라 분기함 */
                        attack(s, e, TARGET_BUILDING, b->id, center(b));
                    return; /* 현재 함수 처리를 끝냄 */
                }
            } else {
                /* 막힌 옛 경유점을 건너뛰되 위치를 바꾸지 않고 실제 우회로를 찾습니다. */
                int planned = 0;
                for (int retry = 0; retry < 8 && e->retreat_index >= 0; retry++) {
                    e->retreat_index--; /* e->retreat_index--를 1 감소시킴 */
                    int x = e->retreat_index >= 0 ? e->inbound[e->retreat_index * 2] : e->entry_x;
                    int y = e->retreat_index >= 0 ? e->inbound[e->retreat_index * 2 + 1] : e->entry_y;
                    if (game_actor_plan(s, &e->actor, x, y, mode) > 0) { /* game_actor_plan(s, &e->actor, x, y, mode) > 0 조건에 따라 분기함 */
                        planned = 1;
                        break; /* 현재 반복 또는 선택 분기를 종료함 */
                    }
                }
                if (!planned && game_actor_plan(s, &e->actor, -1, -1, mode) > 0) { /* !planned && game_actor_plan(s, &e->actor, -1, -1, mode) > 0 조건에 따라 분기함 */
                    e->retreat_index = -1;
                    e->entry_x = e->actor.target_x;
                    e->entry_y = e->actor.target_y; /* e의 entry 세로좌표(entry_y): e->actor.target_y 저장 */
                    planned = 1;
                }
                if (!planned) { /* planned 중 0 또는 널인 값이 있는지 확인함 */
                    e->retarget = 10;
                    return; /* 현재 함수 처리를 끝냄 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
    GamePoint before = e->actor.position;
    arrived = game_actor_walk(s, &e->actor, minutes * e->def.speed / 1000.0f / s->config.minutes_per_tick, /* arrived: game_actor_walk(s, &e->actor, minutes * e->def.speed / 1000.0f / s->confi… 저장 */
                              e->info.ability == 3 ? 2
                              : e->fleeing         ? 3
                                                   : 1, /* arrived의 초기값·계산식을 이어 구성함 */
                              &barrier);
    if (game_distance(before, e->actor.position) < .001f && !barrier && !e->fleeing) {
        e->stalled += minutes; /* e의 stalled: 게임분(minutes) 더함 */
        if (e->stalled >= 60) {
            int alternative = plan_attack_alternative(s, e, e->info.ability == 3 ? 2 : 1);
            if (alternative == 2) { /* alternative == 2 조건에 따라 분기함 */
                CoreBuildingView *b = game_building(s, e->target_id);
                if (b)
                    attack(s, e, TARGET_BUILDING, b->id, center(b)); /* 공격력 처리에 attack 함수를 이용함 */
            }
            e->stalled = 0;
            e->actor.grid_revision = -1; /* e->actor.grid_revision: -1 저장 */
        }
    } else
        e->stalled = 0; /* e의 stalled: 0 저장 */
    if (barrier) {
        if (e->fleeing) {
            e->actor.grid_revision = -1; /* e->actor.grid_revision: -1 저장 */
            return;
        }
        CoreBuildingView *b = game_building(s, barrier); /* 건물 조회값(b): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
        if (b && b->hp > 0 && e->actor.cooldown <= 0) {
            attack(s, e, TARGET_BUILDING, barrier, center(b));
            s->barrier_hits++; /* s의 barrier_hits를 1 증가시킴 */
        }
    }
    if (arrived && e->fleeing && e->retreat_index < 0 && /* arrived && e->fleeing && e->retreat_index < 0 && 조건에 따라 분기함 */
        ((int)e->actor.position.x == 0 || (int)e->actor.position.y == 0 ||
         (int)e->actor.position.x == s->summary.map_width - 1 ||
         (int)e->actor.position.y == s->summary.map_height - 1)) { /* if의 조건식에 (int)e->actor.position.y == s->summary.map_height - 1)) { 항목을 결합함 */
        (void)core_report_enemy_escaped(s->world, s->raid_id, e->actor.id);
        e->hp = 0; /* e의 체력(hp): 0 저장 */
    }
}
void game_combat_step(GameSession *s, float minutes) { /* 교전 단계 관련 처리를 수행함 */
    int i;
    if (s->summary.raid_id && s->alarm_seen_id != s->summary.raid_id) {
        s->alarm_seen_id = s->summary.raid_id; /* s의 alarm seen 식별자(alarm_seen_id): s->summary.raid_id 저장 */
        s->dispatch_delay = researched(s, 15) ? 16.0f : 20.0f;
    } else if (s->dispatch_delay > 0)
        s->dispatch_delay -= minutes; /* s의 실행 delay(dispatch_delay): 게임분(minutes) 뺌 */
    projectiles_step(s, minutes);
    if (!s->raid_id) {
        towers_step(s, minutes); /* 방어탑 단계 처리에 towers_step 함수를 이용함 */
        guards_step(s, minutes);
        return; /* 현재 함수 처리를 끝냄 */
    }
    for (i = 0; i < s->enemy_count; i++)
        if (s->enemies[i].hp > 0) /* s->enemies[i].hp > 0 조건에 따라 분기함 */
            enemy_step(s, &s->enemies[i], minutes);
    /* 가까운 적끼리는 통행 가능한 칸 안에서 조금씩 떨어집니다. 경로를 막지는 않습니다. */
    for (i = 0; i < s->enemy_count; i++) {
        GameEnemy *e = &s->enemies[i];
        if (e->hp <= 0 || e->pending_spawn) /* e->hp <= 0 || e->pending_spawn 조건에 따라 분기함 */
            continue;
        GamePoint delta = {0, 0};
        for (int j = 0; j < s->enemy_count; j++) { /* int j = 0부터 j < s->enemy_count 동안 반복함 */
            GameEnemy *other = &s->enemies[j];
            if (j == i || other->hp <= 0 || other->pending_spawn)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            float dx = e->actor.position.x - other->actor.position.x,
                  dy = e->actor.position.y - other->actor.position.y;
            float d = sqrtf(dx * dx + dy * dy); /* d: 초기값으로 단정도 제곱근 이용 */
            if (d >= .55f)
                continue;
            if (d < .001f) { /* d < .001f 조건에 따라 분기함 */
                float angle = (e->actor.id * 2.399963f);
                dx = cosf(angle);
                dy = sinf(angle); /* 세로차이(dy): 사인 값 저장 */
                d = 1;
            }
            delta.x += dx / d; /* delta의 가로좌표(x): dx / d 더함 */
            delta.y += dy / d;
        }
        float length = sqrtf(delta.x * delta.x + delta.y * delta.y); /* 길이(length): 초기값으로 단정도 제곱근 이용 */
        if (length > .001f) {
            float step = fminf(.06f, minutes * .025f);
            GamePoint p = {e->actor.position.x + delta.x / length * step, /* 이동 좌표(p): 배열·구조체 초기 항목을 지정함 */
                           e->actor.position.y + delta.y / length * step};
            int x = (int)floorf(p.x), y = (int)floorf(p.y);
            if (x >= 0 && y >= 0 && x < s->summary.map_width && y < s->summary.map_height && /* x >= 0 && y >= 0 && x < s->summary.map_width && y < s->summary.map_height && 조건에 따라 분기함 */
                s->cost[y * s->summary.map_width + x] > 0 &&
                s->cost[y * s->summary.map_width + x] != CORE_COST_WALL &&
                s->cost[y * s->summary.map_width + x] != CORE_COST_GATE) /* if의 조건식에 s->cost[y * s->summary.map_width + x] != CORE_COST_GATE) 항목을 결합함 */
                e->actor.position = p; /* e->actor.position: 이동 좌표(p) 저장 */
        }
    }
    if (s->raid.phase == CORE_RAID_RETREAT && s->visibility) { /* s->raid.phase == CORE_RAID_RETREAT && s->visibility 조건에 따라 분기함 */
        int raid_id = s->raid_id;
        for (i = 0; i < s->enemy_count; i++)
            if (s->enemies[i].hp > 0) { /* s->enemies[i].hp > 0 조건에 따라 분기함 */
                GameEnemy *e = &s->enemies[i];
                int x = (int)e->actor.position.x, y = (int)e->actor.position.y;
                if (s->visibility[y * s->summary.map_width + x] < 2) { /* s->visibility[y * s->summary.map_width + x] < 2 조건에 따라 분기함 */
                    (void)core_report_enemy_escaped(s->world, raid_id, e->actor.id);
                    e->hp = 0; /* e의 체력(hp): 0 저장 */
                }
            }
        if (game_combat_sync(s) != CORE_OK) /* game_combat_sync(s) != CORE_OK 조건에 따라 분기함 */
            return;
    }
    if (s->visibility) /* s->visibility 조건에 따라 분기함 */
        for (i = 0; i < s->enemy_count; i++)
            if (s->enemies[i].hp > 0 && !s->enemies[i].pending_spawn) {
                int x = (int)s->enemies[i].actor.position.x, y = (int)s->enemies[i].actor.position.y; /* 가로좌표(x): 초기값으로 (int)s->enemies[i].actor.position.x, y = (int)s->enemies[i].actor.positio… 이용 */
                if (x >= 0 && y >= 0 && x < s->summary.map_width && y < s->summary.map_height &&
                    s->visibility[y * s->summary.map_width + x] == 2)
                    (void)core_expansion_spotted(s->world, x, y); /* core_expansion_spotted 함수를 호출함 */
            }
    towers_step(s, minutes);
    guards_step(s, minutes); /* guards 단계 처리에 guards_step 함수를 이용함 */
    if (s->raid_id)
        for (int n = 0; n < s->enemy_count; n++) {
            GameEnemy *e = &s->enemies[n]; /* e: 초기값으로 &s->enemies[n] 이용 */
            if (e->hp <= 0)
                continue;
            int x = (int)e->actor.position.x, y = (int)e->actor.position.y; /* 가로좌표(x): 초기값으로 (int)e->actor.position.x, y = (int)e->actor.position.y 이용 */
            if (!e->pending_spawn && !e->fleeing &&
                (!e->inbound_count || abs(e->inbound[(e->inbound_count - 1) * 2] - x) +
                                              abs(e->inbound[(e->inbound_count - 1) * 2 + 1] - y) >= /* 정수의 절댓값을 구함 */
                                          3)) {
                if (e->inbound_count == 64) {
                    memmove(e->inbound + 2, e->inbound + 4, 124 * sizeof(int)); /* e->inbound + 4 내용을 e->inbound + 2로 복사함 */
                    e->inbound_count = 63;
                }
                e->inbound[e->inbound_count * 2] = x; /* e->inbound[e->inbound_count * 2]: 가로좌표(x) 저장 */
                e->inbound[e->inbound_count * 2 + 1] = y;
                e->inbound_count++; /* e의 inbound 개수(inbound_count)를 1 증가시킴 */
            }
            CoreEnemyRuntime r = {0};
            r.valid = e->pending_spawn ? 2 : 1; /* r의 유효여부(valid): e->pending_spawn ? 2 : 1 저장 */
            r.hp = e->hp;
            r.x_milli = (int)(e->actor.position.x * 1000);
            r.y_milli = (int)(e->actor.position.y * 1000); /* r의 세로좌표천분값(y_milli): (int)(e->actor.position.y * 1000) 저장 */
            r.retarget_milli = (int)(fmaxf(0, e->retarget) * 1000);
            r.entry_x = e->entry_x;
            r.entry_y = e->entry_y; /* r의 entry 세로좌표(entry_y): e의 entry 세로좌표(entry_y) 저장 */
            r.cooldown_milli = (int)(fmaxf(0, e->actor.cooldown) * 1000);
            r.special_milli = (int)(e->special_clock * 1000);
            r.attack_elapsed_milli = (int)(e->attack_elapsed * 1000); /* r의 공격력 경과량 천분단위(attack_elapsed_milli): (int)(e->attack_elapsed * 1000) 저장 */
            r.attack_serial = e->attack_serial;
            r.attack_applied = e->attack_applied;
            r.attack_kind = e->attack_kind; /* r의 공격력 종류(attack_kind): e의 공격력 종류(attack_kind) 저장 */
            r.attack_target = e->attack_target;
            r.attack_x_milli = (int)(e->attack_to.x * 1000);
            r.attack_y_milli = (int)(e->attack_to.y * 1000); /* r의 공격력 세로좌표 천분단위(attack_y_milli): (int)(e->attack_to.y * 1000) 저장 */
            r.fleeing = e->fleeing;
            r.retreat_index = e->retreat_index;
            r.inbound_count = e->inbound_count; /* r의 inbound 개수(inbound_count): e의 inbound 개수(inbound_count) 저장 */
            memcpy(r.inbound, e->inbound, sizeof(r.inbound));
            (void)core_expansion_enemy_runtime(s->world, e->actor.id, &r); /* 적 실행정보 처리에 core_expansion_enemy_runtime 함수를 이용함 */
        }
    (void)game_combat_sync(s); /* 교전 동기화 처리에 game_combat_sync 함수를 이용함 */
}
