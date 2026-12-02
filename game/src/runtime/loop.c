/* runtime.c — 이동·복장·공격·발사체·공격 대기시간을 저장 가능한 정수 상태로 연결합니다. */
#include "session.h"
#include <math.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */

static int milli(float value) { return (int)lroundf(value * 1000.0f); } /* milli: 반올림한 정수 반환 */
int game_session_checkpoint(GameSession *s, int restore) { /* 코어와 실제 이동·전투의 저장 체크포인트를 맞춤 */
    int32_t clock[2] = {milli(s->tick_minutes), s->projectile_count}; /* clock[2]: 배열·구조체 초기 항목을 지정함 */
    if (restore) {
        int rc = core_expansion_copy_runtime(s->world, CORE_RUNTIME_CLOCK, 0, clock, 2);
        if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
            return rc;
        if (clock[0] < 0 || clock[0] > 10000 || clock[1] < 0 || clock[1] > GAME_MAX_PROJECTILES)
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        s->tick_minutes = clock[0] / 1000.0f;
        s->projectile_count = clock[1];
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        int rc = core_expansion_report_runtime(s->world, CORE_RUNTIME_CLOCK, 0, clock, 2);
        if (rc != CORE_OK)
            return rc; /* rc 반환 */
    }
    for (int i = 0; i < s->actor_count; i++) {
        GameActor *a = &s->actors[i]; /* a: 초기값으로 &s->actors[i] 이용 */
        CoreVillagerView *v = game_villager(s, a->id);
        if (!v)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int32_t r[20] = {1,
                         milli(a->position.x),
                         milli(a->position.y), /* 천분단위 처리에 milli 함수를 이용함 */
                         milli(a->cooldown),
                         milli(a->walk_distance),
                         a->facing, /* milli 호출의 후속 인자를 지정함: a->facing */
                         milli(a->indoor),
                         a->indoor_building,
                         a->chasing, /* milli 호출의 후속 인자를 지정함: a->chasing */
                         milli(a->chase_goal.x),
                         milli(a->chase_goal.y),
                         milli(a->attack_elapsed), /* 천분단위 처리에 milli 함수를 이용함 */
                         a->attack_serial,
                         a->attack_applied,
                         a->attack_kind, /* milli 호출의 후속 인자를 지정함: a->attack_kind */
                         a->attack_target,
                         a->outfit,
                         a->target_x, /* milli 호출의 후속 인자를 지정함: a->target_x */
                         a->target_y,
                         a->revision};
        if (restore) { /* restore 조건에 따라 분기함 */
            if (core_expansion_copy_runtime(s->world, CORE_RUNTIME_ACTOR, a->id, r, 20) != CORE_OK || !r[0])
                continue;
            if (r[1] < 0 || r[2] < 0 || r[1] >= s->summary.map_width * 1000 || /* r[1] < 0 || r[2] < 0 || r[1] >= s->summary.map_width * 1000 || 조건에 따라 분기함 */
                r[2] >= s->summary.map_height * 1000)
                return CORE_ERR_FORMAT;
            a->position = (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f}; /* a의 위치(position): (GamePoint){v->current_x_milli / 1000.0f, v->current_y_milli / 1000.0f} 저장 */
            a->cooldown = r[3] / 1000.0f;
            a->walk_distance = r[4] / 1000.0f;
            a->facing = r[5]; /* a의 facing: r[5] 저장 */
            a->indoor = r[6] / 1000.0f;
            a->indoor_building = r[7];
            a->chasing = r[8]; /* a의 chasing: r[8] 저장 */
            a->chase_goal = (GamePoint){r[9] / 1000.0f, r[10] / 1000.0f};
            a->attack_elapsed = r[11] / 1000.0f;
            a->attack_serial = r[12]; /* a의 공격력 일련번호(attack_serial): r[12] 저장 */
            a->attack_applied = r[13];
            a->attack_kind = r[14];
            a->attack_target = r[15]; /* a의 공격력 목표(attack_target): r[15] 저장 */
            a->outfit = r[16];
            (void)game_actor_plan(s, a, r[17], r[18], 0);
            a->revision = r[19]; /* a의 개정번호(revision): r[19] 저장 */
        } else {
            int rc = core_expansion_report_runtime(s->world, CORE_RUNTIME_ACTOR, a->id, r, 20);
            if (rc != CORE_OK) /* rc != CORE_OK 조건에 따라 분기함 */
                return rc; /* rc 반환 */
        }
    }
    if (restore) { /* restore 조건에 따라 분기함 */
        GameTower *states = realloc(s->towers, (size_t)(s->building_count + 1) * sizeof(*states));
        if (!states)
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        s->towers = states;
        s->tower_capacity = s->building_count + 1;
        s->tower_count = 0; /* s의 탑 개수(tower_count): 0 저장 */
        for (int i = 0; i < s->building_count; i++) {
            int32_t r[2] = {0};
            int id = s->buildings[i].id; /* 식별자(id): 초기값으로 s->buildings[i].id 이용 */
            if (core_expansion_copy_runtime(s->world, CORE_RUNTIME_TOWER, id, r, 2) == CORE_OK && r[0])
                s->towers[s->tower_count++] = (GameTower){id, r[1] / 1000.0f}; /* s->towers[s->tower_count++]: (GameTower){id, r[1] / 1000.0f} 저장 */
        }
    } else
        for (int i = 0; i < s->tower_count; i++) { /* int i = 0부터 i < s->tower_count 동안 반복함 */
            int32_t r[2] = {1, milli(s->towers[i].cooldown)};
            (void)core_expansion_report_runtime(s->world, CORE_RUNTIME_TOWER, s->towers[i].id, r, 2); /* 보고서 실행정보 처리에 core_expansion_report_runtime 함수를 이용함 */
        }
    for (int i = 0; i < s->projectile_count; i++) {
        GameProjectile *p = &s->projectiles[i]; /* p: 초기값으로 &s->projectiles[i] 이용 */
        int32_t r[13] = {milli(p->from.x),  milli(p->from.y),   milli(p->to.x),   milli(p->to.y),
                         milli(p->elapsed), milli(p->duration), milli(p->radius), p->raid_id,
                         p->target_id,      p->target_kind,     p->damage,        p->source_type, /* milli 호출의 후속 인자를 지정함: p->target_id, p->target_kind, p->damage, p->source_type */
                         p->source_id};
        if (restore) {
            if (core_expansion_copy_runtime(s->world, CORE_RUNTIME_PROJECTILE, i, r, 13) != CORE_OK || /* core_expansion_copy_runtime(s->world, CORE_RUNTIME_PROJECTILE, i, r, 13) != CORE_OK || 조건에 따라 분기함 */
                r[5] < 1)
                return CORE_ERR_FORMAT;
            *p = (GameProjectile){{r[0] / 1000.0f, r[1] / 1000.0f}, /* p: (GameProjectile){{r[0] / 1000.0f, r[1] / 1000.0f} 저장 */
                                  {r[2] / 1000.0f, r[3] / 1000.0f},
                                  r[4] / 1000.0f,
                                  r[5] / 1000.0f, /* *p의 초기값·계산식을 이어 구성함 */
                                  r[6] / 1000.0f,
                                  r[7],
                                  r[8], /* *p의 초기값·계산식을 이어 구성함 */
                                  r[9],
                                  r[10],
                                  r[11], /* *p의 초기값·계산식을 이어 구성함 */
                                  r[12]};
            if (p->target_kind == 1 && p->raid_id == s->raid_id) {
                GameEnemy *enemy = game_enemy(s, p->target_id); /* 적(enemy): 초기값으로 game_enemy 반환값 이용 */
                if (enemy)
                    enemy->incoming += p->damage; /* enemy의 합류대기(incoming): p의 피해량(damage) 더함 */
            }
        } else {
            int rc = core_expansion_report_runtime(s->world, CORE_RUNTIME_PROJECTILE, i, r, 13); /* rc: 초기값으로 core_expansion_report_runtime 반환값 이용 */
            if (rc != CORE_OK)
                return rc; /* rc 반환 */
        }
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
