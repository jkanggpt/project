/* sprite_layout.c — 세이브·길찾기는 점유 칸, 그림은 지면 기준점으로 배치합니다. */
#include "sprite_layout.h"
#include <castle_expansion.h>
#include <math.h> /* math.h의 선언을 이용함 */

int game_animal_variant_kind(int row) { /* 아종 시트 행에 대응하는 원종 번호를 구함 */
    static const int kinds[10] = {15, 12, 37, 12, 11, 4, 14, 15, 13, 0};
    return row >= 0 && row < 10 ? kinds[row] : -1; /* row >= 0 && row < 10 ? kinds[row] : -1 반환 */
}
int game_work_effect_kind(int type) { /* 건물 직종에 대응하는 근무 효과 번호를 구함 */
    switch (type) { /* type 값별 처리로 분기함 */
    case CORE_BLD_GARDEN:
    case CORE_BLD_CROPLAND:
    case CORE_BLD_FARM: /* CORE_BLD_FARM인 경우를 처리함 */
        return 1;
    case CORE_BLD_ORCHARD:
        return 2; /* 2 반환 */
    case CORE_BLD_GREENHOUSE:
        return 3;
    case CORE_BLD_IRRIGATED_FARM: /* CORE_BLD_IRRIGATED_FARM인 경우를 처리함 */
        return 4;
    case CORE_BLD_LUMBER:
    case CORE_BLD_LOGGING_BASE: /* CORE_BLD_LOGGING_BASE인 경우를 처리함 */
    case CORE_BLD_LOGGING_SITE:
        return 5;
    case CORE_BLD_FORESTRY: /* CORE_BLD_FORESTRY인 경우를 처리함 */
        return 6;
    case CORE_BLD_QUARRY:
        return 7; /* 7 반환 */
    case CORE_BLD_MINE:
    case CORE_BLD_MANA_MINE:
    case CORE_BLD_ULTRADEEP_MINE: /* CORE_BLD_ULTRADEEP_MINE인 경우를 처리함 */
        return 8;
    case CORE_BLD_CLAY_PIT:
        return 9; /* 9 반환 */
    case CORE_BLD_HERB_GARDEN:
    case CORE_BLD_GATHERER:
        return 10; /* 10 반환 */
    case CORE_BLD_RANCH:
    case CORE_BLD_PASTURE:
    case CORE_BLD_BREEDING_CENTER: /* CORE_BLD_BREEDING_CENTER인 경우를 처리함 */
        return 11;
    case CORE_BLD_SAWMILL:
        return 12; /* 12 반환 */
    case CORE_BLD_KILN:
        return 13;
    case CORE_BLD_BLAST_FURNACE: /* CORE_BLD_BLAST_FURNACE인 경우를 처리함 */
    case CORE_BLD_SMELTER:
        return 14;
    case CORE_BLD_MAGIC_WORKSHOP: /* CORE_BLD_MAGIC_WORKSHOP인 경우를 처리함 */
        return 15;
    case CORE_BLD_STALL:
    case CORE_BLD_MARKET: /* CORE_BLD_MARKET인 경우를 처리함 */
    case CORE_BLD_TRADING_POST:
        return 16;
    case CORE_BLD_SCHOOL: /* CORE_BLD_SCHOOL인 경우를 처리함 */
    case CORE_BLD_LIBRARY:
    case CORE_BLD_ACADEMY:
        return 17; /* 17 반환 */
    case CORE_BLD_HEALER:
    case CORE_BLD_CLINIC:
    case CORE_BLD_HOSPITAL: /* CORE_BLD_HOSPITAL인 경우를 처리함 */
        return 18;
    case CORE_BLD_HUNTER_CAMP:
    case CORE_BLD_HUNTING_LODGE: /* CORE_BLD_HUNTING_LODGE인 경우를 처리함 */
        return 19;
    case CORE_BLD_WAREHOUSE:
    case CORE_BLD_GRANARY: /* CORE_BLD_GRANARY인 경우를 처리함 */
    case CORE_BLD_LOGISTICS:
        return 20;
    case CORE_BLD_BARRACKS: /* CORE_BLD_BARRACKS인 경우를 처리함 */
    case CORE_BLD_GARRISON:
        return 21;
    case CORE_BLD_BATHHOUSE: /* CORE_BLD_BATHHOUSE인 경우를 처리함 */
    case CORE_BLD_TAVERN:
    case CORE_BLD_THEATRE:
    case CORE_BLD_CHURCH: /* CORE_BLD_CHURCH인 경우를 처리함 */
    case CORE_BLD_ART_MUSEUM:
        return 22;
    case CORE_BLD_OBSERVATORY: /* CORE_BLD_OBSERVATORY인 경우를 처리함 */
        return 23;
    default:
        return 0; /* 0 반환 */
    }
}
int game_animal_variant(int kind, int biome) { /* 동물의 바이옴 아종 표시 행을 선택함 */
    if (kind == 15 && biome == CORE_BIOME_MOUNTAIN)
        return 0;
    if (kind == 12 && biome == CORE_BIOME_MOUNTAIN) /* kind == 12 && biome == CORE_BIOME_MOUNTAIN 조건에 따라 분기함 */
        return 1;
    if (kind == 37 && (biome == CORE_BIOME_FOREST || biome == CORE_BIOME_TAIGA))
        return 2; /* 2 반환 */
    if (kind == 12 && biome == CORE_BIOME_SNOW)
        return 3;
    if (kind == 11 && biome == CORE_BIOME_SNOW) /* kind == 11 && biome == CORE_BIOME_SNOW 조건에 따라 분기함 */
        return 4;
    if (kind == 4 && biome == CORE_BIOME_SNOW)
        return 5; /* 5 반환 */
    if (kind == 14 && biome == CORE_BIOME_WETLAND)
        return 6;
    if (kind == 15 && biome == CORE_BIOME_DESERT) /* kind == 15 && biome == CORE_BIOME_DESERT 조건에 따라 분기함 */
        return 7;
    if (kind == 13 && biome == CORE_BIOME_SWAMP)
        return 8; /* 8 반환 */
    if (kind == 0 && biome == CORE_BIOME_DESERT)
        return 9;
    return -1; /* -1 반환 */
}

