/* sprite_layout.c — 세이브·길찾기는 점유 칸, 그림은 지면 기준점으로 배치합니다. */
#include "sprite_layout.h"
#include <castle_expansion.h>
#include <math.h>

int game_animal_variant_kind(int row) {
    static const int kinds[10] = {15, 12, 37, 12, 11, 4, 14, 15, 13, 0};
    return row >= 0 && row < 10 ? kinds[row] : -1;
}
int game_work_effect_kind(int type) {
    switch (type) {
    case CORE_BLD_GARDEN:
    case CORE_BLD_CROPLAND:
    case CORE_BLD_FARM:
        return 1;
    case CORE_BLD_ORCHARD:
        return 2;
    case CORE_BLD_GREENHOUSE:
        return 3;
    case CORE_BLD_IRRIGATED_FARM:
        return 4;
    case CORE_BLD_LUMBER:
    case CORE_BLD_LOGGING_BASE:
    case CORE_BLD_LOGGING_SITE:
        return 5;
    case CORE_BLD_FORESTRY:
        return 6;
    case CORE_BLD_QUARRY:
        return 7;
    case CORE_BLD_MINE:
    case CORE_BLD_MANA_MINE:
    case CORE_BLD_ULTRADEEP_MINE:
        return 8;
    case CORE_BLD_CLAY_PIT:
        return 9;
    case CORE_BLD_HERB_GARDEN:
    case CORE_BLD_GATHERER:
        return 10;
    case CORE_BLD_RANCH:
    case CORE_BLD_PASTURE:
    case CORE_BLD_BREEDING_CENTER:
        return 11;
    case CORE_BLD_SAWMILL:
        return 12;
    case CORE_BLD_KILN:
        return 13;
    case CORE_BLD_BLAST_FURNACE:
    case CORE_BLD_SMELTER:
        return 14;
    case CORE_BLD_MAGIC_WORKSHOP:
        return 15;
    case CORE_BLD_STALL:
    case CORE_BLD_MARKET:
    case CORE_BLD_TRADING_POST:
        return 16;
    case CORE_BLD_SCHOOL:
    case CORE_BLD_LIBRARY:
    case CORE_BLD_ACADEMY:
        return 17;
    case CORE_BLD_HEALER:
    case CORE_BLD_CLINIC:
    case CORE_BLD_HOSPITAL:
        return 18;
    case CORE_BLD_HUNTER_CAMP:
    case CORE_BLD_HUNTING_LODGE:
        return 19;
    case CORE_BLD_WAREHOUSE:
    case CORE_BLD_GRANARY:
    case CORE_BLD_LOGISTICS:
        return 20;
    case CORE_BLD_BARRACKS:
    case CORE_BLD_GARRISON:
        return 21;
    case CORE_BLD_BATHHOUSE:
    case CORE_BLD_TAVERN:
    case CORE_BLD_THEATRE:
    case CORE_BLD_CHURCH:
    case CORE_BLD_ART_MUSEUM:
        return 22;
    case CORE_BLD_OBSERVATORY:
        return 23;
    default:
        return 0;
    }
}
int game_animal_variant(int kind, int biome) {
    if (kind == 15 && biome == CORE_BIOME_MOUNTAIN)
        return 0;
    if (kind == 12 && biome == CORE_BIOME_MOUNTAIN)
        return 1;
    if (kind == 37 && (biome == CORE_BIOME_FOREST || biome == CORE_BIOME_TAIGA))
        return 2;
    if (kind == 12 && biome == CORE_BIOME_SNOW)
        return 3;
    if (kind == 11 && biome == CORE_BIOME_SNOW)
        return 4;
    if (kind == 4 && biome == CORE_BIOME_SNOW)
        return 5;
    if (kind == 14 && biome == CORE_BIOME_WETLAND)
        return 6;
    if (kind == 15 && biome == CORE_BIOME_DESERT)
        return 7;
    if (kind == 13 && biome == CORE_BIOME_SWAMP)
        return 8;
    if (kind == 0 && biome == CORE_BIOME_DESERT)
        return 9;
    return -1;
}

