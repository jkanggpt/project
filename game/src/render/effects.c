/* effects.c — 로직에서 제거된 대상은 충돌 없는 그림 잔상만 남깁니다. */
#include "session.h"
#include <math.h>
#include <string.h> /* string.h의 선언을 이용함 */
static GamePoint wildlife_origin(const GameSession *s, int id, GamePoint fallback) { /* wildlife 원점 관련 처리를 수행함 */
    for (int i = 0; i < s->animal_count; i++)
        if (s->animals[i].id == id) /* s->animals[i].id == id 조건에 따라 분기함 */
            return s->animal_actors[i].position;
    return (GamePoint){fallback.x - 1, fallback.y}; /* (GamePoint){fallback.x - 1, fallback.y} 반환 */
}
GameEffect *game_effect(GameSession *s, int category, int id) { /* 효과 관련 처리를 수행함 */
    unsigned start = ((unsigned)id * 2654435761u + (unsigned)category * 2246822519u) & 2047u; /* 시작점(start): 초기값으로 ((unsigned)id * 2654435761u + (unsigned)category * 2246822519u) & 2047u 이용 */
    for (unsigned n = 0; n < 2048; n++) {
        GameEffect *e = &s->effects[(start + n) & 2047u];
        if (e->id == id && e->category == category) /* e->id == id && e->category == category 조건에 따라 분기함 */
            return e;
        if (!e->id ||
            (e->seen < s->effect_revision - 2 && (!e->dead || s->visual_time - e->death_started > 1))) { /* if의 조건식에 (e->seen < s->effect_revision - 2 && (!e->dead || s->visual_time - e->deat… 항목을 결합함 */
            memset(e, 0, sizeof(*e));
            e->id = id;
            e->category = category; /* e의 분류(category): 분류(category) 저장 */
            e->attack_started = -1;
            e->hurt_until = -1;
            e->bar_until = -1; /* e의 bar_until: -1 저장 */
            return e; /* e 반환 */
        }
    }
    return NULL; /* 널 포인터 반환 */
}
static void observe(GameSession *s, int category, int id, int hp, int max, int skin, GamePoint p, int facing, /* observe 함수의 처리 범위를 정의함 */
                    int attack) { /* observe 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    GameEffect *e = game_effect(s, category, id);
    if (!e)
        return; /* 현재 함수 처리를 끝냄 */
    if (e->seen && hp < e->hp) {
        if (category == 0) {
            CoreVillagerView *v = game_villager(s, id); /* 주민 조회값(v): 초기값으로 game_villager 반환값 이용 */
            if (v && v->mood_source_kind == 2)
                game_hit_fx_direction(s, wildlife_origin(s, v->mood_event_source, p), p, 3); /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
        }
        e->hurt_started = s->visual_time;
        e->hurt_until = s->visual_time + 0.18f; /* e의 hurt_until: s->visual_time + 0.18f 저장 */
        e->bar_until = s->visual_time + 3.0f;
    }
    if (attack && attack != e->attack_tick) { /* attack && attack != e->attack_tick 조건에 따라 분기함 */
        e->attack_started = s->visual_time;
        e->attack_tick = attack; /* e의 공격력 틱(attack_tick): 공격력(attack) 저장 */
    }
    if (!e->seen && hp < max)
        e->bar_until = s->visual_time + 3.0f; /* e의 bar_until: s->visual_time + 3.0f 저장 */
    e->hp = hp;
    e->max_hp = max;
    e->skin = skin; /* e의 skin: skin 저장 */
    e->position = p;
    e->facing = facing;
    e->seen = s->effect_revision; /* e의 seen: s의 효과 개정번호(effect_revision) 저장 */
    if (hp <= 0 && !e->dead) {
        e->dead = 1;
        e->death_started = s->visual_time; /* e의 사망 started(death_started): s의 visual 시간(visual_time) 저장 */
    }
}
void game_effects_sync(GameSession *s) { /* 효과목록 동기화 관련 처리를 수행함 */
    s->effect_revision++;
    for (int i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i]; /* 주민 조회값(v): 초기값으로 &s->villagers[i] 이용 */
        GameActor *a = game_actor(s, v->id);
        if (a)
            observe(s, 0, v->id, v->health, 100, v->appearance + 1, a->position, a->facing, 0); /* observe 함수를 호출함 */
    }
    for (int i = 0; i < s->animal_count; i++) {
        CoreAnimalView *a = &s->animals[i]; /* 동물(a): 초기값으로 &s->animals[i] 이용 */
        CoreAnimalInfo info;
        core_expansion_animal_info(a->kind, &info);
        observe(s, 1, a->id, a->hp, info.hp, a->kind, s->animal_actors[i].position, /* observe 함수를 호출함 */
                s->animal_actors[i].facing, a->attack_remaining_milli > 0 ? a->attack_tick : 0);
        GameEffect *fx = game_effect(s, 1, a->id);
        if (fx) { /* fx 조건에 따라 분기함 */
            fx->owner = a->owner;
            int cell = a->y_milli / 1000 * s->summary.map_width + a->x_milli / 1000;
            fx->visual_biome = s->exp_tiles[cell].water_id ? a->last_land_biome : s->exp_tiles[cell].biome; /* fx의 visual 바이옴(visual_biome): s->exp_tiles[cell].water_id ? a->last_land_biome : s->exp_tiles[cell].bio… 저장 */
        }
        if (fx && a->attack_remaining_milli > 0)
            fx->attack_started = s->visual_time - (2400 - a->attack_remaining_milli) / 12000.0f; /* fx의 공격력 started(attack_started): s->visual_time - (2400 - a->attack_remaining_milli) / 12000.0f 저장 */
    }
    for (int i = 0; i < s->enemy_count; i++) {
        GameEnemy *e = &s->enemies[i]; /* e: 초기값으로 &s->enemies[i] 이용 */
        observe(s, 2, e->actor.id, e->hp, e->def.hp, e->def.type, e->actor.position, e->actor.facing, 0);
    }
    /* 사냥·아사한 야생 개체는 새 스냅숏에서 빠져도 마지막 그림으로 사망 연출합니다. */
    for (int i = 0; i < 2048; i++) {
        GameEffect *e = &s->effects[i];
        if (e->id && e->category == 1 && e->seen < s->effect_revision && !e->dead) { /* e->id && e->category == 1 && e->seen < s->effect_revision && !e->dead 조건에 따라 분기함 */
            e->dead = 1;
            e->death_started = s->visual_time; /* e의 사망 started(death_started): s의 visual 시간(visual_time) 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void game_effects_event(GameSession *s, const CoreEventView *event) { /* 효과목록 사건 관련 처리를 수행함 */
    if (event->type == CORE_EVT_BUILDING_DAMAGED && (event->cause_kind == 2 || event->cause_kind == 3)) {
        CoreBuildingView *b = game_building(s, event->a); /* 건물 조회값(b): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
        if (b) {
            GamePoint p = {b->x + b->w * .5f, b->y + b->h * .5f};
            game_hit_fx_direction(s, wildlife_origin(s, event->source_id, p), p, /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
                                  event->cause_kind == 2 ? 3 : 2); /* game_hit_fx_direction 호출의 후속 인자를 지정함: event->cause_kind == 2 ? 3 : 2) */
        }
    }
    if (event->type == CORE_EVT_VILLAGER_DIED && event->b == CORE_DEATH_WILDLIFE) { /* event->type == CORE_EVT_VILLAGER_DIED && event->b == CORE_DEATH_WILDLIFE 조건에 따라 분기함 */
        GameEffect *fx = game_effect(s, 0, event->a);
        if (fx)
            game_hit_fx_direction(s, wildlife_origin(s, event->source_id, fx->position), fx->position, 3); /* fx 방향 처리를 타격함 (game_hit_fx_direction) */
    }

    int category = event->type == CORE_EVT_VILLAGER_DIED ? 0 : event->type == CORE_EVT_ENEMY_KILLED ? 2 : -1;
    if (category >= 0) { /* category >= 0 조건에 따라 분기함 */
        GameEffect *e = game_effect(s, category, event->a);
        if (e && !e->dead) {
            e->dead = 1; /* e의 dead: 1 저장 */
            e->hp = 0;
            e->death_started = e->hurt_started > s->visual_time ? e->hurt_started : s->visual_time; /* e의 사망 started(death_started): e->hurt_started > s->visual_time ? e->hurt_started : s->visual_time 저장 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */

int game_hit_style(int source) { /* style 처리를 타격함 */
    if (source == 50)
        return 1; /* 1 반환 */
    if (source == 100 + CORE_BLD_CANNON_TOWER)
        return 7;
    if (source == 100 + CORE_BLD_ARCANE_TOWER) /* source == 100 + CORE_BLD_ARCANE_TOWER 조건에 따라 분기함 */
        return 6;
    if (source >= 100)
        return 1; /* 1 반환 */
    if (source == 25)
        return 4;
    if (source == 12 || source == 21) /* source == 12 || source == 21 조건에 따라 분기함 */
        return 5;
    if (source == 6 || source == 13 || source == 16 || source == 27)
        return 6; /* 6 반환 */
    return 1;
}
void game_hit_fx(GameSession *s, GamePoint position, int style) { /* fx 처리를 타격함 */
    game_hit_fx_direction(s, (GamePoint){position.x - 1, position.y}, position, style);
}
void game_hit_fx_direction(GameSession *s, GamePoint origin, GamePoint position, int style) { /* fx 방향 처리를 타격함 */
    int x = (int)position.x, y = (int)position.y;
    if (x < 0 || y < 0 || x >= s->summary.map_width || y >= s->summary.map_height ||
        (s->visibility && s->visibility[y * s->summary.map_width + x] < 2)) /* if의 조건식에 (s->visibility && s->visibility[y * s->summary.map_width + x] < 2)) 항목을 결합함 */
        return;
    int n = s->hit_cursor;
    s->hit_cursor = (n + 1) % 160; /* s의 hit 커서(hit_cursor): (n + 1) % 160 저장 */
    s->hit_fx[n] = (GameHitFx){position, s->visual_time,
                               atan2f(position.y - origin.y, position.x - origin.x) * 57.2957795f, style, 1}; /* atan2f 함수를 호출함 */
}