GameSpriteBox game_building_sprite(int type, int x, int y, int w, int h, int image_w, int image_h) { /* game_building_sprite: 건물 방향·계절에 맞는 그림과 배치 영역을 구함 */
    static const float rise[CORE_BLD_COUNT] = {24, 16, 8, 16, 12, 12, 16, 16, 16, 24, 32, 8, 16, 16, 36, 0}; /* rise[CORE_BLD_COUNT]: 배열·구조체 초기 항목을 지정함 */
    float width = w * GAME_TILE_SIZE, height = h * GAME_TILE_SIZE;
    if (type >= 0 && type < CORE_BLD_COUNT && image_w > 0 && image_h > 0) {
        float scale = fmaxf(width / image_w, (height + rise[type]) / image_h); /* 배율(scale): 초기값으로 width / image_w·(height + rise[type]) / image_h 중 큰 값 이용 */
        width = image_w * scale;
        height = image_h * scale; /* 높이(height): image_h * scale 저장 */
    }
    return (GameSpriteBox){(x + w * 0.5f) * GAME_TILE_SIZE - width * 0.5f, (y + h) * GAME_TILE_SIZE - height,
                           width, height}; /* return 호출의 후속 인자를 지정함: width, height} */
}
GameSpriteBox game_expansion_building_sprite(const CoreBuildingView *b, int image_w, int image_h) { /* 논리 점유와 원화 비율을 반영한 건물 그림 크기를 구함 */
    float width = b->w * 16.0f, height; /* 너비(width): 초기값으로 b->w * 16.0f, height 이용 */
    if (b->kind_flags & CORE_EXP_PLOT)
        return (GameSpriteBox){b->x * 16.0f, b->y * 16.0f, width, b->h * 16.0f};
    if (b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE)) /* b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE) 조건에 따라 분기함 */
        return (GameSpriteBox){b->x * 16.0f, b->y * 16.0f - 4, width, b->h * 16.0f + 4};
    height = b->h * 16.0f + (b->worker_slots || b->resident_slots || b->type == CORE_BLD_KEEP ? 24 : 10);
    if (image_w > 0 && image_h > 0) { /* image_w > 0 && image_h > 0 조건에 따라 분기함 */
        float scale = fmaxf(width / image_w, height / image_h);
        width = image_w * scale;
        height = image_h * scale; /* 높이(height): image_h * scale 저장 */
    }
    width = fminf(width, b->w * 16.0f * 1.10f + 4.0f);
    if (image_w > 0 && image_h > 0) /* image_w > 0 && image_h > 0 조건에 따라 분기함 */
        height = fmaxf(b->h * 16.0f, fminf(height, width * image_h / (float)image_w));
    if (b->type == CORE_BLD_WINDMILL && image_w > 0 && image_h > 0) {
        width=b->w*16.0f/.66f; /* 받침 소품을 제외한 몸통 너비를 점유 3칸에 맞춤 */
        height=fmaxf(b->h*16.0f+24,width*image_h/image_w);
    }
    if (b->type == CORE_BLD_LOGGING_BASE) /* 기존 평지붕 디자인의 높이를 보강함 */
        height=fmaxf(height*1.20f,b->h*16.0f+24);
    return (GameSpriteBox){(b->x + b->w * 0.5f) * 16 - width / 2, (b->y + b->h) * 16 - height, width, height}; /* (GameSpriteBox){(b->x + b->w * 0.5f) * 16 - width / 2, (b->y + b->h) * 16… 반환 */
}
/* 잘린 그림의 표시 영역을 원본 전체 캔버스 좌표로 되돌림 */
GameSpriteBox game_building_canvas(GameSpriteBox dest,GameSpriteBox crop,int width,int height) { /* game_building_canvas 함수의 처리 범위를 정의함 */
    if(crop.w<=0 || crop.h<=0)return dest; /* 빈 이미지의 나눗셈을 방지함 */
    float sx=dest.w/crop.w,sy=dest.h/crop.h;
    return (GameSpriteBox){dest.x-crop.x*sx,dest.y-crop.y*sy,width*sx,height*sy}; /* (GameSpriteBox){dest.x-crop.x*sx,dest.y-crop.y*sy,width*sx,height*sy} 반환 */
}