GameSpriteBox game_building_sprite(int type, int x, int y, int w, int h, int image_w, int image_h) {
    static const float rise[CORE_BLD_COUNT] = {24, 16, 8, 16, 12, 12, 16, 16, 16, 24, 32, 8, 16, 16, 36, 0};
    float width = w * GAME_TILE_SIZE, height = h * GAME_TILE_SIZE;
    if (type >= 0 && type < CORE_BLD_COUNT && image_w > 0 && image_h > 0) {
        float scale = fmaxf(width / image_w, (height + rise[type]) / image_h);
        width = image_w * scale;
        height = image_h * scale;
    }
    return (GameSpriteBox){(x + w * 0.5f) * GAME_TILE_SIZE - width * 0.5f, (y + h) * GAME_TILE_SIZE - height,
                           width, height};
}
GameSpriteBox game_expansion_building_sprite(const CoreBuildingView *b, int image_w, int image_h) {
    float width = b->w * 16.0f, height;
    if (b->kind_flags & CORE_EXP_PLOT)
        return (GameSpriteBox){b->x * 16.0f, b->y * 16.0f, width, b->h * 16.0f};
    if (b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE))
        return (GameSpriteBox){b->x * 16.0f, b->y * 16.0f - 4, width, b->h * 16.0f + 4};
    height = b->h * 16.0f + (b->worker_slots || b->resident_slots || b->type == CORE_BLD_KEEP ? 24 : 10);
    if (image_w > 0 && image_h > 0) {
        float scale = fmaxf(width / image_w, height / image_h);
        width = image_w * scale;
        height = image_h * scale;
    }
    width = fminf(width, b->w * 16.0f * 1.10f + 4.0f);
    if (image_w > 0 && image_h > 0)
        height = fmaxf(b->h * 16.0f, fminf(height, width * image_h / (float)image_w));
    return (GameSpriteBox){(b->x + b->w * 0.5f) * 16 - width / 2, (b->y + b->h) * 16 - height, width, height};
}
int game_wall_mask(const uint8_t *cost, int width, int height, int x, int y) {
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    int i, mask = 0;
    if (!cost)
        return 0;
    for (i = 0; i < 4; i++) {
        int xx = x + dx[i], yy = y + dy[i];
        if (xx >= 0 && yy >= 0 && xx < width && yy < height) {
            int value = cost[yy * width + xx];
            if (value == CORE_COST_WALL || value == CORE_COST_GATE)
                mask |= 1 << i;
        }
    }
    return mask;
}
GameSpriteBox game_actor_sprite(float feet_x, float feet_y, float height) {
    return (GameSpriteBox){feet_x - height * 0.5f, feet_y - height, height, height};
}
int game_draw_compare(const void *left, const void *right) {
    const GameDrawItem *a = (const GameDrawItem *)left, *b = (const GameDrawItem *)right;
    if (a->depth < b->depth)
        return -1;
    if (a->depth > b->depth)
        return 1;
    if (a->kind != b->kind)
        return a->kind < b->kind ? -1 : 1;
    return (a->key > b->key) - (a->key < b->key);
}
int game_villager_art(int id) {
    /* 직업과 분리해 저장·로드·일터 변경에도 같은 주민의 외형을 유지합니다. */
    return id > 0 ? (id - 1) % GAME_VILLAGER_DESIGNS : 0;
}
int game_walk_facing(float dx, float dy, int previous) {
    if (fabsf(dx) + fabsf(dy) < 0.0001f)
        return previous;
    if (fabsf(dx) >= fabsf(dy))
        return dx > 0 ? FACE_RIGHT : FACE_LEFT;
    return dy > 0 ? FACE_DOWN : FACE_UP;
}
int game_road_mask(const uint8_t *roads,const uint8_t *cost,int width,int height,int x,int y) {
    static const int dx[8]={0,1,0,-1,1,1,-1,-1},dy[8]={-1,0,1,0,-1,1,1,-1};
    int mask=0;if(!roads)return 0;
    for(int k=0;k<8;k++) {
        int xx=x+dx[k],yy=y+dy[k];if(xx<0 || yy<0 || xx>=width || yy>=height)continue;
        int p=yy*width+xx;if(roads[p] || (cost && cost[p]==CORE_COST_GATE))mask|=1<<k;
    }
    return mask;
}
int game_rotor_frame(double seconds, int type, int running) {
    if (!running || !isfinite(seconds) || seconds < 0) return 0;
    double cycle = type == CORE_BLD_WINDMILL ? 4.8 : 7.2;
    return (int)fmod(floor(seconds * 3.0 / cycle), 3.0);
}
int game_building_rotor_frame(const CoreBuildingView *b,double seconds) {
    if(!b || b->state!=CORE_BSTATE_ACTIVE || (b->type!=CORE_BLD_WINDMILL && b->type!=CORE_BLD_IRRIGATED_FARM))return -1;
    /* 바람과 물에 의한 회전은 직원·출근·일당 정산과 분리합니다. 정지 시 시계도 멈춥니다. */
    return game_rotor_frame(seconds,b->type,1);
}
int game_walk_frame(float distance, int moving) {
    if (!moving || !isfinite(distance) || distance < 0)
        return 1;
    return (int)(fmodf(distance, 0.8f) * 5.0f) % 4;
}
GameSpriteFrame game_villager_frame(int id, int facing, float distance, int moving) {
    int direction = facing == FACE_LEFT ? FACE_RIGHT : facing;
    if (direction < FACE_DOWN || direction > FACE_UP)
        direction = FACE_DOWN;
    return (GameSpriteFrame){direction * 4 + game_walk_frame(distance, moving), game_villager_art(id),
                             facing == FACE_LEFT};
}

