/* 광원은 원화의 창·문·불꽃 위치에 붙이고 체적은 그림자 계산에만 사용합니다. */
#include "scene_profiles.h"
#include "fire_atlas.h"
#include <castle_expansion.h> /* castle_expansion.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <string.h> /* string.h의 선언을 이용함 */

enum Shape {
    SHAPE_FLAT,
    SHAPE_GABLE, /* SHAPE_GABLE 열거 항목을 정의함 */
    SHAPE_TOWER,
    SHAPE_WALL,
    SHAPE_GATE, /* SHAPE_GATE 열거 항목을 정의함 */
    SHAPE_KEEP,
    SHAPE_TENT,
    SHAPE_OPEN, /* SHAPE_OPEN 열거 항목을 정의함 */
    SHAPE_PIT,
    SHAPE_BLOCK /* SHAPE_BLOCK 열거 항목을 정의함 */
};
enum Policy {
    POLICY_NONE, /* POLICY_NONE 열거 항목을 정의함 */
    POLICY_HOME,
    POLICY_WORK,
    POLICY_SERVICE, /* POLICY_SERVICE 열거 항목을 정의함 */
    POLICY_GUARD,
    POLICY_ALWAYS,
    POLICY_MAGIC /* POLICY_MAGIC 열거 항목을 정의함 */
};
typedef struct Anchor {
    float u, v; /* u·v 저장 공간을 선언함 */
} Anchor;
typedef struct SourceProfile {
    int type, shape, policy, light_kind; /* 종류(type)·shape·policy·광원 종류(light_kind) 저장 공간을 선언함 */
    float base[4], half_width[4], depth[4], wall_top[4], roof_top[4];
    Anchor opening[4];
    unsigned pair_mask; /* pair 마스크(pair_mask) 저장 공간을 선언함 */
    Anchor chimney[4], feature[4];
    int feature_kind; /* feature 종류(feature_kind) 저장 공간을 선언함 */
} SourceProfile;
#define F(n) n##f
#define V(a, b, c, d) {F(a), F(b), F(c), F(d)} /* V 매크로의 인자와 치환식을 정의함 */
#define A(a, b, c, d, e, f, g, h)                                                                            \
    {                                                                                                        \
        {F(a), F(b)}, {F(c), F(d)}, {F(e), F(f)}, { F(g), F(h) } /* 순서에 맞춰 {F(a), F(b)}, {F(c), F(d)}, {F(e), F(f)}, { F(g), F(h) } 초기 데이터를 배치함 */ \
    }