int game_wall_mask(const uint8_t *cost, int width, int height, int x, int y) { /* game_wall_mask: 이웃 성벽·성문의 연결 비트를 계산함 */
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
    int i, mask = 0;
    if (!cost)
        return 0; /* 0 반환 */
    for (i = 0; i < 4; i++) {
        int xx = x + dx[i], yy = y + dy[i];
        if (xx >= 0 && yy >= 0 && xx < width && yy < height) { /* xx >= 0 && yy >= 0 && xx < width && yy < height 조건에 따라 분기함 */
            int value = cost[yy * width + xx];
            if (value == CORE_COST_WALL || value == CORE_COST_GATE)
                mask |= 1 << i; /* 마스크(mask): 1 << i 비트 표식을 합침 */
        }
    }
    return mask; /* 마스크(mask) 반환 */
}
GameSpriteBox game_actor_sprite(float feet_x, float feet_y, float height) { /* 이동 객체의 발밑 기준 그림 영역을 구함 */
    return (GameSpriteBox){feet_x - height * 0.5f, feet_y - height, height, height}; /* (GameSpriteBox){feet_x - height * 0.5f, feet_y - height, height, height} 반환 */
}
int game_draw_compare(const void *left, const void *right) { /* compare 처리를 그림 */
    const GameDrawItem *a = (const GameDrawItem *)left, *b = (const GameDrawItem *)right; /* a: 초기값으로 (const GameDrawItem *)left, *b = (const GameDrawItem *)right 이용 */
    if (a->depth < b->depth)
        return -1;
    if (a->depth > b->depth) /* a->depth > b->depth 조건에 따라 분기함 */
        return 1;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1; /* a->kind < b->kind ? -1 : 1 반환 */
    return (a->key > b->key) - (a->key < b->key);
}
int game_villager_art(int id) { /* 성별·머리색·변형에 맞는 주민 외형 번호를 구함 */
    /* 직업과 분리해 저장·로드·일터 변경에도 같은 주민의 외형을 유지합니다. */
    return id > 0 ? (id - 1) % GAME_VILLAGER_DESIGNS : 0;
}
int game_walk_facing(float dx, float dy, int previous) { /* 이동 벡터로 정면·후면·옆면과 반전 여부를 정함 */
    if (fabsf(dx) + fabsf(dy) < 0.0001f)
        return previous;
    if (fabsf(dx) >= fabsf(dy)) /* fabsf(dx) >= fabsf(dy) 조건에 따라 분기함 */
        return dx > 0 ? FACE_RIGHT : FACE_LEFT;
    return dy > 0 ? FACE_DOWN : FACE_UP; /* dy > 0 ? FACE_DOWN : FACE_UP 반환 */
}
int game_road_mask(const uint8_t *roads,const uint8_t *cost,int width,int height,int x,int y) { /* game_road_mask: 상하좌우와 대각선의 도로 연결 비트를 계산함 */
    static const int dx[8]={0,1,0,-1,1,1,-1,-1},dy[8]={-1,0,1,0,-1,1,1,-1}; /* dx[8]: 배열·구조체 초기 항목을 지정함 */
    int mask=0;if(!roads)return 0;
    for(int k=0;k<8;k++) {
        int xx=x+dx[k],yy=y+dy[k];if(xx<0 || yy<0 || xx>=width || yy>=height)continue; /* 비교가로좌표(xx): 초기값으로 x+dx[k],yy=y+dy[k];if(xx<0 || yy<0 || xx>=width || yy>=height)continue 이용 */
        int p=yy*width+xx;if(roads[p] || (cost && cost[p]==CORE_COST_GATE))mask|=1<<k;
    }
    return mask; /* 마스크(mask) 반환 */
}
int game_rotor_frame(double seconds, int type, int running) { /* game_rotor_frame: 실시간 시계에서 회전 부품의 3프레임 위상을 구함 */
    if (!running || !isfinite(seconds) || seconds < 0) return 0; /* !running || !isfinite(seconds) || seconds < 0 조건에 따라 분기함 */
    double cycle = type == CORE_BLD_WINDMILL ? 4.8 : 7.2;
    return (int)fmod(floor(seconds * 3.0 / cycle), 3.0); /* fmod 반환값 반환 */
}
int game_building_rotor_frame(const CoreBuildingView *b,double seconds) { /* game_building_rotor_frame: 완공 건물의 느린 회전 프레임을 고름 */
    if(!b || b->state!=CORE_BSTATE_ACTIVE || (b->type!=CORE_BLD_WINDMILL && b->type!=CORE_BLD_IRRIGATED_FARM))return -1; /* !b || b->state!=CORE_BSTATE_ACTIVE || (b->type!=CORE_BLD_WINDMILL && b->type!=CORE… 조건으로 완공·가동 상태를 구분함 */
    /* 바람과 물에 의한 회전은 직원·출근·일당 정산과 분리합니다. 정지 시 시계도 멈춥니다. */
    return game_rotor_frame(seconds,b->type,1);
}
int game_walk_frame(float distance, int moving) { /* 이동 시간에서 네 프레임의 걷기 위상을 구함 */
    if (!moving || !isfinite(distance) || distance < 0)
        return 1;
    return (int)(fmodf(distance, 0.8f) * 5.0f) % 4; /* (int)(fmodf(distance, 0.8f) * 5.0f) % 4 반환 */
}
GameSpriteFrame game_villager_frame(int id, int facing, float distance, int moving) { /* 주민 행동·방향에 맞는 스프라이트 셀을 고름 */
    int direction = facing == FACE_LEFT ? FACE_RIGHT : facing; /* 방향(direction): 초기값으로 facing == FACE_LEFT ? FACE_RIGHT : facing 이용 */
    if (direction < FACE_DOWN || direction > FACE_UP)
        direction = FACE_DOWN;
    return (GameSpriteFrame){direction * 4 + game_walk_frame(distance, moving), game_villager_art(id), /* (GameSpriteFrame){direction * 4 + game_walk_frame(distance, moving), game… 반환 */
                             facing == FACE_LEFT};
}