/* 광맥 재고는 그대로 두고 표시만 성기게 합니다. 작은 광맥도 4×4 구역마다 대표 한 곳을 남깁니다. */
static uint32_t rock_noise(int x, int y) {
    uint32_t n = (uint32_t)x * 0x9e3779b9u ^ (uint32_t)y * 0x85ebca6bu;
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    return n;
}
static int rock_kind(const CoreExpansionTileView *tile) {
    return tile->ore_milli > 0 ? tile->ore_kind : CORE_RES_STONE;
}
int game_rock_marker(const CoreExpansionTileView *tiles, const uint8_t *roads, const uint8_t *blocked,
                     int width, int height, int x, int y) {
    if (!tiles || x < 0 || y < 0 || x >= width || y >= height)
        return 0;
    int p = y * width + x;
    const CoreExpansionTileView *tile = &tiles[p];
    if (!tile->rock_variant || (!tile->stone_milli && !tile->ore_milli) || (roads && roads[p]) ||
        (blocked && blocked[p]))
        return 0;
    uint32_t score = rock_noise(x, y);
    if (score % 5 == 0)
        return 1;
    int kind = rock_kind(tile);
    for (int yy = y / 4 * 4; yy < y / 4 * 4 + 4 && yy < height; yy++)
        for (int xx = x / 4 * 4; xx < x / 4 * 4 + 4 && xx < width; xx++) {
            int q = yy * width + xx;
            const CoreExpansionTileView *other = &tiles[q];
            if (!other->rock_variant || (!other->stone_milli && !other->ore_milli) || (roads && roads[q]) ||
                (blocked && blocked[q]) || rock_kind(other) != kind)
                continue;
            uint32_t candidate = rock_noise(xx, yy);
            if (candidate < score || (candidate == score && q < p))
                return 0;
        }
    return 1;
}

/* 같은 부착 좌표로 게임과 카드의 정지 합성 그림을 만듭니다. */
GameSpriteBox game_building_attachment(int type, int rotation) {
    int r = rotation & 3;
    if (type == CORE_BLD_WINDMILL) {
        static const GameSpriteBox boxes[4] = {{.07f, .224f, .86f, .60f},
                                               {-.142f, .228f, .86f, .60f},
                                               {.08f, .226f, .86f, .60f},
                                               {.276f, .228f, .86f, .60f}};
        return boxes[r];
    }
    if (type == CORE_BLD_IRRIGATED_FARM) {
        static const GameSpriteBox boxes[4] = {{.68f, .32f, .40f, .44f},
                                               {.30f, .60f, .40f, .44f},
                                               {-.10f, .32f, .40f, .44f},
                                               {.30f, -.06f, .40f, .44f}};
        return boxes[r];
    }
    return (GameSpriteBox){0, 0, 0, 0};
}
GameSpriteBox game_boat_seat(int kind, int direction, int seat) {
    static const float seats[2][4][2][2] = {{{{.5f, .43f}, {.5f, .61f}},
                                             {{.43f, .5f}, {.61f, .5f}},
                                             {{.5f, .41f}, {.5f, .59f}},
                                             {{.4f, .5f}, {.58f, .5f}}},
                                            {{{.45f, .49f}, {.57f, .62f}},
                                             {{.48f, .44f}, {.62f, .55f}},
                                             {{.43f, .42f}, {.57f, .54f}},
                                             {{.4f, .45f}, {.54f, .56f}}}};
    const float *p = seats[kind != 0][direction & 3][seat != 0];
    return (GameSpriteBox){p[0], p[1], 0, 0};
}
/* 중심 좌표 대신 실제 선체 경계에 그물의 안쪽 끝을 맞춥니다. 그물은 항상 고물 밖에 있습니다. */
GameSpriteBox game_boat_net(GameSpriteBox hull, int facing, float width, float height) {
    GameSpriteBox net = {hull.x + (hull.w - width) * .5f, hull.y + (hull.h - height) * .5f, width, height};
    switch (facing & 3) {
    case 0:
        net.y = hull.y + hull.h + 1;
        break;
    case 1:
        net.x = hull.x - width - 1;
        break;
    case 2:
        net.y = hull.y - height - 1;
        break;
    case 3:
        net.x = hull.x + hull.w + 1;
        break;
    }
    return net;
}
int game_boat_net_on_water(GameSpriteBox net, const unsigned char *terrain,
                           const unsigned char *roads, int width, int height) {
    if (!terrain || width < 1 || height < 1 || net.w <= 0 || net.h <= 0)
        return 0;
    int x0 = (int)floorf(net.x / 16), y0 = (int)floorf(net.y / 16);
    int x1 = (int)floorf((net.x + net.w - .001f) / 16);
    int y1 = (int)floorf((net.y + net.h - .001f) / 16);
    if (x0 < 0 || y0 < 0 || x1 >= width || y1 >= height)
        return 0;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int p = y * width + x;
            if (terrain[p] != CORE_TERRAIN_WATER || (roads && roads[p]))
                return 0;
        }
    return 1;
}