#define PROFILE(type, shape, policy, kind, base, width, depth, wall, roof, opening, pairs, chimney, feature, /* PROFILE 매크로의 인자와 치환식을 정의함 */ \
                feature_kind)                                                                                \
    {CORE_BLD_##type, /* 순서에 맞춰 {CORE_BLD_##type 초기 데이터를 배치함 */ \
     SHAPE_##shape,                                                                                          \
     POLICY_##policy,                                                                                        \
     GAME_SCENE_##kind, /* GAME_SCENE_##kind 식의 인자·연산을 이어 구성함 */ \
     base,                                                                                                   \
     width,                                                                                                  \
     depth, /* depth 식의 인자·연산을 이어 구성함 */ \
     wall,                                                                                                   \
     roof,                                                                                                   \
     opening, /* opening 식의 인자·연산을 이어 구성함 */ \
     pairs,                                                                                                  \
     chimney,                                                                                                \
     feature, /* feature 식의 인자·연산을 이어 구성함 */ \
     GAME_SCENE_##feature_kind},
static const SourceProfile sources[] = {
#include "../../../art/sources/scene_profiles/buildings.inc" /* ../../../art/sources/scene_profiles/buildings.inc의 선언을 이용함 */
};
#undef PROFILE
#undef A /* A 매크로의 정의를 해제함 */
#undef V
#undef F

static float bounded(float n, float low, float high) { return fminf(high, fmaxf(low, n)); } /* bounded: high·fmaxf(low, n) 중 작은 값 반환 */
static int eligible(const CoreBuildingView *b, int policy) { /* eligible 함수의 처리 범위를 정의함 */
    if (b->state != CORE_BSTATE_ACTIVE)
        return 0; /* 0 반환 */
    switch (policy) {
    case POLICY_HOME:
        return b->residents > 0; /* b->residents > 0 반환 */
    case POLICY_WORK:
        return b->workers > 0 && b->working_now > 0 && b->operating && b->blocked_reason == 0;
    case POLICY_SERVICE: /* POLICY_SERVICE인 경우를 처리함 */
        return b->workers > 0 && b->operating;
    case POLICY_GUARD:
        return b->workers > 0; /* b->workers > 0 반환 */
    case POLICY_ALWAYS:
        return 1;
    case POLICY_MAGIC: /* POLICY_MAGIC인 경우를 처리함 */
        return b->operating != 0;
    default:
        return 0; /* 0 반환 */
    }
}
/* 창·문 불빛은 지금 누군가 일하거나(일터) 주민이 사는(집) 동안만 켭니다. */
static int windows_lit(const CoreBuildingView *b, int policy) { /* windows_lit 함수의 처리 범위를 정의함 */
    if (b->state != CORE_BSTATE_ACTIVE)
        return 0; /* 0 반환 */
    switch (policy) {
    case POLICY_HOME:
        return b->residents > 0; /* b->residents > 0 반환 */
    case POLICY_WORK:
    case POLICY_SERVICE:
    case POLICY_GUARD: /* POLICY_GUARD인 경우를 처리함 */
        /* 일꾼 자리가 없는 시설(등대 등)은 가동 여부를 따릅니다. */
        return b->worker_slots == 0 ? b->operating != 0 : b->workers > 0 && b->working_now > 0 && b->operating;
    case POLICY_ALWAYS:
        return 1; /* 1 반환 */
    case POLICY_MAGIC:
        return b->operating != 0;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return 0; /* 0 반환 */
    }
}
int game_scene_lit(const CoreBuildingView *b) { /* 장면 lit 관련 처리를 수행함 */
    if (!b || b->type < 0 || b->type >= CORE_BLD_COUNT)
        return 0;
    return windows_lit(b, sources[b->type].policy); /* windows_lit 반환값 반환 */
}
/* 가마·용광로는 생산 불이므로 실제 작업 중에만, 그 밖의 불(사냥 야영 모닥불 등)은 늘 켭니다. */
static int production_fire(int type) { return type == CORE_BLD_KILN || type == CORE_BLD_SMELTER || type == CORE_BLD_BLAST_FURNACE; } /* production_fire: type == CORE_BLD_KILN || type == CORE_BLD_SMELTER || type == CORE_BLD_BLA… 반환 */
static void volume(GameSceneProfile *p, int kind, Vector3 center, Vector3 extent, int contact) { /* volume 함수의 처리 범위를 정의함 */
    if (p->volume_count < 8) /* p->volume_count < 8 조건에 따라 분기함 */
        p->volumes[p->volume_count++] = (GameSceneVolume){center, extent, kind, contact};
}
static void light(GameSceneProfile *p, Rectangle picture, Anchor a, int kind, float depth, float strength, /* 광원 관련 처리를 수행함 */
                  float time, int id) {
    if (a.u < 0 || p->light_count >= 8)
        return; /* 현재 함수 처리를 끝냄 */
    Vector2 screen = {picture.x + a.u * picture.width, picture.y + a.v * picture.height};
    /* 앞 벽보다 한 화소 밖에서 시작해 벽을 통과하는 광원을 만들지 않습니다. */
    float y = p->front + 1.0f - depth;
    float z = fmaxf(1, (y - screen.y) / .9f);
    float size = bounded(picture.width * .70f, 22, 72); /* 크기(size): 초기값으로 bounded 반환값 이용 */
    Color color = {255, 172, 84, 255};
    if (kind == GAME_SCENE_TORCH) {
        size = bounded(picture.width * .75f, 26, 72); /* 크기(size): bounded 반환값 저장 */
        color = (Color){255, 156, 66, 255};
    }
    if (kind == GAME_SCENE_FURNACE) { /* kind == GAME_SCENE_FURNACE 조건에 따라 분기함 */
        size = bounded(picture.width * .95f, 30, 88);
        color = (Color){255, 111, 40, 255}; /* 색상(color): (Color){255, 111, 40, 255} 저장 */
    }
    if (kind == GAME_SCENE_MAGIC) {
        size = bounded(picture.width * .90f, 30, 96); /* 크기(size): bounded 반환값 저장 */
        color = (Color){84, 199, 255, 255};
    }
    if (kind == GAME_SCENE_BEACON) { /* kind == GAME_SCENE_BEACON 조건에 따라 분기함 */
        size = 144;
        color = (Color){255, 225, 150, 255}; /* 색상(color): (Color){255, 225, 150, 255} 저장 */
    }
    float flicker = kind == GAME_SCENE_FURNACE || kind == GAME_SCENE_TORCH /* flicker: 초기값으로 kind == GAME_SCENE_FURNACE || kind == GAME_SCENE_TORCH 이용 */
                        ? .94f + .04f * sinf(time * 7.7f + (float)id * .73f) +
                              .02f * sinf(time * 13.1f + (float)id * 1.13f) /* .02f * sinf(time * 13.1f + (float)id * 1.13f) 지정 필드의 초기값을 구성함 */
                        : 1.0f;
    p->lights[p->light_count++] = (GameSceneLight){.position = {screen.x, y, z},
                                                   .screen = screen, /* .screen: 2차원 벡터(screen) 저장 */
                                                   .color = color,
                                                   .radius = size,
                                                   .strength = strength * flicker, /* .strength: strength * flicker 저장 */
                                                   .direction = time * .47f + (float)id * .618f,
                                                   .cone = kind == GAME_SCENE_BEACON ? .30f : 0,
                                                   .kind = kind}; /* .kind: kind} 저장 */
}
/* 받침이 땅(ground_y)에 닿는 고정 불. 화면 위치는 아틀라스의 불꽃 중심입니다. */
static void ground_fire(GameSceneProfile *p, int kind, float x, float ground_y, float time, int id) { /* 지상 불꽃 관련 처리를 수행함 */
    if (p->light_count >= 8)
        return; /* 현재 함수 처리를 끝냄 */
    const GameFireRow *row = &GAME_STATIONARY_ROWS[kind == GAME_SCENE_BRAZIER ? GAME_STATIONARY_BRAZIER
                                                                              : GAME_STATIONARY_CAMPFIRE];
    Vector2 screen = {x - (float)row->base_x + row->flame_x, ground_y - (float)(row->base_y + 1) + row->flame_y}; /* 2차원 벡터(screen): 배열·구조체 초기 항목을 지정함 */
    float z = fmaxf(1, (ground_y - screen.y) / .9f);
    float flicker = .93f + .05f * sinf(time * 8.3f + (float)id * .91f) + .02f * sinf(time * 13.7f + (float)id);
    p->lights[p->light_count++] = (GameSceneLight){.position = {screen.x, ground_y, z}, /* p->lights[p->light_count++]: (GameSceneLight){.position = {screen.x, ground_y, z} 저장 */
                                                   .screen = screen,
                                                   .color = kind == GAME_SCENE_BRAZIER ? (Color){255, 150, 62, 255}
                                                                                       : (Color){255, 140, 54, 255}, /* .color의 초기값·계산식을 이어 구성함 */
                                                   .radius = kind == GAME_SCENE_BRAZIER ? 58.0f : 66.0f,
                                                   .strength = .92f * flicker,
                                                   .direction = 0, /* .direction: 0 저장 */
                                                   .cone = 0,
                                                   .kind = kind}; /* .kind: kind} 저장 */
}
/* 모든 건물이 아니라 야영지·검문·모임 장소에만 고정 불을 둡니다. */
static int fire_site(int type) { /* 불꽃 site 관련 처리를 수행함 */
    switch (type) {
    case CORE_BLD_GATHERER: /* CORE_BLD_GATHERER인 경우를 처리함 */
    case CORE_BLD_LOGGING_SITE:
        return GAME_SCENE_CAMPFIRE;
    case CORE_BLD_TOWER: /* CORE_BLD_TOWER인 경우를 처리함 */
    case CORE_BLD_MARKET:
        return GAME_SCENE_BRAZIER;
    default: /* 개별 항목과 일치하지 않는 기본 경우를 처리함 */
        return -1; /* -1 반환 */
    }
}
int game_scene_profile(const CoreBuildingView *b, Rectangle picture, float time, GameSceneProfile *p) { /* 장면 기준점 관련 처리를 수행함 */
    if (!p)
        return 0;
    memset(p, 0, sizeof(*p)); /* p 메모리를 0으로 채움 */
    if (!b || b->type < 0 || b->type >= CORE_BLD_COUNT || picture.width <= 0 || picture.height <= 0)
        return 0;
    const SourceProfile *s = &sources[b->type]; /* s: 초기값으로 &sources[b->type] 이용 */
    int r = b->rotation & 3;
    if (s->shape == SHAPE_FLAT || b->kind_flags & CORE_EXP_PLOT)
        return 0; /* 0 반환 */
    float x = picture.x + picture.width * .5f, front = picture.y + picture.height * s->base[r];
    float half = picture.width * s->half_width[r];
    float depth = fminf((float)b->h * 16.0f * .84f, picture.height * s->depth[r]); /* 깊이(depth): 초기값으로 (float)b->h * 16.0f * .84f·picture.height * s->depth[r] 중 작은 값 이용 */
    float center_y = front - depth * .5f;
    float wall = fmaxf(2, (center_y - (picture.y + picture.height * s->wall_top[r])) / .9f);
    float top = fmaxf(wall, (center_y - (picture.y + picture.height * s->roof_top[r])) / .9f); /* 상단(top): 초기값으로 wall·(center_y - (picture.y + picture… 중 큰 값 이용 */
    if(s->shape==SHAPE_BLOCK)top=wall;
    p->front = front;
    p->wall_height = wall; /* p의 성벽 높이(wall_height): 성벽(wall) 저장 */
    p->roof_height = top;
    p->ground = (Rectangle){x - half, front - depth, half * 2, depth};
    if (b->type == CORE_BLD_LIGHTHOUSE) { /* b->type == CORE_BLD_LIGHTHOUSE 조건에 따라 분기함 */
        volume(p, 1, (Vector3){x, center_y, wall * .5f}, (Vector3){half, depth * .5f, wall * .5f}, 1);
        float cap_base = fmaxf(wall, (center_y - (picture.y + picture.height * .18f)) / .9f);
        volume(p, 2, (Vector3){x, center_y, cap_base}, /* volume 함수를 호출함 */
               (Vector3){half * .90f, depth * .52f, fmaxf(1, top - cap_base)}, 0);
        /* 등실은 빈 공간으로 남기고 가는 기둥만 빛을 가립니다. */
        for (int side = -1; side <= 1; side += 2)
            volume(p, 0, (Vector3){x + (float)side * half * .72f, center_y, (wall + cap_base) * .5f},
                   (Vector3){fmaxf(.5f, half * .045f), depth * .40f, (cap_base - wall) * .5f}, 0); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
    } else if (s->shape == SHAPE_GATE) {
        float post = half * .28f;
        volume(p, 0, (Vector3){x - half + post, center_y, wall * .5f}, /* volume 함수를 호출함 */
               (Vector3){post, depth * .5f, wall * .5f}, 1);
        volume(p, 0, (Vector3){x + half - post, center_y, wall * .5f},
               (Vector3){post, depth * .5f, wall * .5f}, 1); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
        volume(p, 0, (Vector3){x, center_y, wall * .87f}, (Vector3){half, depth * .5f, wall * .13f}, 0);
    } else if (s->shape == SHAPE_KEEP) {
        volume(p, 0, (Vector3){x, center_y, wall * .5f}, (Vector3){half * .67f, depth * .5f, wall * .5f}, 1); /* volume 함수를 호출함 */
        volume(p, 2, (Vector3){x, center_y, wall}, (Vector3){half * .71f, depth * .54f, top - wall}, 0);
        for (int side = -1; side <= 1; side += 2)
            volume(p, 1, (Vector3){x + (float)side * half * .79f, center_y, top * .43f}, /* volume 함수를 호출함 */
                   (Vector3){half * .22f, depth * .43f, top * .43f}, 1);
    } else if (s->shape == SHAPE_OPEN) {
        for (int side = -1; side <= 1; side += 2) /* int side = -1부터 side <= 1 동안 반복함 */
            volume(p, 0, (Vector3){x + (float)side * half * .88f, center_y, wall * .5f},
                   (Vector3){fmaxf(.8f, half * .07f), depth * .45f, wall * .5f}, 1);
    } else if (s->shape == SHAPE_PIT) { /* 앞 조건이 아니면 s->shape == SHAPE_PIT 조건에 따라 분기함 */
        volume(p, 1, (Vector3){x, center_y, wall * .40f}, (Vector3){half, depth * .5f, wall * .4f}, 1);
        volume(p, 1, (Vector3){x - half * .24f, center_y - depth * .12f, top * .48f},
               (Vector3){half * .58f, depth * .35f, top * .48f}, 0); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
    } else {
        int kind = s->shape == SHAPE_TOWER ? 1 : 0;
        volume(p, kind, (Vector3){x, center_y, wall * .5f}, (Vector3){half, depth * .5f, wall * .5f}, 1); /* volume 함수를 호출함 */
    }
    if (b->type != CORE_BLD_LIGHTHOUSE && s->shape != SHAPE_KEEP && s->shape != SHAPE_WALL &&
        s->shape != SHAPE_PIT && top > wall + .5f) /* if의 조건식에 s->shape != SHAPE_PIT && top > wall + .5f) 항목을 결합함 */
        volume(p, 2, (Vector3){x, center_y, wall}, (Vector3){half * 1.02f, depth * .54f, top - wall}, 0);
    Anchor chimney = s->chimney[r];
    if (chimney.u >= 0) { /* chimney.u >= 0 조건에 따라 분기함 */
        float sy = picture.y + picture.height * chimney.v, cy = front - depth * .60f;
        float z = fmaxf(3, (cy - sy) / .9f);
        /* 일터 굴뚝은 일꾼이 배치되어 가동 중이면 근무 교대 사이에도 연기를 냅니다. */
        int smoke = eligible(b, s->policy == POLICY_WORK ? POLICY_SERVICE : s->policy);
        if (s->policy == POLICY_HOME && (b->flags & CORE_BF_COLD))
            smoke = 0; /* 연기(smoke): 0 저장 */
        p->chimneys[p->chimney_count++] =
            (GameSceneChimney){.position = {picture.x + picture.width * chimney.u, cy, z},
                               .extent = {fmaxf(.8f, picture.width * .025f), fmaxf(.8f, depth * .055f), /* .extent: 배열·구조체 초기 항목을 지정함 */
                                          fmaxf(1.5f, picture.height * .045f)},
                               .smoke = smoke}; /* .smoke: smoke} 저장 */
    }
    if (b->state != CORE_BSTATE_ACTIVE)
        return 1; /* 1 반환 */
    /* 횃불·등불 개구부는 일하지 않는 밤에도 켜 두고, 창·문 불빛만 근무·거주 상태를 따릅니다. */
    int windows = windows_lit(b, s->policy), lamp = s->light_kind == GAME_SCENE_TORCH;
    if (lamp || windows) {
        float strength = s->light_kind == GAME_SCENE_WINDOW ? .44f : .68f; /* 힘(strength): 초기값으로 s->light_kind == GAME_SCENE_WINDOW ? .44f : .68f 이용 */
        light(p, picture, s->opening[r], s->light_kind, 0, strength, time, b->id);
        if ((s->pair_mask & (1u << (unsigned)r)) && fabsf(s->opening[r].u - .5f) > .08f) {
            Anchor second = {1.0f - s->opening[r].u, s->opening[r].v}; /* second: 배열·구조체 초기 항목을 지정함 */
            light(p, picture, second, s->light_kind, 0, strength, time, b->id + 1); /* 광원 처리에 light 함수를 이용함 */
        }
    }
    int feature = s->feature_kind == GAME_SCENE_FURNACE  ? !production_fire(b->type) || eligible(b, POLICY_WORK) /* feature: 초기값으로 s->feature_kind == GAME_SCENE_FURNACE ? !production_fire(b->type) || elig… 이용 */
                  : s->feature_kind == GAME_SCENE_MAGIC  ? windows
                  : s->feature_kind == GAME_SCENE_BEACON ? b->operating && (b->worker_slots == 0 || b->workers > 0)
                                                         : 1; /* : 1 식의 인자·연산을 이어 구성함 */
    if (feature)
        light(p, picture, s->feature[r], s->feature_kind, s->feature_kind == GAME_SCENE_BEACON ? depth * .50f : 0,
              s->feature_kind == GAME_SCENE_FURNACE ? .85f /* light 호출의 후속 인자를 지정함: s->feature_kind == GAME_SCENE_FURNACE ? .85f */
              : s->feature_kind == GAME_SCENE_MAGIC ? .65f
                                                    : .90f,
              time, b->id + 2); /* light 호출의 후속 인자를 지정함: time, b->id + 2) */
    if (b->type == CORE_BLD_KEEP && r == 0) {
        Anchor second = {1.0f - s->feature[r].u, s->feature[r].v};
        light(p, picture, second, GAME_SCENE_TORCH, 0, .90f, time, b->id + 3); /* 광원 처리에 light 함수를 이용함 */
    }
    int site = fire_site(b->type);
    if (site >= 0) { /* site >= 0 조건에 따라 분기함 */
        /* 정문 쪽 오른편 바닥에 둡니다. 그림 사각형 안에 받침이 들어오도록 제한합니다. */
        float offset = site == GAME_SCENE_CAMPFIRE ? -.30f : .40f;
        float fx = bounded(x + picture.width * offset, picture.x + 8, picture.x + picture.width - 8);
        ground_fire(p, site, fx, fminf(front, picture.y + picture.height - 1), time, b->id + 5); /* 지상 불꽃 처리에 ground_fire 함수를 이용함 */
    }
    return 1; /* 1 반환 */
}
int game_scene_profile_validate(void) { /* 장면 기준점 처리를 검증함 */
    int errors = 0, lamps = 0, count = (int)(sizeof(sources) / sizeof(sources[0])); /* 오류수(errors): 초기값으로 0, lamps = 0, count = (int)(sizeof(sources) / sizeof(sources[0])) 이용 */
    errors += count != CORE_BLD_COUNT;
    for (int type = 0; type < count; type++) {
        const SourceProfile *s = &sources[type]; /* s: 초기값으로 &sources[type] 이용 */
        errors += s->type != type;
        for (int rotation = 0; rotation < 4; rotation++) {
            CoreBuildingView b = {.id = type + 1, /* 건물 조회값(b): 배열·구조체 초기 항목을 지정함 */
                                  .type = type,
                                  .w = 3,
                                  .h = 2, /* .h: 2 저장 */
                                  .state = CORE_BSTATE_ACTIVE,
                                  .workers = 2,
                                  .working_now = 1, /* .working_now: 1 저장 */
                                  .residents = 3,
                                  .operating = 1,
                                  .rotation = rotation}; /* .rotation: rotation} 저장 */
            Rectangle picture = {40, 30, 72, 80};
            GameSceneProfile p;
            int present = game_scene_profile(&b, picture, 2, &p); /* present: 초기값으로 game_scene_profile 반환값 이용 */
            errors += (s->shape != SHAPE_FLAT) != present;
            for (int v = 0; v < p.volume_count; v++) {
                Vector3 e = p.volumes[v].extent; /* 3차원 벡터(e): 초기값으로 p.volumes[v].extent 이용 */
                errors +=
                    !isfinite(e.x) || !isfinite(e.y) || !isfinite(e.z) || e.x <= 0 || e.y <= 0 || e.z <= 0; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            }
            for (int l = 0; l < p.light_count; l++) {
                GameSceneLight *a = &p.lights[l]; /* a: 초기값으로 &p.lights[l] 이용 */
                errors += fabsf(a->position.x - a->screen.x) > .001f ||
                          fabsf(a->position.y - a->position.z * .9f - a->screen.y) > .001f;
                errors += a->screen.x < picture.x || a->screen.x > picture.x + picture.width || /* 오류수(errors): a->screen.x < picture.x || a->screen.x > picture.x + picture.width || 더함 */
                          a->screen.y < picture.y || a->screen.y > picture.y + picture.height;
                errors += !isfinite(a->position.z) || a->radius <= 0 || a->strength <= 0; /* 오류수(errors): !isfinite(a->position.z) || a->radius <= 0 || a->strength <= 0 더함 */
            }
            b.state = CORE_BSTATE_RUINED;
            (void)game_scene_profile(&b, picture, 2, &p); /* 장면 기준점 처리에 game_scene_profile 함수를 이용함 */
            errors += p.light_count != 0;
            for (int c = 0; c < p.chimney_count; c++)
                errors += p.chimneys[c].smoke != 0; /* 오류수(errors): p.chimneys[c].smoke != 0 더함 */
            b.state = CORE_BSTATE_ACTIVE;
            b.workers = b.working_now = b.residents = 0;
            b.operating = 0; /* b의 가동여부(operating): 0 저장 */
            (void)game_scene_profile(&b, picture, 2, &p);
            /* 일하지 않는 건물: 창·문·마법·생산 불·등대 빛은 꺼지고 횃불·화로·모닥불만 남습니다. */
            for (int l = 0; l < p.light_count && s->policy != POLICY_ALWAYS; l++) {
                int kind = p.lights[l].kind;
                errors += kind == GAME_SCENE_WINDOW || kind == GAME_SCENE_DOOR || kind == GAME_SCENE_MAGIC || /* 오류수(errors): kind == GAME_SCENE_WINDOW || kind == GAME_SCENE_DOOR || kind == GAME_SCEN… 더함 */
                          kind == GAME_SCENE_BEACON || (kind == GAME_SCENE_FURNACE && production_fire(type));
            }
            lamps += p.light_count; /* lamps: p의 광원 개수(light_count) 더함 */
            for (int c = 0; c < p.chimney_count; c++)
                errors += p.chimneys[c].smoke != 0; /* 오류수(errors): p.chimneys[c].smoke != 0 더함 */
        }
    }
    /* 문은 네 방향 모두 양쪽 기둥에 횃불을 둡니다. */
    static const int gates[4] = {CORE_BLD_GATE, CORE_BLD_PALISADE_GATE, CORE_BLD_STONE_GATE, CORE_BLD_IRON_GATE};
    for (int g = 0; g < 4; g++)
        for (int rotation = 0; rotation < 4; rotation++) { /* int rotation = 0부터 rotation < 4 동안 반복함 */
            CoreBuildingView gate = {.id = 1, .type = gates[g], .w = 3, .h = 1, .state = CORE_BSTATE_ACTIVE,
                                     .rotation = rotation};
            GameSceneProfile p; /* p 저장 공간을 선언함 */
            (void)game_scene_profile(&gate, (Rectangle){0, 0, 48, 20}, 0, &p);
            int torches = 0;
            for (int l = 0; l < p.light_count; l++) /* int l = 0부터 l < p.light_count 동안 반복함 */
                torches += p.lights[l].kind == GAME_SCENE_TORCH;
            errors += torches < 2; /* 오류수(errors): torches < 2 더함 */
        }
    printf("SCENE PROFILES: types=%d rotations=%d idle_lamps=%d errors=%d\n", count, count * 4, lamps, errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}