/* 광맥 재고는 그대로 두고 표시만 성기게 합니다. 작은 광맥도 4×4 구역마다 대표 한 곳을 남깁니다. */
static uint32_t rock_noise(int x, int y) { /* rock 잡음 관련 처리를 수행함 */
    uint32_t n = (uint32_t)x * 0x9e3779b9u ^ (uint32_t)y * 0x85ebca6bu;
    n ^= n >> 16; /* n: n >> 16 비트를 반전함 */
    n *= 0x7feb352du;
    n ^= n >> 15;
    return n; /* n 반환 */
}
static int rock_kind(const CoreExpansionTileView *tile) { /* rock 종류 관련 처리를 수행함 */
    return tile->ore_milli > 0 ? tile->ore_kind : CORE_RES_STONE; /* tile->ore_milli > 0 ? tile->ore_kind : CORE_RES_STONE 반환 */
}
int game_rock_marker(const CoreExpansionTileView *tiles, const uint8_t *roads, const uint8_t *blocked, /* 광상 전체를 덮지 않도록 지상 바위 표시 여부를 정함 */
                     int width, int height, int x, int y) { /* game_rock_marker 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!tiles || x < 0 || y < 0 || x >= width || y >= height)
        return 0;
    int p = y * width + x; /* p: 초기값으로 y * width + x 이용 */
    const CoreExpansionTileView *tile = &tiles[p];
    if (!tile->rock_variant || (!tile->stone_milli && !tile->ore_milli) || (roads && roads[p]) ||
        (blocked && blocked[p])) /* if의 조건식에 (blocked && blocked[p])) 항목을 결합함 */
        return 0;
    uint32_t score = rock_noise(x, y);
    if (score % 5 == 0) /* score % 5 == 0 조건에 따라 분기함 */
        return 1;
    int kind = rock_kind(tile);
    for (int yy = y / 4 * 4; yy < y / 4 * 4 + 4 && yy < height; yy++) /* int yy = y / 4 * 4부터 yy < y / 4 * 4 + 4 && yy < height 동안 반복함 */
        for (int xx = x / 4 * 4; xx < x / 4 * 4 + 4 && xx < width; xx++) {
            int q = yy * width + xx;
            const CoreExpansionTileView *other = &tiles[q]; /* 타일 정보(other): 초기값으로 &tiles[q] 이용 */
            if (!other->rock_variant || (!other->stone_milli && !other->ore_milli) || (roads && roads[q]) ||
                (blocked && blocked[q]) || rock_kind(other) != kind)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            uint32_t candidate = rock_noise(xx, yy);
            if (candidate < score || (candidate == score && q < p))
                return 0; /* 0 반환 */
        }
    return 1; /* 1 반환 */
}

/* 같은 부착 좌표로 게임과 카드의 정지 합성 그림을 만듭니다. */
GameSpriteBox game_building_attachment(int type, int rotation) { /* 회전 부품의 몸체 부착 좌표와 크기를 구함 */
    int r = rotation & 3;
    if (type == CORE_BLD_WINDMILL) { /* type == CORE_BLD_WINDMILL 조건에 따라 분기함 */
        static const GameSpriteBox boxes[4] = {{.07f, .224f, .86f, .60f},
                                               {-.142f, .228f, .86f, .60f},
                                               {.08f, .226f, .86f, .60f}, /* boxes의 순서에 맞춰 {.08f, .226f, .86f, .60f} 초기 데이터를 배치함 */
                                               {.276f, .228f, .86f, .60f}};
        return boxes[r]; /* boxes[r] 반환 */
    }
    if (type == CORE_BLD_IRRIGATED_FARM) {
        static const GameSpriteBox boxes[4] = {{.68f, .32f, .40f, .44f}, /* boxes[4]: 배열·구조체 초기 항목을 지정함 */
                                               {.30f, .60f, .40f, .44f},
                                               {-.10f, .32f, .40f, .44f},
                                               {.30f, -.06f, .40f, .44f}}; /* boxes의 순서에 맞춰 {.30f, -.06f, .40f, .44f}} 초기 데이터를 배치함 */
        return boxes[r];
    }
    return (GameSpriteBox){0, 0, 0, 0}; /* (GameSpriteBox){0, 0, 0, 0} 반환 */
}
GameSpriteBox game_boat_seat(int kind, int direction, int seat) { /* 어선 방향별 승선 주민의 좌석 위치를 구함 */
    static const float seats[2][4][2][2] = {{{{.5f, .43f}, {.5f, .61f}}, /* static const float seats[2][4][2][2]: 배열·구조체 초기 항목을 지정함 */
                                             {{.43f, .5f}, {.61f, .5f}},
                                             {{.5f, .41f}, {.5f, .59f}},
                                             {{.4f, .5f}, {.58f, .5f}}}, /* boxes의 순서에 맞춰 {{.4f, .5f}, {.58f, .5f}}} 초기 데이터를 배치함 */
                                            {{{.45f, .49f}, {.57f, .62f}},
                                             {{.48f, .44f}, {.62f, .55f}},
                                             {{.43f, .42f}, {.57f, .54f}}, /* boxes의 순서에 맞춰 {{.43f, .42f}, {.57f, .54f}} 초기 데이터를 배치함 */
                                             {{.4f, .45f}, {.54f, .56f}}}};
    const float *p = seats[kind != 0][direction & 3][seat != 0];
    return (GameSpriteBox){p[0], p[1], 0, 0}; /* (GameSpriteBox){p[0], p[1], 0, 0} 반환 */
}
/* 중심 좌표 대신 실제 선체 경계에 그물의 안쪽 끝을 맞춥니다. 그물은 항상 고물 밖에 있습니다. */
GameSpriteBox game_boat_net(GameSpriteBox hull, int facing, float width, float height) { /* 배 후미 기준의 그물 표시 영역과 방향을 구함 */
    GameSpriteBox net = {hull.x + (hull.w - width) * .5f, hull.y + (hull.h - height) * .5f, width, height};
    switch (facing & 3) { /* facing & 3 값별 처리로 분기함 */
    case 0:
        net.y = hull.y + hull.h + 1;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 1:
        net.x = hull.x - width - 1;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 2:
        net.y = hull.y - height - 1;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case 3:
        net.x = hull.x + hull.w + 1;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    return net; /* 그물(net) 반환 */
}
int game_boat_net_on_water(GameSpriteBox net, const unsigned char *terrain, /* 그물 그림의 전체 영역이 수면 위인지 검사함 */
                           const unsigned char *roads, int width, int height) { /* game_boat_net_on_water 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    if (!terrain || width < 1 || height < 1 || net.w <= 0 || net.h <= 0)
        return 0;
    int x0 = (int)floorf(net.x / 16), y0 = (int)floorf(net.y / 16); /* x0: 초기값으로 정수 방향으로 내린 값 이용 */
    int x1 = (int)floorf((net.x + net.w - .001f) / 16);
    int y1 = (int)floorf((net.y + net.h - .001f) / 16);
    if (x0 < 0 || y0 < 0 || x1 >= width || y1 >= height) /* x0 < 0 || y0 < 0 || x1 >= width || y1 >= height 조건에 따라 분기함 */
        return 0;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) { /* int x = x0부터 x <= x1 동안 반복함 */
            int p = y * width + x;
            if (terrain[p] != CORE_TERRAIN_WATER || (roads && roads[p]))
                return 0; /* 0 반환 */
        }
    return 1; /* 1 반환 */
}
