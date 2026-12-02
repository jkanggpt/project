/* render.c — 픽셀 지도·주민·건물·전투와 카메라·건설 입력 */
#include "app.h"
#include "shoreline.h"
#include "sky.h" /* sky.h의 선언을 이용함 */
#include "format.h"
#include "gpu_bridge.h"
#include "carried_lights.h" /* carried_lights.h의 선언을 이용함 */
#include "fire_atlas.h"
#include "scene_profiles.h"
#include "review.h" /* review.h의 선언을 이용함 */
#include "gpu.h"
#include "rlgl.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */

static Vector2 pixel(GamePoint p) { return (Vector2){p.x * 16, p.y * 16}; } /* pixel: (Vector2){p.x * 16, p.y * 16} 반환 */
void game_render_connection_preview(GameApp *a) { /* 성벽·성문의 연결과 동물 걷기 시트를 검토 화면에 표시함 */
    static const char *const walls[4] = {u8"목책", u8"방벽", u8"성벽", u8"철성벽"}; /* static const char *const walls[4]: 배열·구조체 초기 항목을 지정함 */
    float scale = fminf(GetScreenWidth() / 1440.0f, GetScreenHeight() / 900.0f);
    Camera2D camera = {{0, 0}, {0, 0}, 0, scale};
    int r, c, x, y; /* r·c·가로좌표(x)·세로좌표(y) 저장 공간을 선언함 */
    BeginMode2D(camera);
    ui_text(&a->ui, 28, 18, UI_GOLD, u8"자동 연결 성벽·성문 · 동물 %d종 걷기 4프레임", CORE_EXP_ANIMALS);
    ui_small(&a->ui, 28, 52, UI_MUTED, /* 작은 글씨로 안내 문구를 표시함 */
             u8"가로·세로·꺾임·교차를 이웃 칸에 맞춰 선택합니다. 동물은 이동 방향에 따라 좌우 반전합니다.");
    for (r = 0; r < 4; r++) {
        uint8_t cost[7 * 5]; /* cost[7 * 5] 저장 공간을 선언함 */
        memset(cost, CORE_COST_NORMAL, sizeof(cost));
        for (y = 0; y < 5; y++)
            for (x = 0; x < 7; x++) /* x = 0부터 x < 7 동안 반복함 */
                if (x == 0 || x == 6 || y == 0 || y == 4 || x == 3)
                    cost[y * 7 + x] = CORE_COST_WALL;
        cost[4 * 7 + 3] = CORE_COST_GATE; /* cost[4 * 7 + 3]: 코어 비용 성문(CORE_COST_GATE) 저장 */
        cost[2 * 7] = CORE_COST_GATE;
        ui_small(&a->ui, 28 + r * 350.0f, 86, UI_GOLD, "%s", walls[r]);
        for (y = 0; y < 5; y++) /* y = 0부터 y < 5 동안 반복함 */
            for (x = 0; x < 7; x++) {
                float xx = 28 + r * 350.0f + x * 40, yy = 126.0f + y * 32;
                DrawRectangle((int)xx, (int)yy, 40, 32, (Color){48, 75, 46, 255}); /* 단색 사각형을 그림 */
                if (cost[y * 7 + x] == CORE_COST_GATE) {
                    DrawTexturePro(a->assets.gates,
                                   (Rectangle){(x == 0 ? 1 : 0) * 128.0f, r * 128.0f, 128, 128}, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                                   (Rectangle){xx, yy - 8, 40, 40}, (Vector2){0, 0}, 0, WHITE);
                } else if (cost[y * 7 + x] == CORE_COST_WALL) {
                    int mask = game_wall_mask(cost, 7, 5, x, y); /* 마스크(mask): 초기값으로 성벽·성문 연결 마스크 이용 */
                    DrawTexturePro(a->assets.wall_links, (Rectangle){mask * 128.0f, r * 128.0f, 128, 128},
                                   (Rectangle){xx, yy - 8, 40, 40}, (Vector2){0, 0}, 0, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                }
            }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    int animal_rows = (CORE_EXP_ANIMALS + 3) / 4;
    float row_height = fminf(67, (900.0f - 292) / animal_rows);
    for (r = 0; r < animal_rows; r++) /* r = 0부터 r < animal_rows 동안 반복함 */
        for (c = 0; c < 4; c++) {
            int kind = r * 4 + c, frame;
            if (kind >= CORE_EXP_ANIMALS) /* kind >= CORE_EXP_ANIMALS 조건에 따라 분기함 */
                continue;
            CoreAnimalInfo info;
            core_expansion_animal_info(kind, &info); /* 동물종의 이름·생태·전투 기본값을 조회함 */
            float xx = 28 + c * 350.0f, yy = 292 + r * row_height;
            ui_small(&a->ui, xx, yy, UI_TEXT, "%s", info.name);
            for (frame = 0; frame < 4; frame++) /* frame = 0부터 frame < 4 동안 반복함 */
                DrawTexturePro(kind==CORE_PEST_RAT?a->assets.rat_walk:a->assets.animal_walk, kind==CORE_PEST_RAT?(Rectangle){frame*32.0f,0,32,32}:(Rectangle){frame * 96.0f, kind * 96.0f, 96, 96},
                               (Rectangle){xx + frame * 77, yy + 24, 65, fminf(44, row_height - 24)},
                               (Vector2){0, 0}, 0, WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
        }
    EndMode2D(); /* 카메라 변환을 해제함 */
}
void game_render_wildlife_preview(GameApp *a) { /* 바이옴 아종의 이동·공격·수영 셀을 비교함 */
    static const char *const names[10] = {u8"산악 뱀",   u8"산악 곰",   u8"숲·타이가 멧돼지", u8"설원 곰", /* static const char *const names[10]: 배열·구조체 초기 항목을 지정함 */
                                          u8"설원 늑대", u8"설원 여우", u8"습지 버팔로",      u8"사막 뱀",
                                          u8"늪 악어",   u8"사막 토끼"};
    float width = (GetScreenWidth() - 36) / 2.0f, height = (GetScreenHeight() - 70) / 5.0f; /* 너비(width): 초기값으로 (GetScreenWidth() - 36) / 2.0f, height = (GetScreenHeight() - 70) / 5.0f 이용 */
    ui_text(&a->ui, 16, 12, UI_GOLD, u8"새로 그린 바이옴 아종 · 이동 / 공격 / 악어 수영");
    for (int i = 0; i < 10; i++) {
        Rectangle box = {12 + (i % 2) * (width + 12), 52 + (i / 2) * height, width, height - 6}; /* 사각형(box): 배열·구조체 초기 항목을 지정함 */
        Color floor = i >= 3 && i <= 5 ? (Color){87, 100, 114, 255} : (Color){37, 60, 46, 255};
        ui_box(box, floor);
        ui_small(&a->ui, box.x + 9, box.y + 4, UI_TEXT, "%s", names[i]); /* 작은 글씨로 안내 문구를 표시함 */
        float size = fminf(height - 26, 96), y = box.y + 22;
        int frame = (int)(GetTime() * 6) % 4;
        for (int action = 0; action < (i == 8 ? 3 : i == 9 ? 1 : 2); action++) { /* int action = 0부터 action < (i == 8 ? 3 : i == 9 ? 1 : 2) 동안 반복함 */
            Texture2D t = action == 0   ? a->assets.animal_variant_walk
                          : action == 1 ? a->assets.animal_variant_attack
                                        : a->assets.animal_variant_swim; /* for의 조건식에 : a->assets.animal_variant_swim 항목을 결합함 */
            int row = action == 2 ? 0 : i;
            DrawTexturePro(t, (Rectangle){frame * 96.0f, row * 96.0f, 96, 96},
                           (Rectangle){box.x + 12 + action * (size + 30), y, size, size}, (Vector2){0, 0}, 0, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                           WHITE); /* DrawTexturePro 호출의 후속 인자를 지정함: WHITE) */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void game_render_rotation_preview(GameApp *a) { /* 건물 네 방향 그림과 점유 크기를 비교함 */
    static const int types[6] = {CORE_BLD_GRANARY,  CORE_BLD_HOUSE, CORE_BLD_GREENHOUSE,
                                 CORE_BLD_BARRACKS, CORE_BLD_PORT,  CORE_BLD_MAGE_TOWER}; /* CORE_BLD_BARRACKS, CORE_BLD_PORT, CORE_BLD_MAGE_TOWER} 열거 항목을 정의함 */
    static const char *const directions[4] = {u8"정면 · 남쪽 입구", u8"오른쪽 · 동쪽 입구",
                                              u8"후면 · 북쪽 입구", u8"왼쪽 · 서쪽 입구"};
    float column = (GetScreenWidth() - 190.0f) / 4, row = (GetScreenHeight() - 128.0f) / 6; /* 열(column): 초기값으로 (GetScreenWidth() - 190.0f) / 4, row = (GetScreenHeight() - 128.0f) / 6 이용 */
    int r, c;
    ui_text(&a->ui, 28, 20, UI_GOLD, u8"새 건물 4방향 · 실제 점유와 그림 높이");
    ui_small(&a->ui, 28, 53, UI_MUTED, /* 작은 글씨로 안내 문구를 표시함 */
             u8"R 키로 회전합니다. 온실은 유리 지붕, 일반 농장은 밭으로 표시합니다. 그림 높이와 점유는 "
             u8"별개입니다.");
    for (c = 0; c < 4; c++) /* c = 0부터 c < 4 동안 반복함 */
        ui_small(&a->ui, 200 + c * column, 87, UI_TEXT, "%s", directions[c]);
    for (r = 0; r < 6; r++) {
        CoreExpansionBuildingInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
        float y = 121 + r * row;
        (void)core_expansion_building_info(types[r], &info);
        ui_small(&a->ui, 25, y + row / 2, UI_GOLD, u8"%s\n%d×%d칸", info.name, info.w, info.h); /* 작은 글씨로 안내 문구를 표시함 */
        for (c = 0; c < 4; c++) {
            Texture2D t = a->assets.turns[types[r]][c];
            Rectangle source = {0, 0, (float)t.width, (float)t.height}; /* 사각형(source): 배열·구조체 초기 항목을 지정함 */
            if (types[r] == CORE_BLD_GREENHOUSE) {
                t = a->assets.greenhouse_turns;
                source = a->assets.greenhouse_sources[a->session.summary.season * 4 + c]; /* 사각형(source): a->assets.greenhouse_sources[a->session.summary.season * 4 + c] 저장 */
            }
            float width, height, scale;
            float x = 190 + c * column, base = y + row - 9; /* 가로좌표(x): 초기값으로 190 + c * column, base = y + row - 9 이용 */
            int bw = c & 1 ? info.h : info.w, bh = c & 1 ? info.w : info.h, xx, yy;
            for (yy = 0; yy < bh; yy++)
                for (xx = 0; xx < bw; xx++) { /* xx = 0부터 xx < bw 동안 반복함 */
                    Rectangle tile = {x + column / 2 - bw * 8.0f + xx * 16, base - bh * 9.0f + yy * 9, 16, 9};
                    DrawRectangleRec(tile, (Color){54, 79, 60, 255});
                    DrawRectangleLinesEx(tile, 1, (Color){112, 146, 113, 255}); /* 지정 두께로 사각형 테두리를 그림 */
                }
            scale = fminf((column - 32) / source.width, (row - 15) / source.height);
            width = source.width * scale; /* 너비(width): source.width * scale 저장 */
            height = source.height * scale;
            DrawTexturePro(t, source, (Rectangle){x + column / 2 - width / 2, base - height, width, height},
                           (Vector2){0, 0}, 0, WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static unsigned tile_noise(int x, int y) {
    unsigned n = (unsigned)x * 0x9e3779b9u ^ (unsigned)y * 0x85ebca6bu;
    n ^= n >> 16; /* n: n >> 16 비트를 반전함 */
    n *= 0x7feb352du;
    n ^= n >> 15;
    return n; /* n 반환 */
}
static Color terrain_tint(const GameSession *s) { /* 지형 종류에 맞는 바탕 색조를 고름 */
    if (s->summary.season == CORE_SEASON_AUTUMN) /* s->summary.season == CORE_SEASON_AUTUMN 조건에 따라 분기함 */
        return (Color){237, 207, 151, 255};
    if (s->summary.season == CORE_SEASON_WINTER)
        return (Color){191, 211, 227, 255}; /* (Color){191, 211, 227, 255} 반환 */
    if (s->summary.nature_event == CORE_NATURE_DROUGHT)
        return (Color){239, 211, 131, 255};
    return WHITE; /* WHITE 반환 */
}
static void sprite(Texture2D texture, Rectangle source, Rectangle destination, Color tint) { /* 스프라이트 관련 처리를 수행함 */
    if (game_gpu_sprite(texture, source, destination, tint)) /* game_gpu_sprite(texture, source, destination, tint) 조건에 따라 분기함 */
        return;
    if (texture.id)
        DrawTexturePro(texture, source, destination, (Vector2){0, 0}, 0, tint); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
    else
        DrawRectangleRec(destination, tint); /* 지정 사각형 영역을 채움 */
}
static Color effect_tint(GameApp *a, int category, int id) { /* 효과 종류와 진행 상태에 맞는 색조를 고름 */
    GameEffect *fx = game_effect(&a->session, category, id); /* fx: 초기값으로 game_effect 반환값 이용 */
    return fx && fx->hurt_started <= a->session.visual_time && fx->hurt_until > a->session.visual_time
               ? (Color){255, 90, 90, 255}
               : WHITE; /* 삼항 조건식의 조건별 대체값을 이어 선택함 */
}
static void life_bar(GameApp *a, int category, int id, int hp, int max, Rectangle dest) { /* 현재 체력 비율을 작은 막대로 표시함 */
    if (max <= 0 || hp <= 0) /* max <= 0 || hp <= 0 조건에 따라 분기함 */
        return;
    GameEffect *fx = game_effect(&a->session, category, id);
    Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), game_gpu_screen_camera(a)); /* 2차원 벡터(mouse): 초기값으로 카메라 변환을 되돌린 월드 좌표 이용 */
    int selected = category == 0   ? a->selected_villager == id
                   : category == 1 ? a->selection_kind == 3 && a->selection_id == id
                                   : a->selection_kind == 4 && a->selection_id == id; /* int selected의 초기값·계산식을 이어 구성함 */
    if (!selected && !CheckCollisionPointRec(mouse, dest) &&
        (!fx || fx->bar_until < a->session.visual_time || fx->hurt_started > a->session.visual_time))
        return; /* 현재 함수 처리를 끝냄 */
    Vector2 screen =
        GetWorldToScreen2D((Vector2){dest.x + dest.width * .5f, dest.y}, game_gpu_screen_camera(a));
    float zoom = game_gpu_screen_camera(a).zoom; /* 확대율(zoom): 초기값으로 game_gpu_screen_camera(a).zoom 이용 */
    float width = fminf(72, fmaxf(32, dest.width * zoom * .65f)),
          height = selected || hp * 4 <= max ? 8.0f : 6.0f;
    if (screen.x + width / 2 < 0 || screen.x - width / 2 > GetScreenWidth() || screen.y > GetScreenHeight()) /* screen.x + width / 2 < 0 || screen.x - width / 2 > GetScreenWidth() || screen.y > GetScreenHeig… 조건에 따라 분기함 */
        return;
    float top = screen.y - height - 10;
    if (top < 0) /* top < 0 조건에 따라 분기함 */
        top = screen.y + 2;
    Vector2 origin =
        GetScreenToWorld2D((Vector2){floorf(screen.x - width / 2), floorf(top)}, game_gpu_screen_camera(a)); /* 마우스 화면 좌표를 월드 좌표로 변환함 */
    float z = zoom;
    Rectangle bar = {origin.x, origin.y, width / z, height / z};
    DrawRectangleRec(bar, Fade(BLACK, .75f)); /* 지정 사각형 영역을 채움 */
    DrawRectangleLinesEx(bar, 1 / z, Fade(WHITE, .75f));
    Color color = hp * 4 <= max ? RED : hp * 2 <= max ? YELLOW : GREEN;
    DrawRectangleRec((Rectangle){bar.x + 1 / z, bar.y + 1 / z, (width - 2) / z * hp / max, (height - 2) / z}, /* 지정 사각형 영역을 채움 */
                     color);
}

/* 시뮬레이션 시야는 그대로 두고, 탐험한 땅 둘레의 구름 밑에 지면 한 칸을 여유로 그립니다. */
static int terrain_fringe(const GameSession *s, int x, int y) { /* 인접 지형에 맞는 경계 그림을 덧그림 */
    if (!s->visibility || s->visibility[y * s->summary.map_width + x] >= 1)
        return 1; /* 1 반환 */
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            int xx = x + dx, yy = y + dy; /* 비교가로좌표(xx): 초기값으로 x + dx, yy = y + dy 이용 */
            if (xx >= 0 && yy >= 0 && xx < s->summary.map_width && yy < s->summary.map_height &&
                s->visibility[yy * s->summary.map_width + xx] >= 1)
                return 1; /* 1 반환 */
        }
    return 0; /* 0 반환 */
}
static int water_at(const GameSession *s,int x,int y) { /* 지정 좌표의 물 타일 여부를 확인함 */
    return x>=0 && y>=0 && x<s->summary.map_width && y<s->summary.map_height && s->terrain[y*s->summary.map_width+x]==CORE_TERRAIN_WATER; /* x>=0 && y>=0 && x<s->summary.map_width && y<s->summary.map_height && s->t… 반환 */
}
static void land_cell(GameApp *a,int index,Rectangle dest,Color tint) { /* 육상 지형의 타일 그림을 배치함 */
    Rectangle src={index%56*36+2.0f,index/56*36+2.0f,32,32}; /* 사각형(src): 배열·구조체 초기 항목을 지정함 */
    if(!game_gpu_decal(a->assets.land_shore,src,dest,tint,0))
        DrawTexturePro(a->assets.land_shore,src,dest,(Vector2){0,0},0,tint); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
}
static void land_blend(GameApp *a,int x,int y,Rectangle dest,Color tint) { /* 서로 다른 육상 바이옴의 접점을 그려 연결함 */
    GameSession *s=&a->session;int at=y*s->summary.map_width+x; /* 게임 세션(s): 초기값으로 &a->session;int at=y*s->summary.map_width+x 이용 */
    if(!s->exp_tiles || s->terrain[at]==CORE_TERRAIN_WATER || s->roads[at] || (a->decor_blocked && a->decor_blocked[at]))return;
    int biome=s->exp_tiles[at].biome,m=biome<7?biome:biome-1;
    if(m<0 || m>=9)return; /* m<0 || m>=9이면 현재 처리를 종료함 */
    int mask=0,corners=0,band=-1;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    for(int r=1;r<=2 && band<0;r++){ /* int r=1부터 r<=2 && band<0 동안 반복함 */
        for(int yy=-r;yy<=r;yy++)for(int xx=-r;xx<=r;xx++){
            if((abs(xx)!=r && abs(yy)!=r) || !water_at(s,x+xx,y+yy))continue;
            if(abs(xx)>abs(yy))mask|=xx>0?2:8; /* abs(xx)>abs(yy) 조건에 따라 분기함 */
            else if(abs(yy)>abs(xx))mask|=yy>0?4:1;
            else corners|=1<<(yy>0?(xx>0?2:3):(xx>0?1:0)); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        }
        if(mask || corners)band=r-1; /* mask || corners 조건에 따라 분기함 */
    }
    if(band<0)return;
    unsigned n=tile_noise(x,y)^(unsigned)s->summary.seed*0x9e3779b9u^(unsigned)band*0x85ebca6bu; /* n: 초기값으로 tile_noise(x,y)^(unsigned)s->summary.seed*0x9e3779b9u^(unsigned)band*0x85… 이용 */
    n^=n>>16;int variant=(int)(tile_noise(x,y)%4);
    if(mask){land_cell(a,(((m*16+mask)*4+variant)*2+band),dest,tint);return;}
    int selected=-1,pair_mask=0; /* 선택값(selected): 초기값으로 -1,pair_mask=0 이용 */
    static const int pairs[4][2]={{1,4},{0,6},{1,8},{2,5}};
    for(int p=0;p<4;p++)if(biome==pairs[p][0] || biome==pairs[p][1]) {
        int bits=0;for(int d=0;d<4;d++){int xx=x+dx[d],yy=y+dy[d]; /* 비트목록(bits): 초기값으로 0;for(int d=0;d<4;d++){int xx=x+dx[d],yy=y+dy[d] 이용 */
            if(xx>=0&&yy>=0&&xx<s->summary.map_width&&yy<s->summary.map_height&&s->exp_tiles[yy*s->summary.map_width+xx].biome==(biome==pairs[p][0]?pairs[p][1]:pairs[p][0]))bits|=1<<d;}
        if(bits){selected=p;pair_mask=bits;break;} /* bits 조건에 따라 분기함 */
    }
    if(selected>=0 && !corners){land_cell(a,1368+(selected*16+pair_mask)*4+variant,dest,tint);return;}
    if(!mask)for(int corner=0;corner<4;corner++)if(corners&(1<<corner)){ /* 마스크(mask) 중 0 또는 널인 값이 있는지 확인함 */
        int index=1152+(((m*4+corner)*3+(int)(n%3))*2+band);
        int right=corner==1 || corner==2,lower=corner>=2;
        Rectangle src={index%56*36+2.0f+right*16,index/56*36+2.0f+lower*16,16,16}; /* 사각형(src): 배열·구조체 초기 항목을 지정함 */
        Rectangle to={dest.x+right*8,dest.y+lower*8,8,8};
        if(!game_gpu_decal(a->assets.land_shore,src,to,tint,0))
            DrawTexturePro(a->assets.land_shore,src,to,(Vector2){0,0},0,tint); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
    }
}

/* 완공된 도로와 배치 미리보기가 같은 연결 마스크·시트·난간을 사용합니다. */
static void road_sprite(GameApp *a,int x,int y,int quality,Color tint,int front) { /* 완공·배치 후보가 공유하는 도로와 교량 그림을 구성함 */
    GameSession *s=&a->session;Rectangle dest={x*16.0f,y*16.0f,16,16};
    int variant=(int)(tile_noise(x,y)%4); /* variant: 초기값으로 (int)(tile_noise(x,y)%4) 이용 */
    if(quality==3) {
        if(!front)sprite(a->assets.bridge_parts,(Rectangle){variant*128.0f,128,128,128},dest,tint);
        int rails=core_expansion_bridge_preview_mask(s->world,x,y); /* rails: 초기값으로 core_expansion_bridge_preview_mask 반환값 이용 */
        for(int d=0;d<4;d++)if((rails&(1<<d)) && ((d==1 || d==2)==front))
            sprite(a->assets.bridge_parts,(Rectangle){d*128.0f,384,128,128},(Rectangle){dest.x,dest.y-5,16,21},tint);
    } else if(!front) { /* 앞 조건이 아니면 front 중 0 또는 널인 값이 있는지 확인함 */
        int mask=game_road_mask(s->roads,s->cost,s->summary.map_width,s->summary.map_height,x,y);
        int style=quality==4?2:quality-1;
        sprite(a->assets.road_tiles,(Rectangle){mask%16*64.0f,(style*16+mask/16)*64.0f,64,64},dest,tint); /* 스프라이트 처리에 sprite 함수를 이용함 */
    }
}
static void terrain(GameApp *a) { /* 지형 관련 처리를 수행함 */
    GameSession *s = &a->session;
    int x, y, w = s->summary.map_width, h = s->summary.map_height;
    Vector2 top = GetScreenToWorld2D((Vector2){0, 0}, game_gpu_screen_camera(a)), /* 2차원 벡터(top): 초기값으로 카메라 변환을 되돌린 월드 좌표 이용 */
            bottom = GetScreenToWorld2D((Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()},
                                        game_gpu_screen_camera(a));
    int x0 = (int)floorf(top.x / 16) - 1, y0 = (int)floorf(top.y / 16) - 1, /* x0: 초기값으로 (int)floorf(top.x / 16) - 1, y0 = (int)floorf(top.y / 16) - 1 이용 */
        x1 = (int)ceilf(bottom.x / 16) + 1, y1 = (int)ceilf(bottom.y / 16) + 1;
    Color tint = terrain_tint(s);
    if (x0 < 0) /* x0 < 0 조건에 따라 분기함 */
        x0 = 0;
    if (y0 < 0)
        y0 = 0; /* y0: 0 저장 */
    if (x1 > w)
        x1 = w;
    if (y1 > h) /* y1 > h 조건에 따라 분기함 */
        y1 = h;
    for (int pass = 0; pass < 2; pass++)
        for (y = y0; y < y1; y++) /* y = y0부터 y < y1 동안 반복함 */
            for (x = x0; x < x1; x++) {
                int i = y * w + x, variant = (int)(tile_noise(x, y) % 4);
                if ((pass && !s->roads[i]) || !terrain_fringe(s, x, y)) /* (pass && !s->roads[i]) || !terrain_fringe(s, x, y) 조건에 따라 분기함 */
                    continue;
                Rectangle dest = {(float)x * 16, (float)y * 16, 16, 16};
                if (pass) { /* pass 조건에 따라 분기함 */
                    road_sprite(a,x,y,s->roads[i],WHITE,0);
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                }
                if (s->exp_tiles) {
                    int biome = s->exp_tiles[i].biome, cold = 0; /* 바이옴(biome): 초기값으로 s->exp_tiles[i].biome, cold = 0 이용 */
                    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
                    int masks[10] = {0};
                    if (biome == CORE_BIOME_LAKE) { /* biome == CORE_BIOME_LAKE 조건에 따라 분기함 */
                        CoreWaterView water;
                        if (core_expansion_water(s->world, s->exp_tiles[i].water_id, &water) == CORE_OK) {
                            biome = water.cold ? 11 : 10; /* 바이옴(biome): water.cold ? 11 : 10 저장 */
                            cold = water.cold != 0; /* cold: water.cold != 0 저장 */
                        }
                    }
                    sprite(a->assets.biomes, (Rectangle){variant * 64.0f, biome * 64.0f, 64, 64}, dest, tint); /* 스프라이트 처리에 sprite 함수를 이용함 */
                    for (int k = 0; s->terrain[i] != CORE_TERRAIN_WATER && k < 4; k++) {
                        int xx = x + dx[k], yy = y + dy[k], other;
                        if (xx < 0 || yy < 0 || xx >= w || yy >= h) /* xx < 0 || yy < 0 || xx >= w || yy >= h 조건에 따라 분기함 */
                            continue;
                        other = s->exp_tiles[yy * w + xx].biome;
                        if (other != s->exp_tiles[i].biome && other != CORE_BIOME_LAKE) /* other != s->exp_tiles[i].biome && other != CORE_BIOME_LAKE 조건에 따라 분기함 */
                            masks[other] |= 1 << k;
                    }
                    for (int b = 0; b < 10; b++) /* int b = 0부터 b < 10 동안 반복함 */
                        if (masks[b])
                            sprite(a->assets.biome_edges, (Rectangle){masks[b] * 64.0f, b * 64.0f, 64, 64},
                                   dest, tint); /* sprite 호출의 후속 인자를 지정함: dest, tint) */
                    if (s->terrain[i] == CORE_TERRAIN_WATER) {
                        static const int nx8[8]={0,1,0,-1,1,1,-1,-1},ny8[8]={-1,0,1,0,-1,1,1,-1};
                        int mask=0,materials[8]; /* 마스크(mask): 초기값으로 0,materials[8] 이용 */
                        for(int d=0;d<8;d++) {int xx=x+nx8[d],yy=y+ny8[d];materials[d]=-1;
                            if(xx>=0&&yy>=0&&xx<w&&yy<h&&s->terrain[yy*w+xx]!=CORE_TERRAIN_WATER){
                                mask|=1<<d;int b=s->exp_tiles[yy*w+xx].biome;materials[d]=b<7?b:b==7?9:b-1; /* 마스크(mask): 1<<d;int b=s->exp_tiles[yy*w+xx].biome;materials[d]=b<7?b:b==7?9:b-1 비트 표식을 합침 */
                            }
                        }
                        for(int corner=0;corner<4;corner++) { /* int corner=0부터 corner<4 동안 반복함 */
                            int shape=game_shore_shape(mask,corner);if(shape<0)continue;
                            static const int dirs[4][3]={{3,0,7},{1,0,4},{1,2,5},{3,2,6}};
                            int material=-1,mixed=0; /* 재질(material): 초기값으로 -1,mixed=0 이용 */
                            for(int k=0;k<3;k++) {
                                int candidate=materials[dirs[corner][k]];
                                if(candidate<0)continue; /* candidate<0이면 이번 항목을 건너뜀 */
                                if(material<0)material=candidate;
                                else if(material!=candidate)mixed=1; /* 앞 조건이 아니면 material!=candidate 조건에 따라 분기함 */
                            }
                            if(material<0||mixed)material=9;
                            int index=game_shore_index(cold,material,shape,(int)(tile_noise(x,y)%4)); /* 인덱스(index): 초기값으로 game_shore_index 반환값 이용 */
                            int page=index/3136,slot=index%3136,right=corner==1||corner==2,lower=corner>=2;
                            sprite(a->assets.curved_shores[page],(Rectangle){slot%56*36+2+right*16.0f,slot/56*36+2+lower*16.0f,16,16},
                                   (Rectangle){dest.x+right*8,dest.y+lower*8,8,8},tint); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                        }
                    }
                } else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                    sprite(a->assets.terrain, (Rectangle){variant * 64.0f, s->terrain[i] * 64.0f, 64, 64},
                           dest, tint);
                if(!pass)land_blend(a,x,y,dest,tint); /* pass 중 0 또는 널인 값이 있는지 확인함 */
                if (s->exp_tiles && s->terrain[i] != CORE_TERRAIN_WATER && tile_noise(x, y) % 43 == 0) {
                    CoreExpansionTileView *soil = &s->exp_tiles[i];
                    if (soil->clay_initial_milli > 0 && soil->clay_milli > 0) { /* soil->clay_initial_milli > 0 && soil->clay_milli > 0 조건에 따라 분기함 */
                        int col = soil->clay_shore_percent > 100 || soil->biome == CORE_BIOME_SWAMP ? 3
                                  : soil->biome == CORE_BIOME_WETLAND                               ? 2
                                  : soil->biome == CORE_BIOME_FOREST                                ? 1 /* if의 조건식에 : soil->biome == CORE_BIOME_FOREST ? 1 항목을 결합함 */
                                                                                                    : 0;
                        float alpha = .42f * soil->clay_milli / soil->clay_initial_milli;
                        sprite(a->assets.soil_markers, (Rectangle){col * 128.0f, 0, 128, 128}, dest, /* 스프라이트 처리에 sprite 함수를 이용함 */
                               Fade(WHITE, alpha)); /* 기준 색상에 지정 알파 비율을 적용함 */
                    }
                }
                if (s->summary.season == CORE_SEASON_WINTER && s->terrain[i] != CORE_TERRAIN_WATER) /* s->summary.season == CORE_SEASON_WINTER && s->terrain[i] != CORE_TERRAIN_WATER 조건에 따라 분기함 */
                    sprite(a->assets.snow, (Rectangle){variant * 64.0f, 0, 64, 64}, dest,
                           (Color){255, 255, 255, 225}); /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
            }
}
static Rectangle box_rect(GameSpriteBox b) { return (Rectangle){b.x, b.y, b.w, b.h}; } /* box_rect: (Rectangle){b.x, b.y, b.w, b.h} 반환 */
static int farm_row(int type) { /* 농장 종류·계절·성숙도에 맞는 시트 행을 고름 */
    return type == CORE_BLD_CROPLAND         ? 0
           : type == CORE_BLD_FARM           ? 1 /* farm_row 함수의 후속 인자·출력 버퍼 형식을 지정함 */
           : type == CORE_BLD_IRRIGATED_FARM ? 2
           : type == CORE_BLD_ORCHARD        ? 3
           : type == CORE_BLD_GARDEN         ? 4 /* farm_row 함수의 후속 인자·출력 버퍼 형식을 지정함 */
                                             : -1;
}
static int observation_frame(const GameApp *a, const CoreBuildingView *b) { /* observation 프레임 관련 처리를 수행함 */
    if (b->type != CORE_BLD_OBSERVATORY || b->state != CORE_BSTATE_ACTIVE || !b->working_now)
        return -1;
    CoreForecastView f; /* f 저장 공간을 선언함 */
    if (core_expansion_forecast(a->session.world, b->id, &f) != CORE_OK || f.reason)
        return -1;
    return b->rotation * 16 + (a->session.summary.is_night ? 8 : 0) + (int)(a->session.visual_time * 2) % 8; /* b->rotation * 16 + (a->session.summary.is_night ? 8 : 0) + (int)(a->sessi… 반환 */
}
static Rectangle building_rect(const GameApp *a, const CoreBuildingView *b, Texture2D t) { /* 건물 그림의 실제 표시 사각형을 구함 */
    int frame = observation_frame(a, b); /* 프레임(frame): 초기값으로 observation_frame 반환값 이용 */
    if (frame >= 0) {
        Rectangle source = a->assets.observatory_sources[(frame / 16) * 16 + (frame % 16)];
        return box_rect(game_expansion_building_sprite(b, (int)source.width, (int)source.height)); /* box_rect 반환값 반환 */
    }
    if (farm_row(b->type) >= 0)
        return (Rectangle){b->x * 16.0f, b->y * 16.0f, b->w * 16.0f, b->h * 16.0f}; /* (Rectangle){b->x * 16.0f, b->y * 16.0f, b->w * 16.0f, b->h * 16.0f} 반환 */
    if (b->type == CORE_BLD_GREENHOUSE) {
        Rectangle source = a->assets.greenhouse_sources[a->session.summary.season * 4 + b->rotation];
        return box_rect(game_expansion_building_sprite(b, (int)source.width, (int)source.height)); /* box_rect 반환값 반환 */
    }
    /* 개별 건물은 투명 여백을 뺀 원본 크기로 표시 영역을 계산함 */
    Rectangle source = b->type == CORE_BLD_KEEP ? (Rectangle){0,0,(float)t.width,(float)t.height}
                       : a->assets.building_sources[b->type][b->rotation];
    return box_rect(game_expansion_building_sprite(b, (int)source.width, (int)source.height)); /* box_rect 반환값 반환 */
}
static Texture2D building_texture(const GameApp *a, const CoreBuildingView *b) { /* 건물 종류·계절·방향에 맞는 텍스처를 고름 */
    if (observation_frame(a, b) >= 0)
        return a->assets.observatory_motion;
    if (b->kind_flags & CORE_EXP_GATE) /* b->kind_flags & CORE_EXP_GATE 조건에 따라 분기함 */
        return a->assets.gates;
    if (b->type == CORE_BLD_GREENHOUSE)
        return a->assets.greenhouse_turns; /* a->assets.greenhouse_turns 반환 */
    if (farm_row(b->type) >= 0)
        return a->assets.farms;
    if (b->type == CORE_BLD_KEEP) /* b->type == CORE_BLD_KEEP 조건에 따라 분기함 */
        return a->assets.manors[a->session.summary.rank];
    return b->kind_flags & CORE_EXP_WALL ? a->assets.wall_links : a->assets.turns[b->type][b->rotation]; /* b->kind_flags & CORE_EXP_WALL ? a->assets.wall_links : a->assets.turns[b-… 반환 */
}
static Rectangle building_source(const GameApp *a, const CoreBuildingView *b, Texture2D t) { /* 건물 아틀라스에서 사용할 원본 영역을 구함 */
    int frame = observation_frame(a, b); /* 프레임(frame): 초기값으로 observation_frame 반환값 이용 */
    if (frame >= 0)
        return a->assets.observatory_sources[frame];
    if (b->type == CORE_BLD_GREENHOUSE) /* b->type == CORE_BLD_GREENHOUSE 조건에 따라 분기함 */
        return a->assets.greenhouse_sources[a->session.summary.season * 4 + b->rotation];
    if (b->kind_flags & CORE_EXP_GATE) {
        int row = b->type == CORE_BLD_PALISADE_GATE ? 0 /* 행(row): 초기값으로 b->type == CORE_BLD_PALISADE_GATE ? 0 이용 */
                  : b->type == CORE_BLD_STONE_GATE  ? 1
                  : b->type == CORE_BLD_IRON_GATE   ? 3
                                                    : 2; /* if의 조건식에 : 2 항목을 결합함 */
        return (Rectangle){b->rotation * 128.0f, row * 128.0f, 128, 128};
    }
    int row = farm_row(b->type); /* 행(row): 초기값으로 farm_row 반환값 이용 */
    if (row >= 0) {
        int atlas_row = row * 4 + a->session.summary.season;
        if (b->type == CORE_BLD_ORCHARD && a->session.summary.day - b->completed_day < 24) /* b->type == CORE_BLD_ORCHARD && a->session.summary.day - b->completed_day < 24 조건에 따라 분기함 */
            atlas_row = 20;
        return a->assets.farm_sources[atlas_row * 4 + b->rotation]; /* a->assets.farm_sources[atlas_row * 4 + b->rotation] 반환 */
    }
    if (b->kind_flags & CORE_EXP_WALL) {
        int style = b->type == CORE_BLD_PALISADE    ? 0 /* style: 초기값으로 b->type == CORE_BLD_PALISADE ? 0 이용 */
                    : b->type == CORE_BLD_BARRIER   ? 1
                    : b->type == CORE_BLD_IRON_WALL ? 3
                                                    : 2; /* if의 조건식에 : 2 항목을 결합함 */
        int mask = game_wall_mask(a->session.cost, a->session.summary.map_width,
                                  a->session.summary.map_height, b->x, b->y);
        return (Rectangle){mask * 128.0f, style * 128.0f, 128, 128}; /* (Rectangle){mask * 128.0f, style * 128.0f, 128, 128} 반환 */
    }
    if (b->type != CORE_BLD_KEEP) /* 피팅과 동일한 알파 영역을 실제로 그림 */
        return a->assets.building_sources[b->type][b->rotation];
    return (Rectangle){0, 0, (float)t.width, (float)t.height}; /* (Rectangle){0, 0, (float)t.width, (float)t.height} 반환 */
}
static int building_attachment(const GameApp *a, const CoreBuildingView *b, Rectangle base, /* 풍차·수차 등 회전 부품을 몸체 기준점에 그림 */
                               Texture2D *texture, Rectangle *source, Rectangle *dest) { /* building_attachment 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    int frame=game_building_rotor_frame(b,a->battle.anim_clock);
    if(frame<0)return 0;
    *texture = b->type == CORE_BLD_WINDMILL ? a->assets.windmill_blades[b->rotation] /* 텍스처(texture): b->type == CORE_BLD_WINDMILL ? a->assets.windmill_blades[b->rotation] 저장 */
                                            : a->assets.irrigated_wheel[b->rotation];
    if(b->type==CORE_BLD_WINDMILL) { /* 풍차만 개별 몸체의 투명 여백을 되돌림 */
        Texture2D body=building_texture(a,b);Rectangle crop=building_source(a,b,body);
        GameSpriteBox canvas=game_building_canvas((GameSpriteBox){base.x,base.y,base.width,base.height},
            (GameSpriteBox){crop.x,crop.y,crop.width,crop.height},body.width,body.height); /* GameSpriteBox canvas의 초기값·계산식을 이어 구성함 */
        base=box_rect(canvas); /* 농장·수차의 셀 기준 좌표는 유지함 */
    }
    GameSpriteBox attach = game_building_attachment(b->type, b->rotation);
    *source = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        (Rectangle){frame * (texture->height * 1.0f), 0, (float)texture->height, (float)texture->height};
    *dest = (Rectangle){base.x + base.width * attach.x, base.y + base.height * attach.y,
                        base.width * attach.w, base.height * attach.h}; /* *dest의 초기값·계산식을 이어 구성함 */
    return 1;
}
/* 몸체·계절/방향 시트·회전 부품을 완공 건물과 배치 후보가 같이 그립니다. */
static Rectangle building_body(GameApp *a,const CoreBuildingView *b,Color tint,int record) { /* 완공 건물과 배치 후보의 몸체·부품을 같은 경로로 그림 */
    Texture2D texture=building_texture(a,b);
    Rectangle source=building_source(a,b,texture),dest=building_rect(a,b,texture); /* 사각형(source): 초기값으로 building_source 반환값 이용 */
    if(record)game_render_audit_record(a,b,texture,source,dest);
    sprite(texture,source,dest,tint);
    Texture2D attachment;Rectangle attachment_source,attachment_dest; /* 텍스처(attachment) 저장 공간을 선언함 */
    if(building_attachment(a,b,dest,&attachment,&attachment_source,&attachment_dest))
        sprite(attachment,attachment_source,attachment_dest,tint);
    return dest; /* 사각형(dest) 반환 */
}
int game_hover_building(GameApp *a, Vector2 screen) { /* 커서 칸에서 선택할 건물을 찾음 */
    Vector2 p = GetScreenToWorld2D(screen, game_gpu_screen_camera(a)); /* 2차원 벡터(p): 초기값으로 카메라 변환을 되돌린 월드 좌표 이용 */
    int found = 0;
    float depth = -1;
    for (int i = 0; i < a->session.building_count; i++) { /* int i = 0부터 i < a->session.building_count 동안 반복함 */
        CoreBuildingView *b = &a->session.buildings[i];
        int cell = b->y * a->session.summary.map_width + b->x;
        if (cell < 0 || cell >= a->session.cells || !a->session.visibility[cell]) /* cell < 0 || cell >= a->session.cells || !a->session.visibility[cell] 조건에 따라 분기함 */
            continue;
        Texture2D texture = building_texture(a, b);
        Rectangle source = building_source(a, b, texture), dest = building_rect(a, b, texture); /* 사각형(source): 초기값으로 building_source 반환값 이용 */
        if (b->state == CORE_BSTATE_CONSTRUCTING) {
            texture = a->assets.construction;
            source = (Rectangle){0, 0, (float)texture.width, (float)texture.height}; /* 사각형(source): (Rectangle){0, 0, (float)texture.width, (float)texture.height} 저장 */
            dest = (Rectangle){b->x * 16.0f, b->y * 16.0f, b->w * 16.0f, b->h * 16.0f};
        }
        int hit = dest.width > 0 && dest.height > 0 && CheckCollisionPointRec(p, dest) && /* hit: 초기값으로 dest.width > 0 && dest.height > 0 && CheckCollisionPointRec(p, dest) && 이용 */
                  game_texture_hit(&a->assets, texture, source, (p.x - dest.x) / dest.width,
                                   (p.y - dest.y) / dest.height);
        Texture2D attachment; /* 텍스처(attachment) 저장 공간을 선언함 */
        Rectangle attachment_source, attachment_dest;
        if (!hit && building_attachment(a, b, dest, &attachment, &attachment_source, &attachment_dest) &&
            CheckCollisionPointRec(p, attachment_dest)) /* 마우스 등의 점이 사각형 안에 있는지 검사함 */
            hit = game_texture_hit(&a->assets, attachment, attachment_source,
                                   (p.x - attachment_dest.x) / attachment_dest.width,
                                   (p.y - attachment_dest.y) / attachment_dest.height); /* hit의 초기값·계산식을 이어 구성함 */
        if (hit) {
            float d = (b->y + b->h) * 16.0f;
            if (d >= depth) { /* d >= depth 조건에 따라 분기함 */
                depth = d;
                found = b->id; /* 발견여부(found): b의 식별자(id) 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    return found;
}
Texture2D game_building_preview(const GameApp *a, int type, Rectangle *source) { /* 점유·연결 검사 결과로 반투명 배치 후보를 그림 */
    CoreExpansionBuildingInfo info;
    if (core_expansion_building_info(type, &info) != CORE_OK) {
        *source = (Rectangle){0}; /* 사각형(source): (Rectangle){0} 저장 */
        return (Texture2D){0};
    }
    CoreBuildingView b = {0}; /* 건물 조회값(b): 모든 필드를 0으로 초기화함 */
    b.type = type;
    b.w = info.w;
    b.h = info.h; /* b의 높이(h): info의 높이(h) 저장 */
    b.kind_flags = info.flags;
    b.state = CORE_BSTATE_ACTIVE;
    b.completed_day = a->session.summary.day - 24; /* b의 completed 일(completed_day): a->session.summary.day - 24 저장 */
    if (info.flags & CORE_EXP_ROAD) {
        if (type == CORE_BLD_BRIDGE) {
            *source = (Rectangle){0, 128, 128, 128}; /* 사각형(source): (Rectangle){0, 128, 128, 128} 저장 */
            return a->assets.bridge_parts;
        }
        *source = (Rectangle){0, /* 사각형(source): (Rectangle){0 저장 */
                              type == CORE_BLD_PAVED_ROAD   ? 2048.0f
                              : type == CORE_BLD_STONE_ROAD ? 1024.0f
                                                            : 0, /* *source의 초기값·계산식을 이어 구성함 */
                              64, 64};
        return a->assets.road_tiles; /* a->assets.road_tiles 반환 */
    }
    if (info.flags & CORE_EXP_WALL) {
        int style = type == CORE_BLD_PALISADE    ? 0 /* style: 초기값으로 type == CORE_BLD_PALISADE ? 0 이용 */
                    : type == CORE_BLD_BARRIER   ? 1
                    : type == CORE_BLD_IRON_WALL ? 3
                                                 : 2; /* if의 조건식에 : 2 항목을 결합함 */
        *source = (Rectangle){10 * 128.0f, style * 128.0f, 128, 128};
        return a->assets.wall_links; /* a->assets.wall_links 반환 */
    }
    if (type == CORE_BLD_WINDMILL) {
        Texture2D t = a->assets.windmill_previews[0]; /* 텍스처(t): 초기값으로 a->assets.windmill_previews[0] 이용 */
        *source = a->assets.windmill_preview_sources[0];
        return t; /* 텍스처(t) 반환 */
    }
    if (type == CORE_BLD_IRRIGATED_FARM) {
        *source = a->assets.irrigated_preview_sources[a->session.summary.season * 4]; /* 사각형(source): a->assets.irrigated_preview_sources[a->session.summary.season * 4] 저장 */
        return a->assets.irrigated_previews;
    }
    Texture2D texture = building_texture(a, &b); /* 텍스처(texture): 초기값으로 building_texture 반환값 이용 */
    *source = building_source(a, &b, texture);
    return texture; /* 텍스처(texture) 반환 */
}
/* 한쪽 감김 방향만 그려지는 삼각형을 두 방향 모두 시도해 정확히 한 번 칠합니다. */
/* 등대 불빛: 등실에서 마주 보는 두 줄기가 천천히 돕니다. 줄기는 등실 높이에서 시작해 바깥으로 넓어지며
   끝에서 땅에 닿는 원뿔입니다. 가로로는 가운데가 가장 밝고 가장자리는 투명하며, 세로로는 등실에서 부드럽게
   밝아졌다가 끝으로 갈수록 사라집니다(꼭짓점 색 보간). 줄기를 따라 움직이는 광원 세 개가 실제로 땅과 건물을
   비춥니다. 이전의 평평한 삼각형 네 조각을 대신합니다. */
#define BEAM_LENGTH 136.0f
#define BEAM_STEPS 28
static Vector2 beam_point(Vector3 lamp, float angle, float r, float side) { /* 등대 빛의 투영 경로에서 한 지점을 구함 */
    float c = cosf(angle), s = sinf(angle), z = lamp.z * (1.0f - r / BEAM_LENGTH);
    float half = 2.0f + r * .22f;
    /* 땅 위 위치(x, 발밑 y)를 화면으로 옮깁니다(높이 z는 화면에서 0.9z 위). */
    return (Vector2){lamp.x + c * r - s * half * side, lamp.y + s * r + c * half * side - .9f * z};
}
static float beam_strength(float r) { /* 등대 빛의 위치별 세기를 구함 */
    float t = r / BEAM_LENGTH, rise = fminf(1, r / 14.0f);
    rise = rise * rise * (3 - 2 * rise);
    return rise * powf(1.0f - t, 1.6f); /* rise * powf(1.0f - t, 1.6f) 반환 */
}
static void lighthouse_beam(GameApp *a, uint32_t owner, Vector3 lamp, Vector2 origin, float strength) { /* 등대의 방향·가동 상태에 맞는 빛줄기를 그림 */
    if (strength <= .01f) /* strength <= .01f 조건에 따라 분기함 */
        return;
    static const float columns[5] = {-1.0f, -.5f, 0, .5f, 1.0f}, weights[5] = {0, .62f, 1.0f, .62f, 0};
    float angle = a->session.visual_time * .85f; /* 각도(angle): 초기값으로 a->session.visual_time * .85f 이용 */
    lamp.y = origin.y + .9f * lamp.z; /* 등실 바로 아래 땅 */
    lamp.x = origin.x;
    /* 줄기마다 삼각형 띠를 한 번에 그립니다. 방향에 따라 감기는 방향이 바뀌므로 뒷면 제거를 잠시 끕니다. */
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES); /* rlBegin 함수를 호출함 */
    for (int side = 0; side < 2; side++) {
        float direction = angle + (float)side * PI;
        for (int step = 0; step < BEAM_STEPS; step++) { /* int step = 0부터 step < BEAM_STEPS 동안 반복함 */
            float r0 = BEAM_LENGTH * (float)step / BEAM_STEPS,
                  r1 = BEAM_LENGTH * (float)(step + 1) / BEAM_STEPS;
            float a0 = beam_strength(r0) * strength * 145.0f, a1 = beam_strength(r1) * strength * 145.0f; /* a0: 초기값으로 beam_strength(r0) * strength * 145.0f, a1 = beam_strength(r1) * strength … 이용 */
            for (int c = 0; c < 4; c++) {
                Vector2 p00 = beam_point(lamp, direction, r0, columns[c]),
                        p01 = beam_point(lamp, direction, r0, columns[c + 1]), /* p01: beam_point 반환값 저장 */
                        p10 = beam_point(lamp, direction, r1, columns[c]),
                        p11 = beam_point(lamp, direction, r1, columns[c + 1]);
                unsigned char c00 = (unsigned char)(a0 * weights[c]), /* c00: 초기값으로 (unsigned char)(a0 * weights[c]) 이용 */
                              c01 = (unsigned char)(a0 * weights[c + 1]),
                              c10 = (unsigned char)(a1 * weights[c]),
                              c11 = (unsigned char)(a1 * weights[c + 1]); /* c11: (unsigned char)(a1 * weights[c + 1]) 저장 */
                rlColor4ub(255, 241, 204, c00);
                rlVertex2f(p00.x, p00.y);
                rlColor4ub(255, 241, 204, c10); /* rlColor4ub 함수를 호출함 */
                rlVertex2f(p10.x, p10.y);
                rlColor4ub(255, 241, 204, c11);
                rlVertex2f(p11.x, p11.y); /* rlVertex2f 함수를 호출함 */
                rlColor4ub(255, 241, 204, c00);
                rlVertex2f(p00.x, p00.y);
                rlColor4ub(255, 241, 204, c11); /* rlColor4ub 함수를 호출함 */
                rlVertex2f(p11.x, p11.y);
                rlColor4ub(255, 241, 204, c01);
                rlVertex2f(p01.x, p01.y); /* rlVertex2f 함수를 호출함 */
            }
        }
        /* 줄기가 지나는 땅과 건물을 실제 광원으로 비춥니다. 끝으로 갈수록 낮고 넓고 옅어집니다. */
        static const float place[3] = {.30f, .58f, .86f}, power[3] = {.55f, .45f, .34f};
        for (int k = 0; k < 3; k++) {
            float r = BEAM_LENGTH * place[k], z = fmaxf(4.0f, lamp.z * (1.0f - place[k])); /* r: 초기값으로 BEAM_LENGTH * place[k], z = fmaxf(4.0f, lamp.z * (1.0f - place[k])) 이용 */
            float x = lamp.x + cosf(direction) * r, foot = lamp.y + sinf(direction) * r;
            game_gpu_moving_light(owner, (owner & 0xfffffu) << 3 | (uint32_t)(side * 4 + k), x,
                                  foot - .9f * z, z, 30.0f + r * .30f, (Color){255, 236, 190, 255}, /* game_gpu_moving_light 호출의 후속 인자를 지정함: foot - .9f * z, z, 30.0f + r * .30f, (Color){255, 236, 190, 255} */
                                  strength * power[k]); /* game_gpu_moving_light 호출의 후속 인자를 지정함: strength * power[k]) */
        }
    }
    rlEnd(); /* rlEnd 함수를 호출함 */
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();
    /* 등실의 부드러운 빛무리 */
    DrawCircleGradient((int)origin.x, (int)origin.y, 11.0f,
                       (Color){255, 244, 210, (unsigned char)(190.0f * strength)}, (Color){255, 230, 170, 0}); /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
}
static void building(GameApp *a, int index) { /* 건물 관련 처리를 수행함 */
    CoreBuildingView *b = &a->session.buildings[index]; /* 건물 조회값(b): 초기값으로 &a->session.buildings[index] 이용 */
    Color tint = WHITE;
    if (farm_row(b->type) >= 0 && a->session.summary.nature_event == CORE_NATURE_DROUGHT)
        tint = b->type == CORE_BLD_GREENHOUSE ? (Color){240, 225, 190, 255} : (Color){220, 185, 125, 255}; /* 색상(tint): b->type == CORE_BLD_GREENHOUSE ? (Color){240, 225, 190, 255} : (Color){22… 저장 */
    float bar_x = b->x * 16.0f, bar_w = b->w * 16.0f;
    if (b->state == CORE_BSTATE_RUINED)
        tint = (Color){105, 95, 103, 255}; /* 색상(tint): (Color){105, 95, 103, 255} 저장 */
    if (b->state == CORE_BSTATE_CONSTRUCTING)
        tint = (Color){185, 168, 126, 170};
    /* 빈 집·멈춘 일터의 창과 화덕은 원화에 그려져 있어도 밤에 빛나지 않습니다. */
    game_gpu_emission(game_scene_lit(b) ? 1.0f : 0.0f);
    Rectangle dest=building_body(a,b,tint,1);
    GameSceneProfile illumination; /* illumination 저장 공간을 선언함 */
    if (a->settings.gfx_enhanced && game_scene_profile(b, dest, a->session.visual_time, &illumination))
        for (int light = 0; light < illumination.light_count; light++) {
            GameSceneLight *source = &illumination.lights[light]; /* 사각형(source): 초기값으로 &illumination.lights[light] 이용 */
            float night = game_gpu_darkness(a);
            uint32_t owner = 0x10000000u | (uint32_t)b->id;
            float front = (b->y + b->h) * 16.0f; /* front: 초기값으로 (b->y + b->h) * 16.0f 이용 */
            /* 가마·용광로 입구는 작업 중에만, 야영·검문·모임 불은 밤에만 움직이는 불꽃을 그립니다.
               창·문 등불은 원화에 그려져 있으므로 빛만 더합니다. */
            if (source->kind == GAME_SCENE_FURNACE)
                game_stationary_fire(a, owner, GAME_STATIONARY_FURNACE, source->screen, front,
                                     fminf(1, source->strength + .1f), 0); /* 두 실수 중 작은 값을 고름 */
            else if (source->kind == GAME_SCENE_BRAZIER || source->kind == GAME_SCENE_CAMPFIRE)
                game_stationary_fire(a, owner + (uint32_t)light,
                                     source->kind == GAME_SCENE_BRAZIER ? GAME_STATIONARY_BRAZIER /* game_stationary_fire 호출의 후속 인자를 지정함: source->kind == GAME_SCENE_BRAZIER ? GAME_STATIONARY_BRAZIER */
                                                                        : GAME_STATIONARY_CAMPFIRE,
                                     source->screen, source->position.y, night, 0);
            else if (source->kind == GAME_SCENE_TORCH && /* 앞 조건이 아니면 (source->kind == GAME_SCENE_TORCH && 조건에 따라 분기함 */
                     (b->type == CORE_BLD_KEEP || (b->kind_flags & CORE_EXP_GATE)))
                game_stationary_fire(a, owner + (uint32_t)light, GAME_STATIONARY_WALL_TORCH, source->screen,
                                     front, night, source->screen.x > dest.x + dest.width * .5f); /* game_stationary_fire 호출의 후속 인자를 지정함: front, night, source->screen.x > dest.x + dest.width * .5f) */
            else if (source->kind == GAME_SCENE_BEACON)
                lighthouse_beam(a, owner, source->position, source->screen, night); /* lighthouse_beam 함수를 호출함 */
        }
    if (farm_row(b->type) >= 0 && b->type != CORE_BLD_GARDEN &&
        a->session.summary.season == CORE_SEASON_AUTUMN) { /* if의 조건식에 a->session.summary.season == CORE_SEASON_AUTUMN) { 항목을 결합함 */
        CoreHarvestView h;
        if (core_expansion_harvest(a->session.world, b->id, &h) == CORE_OK &&
            h.year == a->session.summary.year && (h.release_day - 1) % 48 >= 24 && /* if의 조건식에 h.year == a->session.summary.year && (h.release_day - 1) % 48 >= 24 && 항목을 결합함 */
            (h.release_day - 1) % 48 <= 29 && h.total_milli > 0) {
            int frame = (h.release_day - 1) % 48 - 24;
            sprite(a->assets.harvest_phases, (Rectangle){frame * 128.0f, 0, 128, 128}, /* 스프라이트 처리에 sprite 함수를 이용함 */
                   (Rectangle){dest.x + dest.width * .35f, dest.y + dest.height * .3f, dest.width * .4f,
                               dest.height * .4f},
                   WHITE); /* sprite 호출의 후속 인자를 지정함: WHITE) */
        }
    }
    if (b->type == CORE_BLD_CLAY_PIT && b->working_now && b->state == CORE_BSTATE_ACTIVE) { /* b->type == CORE_BLD_CLAY_PIT && b->working_now && b->state == CORE_BSTATE_ACTIVE 조건으로 완공·가동 상태를 구분함 */
        int frame = (int)(a->session.visual_time * 8) % 4;
        sprite(a->assets.ore_soil, (Rectangle){frame * 128.0f, 256, 128, 128},
               (Rectangle){dest.x + dest.width * .25f, dest.y + dest.height * .5f, 20, 16}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
    }
    if (b->state == CORE_BSTATE_CONSTRUCTING ||
        (b->type == CORE_BLD_KEEP && a->session.summary.promotion_state)) { /* if의 조건식에 (b->type == CORE_BLD_KEEP && a->session.summary.promotion_state)) { 항목을 결합함 */
        Texture2D scaffold = a->assets.construction;
        float site_height = b->h * 16.0f;
        sprite(scaffold, (Rectangle){0, 0, (float)scaffold.width, (float)scaffold.height}, /* 스프라이트 처리에 sprite 함수를 이용함 */
               (Rectangle){bar_x, b->y * 16.0f, bar_w, site_height}, WHITE);
        ui_bar((Rectangle){bar_x, dest.y - 4, bar_w, 3},
               b->type == CORE_BLD_KEEP ? (144 - a->session.summary.promotion_remaining) / 144.0f /* ui_bar 호출의 후속 인자를 지정함: b->type == CORE_BLD_KEEP ? (144 - a->session.summary.promotion_remain… */
                                        : b->build_progress / (float)(b->build_total ? b->build_total : 1),
               UI_GOLD);
        if (b->type == CORE_BLD_KEEP) { /* b->type == CORE_BLD_KEEP 조건에 따라 분기함 */
            float phase = fmodf(a->session.visual_time + b->id * .13f, 1);
            DrawCircleV((Vector2){dest.x + dest.width * .55f, dest.y + dest.height * .7f - phase * 12}, 2,
                        Fade(BEIGE, .5f * (1 - phase))); /* 기준 색상에 지정 알파 비율을 적용함 */
        }
    } else if (b->hp < b->max_hp)
        ui_bar((Rectangle){bar_x, dest.y - 4, bar_w, 3}, b->hp / (float)b->max_hp, UI_BAD); /* 현재량과 한도로 상태 막대를 그림 */
    game_work_effect(a, b, dest);
}
static void villager(GameApp *a, int index) { /* 주민 관련 처리를 수행함 */
    CoreVillagerView *v = &a->session.villagers[index];
    GameActor *unit = game_actor(&a->session, v->id);
    Vector2 p = pixel(unit->position); /* 2차원 벡터(p): 초기값으로 pixel 반환값 이용 */
    int moving = a->speed > 0 && a->panel == PANEL_NONE && !v->at_target &&
                 !(v->intent_flags & CORE_INTENT_HOLD) && unit->next < unit->path.count;
    GameSpriteFrame frame; /* 프레임(frame) 저장 공간을 선언함 */
    int carry_pose = game_walk_frame(unit->walk_distance, moving || unit->chasing);
    if (unit->indoor > 0) {
        CoreBuildingView *b = game_building(&a->session, unit->indoor_building); /* 건물 조회값(b): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
        if (b) {
            p.x += (b->rotation == 1 ? -1 : b->rotation == 3 ? 1 : 0) * 12 * unit->indoor;
            p.y += (b->rotation == 2 ? 1 : b->rotation == 0 ? -1 : 0) * 12 * unit->indoor; /* p의 세로좌표(y): (b->rotation == 2 ? 1 : b->rotation == 0 ? -1 : 0) * 12 * unit->indoor 더함 */
        }
    }
    frame = game_villager_frame(v->appearance + 1, unit->facing, unit->walk_distance, /* 프레임(frame): game_villager_frame(v->appearance + 1, unit->facing, unit->walk_distance 저장 */
                                moving || (unit->indoor > 0 && unit->indoor < 1));
    Rectangle dest = box_rect(game_actor_sprite(p.x, p.y, GAME_ACTOR_HEIGHT));
    Texture2D clothes = a->assets.villagers; /* 텍스처(clothes): 초기값으로 a->assets.villagers 이용 */
    if (unit->outfit > 0 && unit->outfit <= 5) {
        int dir = unit->facing == FACE_LEFT ? 1 : unit->facing;
        if (dir < 0 || dir > 2) /* dir < 0 || dir > 2 조건에 따라 분기함 */
            dir = 0;
        int attacking = unit->attack_serial && unit->attack_elapsed < 4.8f;
        int pose = attacking ? (int)(unit->attack_elapsed / 1.2f) /* pose: 초기값으로 attacking ? (int)(unit->attack_elapsed / 1.2f) 이용 */
                             : game_walk_frame(unit->walk_distance, moving || unit->chasing);
        if (pose > 3)
            pose = 3; /* pose: 3 저장 */
        if(unit->outfit==5) {
            CorePestWorkerView worker={0};
            if(core_get_pest_worker(a->session.world,v->id,&worker,sizeof(worker))==CORE_OK){ /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
                int since=a->session.summary.tick-worker.capture_tick;
                attacking=worker.working || (worker.capture_tick>0 && since>=0 && since<3);
                if(attacking)pose=worker.working?0:since+1; /* attacking 조건에 따라 분기함 */
            }
        }
        carry_pose = pose; /* carry_pose: pose 저장 */
        frame.column = dir * 8 + attacking * 4 + pose;
        clothes = a->assets.uniforms[unit->outfit - 1]; /* 텍스처(clothes): a->assets.uniforms[unit->outfit - 1] 저장 */
    }
    uint32_t carry_owner = 0x30000000u | ((uint32_t)DRAW_VILLAGER << 24) | (uint32_t)v->id;
    /* 경비(병영·주둔지 복장)는 횃불, 다른 주민은 랜턴입니다. 미탐험(구름 아래) 칸에서는 빛이 새지 않게
     * 끕니다. */
    int carry_torch = unit->outfit == 3 || unit->outfit == 4;
    int cx = (int)floorf(unit->position.x), cy = (int)floorf(unit->position.y);
    float carry_hidden = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        a->session.visibility && (cx < 0 || cy < 0 || cx >= a->session.summary.map_width ||
                                  cy >= a->session.summary.map_height ||
                                  !a->session.visibility[cy * a->session.summary.map_width + cx]) /* float carry_hidden의 초기값·계산식을 이어 구성함 */
            ? 1.0f
            : unit->indoor;
    game_carried_light(a, carry_owner, (uint32_t)v->id, carry_torch, unit->facing, carry_pose, dest, /* carried 광원 처리에 game_carried_light 함수를 이용함 */
                       unit->position.y * 16, carry_hidden, 1);
    sprite(clothes, (Rectangle){frame.column * 96.0f, frame.row * 96.0f, frame.flip ? -96.0f : 96.0f, 96},
           dest, Fade(effect_tint(a, 0, v->id), 1 - unit->indoor)); /* sprite 호출의 후속 인자를 지정함: dest, Fade(effect_tint(a, 0, v->id), 1 - unit->indoor)) */
    game_carried_light(a, carry_owner, (uint32_t)v->id, carry_torch, unit->facing, carry_pose, dest,
                       unit->position.y * 16, carry_hidden, 0);
    if (unit->indoor < 0.5f) /* unit->indoor < 0.5f 조건에 따라 분기함 */
        life_bar(a, 0, v->id, v->health, 100, dest);
    if (v->flags & CORE_VF_SICK)
        DrawCircleV((Vector2){p.x, dest.y - 2}, 1.5f, PURPLE); /* DrawCircleV 함수를 호출함 */
    else if (v->happiness < 30)
        DrawCircleV((Vector2){p.x, dest.y - 2}, 1.5f, UI_BAD);
    else if (v->state == CORE_VS_SLEEP) /* 앞 조건이 아니면 v->state == CORE_VS_SLEEP 조건에 따라 분기함 */
        DrawCircleV((Vector2){p.x, dest.y - 2}, 1.5f, SKYBLUE);
}
static void enemy(GameApp *a, int index) { /* 적 관련 처리를 수행함 */
    GameEnemy *e = &a->session.enemies[index];
    Vector2 p = pixel(e->actor.position);
    int dir = e->actor.facing == FACE_LEFT ? 1 : e->actor.facing; /* 폴더(dir): 초기값으로 e->actor.facing == FACE_LEFT ? 1 : e->actor.facing 이용 */
    if (dir < 0 || dir > 2)
        dir = 0;
    int attacking = e->attack_serial && e->attack_elapsed < 4.8f; /* attacking: 초기값으로 e->attack_serial && e->attack_elapsed < 4.8f 이용 */
    int frame = attacking ? (int)(e->attack_elapsed / 1.2f)
                          : game_walk_frame(e->actor.walk_distance, e->actor.next < e->actor.path.count);
    if (frame > 3) /* frame > 3 조건에 따라 분기함 */
        frame = 3;
    float width = e->info.width_milli * 16 / 1000.0f, height = e->info.height_milli * 16 / 1000.0f;
    if (width <= 0 || height <= 0) { /* width <= 0 || height <= 0 조건에 따라 분기함 */
        width = 24;
        height = 24; /* 높이(height): 24 저장 */
    }
    Rectangle dest = {p.x - width / 2, p.y - height, width, height};
    sprite(attacking ? a->assets.raider_attack : a->assets.enemies, /* 스프라이트 처리에 sprite 함수를 이용함 */
           (Rectangle){((e->def.type % 4) * 4 + frame) * 96.0f, ((e->def.type / 4) * 3 + dir) * 96.0f,
                       e->actor.facing == FACE_LEFT ? -96.0f : 96.0f, 96},
           dest, effect_tint(a, 2, e->actor.id)); /* sprite 호출의 후속 인자를 지정함: dest, effect_tint(a, 2, e->actor.id)) */
    life_bar(a, 2, e->actor.id, e->hp, e->def.hp, dest);
}
static int prop_type(const GameApp *a, int x, int y) { /* 지도 소품의 종류를 분류함 */
    const GameSession *s = &a->session;
    int i = y * s->summary.map_width + x, type = s->terrain[i], variant = (int)(tile_noise(x, y) % 12);
    if (s->visibility && !s->visibility[i]) /* s->visibility && !s->visibility[i] 조건에 따라 분기함 */
        return -1;
    if (s->roads[i] || a->decor_blocked[i])
        return -1; /* -1 반환 */
    if (s->exp_tiles && type != CORE_TERRAIN_WATER &&
        game_rock_marker(s->exp_tiles, s->roads, a->decor_blocked, s->summary.map_width,
                         s->summary.map_height, x, y)) /* game_rock_marker 호출의 후속 인자를 지정함: s->summary.map_height, x, y)) */
        return 21;
    if (s->exp_tiles && s->exp_tiles[i].tree_kind && s->exp_tiles[i].tree_logs_milli > 0)
        return 20; /* 20 반환 */
    if (s->exp_tiles && type == CORE_TERRAIN_FOREST)
        return -1;
    if (type == CORE_TERRAIN_FOREST) { /* type == CORE_TERRAIN_FOREST 조건에 따라 분기함 */
        if (variant % 3 == 0)
            return 8 + variant % 4;
        if (s->summary.season == CORE_SEASON_WINTER) /* s->summary.season == CORE_SEASON_WINTER 조건에 따라 분기함 */
            return 3;
        if (s->summary.season == CORE_SEASON_AUTUMN)
            return 2; /* 2 반환 */
        return variant % 2;
    }
    if (type == CORE_TERRAIN_ROCK) /* type == CORE_TERRAIN_ROCK 조건에 따라 분기함 */
        return s->exp_tiles       ? (variant % 4 == 0 ? 4 + variant % 2 : -1)
               : variant % 4 == 0 ? -1
                                  : 4 + variant % 2; /* if의 조건식에 : 4 + variant % 2 항목을 결합함 */
    if (type == CORE_TERRAIN_MANA)
        return 6 + variant % 2;
    if (type == CORE_TERRAIN_GRASS && tile_noise(x, y) % 49 == 0) /* type == CORE_TERRAIN_GRASS && tile_noise(x, y) % 49 == 0 조건에 따라 분기함 */
        return 8;
    return -1; /* -1 반환 */
}
static void prop(GameApp *a, int cell_index) { /* prop 함수의 처리 범위를 정의함 */
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    int x = cell_index % s->summary.map_width, y = cell_index / s->summary.map_width,
        type = prop_type(a, x, y);
    float size = type < 4 ? 34.0f : (type < 8 ? 22.0f : 13.0f), cx = (x + 0.5f) * 16, feet = (y + 0.8f) * 16; /* 크기(size): 초기값으로 type < 4 ? 34.0f : (type < 8 ? 22.0f : 13.0f), cx = (x + 0.5f) * 16, feet… 이용 */
    if (type == 21) {
        CoreExpansionTileView *t = &s->exp_tiles[cell_index];
        int row = 0; /* 행(row): 초기값으로 0 이용 */
        if (t->ore_milli > 0)
            row = t->ore_kind == CORE_RES_COAL       ? 1
                  : t->ore_kind == CORE_RES_IRON_ORE ? 2 /* if의 조건식에 : t->ore_kind == CORE_RES_IRON_ORE ? 2 항목을 결합함 */
                  : t->ore_kind == CORE_RES_GOLD_ORE ? 3
                  : t->ore_kind == CORE_RES_MANA     ? 4
                                                     : 0; /* if의 조건식에 : 0 항목을 결합함 */
        size = 20.0f + (float)(tile_noise(x, y) % 4);
        Texture2D texture = row >= 3 ? a->assets.ore_soil : a->assets.rocks;
        Rectangle source = row >= 3 /* 사각형(source): 초기값으로 row >= 3 이용 */
                               ? (Rectangle){(tile_noise(x, y) % 4) * 128.0f, (row - 3) * 128.0f, 128, 128}
                               : (Rectangle){(t->rock_variant - 1) * 128.0f, row * 128.0f, 128, 128};
        sprite(texture, source, (Rectangle){cx - size / 2, feet - size, size, size}, WHITE); /* 스프라이트 처리에 sprite 함수를 이용함 */
        return;
    }
    if (type == 20) { /* type == 20 조건에 따라 분기함 */
        CoreExpansionTileView *t = &s->exp_tiles[cell_index];
        int mature = core_expansion_tree_mature_age(t->tree_kind);
        int stage = t->tree_age < mature * 3 / 10             ? 0 /* stage: 초기값으로 t->tree_age < mature * 3 / 10 ? 0 이용 */
                    : t->tree_age < mature                    ? 1
                    : s->summary.season == CORE_SEASON_AUTUMN ? 3
                    : s->summary.season == CORE_SEASON_WINTER ? 4 /* int stage의 초기값·계산식을 이어 구성함 */
                                                              : 2;
        size = stage == 0 ? 12.0f : stage == 1 ? 25.0f : t->tree_kind == 2 ? 43.0f : 38.0f;
        int species = (int[]){2, 1, 0, 3}[t->tree_kind - 1]; /* 동물종(species): 초기값으로 (int[]){2, 1, 0, 3}[t->tree_kind - 1] 이용 */
        sprite(a->assets.trees, (Rectangle){stage * 128.0f, species * 128.0f, 128, 128},
               (Rectangle){cx - size / 2, feet - size, size, size}, WHITE);
        return; /* 현재 함수 처리를 끝냄 */
    }
    size *= 0.92f + (tile_noise(x, y) % 9) * 0.02f;
    sprite(a->assets.props, (Rectangle){(type % 4) * 256.0f, (type / 4) * 256.0f, 256, 256}, /* 스프라이트 처리에 sprite 함수를 이용함 */
           (Rectangle){cx - size / 2, feet - size, size, size}, WHITE);
}
static int prepare_ground(GameApp *a) { /* 카메라와 설정에 맞는 지면 그리기 자료를 준비함 */
    GameSession *s=&a->session;int i,x,y,w=s->summary.map_width,h=s->summary.map_height;
    if (s->cells > a->decor_capacity) {
        unsigned char *blocked = (unsigned char *)realloc(a->decor_blocked, (size_t)s->cells); /* 막힘(blocked): 초기값으로 크기를 바꾼 메모리 포인터 이용 */
        if (!blocked) {
            (void)snprintf(a->message, sizeof(a->message), u8"소품 지도를 위한 메모리가 부족합니다.");
            return 0; /* 0 반환 */
        }
        a->decor_blocked = blocked;
        a->decor_capacity = s->cells; /* a의 decor 용량(decor_capacity): s의 전체칸수(cells) 저장 */
    }
    memset(a->decor_blocked, 0, (size_t)s->cells);
    /* 칸마다 전체 건물을 탐색하지 않고 한 번 만든 점유 마스크를 재사용합니다. */
    for (i = 0; i < s->building_count; i++) {
        CoreBuildingView *b = &s->buildings[i];
        for (y = b->y; y < b->y + b->h; y++) /* y = b->y부터 y < b->y + b->h 동안 반복함 */
            for (x = b->x; x < b->x + b->w; x++)
                if (x >= 0 && x < w && y >= 0 && y < h)
                    a->decor_blocked[y * w + x] = 1; /* a->decor_blocked[y * w + x]: 1 저장 */
    }
    return 1; /* 1 반환 */
}
static int draw_queue(GameApp *a) { /* 발밑 깊이 순으로 모은 그리기 항목을 처리함 */
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    int count = 0, i, x, y, w = s->summary.map_width, h = s->summary.map_height;
    int needed = s->cells + s->building_count + s->villager_count + s->enemy_count + s->animal_count + 160 +
                 s->boat_count + s->cells + 2 + CORE_MAX_WYVERNS + CORE_MAX_PESTS; /* int needed의 초기값·계산식을 이어 구성함 */
    Vector2 top = GetScreenToWorld2D((Vector2){0, 0}, game_gpu_screen_camera(a)),
            bottom = GetScreenToWorld2D((Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()},
                                        game_gpu_screen_camera(a)); /* GPU 화면 카메라 처리에 game_gpu_screen_camera 함수를 이용함 */
    int x0 = (int)floorf(top.x / 16) - 4, y0 = (int)floorf(top.y / 16) - 2,
        x1 = (int)ceilf(bottom.x / 16) + 4, y1 = (int)ceilf(bottom.y / 16) + 6;
    for(i=0;i<s->building_count;i++) { /* i=0부터 i<s->building_count 동안 반복함 */
        CoreBuildingView *b=&s->buildings[i];Texture2D t=building_texture(a,b);
        Rectangle crop=building_source(a,b,t),dest=building_rect(a,b,t); /* 현재 표시 영역 이용 */
        if(b->type!=CORE_BLD_KEEP && !(b->kind_flags&(CORE_EXP_PLOT|CORE_EXP_WALL|CORE_EXP_GATE)) &&
           b->type!=CORE_BLD_GREENHOUSE && observation_frame(a,b)<0) {
            GameSpriteBox canvas=game_building_canvas((GameSpriteBox){dest.x,dest.y,dest.width,dest.height}, /* canvas: 초기값으로 game_building_canvas((GameSpriteBox){dest.x,dest.y,dest.width,dest.height} 이용 */
                (GameSpriteBox){crop.x,crop.y,crop.width,crop.height},t.width,t.height);
            dest=box_rect(canvas); /* 개별 몸체만 원본 캔버스 기준점을 복원함 */
        }
        game_gpu_building(a,b,dest);
    } /* i=0부터 i<s->building_count 동안 반복함 */
    if (game_gpu_active()) {
        /* 지도 전체가 아니라 화면과 그림자 여유 안의 나무·바위만 차폐체로 제출합니다. */
        Rectangle cull = game_gpu_cull_rect();
        int cx0 = (int)fmaxf(0, floorf(cull.x / 16)), cy0 = (int)fmaxf(0, floorf(cull.y / 16));
        int cx1 = (int)fminf((float)w, ceilf((cull.x + cull.width) / 16)), /* cx1: 초기값으로 (float)w·ceilf((cull.x + cull.width) / 16) 중 작은 값 이용 */
            cy1 = (int)fminf((float)h, ceilf((cull.y + cull.height) / 16));
        for (y = cy0; y < cy1; y++)
            for (x = cx0; x < cx1; x++) { /* x = cx0부터 x < cx1 동안 반복함 */
                int type = prop_type(a, x, y);
                if (type >= 0)
                    game_gpu_prop(a, y * w + x, type); /* game_gpu_prop 함수를 호출함 */
            }
    }
    if (needed > a->draw_capacity) { /* needed > a->draw_capacity 조건에 따라 분기함 */
        GameDrawItem *items = (GameDrawItem *)realloc(a->draw_items, (size_t)needed * sizeof(*items));
        if (!items) {
            (void)snprintf(a->message, sizeof(a->message), u8"그림 목록을 위한 메모리가 부족합니다."); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            return 0;
        }
        a->draw_items = items; /* a의 그리기 items(draw_items): items 저장 */
        a->draw_capacity = needed;
    }
    if (x0 < 0) /* x0 < 0 조건에 따라 분기함 */
        x0 = 0;
    if (y0 < 0)
        y0 = 0; /* y0: 0 저장 */
    if (x1 > w)
        x1 = w;
    if (y1 > h) /* y1 > h 조건에 따라 분기함 */
        y1 = h;
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) /* x = x0부터 x < x1 동안 반복함 */
            if (prop_type(a, x, y) >= 0)
                a->draw_items[count++] = (GameDrawItem){(y + 0.8f) * 16, DRAW_PROP, y * w + x, y * w + x};
    for (i = 0; i < s->building_count; i++) { /* i = 0부터 i < s->building_count 동안 반복함 */
        CoreBuildingView *b = &s->buildings[i];
        if (s->visibility && !s->visibility[b->y * w + b->x])
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        Rectangle image_box=building_rect(a,b,building_texture(a,b));
        Rectangle view={top.x-16,top.y-16,bottom.x-top.x+32,bottom.y-top.y+32};
        if(!CheckCollisionRecs(image_box,view))continue; /* 발밑이 화면 밖인 높은 풍차도 그리도록 검사함 */
        if (b->kind_flags & CORE_EXP_PLOT) { /* b->kind_flags & CORE_EXP_PLOT 조건에 따라 분기함 */
            game_gpu_object(GPU_MATERIAL_BUILDING,0x10000000u|(uint32_t)b->id,(b->y+b->h)*16.0f);
            building(a, i);
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        a->draw_items[count++] = (GameDrawItem){(b->y + b->h) * 16.0f, DRAW_BUILDING, i, b->id};
        if (!game_gpu_active() && a->settings.gfx_enhanced && a->settings.gfx_shadows) /* !game_gpu_active() && a->settings.gfx_enhanced && a->settings.gfx_shadows 조건에 따라 분기함 */
            DrawEllipse((int)((b->x + b->w * 0.5f) * 16), (b->y + b->h) * 16 - 2, b->w * 8.0f, 3,
                        (Color){24, 21, 16, 65}); /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
    }
    for (i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i]; /* 주민 조회값(v): 초기값으로 &s->villagers[i] 이용 */
        GameActor *unit = game_actor(s, v->id);
        Vector2 p;
        CoreResidentStatus status = {0}; /* 처리상태(status): 모든 필드를 0으로 초기화함 */
        core_expansion_resident_status(s->world, v->id, &status);
        if (status.boat_port_id)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (!unit || unit->indoor >= 1)
            continue;
        p = pixel(unit->position); /* 2차원 벡터(p): pixel 반환값 저장 */
        if (unit->position.x < x0 || unit->position.x > x1 || unit->position.y < y0 || unit->position.y > y1)
            continue;
        a->draw_items[count++] = (GameDrawItem){p.y, DRAW_VILLAGER, i, v->id}; /* a->draw_items[count++]: (GameDrawItem){p.y, DRAW_VILLAGER, i, v->id} 저장 */
        if (!game_gpu_active() && a->settings.gfx_enhanced && a->settings.gfx_shadows)
            DrawEllipse((int)p.x, (int)p.y, 4, 1.5f, (Color){0, 0, 0, 75});
        if (v->id == a->selected_villager) /* v->id == a->selected_villager 조건에 따라 분기함 */
            DrawEllipseLines((int)p.x, (int)p.y, 7, 3, UI_GOLD);
    }
    for (i = 0; i < s->enemy_count; i++) /* i = 0부터 i < s->enemy_count 동안 반복함 */
        if (s->enemies[i].hp > 0 && !s->enemies[i].pending_spawn) {
            Vector2 p = pixel(s->enemies[i].actor.position);
            if (s->visibility && s->visibility[(int)(p.y / 16) * w + (int)(p.x / 16)] < 2) /* s->visibility && s->visibility[(int)(p.y / 16) * w + (int)(p.x / 16)] < 2 조건에 따라 분기함 */
                continue;
            a->draw_items[count++] = (GameDrawItem){p.y, DRAW_ENEMY, i, s->enemies[i].actor.id};
            if (!game_gpu_active() && a->settings.gfx_enhanced && a->settings.gfx_shadows) /* !game_gpu_active() && a->settings.gfx_enhanced && a->settings.gfx_shadows 조건에 따라 분기함 */
                DrawEllipse((int)p.x, (int)p.y, 4, 1.5f, (Color){0, 0, 0, 75});
        }
    for (i = 0; i < s->animal_count; i++) { /* i = 0부터 i < s->animal_count 동안 반복함 */
        CoreAnimalView *animal = &s->animals[i];
        if (animal->owner || !animal->alive || animal->hp <= 0)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int xcell = animal->x_milli / 1000, ycell = animal->y_milli / 1000;
        if (xcell < x0 || xcell > x1 || ycell < y0 || ycell > y1)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (s->visibility && s->visibility[ycell * w + xcell] < 2)
            continue;
        a->draw_items[count++] = /* if의 조건식에 a->draw_items[count++] = 항목을 결합함 */
            (GameDrawItem){s->animal_actors[i].position.y * 16, DRAW_ANIMAL, i, animal->id};
    }
    for (i = 0; i < s->boat_count; i++) { /* i = 0부터 i < s->boat_count 동안 반복함 */
        CoreBoatView *boat = &s->boats[i];
        int cell = boat->y_milli / 1000 * w + boat->x_milli / 1000;
        if (cell >= 0 && cell < s->cells && (!s->visibility || s->visibility[cell] >= 2)) /* cell >= 0 && cell < s->cells && (!s->visibility || s->visibility[cell] >= 2) 조건에 따라 분기함 */
            a->draw_items[count++] = (GameDrawItem){boat->y_milli * .016f, DRAW_BOAT, i, i};
    }
    if (s->wandering.state != CORE_MERCHANT_DORMANT) { /* s->wandering.state != CORE_MERCHANT_DORMANT 조건에 따라 분기함 */
        int cell = s->wandering.y_milli / 1000 * w + s->wandering.x_milli / 1000;
        if (cell >= 0 && cell < s->cells && (!s->visibility || s->visibility[cell] >= 2))
            a->draw_items[count++] = (GameDrawItem){s->wandering.y_milli * .016f, DRAW_MERCHANT, 0, 0}; /* a->draw_items[count++]: (GameDrawItem){s->wandering.y_milli * .016f, DRAW_MERCHANT, 0, 0} 저장 */
    }
    for (y = y0; y < y1; y++)
        for (x = x0; x < x1; x++) /* x = x0부터 x < x1 동안 반복함 */
            if (s->roads[y * w + x] == 3 && (!s->visibility || s->visibility[y * w + x]))
                a->draw_items[count++] =
                    (GameDrawItem){(y + 1) * 16.0f + .5f, DRAW_BRIDGE_RAIL, y * w + x, y * w + x}; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    for (i = 0; i < 160; i++) {
        GameHitFx *fx = &s->hit_fx[i];
        float elapsed = s->visual_time - fx->started; /* 경과량(elapsed): 초기값으로 s->visual_time - fx->started 이용 */
        if (fx->active && elapsed >= 0 && elapsed < .5f)
            a->draw_items[count++] = (GameDrawItem){fx->position.y * 16 + .1f, DRAW_HIT_FX, i, i}; /* a->draw_items[count++]: (GameDrawItem){fx->position.y * 16 + .1f, DRAW_HIT_FX, i, i} 저장 */
    }
    for (i = 0; i < s->wyvern_count; i++)
        if (s->wyverns[i].alive) a->draw_items[count++] = (GameDrawItem){s->wyverns[i].y_milli*.016f,DRAW_WYVERN,i,s->wyverns[i].id}; /* s->wyverns[i].alive 조건에 따라 분기함 */
    for(i=0;i<s->pest_count;i++){
        CorePestView *p=&s->pests[i];int px=p->x_milli/1000,py=p->y_milli/1000;
        if(px<0||py<0||px>=w||py>=h||px<x0||px>x1||py<y0||py>y1)continue; /* px<0||py<0||px>=w||py>=h||px<x0||px>x1||py<y0||py>y1이면 이번 항목을 건너뜀 */
        if(s->visibility && s->visibility[py*w+px]<2)continue;
        a->draw_items[count++]=(GameDrawItem){s->pest_actors[i].position.y*16,DRAW_PEST,i,p->id}; /* a->draw_items[count++]: (GameDrawItem){s->pest_actors[i].position.y*16,DRAW_PEST,i,p->id} 저장 */
    }
    if(s->dragon.state==CORE_DRAGON_ACTIVE && s->dragon.air_state==CORE_DRAGON_GROUNDED)
        a->draw_items[count++]=(GameDrawItem){s->dragon.y_milli*.016f,DRAW_DRAGON,0,CORE_DRAGON_ENTITY_ID}; /* a->draw_items[count++]: (GameDrawItem){s->dragon.y_milli*.016f,DRAW_DRAGON,0,CORE_DRAGON_ENTITY_I… 저장 */
    qsort(a->draw_items, (size_t)count, sizeof(*a->draw_items), game_draw_compare);
    return count; /* 개수(count) 반환 */
}
static void merchant_sprite(GameApp *a) { /* 실제 이동 중인 상인의 방향·프레임을 그림 */
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    CoreWanderingMerchantView *m = &s->wandering, *old = &s->wandering_previous;
    float fraction = fminf(1, s->tick_minutes / 10), x = m->x_milli / 1000.0f, y = m->y_milli / 1000.0f;
    int moving = m->state == CORE_MERCHANT_ENTERING || m->state == CORE_MERCHANT_LEAVING, /* moving: 초기값으로 m->state == CORE_MERCHANT_ENTERING || m->state == CORE_MERCHANT_LEAVING 이용 */
        dx = m->x_milli - old->x_milli, dy = m->y_milli - old->y_milli;
    if (old->visit_id == m->visit_id && old->state != CORE_MERCHANT_DORMANT) {
        x = (old->x_milli + (m->x_milli - old->x_milli) * fraction) / 1000.0f; /* 가로좌표(x): (old->x_milli + (m->x_milli - old->x_milli) * fraction) / 1000.0f 저장 */
        y = (old->y_milli + (m->y_milli - old->y_milli) * fraction) / 1000.0f;
    }
    int row = abs(dx) > abs(dy) ? (dx > 0 ? 3 : 1) /* 행(row): 초기값으로 정수 절댓값 이용 */
              : dy < 0          ? 2
                                : 0,
        frame = moving ? (int)(s->visual_time * 7) % 4 : 4 + (int)(s->visual_time * 2) % 2; /* 프레임(frame): moving ? (int)(s->visual_time * 7) % 4 : 4 + (int)(s->visual_time * 2) % 2 저장 */
    Rectangle actor = {x * 16 - 12, y * 16 - 24, 24, 24};
    int facing = (int[]){FACE_DOWN, FACE_LEFT, FACE_UP, FACE_RIGHT}[row];
    uint32_t owner = 0x30000000u | ((uint32_t)DRAW_MERCHANT << 24); /* owner: 초기값으로 0x30000000u | ((uint32_t)DRAW_MERCHANT << 24) 이용 */
    uint32_t identity = 0x70000000u | (uint32_t)m->visit_id;
    game_carried_light(a, owner, identity, 0, facing, frame, actor, y * 16, 0, 1);
    sprite(a->assets.merchant, (Rectangle){frame * 96.0f, row * 96.0f, 96, 96}, actor, WHITE); /* 스프라이트 처리에 sprite 함수를 이용함 */
    game_carried_light(a, owner, identity, 0, facing, frame, actor, y * 16, 0, 0);
}
static void boat_sprite(GameApp *a, int index) { /* 어선 몸체·승선 주민·그물을 같은 배 좌표에 배치함 */
    GameSession *s = &a->session;
    CoreBoatView *b = &s->boats[index];
    float f = b->fishing_phase ? 1 : fminf(1, s->tick_minutes / 10), /* f: 초기값으로 b->fishing_phase ? 1 : fminf(1, s->tick_minutes / 10) 이용 */
          x = (b->previous_x_milli + (b->x_milli - b->previous_x_milli) * f) * .016f,
          y = (b->previous_y_milli + (b->y_milli - b->previous_y_milli) * f) * .016f;
    int row = (int[]){2, 1, 0, 3}[b->facing], kind = b->boat_kind != 0, /* 행(row): 초기값으로 (int[]){2, 1, 0, 3}[b->facing], kind = b->boat_kind != 0 이용 */
        moving = b->x_milli != b->previous_x_milli || b->y_milli != b->previous_y_milli;
    int frame = moving ? (int)(s->visual_time * 6) % 4 : 0;
    float size = kind ? 42.0f : 34.0f; /* 크기(size): 초기값으로 kind ? 42.0f : 34.0f 이용 */
    Rectangle dest = {x - size * .5f, y - size * .68f, size, size};
    if (moving && !b->fishing_phase) {
        static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
        sprite(a->assets.boat_wake[row], (Rectangle){frame * 96.0f, 0, 96, 96},
               (Rectangle){x - size * .5f - dx[b->facing] * size * .45f,
                           y - size * .5f - dy[b->facing] * size * .45f, size, size}, /* sprite 호출의 후속 인자를 지정함: y - size * .5f - dy[b->facing] * size * .45f, size, size} */
               Fade(WHITE, .55f));
    }
    Texture2D hull = a->assets.boats[kind][row]; /* 텍스처(hull): 초기값으로 a->assets.boats[kind][row] 이용 */
    Rectangle source = {frame * 128.0f, 0, 128, 128};
    sprite(hull, source, dest, WHITE);
    for (int i = 0; i < b->crew_count; i++) { /* int i = 0부터 i < b->crew_count 동안 반복함 */
        CoreVillagerView *v = game_villager(s, b->crew[i]);
        if (!v)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int facing = (int[]){FACE_UP, FACE_RIGHT, FACE_DOWN, FACE_LEFT}[b->facing];
        GameSpriteFrame pose = game_villager_frame(v->appearance + 1, facing, 0, 0);
        GameSpriteBox seat = game_boat_seat(kind, row, i); /* seat: 초기값으로 game_boat_seat 반환값 이용 */
        float sx = dest.x + dest.width * seat.x, sy = dest.y + dest.height * seat.y;
        Rectangle carried_actor = {sx - 7, sy - 13, 14, 19};
        /* 배에는 별도 번호가 없으므로 항구와 정박 칸으로 안정된 소유 번호를 만듭니다. */
        uint32_t boat_identity = ((uint32_t)b->port_id << 3) | ((uint32_t)b->slot & 7u);
        uint32_t owner = 0x30000000u | ((uint32_t)DRAW_BOAT << 24) | (boat_identity & 0xffffffu);
        game_carried_light(a, owner, (uint32_t)v->id, 0, facing, 1, carried_actor, y, 0, 1); /* carried 광원 처리에 game_carried_light 함수를 이용함 */
        sprite(a->assets.villagers,
               (Rectangle){pose.column * 96.0f, pose.row * 96.0f, pose.flip ? -96.0f : 96.0f, 61},
               (Rectangle){sx - 7, sy - 13, 14, 12}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        game_carried_light(a, owner, (uint32_t)v->id, 0, facing, 1, carried_actor, y, 0, 0);
    }
    /* 선수 가장자리를 다시 그려 주민의 하체를 선체 안에 가립니다. */
    sprite(hull, (Rectangle){source.x, 88, 128, 40},
           (Rectangle){dest.x, dest.y + dest.height * 88 / 128, dest.width, dest.height * 40 / 128}, WHITE);
    if (b->fishing_phase) { /* b->fishing_phase 조건에 따라 분기함 */
        float elapsed = fminf(2799, b->phase_milli + s->tick_minutes / 12 * 1000);
        int netframe = (int)(elapsed / 350);
        if (netframe > 7) /* netframe > 7 조건에 따라 분기함 */
            netframe = 7;
        float ns = kind ? 38.0f : 31.0f;
        Rectangle hull_bounds = a->assets.boat_sources[kind][row][frame], /* 사각형(hull_bounds): 초기값으로 a->assets.boat_sources[kind][row][frame] 이용 */
                  net_source = a->assets.net_sources[kind][row][netframe];
        GameSpriteBox bounds = {dest.x + (hull_bounds.x - source.x) * size / 128,
                                dest.y + hull_bounds.y * size / 128, hull_bounds.width * size / 128, /* GameSpriteBox bounds의 초기값·계산식을 이어 구성함 */
                                hull_bounds.height * size / 128};
        GameSpriteBox net =
            game_boat_net(bounds, b->facing, net_source.width * ns / 128, net_source.height * ns / 128); /* 배 그물 처리에 game_boat_net 함수를 이용함 */
        /* 불러온 조업 상태나 해안 공사 직후에도 그림 전체가 물 안에 있을 때만 내립니다. */
        if (game_boat_net_on_water(net, s->terrain, s->roads,
                                  s->summary.map_width, s->summary.map_height))
            sprite(a->assets.nets[kind][row], net_source, box_rect(net), Fade(WHITE, .85f)); /* 스프라이트 처리에 sprite 함수를 이용함 */
    }
}
static void hit_effect(GameApp *a, int index); /* hit_effect 함수의 인자·반환형을 선언함 */
static void objects(GameApp *a) { /* objects 함수의 처리 범위를 정의함 */
    int i, count = draw_queue(a);
    for (i = 0; i < count; i++) { /* i = 0부터 i < count 동안 반복함 */
        GameDrawItem *item = &a->draw_items[i];
        int material = item->kind == DRAW_BUILDING ? GPU_MATERIAL_BUILDING
                       : item->kind == DRAW_PROP   ? (prop_type(a, item->index % a->session.summary.map_width, /* int material의 초기값·계산식을 이어 구성함 */
                                                              item->index / a->session.summary.map_width) < 4
                                                          ? GPU_MATERIAL_TREE
                                                          : GPU_MATERIAL_ROCK) /* int material의 초기값·계산식을 이어 구성함 */
                       : item->kind == DRAW_BRIDGE_RAIL ? GPU_MATERIAL_ROAD
                       : item->kind == DRAW_HIT_FX      ? GPU_MATERIAL_UNLIT
                                                        : GPU_MATERIAL_ACTOR; /* int material의 초기값·계산식을 이어 구성함 */
        uint32_t owner = (item->kind == DRAW_BUILDING ? 0x10000000u
                          : item->kind == DRAW_PROP   ? 0x20000000u
                                                      : 0x30000000u | ((uint32_t)item->kind << 24)) | /* uint32_t owner의 초기값·계산식을 이어 구성함 */
                         (uint32_t)(item->key + 1);
        if (item->kind == DRAW_BUILDING)
            owner = 0x10000000u | (uint32_t)item->key; /* owner: 0x10000000u | (uint32_t)item->key 저장 */
        game_gpu_object(material, owner, item->depth);
        if (item->kind == DRAW_VILLAGER) {
            GameActor *actor = game_actor(&a->session, a->session.villagers[item->index].id); /* 사각형(actor): 초기값으로 식별자에 해당하는 이동 객체 이용 */
            if (actor && actor->indoor < .5f)
                game_gpu_actor(owner, actor->position.x * 16, item->depth, GAME_ACTOR_HEIGHT,
                               GAME_ACTOR_HEIGHT); /* game_gpu_actor 호출의 후속 인자를 지정함: GAME_ACTOR_HEIGHT) */
        } else if (item->kind == DRAW_ENEMY) {
            GameEnemy *enemy = &a->session.enemies[item->index];
            game_gpu_actor(owner, enemy->actor.position.x * 16, item->depth, 24, 24); /* game_gpu_actor 함수를 호출함 */
        } else if (item->kind == DRAW_ANIMAL) {
            CoreAnimalInfo info;
            core_expansion_animal_info(a->session.animals[item->index].kind, &info); /* 동물종의 이름·생태·전투 기본값을 조회함 */
            game_gpu_actor(owner, a->session.animal_actors[item->index].position.x * 16, item->depth,
                           info.width_milli * .016f, info.height_milli * .016f);
        } else if (item->kind == DRAW_MERCHANT) { /* 앞 조건이 아니면 item->kind == DRAW_MERCHANT 조건에 따라 분기함 */
            game_gpu_actor(owner, a->session.wandering.x_milli * .016f, item->depth, 24, 24);
        } else if (item->kind == DRAW_BOAT) {
            CoreBoatView *boat = &a->session.boats[item->index]; /* 어선 정보(boat): 초기값으로 &a->session.boats[item->index] 이용 */
            game_gpu_actor(owner, boat->x_milli * .016f, item->depth, boat->boat_kind ? 42.0f : 34.0f, 12.0f);
        }
        switch (item->kind) { /* item->kind 값별 처리로 분기함 */
        case DRAW_PEST: {
            const CorePestView *p=&a->session.pests[item->index];GameAnimalActor *v=&a->session.pest_actors[item->index];
            if(p->alive){ /* p->alive 조건에 따라 분기함 */
                int moving=p->moving || fabsf(v->goal.x-v->position.x)+fabsf(v->goal.y-v->position.y)>.01f;
                int f=moving?(int)(v->walk_distance*6)%4:((int)(a->battle.anim_clock*4)+p->color_variant)%4;
                Texture2D t=p->color_variant?(moving?a->assets.rat_variant_walk:a->assets.rat_variant_idle):(moving?a->assets.rat_walk:a->assets.rat_idle); /* 텍스처(t): 초기값으로 p->color_variant?(moving?a->assets.rat_variant_walk:a->assets.rat_variant… 이용 */
                sprite(t,(Rectangle){f*32.0f,p->color_variant?(p->color_variant-1)*32.0f:0,p->facing<0?-32.0f:32.0f,32},
                    (Rectangle){v->position.x*16-6,v->position.y*16-6,12,8},WHITE);
            }else if(p->animation_event){ /* 앞 조건이 아니면 p->animation_event 조건에 따라 분기함 */
                float elapsed=a->session.summary.tick-p->animation_event+a->session.tick_minutes*.1f;int f=(int)(elapsed*2);
                if(f>=0 && f<4)sprite(a->assets.rat_remove,(Rectangle){f*64.0f,0,64,64},(Rectangle){p->x_milli*.016f-9,p->y_milli*.016f-10,18,18},WHITE); /* f>=0 && f<4 조건에 따라 분기함 */
            }
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        case DRAW_WYVERN:
            game_render_wyvern(a, item->index); /* 와이번 처리를 그림 (game_render_wyvern) */
            break;
        case DRAW_DRAGON:
            game_render_dragon_air(a); /* 드래곤 공중 처리를 그림 (game_render_dragon_air) */
            break;
        case DRAW_MERCHANT:
            merchant_sprite(a); /* 상인 스프라이트 처리에 merchant_sprite 함수를 이용함 */
            break;
        case DRAW_BOAT:
            boat_sprite(a, item->index); /* 배 스프라이트 처리에 boat_sprite 함수를 이용함 */
            break;
        case DRAW_BRIDGE_RAIL: {
            int x = item->index % a->session.summary.map_width, /* 가로좌표(x): 초기값으로 item->index % a->session.summary.map_width 이용 */
                y = item->index / a->session.summary.map_width;
            road_sprite(a,x,y,3,WHITE,1);
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        case DRAW_PROP:
            prop(a, item->index); /* prop 함수를 호출함 */
            break;
        case DRAW_BUILDING:
            building(a, item->index); /* 건물 처리에 building 함수를 이용함 */
            break;
        case DRAW_VILLAGER:
            villager(a, item->index); /* 주민 처리에 villager 함수를 이용함 */
            break;
        case DRAW_ENEMY:
            enemy(a, item->index); /* 적 처리에 enemy 함수를 이용함 */
            break;
        case DRAW_HIT_FX:
            hit_effect(a, item->index); /* 효과 처리를 타격함 (hit_effect) */
            break;
        case DRAW_ANIMAL: {
            CoreAnimalView *animal = &a->session.animals[item->index]; /* 동물(animal): 초기값으로 &a->session.animals[item->index] 이용 */
            CoreAnimalInfo info;
            core_expansion_animal_info(animal->kind, &info);
            float width = info.width_milli * 16 / 1000.0f, height = info.height_milli * 16 / 1000.0f; /* 너비(width): 초기값으로 info.width_milli * 16 / 1000.0f, height = info.height_milli * 16 / 1000.0f 이용 */
            if(animal->kind==13)height*=1.45f;
            GameAnimalActor *unit = &a->session.animal_actors[item->index];
            float x = unit->position.x * 16, y = unit->position.y * 16; /* 가로좌표(x): 초기값으로 unit->position.x * 16, y = unit->position.y * 16 이용 */
            int moving = unit->remaining > 0 && a->speed > 0 && a->panel == PANEL_NONE;
            int frame = game_walk_frame(unit->walk_distance, moving);
            int cell = animal->y_milli / 1000 * a->session.summary.map_width + animal->x_milli / 1000; /* 칸(cell): 초기값으로 animal->y_milli / 1000 * a->session.summary.map_width + animal->x_milli /… 이용 */
            Texture2D texture = core_expansion_animal_class(animal->kind) != 1 &&
                                        a->session.terrain[cell] == CORE_TERRAIN_WATER &&
                                        !a->session.roads[cell] && info.swim_milli /* Texture2D texture의 초기값·계산식을 이어 구성함 */
                                    ? a->assets.animal_swim
                                    : a->assets.animal_walk;
            GameEffect *fx = game_effect(&a->session, 1, animal->id); /* fx: 초기값으로 game_effect 반환값 이용 */
            if (fx && fx->attack_tick && a->session.visual_time - fx->attack_started < .4f &&
                !(fx->hurt_started <= a->session.visual_time && fx->hurt_until > a->session.visual_time)) {
                texture = a->assets.animal_attack; /* 텍스처(texture): a->assets.animal_attack 저장 */
                frame = (int)((a->session.visual_time - fx->attack_started) * 10);
            }
            Rectangle dest = {x - width / 2, y - height, width, height}; /* 사각형(dest): 배열·구조체 초기 항목을 지정함 */
            int row = animal->kind;
            int biome = a->session.exp_tiles[cell].water_id ? animal->last_land_biome
                                                            : a->session.exp_tiles[cell].biome; /* int biome의 초기값·계산식을 이어 구성함 */
            int variant = game_animal_variant(animal->kind, biome);
            if (variant >= 0) {
                if (texture.id == a->assets.animal_walk.id) { /* texture.id == a->assets.animal_walk.id 조건에 따라 분기함 */
                    texture = a->assets.animal_variant_walk;
                    row = variant;
                } else if (texture.id == a->assets.animal_attack.id && variant < 9) { /* 앞 조건이 아니면 texture.id == a->assets.animal_attack.id && variant < 9 조건에 따라 분기함 */
                    texture = a->assets.animal_variant_attack;
                    row = variant;
                } else if (texture.id == a->assets.animal_swim.id && variant == 8) { /* 앞 조건이 아니면 texture.id == a->assets.animal_swim.id && variant == 8 조건에 따라 분기함 */
                    texture = a->assets.animal_variant_swim;
                    row = 0; /* 행(row): 0 저장 */
                }
            }
            sprite(texture, (Rectangle){frame * 96.0f, row * 96.0f, unit->facing < 0 ? -96.0f : 96.0f, 96}, /* 스프라이트 처리에 sprite 함수를 이용함 */
                   dest, effect_tint(a, 1, animal->id));
            life_bar(a, 1, animal->id, animal->hp, info.hp, dest);
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    game_gpu_object(GPU_MATERIAL_UNLIT, 0, 0);
    for (i = 0; i < a->session.projectile_count; i++) {
        GameProjectile *p = &a->session.projectiles[i]; /* 2차원 벡터(p): 초기값으로 &a->session.projectiles[i] 이용 */
        float t = fminf(1, p->elapsed / p->duration);
        Vector2 from = pixel(p->from), to = pixel(p->to),
                now = {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t - 8}; /* now: 배열·구조체 초기 항목을 지정함 */
        Texture2D arrow = a->assets.arrow;
        float height = arrow.width ? 8.0f * arrow.height / arrow.width : 2;
        Color shot = p->source_type == 6    ? (Color){65, 220, 185, 255} /* 색상(shot): 초기값으로 p->source_type == 6 ? (Color){65, 220, 185, 255} 이용 */
                     : p->source_type == 12 ? SKYBLUE
                     : p->source_type == 13 ? PURPLE
                     : p->source_type == 16 ? GREEN /* Color shot의 초기값·계산식을 이어 구성함 */
                     : p->source_type == 21 ? SKYBLUE
                     : p->source_type == 25 ? ORANGE
                     : p->source_type == 27 ? GOLD /* Color shot의 초기값·계산식을 이어 구성함 */
                                            : WHITE;
        Vector2 trail = {now.x - (to.x - from.x) * .04f, now.y - (to.y - from.y) * .04f};
        DrawLineEx(trail, now, 1, Fade(shot, .65f)); /* 두 점을 잇는 선을 지정 두께로 그림 */
        int type = p->source_type;
        if (type == 6 || type == 12 || type == 13 || type == 16 || type == 21 || type == 25 || type == 27 ||
            type == 100 + CORE_BLD_ARCANE_TOWER || type == 100 + CORE_BLD_CANNON_TOWER) { /* if의 조건식에 type == 100 + CORE_BLD_ARCANE_TOWER || type == 100 + CORE_BLD_CANNON_TOWER… 항목을 결합함 */
            if (type == 100 + CORE_BLD_ARCANE_TOWER)
                shot = SKYBLUE;
            if (type == 100 + CORE_BLD_CANNON_TOWER) /* type == 100 + CORE_BLD_CANNON_TOWER 조건에 따라 분기함 */
                shot = DARKGRAY;
            DrawCircleV(now, 2.8f, Fade(shot, .45f));
            if (type == 21) /* type == 21 조건에 따라 분기함 */
                DrawPoly(now, 4, 2.3f, 45 + a->session.visual_time * 100, shot);
            else if (type == 16)
                DrawTriangle((Vector2){now.x - 3, now.y}, (Vector2){now.x + 2, now.y - 1.8f}, /* DrawTriangle 함수를 호출함 */
                             (Vector2){now.x + 1, now.y + 2}, shot);
            else
                DrawCircleV(now, type == 12 ? 1.6f : 2, shot); /* DrawCircleV 함수를 호출함 */
            DrawCircleV(now, .7f, WHITE);
            if (type == 27 && t > .8f)
                DrawCircleLines((int)to.x, (int)to.y, 16 * t, Fade(GOLD, (t - .8f) * 3)); /* DrawCircleLines 함수를 호출함 */
        } else {
            float rotation = atan2f(to.y - from.y, to.x - from.x) * RAD2DEG;
            for (int k = 0; k < 4; k++) /* int k = 0부터 k < 4 동안 반복함 */
                DrawTexturePro(arrow, (Rectangle){0, 0, (float)arrow.width, (float)arrow.height},
                               (Rectangle){now.x + (k == 0   ? .35f
                                                    : k == 1 ? -.35f /* DrawTexturePro 호출의 후속 인자를 지정함: : k == 1 ? -.35f */
                                                             : 0),
                                           now.y + (k == 2   ? .35f
                                                    : k == 3 ? -.35f /* DrawTexturePro 호출의 후속 인자를 지정함: : k == 3 ? -.35f */
                                                             : 0),
                                           8, height},
                               (Vector2){4, height / 2}, rotation, (Color){25, 20, 27, 230}); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
            DrawTexturePro(arrow, (Rectangle){0, 0, (float)arrow.width, (float)arrow.height},
                           (Rectangle){now.x, now.y, 8, height}, (Vector2){4, height / 2}, rotation,
                           type == 10 ? (Color){190, 230, 220, 255} : shot); /* DrawTexturePro 호출의 후속 인자를 지정함: type == 10 ? (Color){190, 230, 220, 255} : shot) */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
static void hit_effect(GameApp *a, int index) { /* 공격 방향과 깊이 순서를 반영해 타격 효과를 그림 */
    GameSession *s = &a->session;
    GameHitFx *fx = &s->hit_fx[index]; /* fx: 초기값으로 &s->hit_fx[index] 이용 */
    float elapsed = s->visual_time - fx->started;
    if (!fx->active || elapsed < 0 || elapsed >= .5f)
        return; /* 현재 함수 처리를 끝냄 */
    int x = (int)fx->position.x, y = (int)fx->position.y;
    if (x < 0 || y < 0 || x >= s->summary.map_width || y >= s->summary.map_height ||
        (s->visibility && s->visibility[y * s->summary.map_width + x] < 2)) /* if의 조건식에 (s->visibility && s->visibility[y * s->summary.map_width + x] < 2)) 항목을 결합함 */
        return;
    int frame = (int)(elapsed * 12), style = fx->style;
    if (frame > 5) /* frame > 5 조건에 따라 분기함 */
        frame = 5;
    if (style < 0 || style > 7)
        style = 0; /* style: 0 저장 */
    float size = style == 7 ? 36.0f : style == 0 || style == 3 ? 25.0f : 22.0f;
    Rectangle source = {frame * 128.0f, style * 128.0f, 128, 128};
    DrawTexturePro(a->assets.combat_fx, source, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                   (Rectangle){fx->position.x * 16, fx->position.y * 16 - 7, size, size},
                   (Vector2){size / 2, size / 2}, fx->angle, WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
}
static void livestock_proxies(GameApp *a) { /* 축산 시설의 가축 표시 대상을 구성함 */
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    static const int kinds[7] = {7, 9, 8, 10, 32, 33, 34};
    for (int b = 0; b < s->building_count; b++) {
        CoreBuildingView *farm = &s->buildings[b]; /* 건물 조회값(farm): 초기값으로 &s->buildings[b] 이용 */
        if (!core_expansion_livestock_capacity(farm->type) ||
            farm->state != CORE_BSTATE_ACTIVE)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (s->visibility && s->visibility[farm->y * s->summary.map_width + farm->x] < 2)
            continue;
        for (int k = 0; k < 7; k++) { /* int k = 0부터 k < 7 동안 반복함 */
            int count = 0, representative = -1;
            for (int i = 0; i < s->animal_count; i++)
                if (s->animals[i].owner == farm->id && s->animals[i].kind == kinds[k]) { /* s->animals[i].owner == farm->id && s->animals[i].kind == kinds[k] 조건에 따라 분기함 */
                    count++;
                    if (representative < 0 || s->animals[i].hp < s->animals[representative].hp)
                        representative = i; /* representative: i 저장 */
                }
            int visible = count > 0 ? (farm->type == CORE_BLD_PASTURE && count > 1 ? 2 : 1) : 0;
            for (int n = 0; n < visible; n++) { /* int n = 0부터 n < visible 동안 반복함 */
                unsigned hash = (unsigned)farm->id * 73u + (unsigned)k * 197u + (unsigned)n * 829u;
                float phase = s->visual_time * .8f + (hash % 97) * .17f;
                float x = (farm->x + .5f + (hash % 100) / 100.0f * (farm->w - 1)) * 16 + sinf(phase) * 2; /* 가로좌표(x): 초기값으로 (farm->x + .5f + (hash % 100) / 100.0f * (farm->w - 1)) * 16 + sinf(phase… 이용 */
                float y = (farm->y + .65f + ((hash / 100) % 100) / 100.0f * (farm->h - 1)) * 16 +
                          cosf(phase) * 1.5f;
                CoreAnimalInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
                core_expansion_animal_info(kinds[k], &info);
                float width = info.width_milli * 16 / 1000.0f, height = info.height_milli * 16 / 1000.0f;
                Rectangle dest = {x - width / 2, y - height, width, height}; /* 사각형(dest): 배열·구조체 초기 항목을 지정함 */
                int frame = (int)(phase * 3) & 3, id = s->animals[representative].id;
                CoreLivestockInfo live = {0};
                core_expansion_livestock_info(kinds[k], farm->type, &live); /* 가축 정보 처리에 core_expansion_livestock_info 함수를 이용함 */
                int age = s->animals[representative].age, young = age < live.mature_days;
                if (young) {
                    dest.width *= .65f; /* dest의 너비(width): .65f 곱함 */
                    dest.height *= .65f;
                    dest.y = y - dest.height;
                    dest.x = x - dest.width / 2; /* dest의 가로좌표(x): x - dest.width / 2 저장 */
                }
                uint32_t owner = 0x40000000u | (uint32_t)(id * 2 + n);
                game_gpu_object(GPU_MATERIAL_ACTOR, owner, y); /* game_gpu_object 함수를 호출함 */
                game_gpu_actor(owner, x, y, dest.width, dest.height);
                sprite(young ? a->assets.animal_babies : a->assets.animal_walk,
                       (Rectangle){frame * 96.0f, kinds[k] * 96.0f, cosf(phase) > 0 ? 96.0f : -96.0f, 96}, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                       dest, effect_tint(a, 1, id));
                life_bar(a, 1, id, s->animals[representative].hp, info.hp, dest); /* life_bar 함수를 호출함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    game_gpu_object(GPU_MATERIAL_UNLIT, 0, 0);
}
static void corpses(GameApp *a) { /* 남아 있는 시신 표시 대상을 처리함 */
    GameSession *s = &a->session;
    for (int i = 0; i < 2048; i++) {
        GameEffect *fx = &s->effects[i]; /* fx: 초기값으로 &s->effects[i] 이용 */
        float elapsed = s->visual_time - fx->death_started;
        if (!fx->id || !fx->dead || elapsed >= 1 || (fx->owner && !game_building(s, fx->owner)))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        Texture2D texture;
        Rectangle source;
        float width = 24, height = 24; /* 너비(width): 초기값으로 24, height = 24 이용 */
        if (fx->category == 0) {
            GameSpriteFrame frame = game_villager_frame(fx->skin, fx->facing, 0, 0);
            texture = a->assets.villagers; /* 텍스처(texture): a->assets.villagers 저장 */
            source = (Rectangle){frame.column * 96.0f, frame.row * 96.0f, frame.flip ? -96.0f : 96.0f, 96};
        } else if (fx->category == 1) {
            CoreAnimalInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
            core_expansion_animal_info(fx->skin, &info);
            width = info.width_milli * 16 / 1000.0f;
            height = info.height_milli * 16 / 1000.0f; /* 높이(height): info.height_milli * 16 / 1000.0f 저장 */
            texture = a->assets.animal_walk;
            source = (Rectangle){96, fx->skin * 96.0f, fx->facing < 0 ? -96.0f : 96.0f, 96};
            int variant = game_animal_variant(fx->skin, fx->visual_biome); /* variant: 초기값으로 game_animal_variant 반환값 이용 */
            if (variant >= 0) {
                texture = a->assets.animal_variant_walk;
                source.y = variant * 96.0f; /* source의 세로좌표(y): variant * 96.0f 저장 */
            }
        } else {
            texture = a->assets.enemies; /* 텍스처(texture): a->assets.enemies 저장 */
            source = (Rectangle){((fx->skin % 4) * 4 + 1) * 96.0f, (fx->skin / 4) * 3 * 96.0f, 96, 96};
        }
        float angle = fmaxf(0, fminf(1, elapsed / .55f)) * 60 * ((fx->id * 73) & 1 ? 1 : -1); /* 각도(angle): 초기값으로 0·fminf(1, elapsed / .55f)) * 60 *… 중 큰 값 이용 */
        Color tint =
            elapsed < 0 ? WHITE
                        : Fade((Color){255, 110, 110, 255}, elapsed < .55f ? 1 : 1 - (elapsed - .55f) / .45f); /* Color tint의 초기값·계산식을 이어 구성함 */
        Rectangle destination = {fx->position.x * 16 - width / 2, fx->position.y * 16 - height, width,
                                 height};
        if (!game_gpu_floor_sprite(texture, source, destination, tint, angle)) /* !game_gpu_floor_sprite(texture, source, destination, tint, angle) 조건에 따라 분기함 */
            DrawTexturePro(texture, source,
                           (Rectangle){fx->position.x * 16, fx->position.y * 16, width, height},
                           (Vector2){width / 2, height}, angle, tint); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
    }
}
void game_render_free(GameApp *a) { /* 렌더링 중 확보한 임시·GPU 자료를 해제함 */
    game_gpu_report();
    game_gpu_shutdown();
    free(a->draw_items); /* a의 그리기 items(draw_items)의 동적 메모리를 해제함 */
    a->draw_items = NULL;
    a->draw_capacity = 0;
    free(a->decor_blocked); /* a의 decor 막힘(decor_blocked)의 동적 메모리를 해제함 */
    a->decor_blocked = NULL;
    a->decor_capacity = 0; /* a의 decor 용량(decor_capacity): 0 저장 */
}
void game_render_villager_preview(GameApp *a) { /* 주민 외형·방향·이동 프레임을 검토 화면에 그림 */
    static const char *const hairs[6] = {u8"갈색", u8"금발", u8"흑발", u8"적발", u8"은발", u8"남색"}; /* static const char *const hairs[6]: 배열·구조체 초기 항목을 지정함 */
    static const char *const directions[4] = {u8"정면", u8"오른쪽", u8"후면", u8"왼쪽"};
    int direction = ((int)GetTime() / 3) % 4;
    float gap = (GetScreenWidth() - 48.0f) / 6, row_height = (GetScreenHeight() - 130.0f) / 8; /* gap: 초기값으로 (GetScreenWidth() - 48.0f) / 6, row_height = (GetScreenHeight() - 130.0f)… 이용 */
    float height = fminf(72, row_height - 24);
    ClearBackground((Color){23, 32, 33, 255});
    ui_text(&a->ui, 24, 18, UI_GOLD, u8"주민 외형48종 · 방향별 걷기"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    ui_small(&a->ui, 24, 54, UI_TEXT, u8"기존12종 + 추가36종 · 밝은 금발 · 현재 %s", directions[direction]);
    for (int appearance = 0; appearance < 48; appearance++) {
        int hair = appearance < 12 ? appearance / 2 : (appearance - 12) / 6; /* hair: 초기값으로 appearance < 12 ? appearance / 2 : (appearance - 12) / 6 이용 */
        int variant = appearance < 12 ? 1 : 2 + (appearance - 12) % 6 / 2;
        float cx = 24 + (appearance % 6 + .5f) * gap, feet = 112 + (appearance / 6) * row_height + height;
        GameSpriteFrame frame = game_villager_frame(appearance + 1, direction, (float)GetTime() * .5f, 1); /* 프레임(frame): 초기값으로 game_villager_frame 반환값 이용 */
        sprite(a->assets.villagers,
               (Rectangle){frame.column * 96.0f, frame.row * 96.0f, frame.flip ? -96.0f : 96.0f, 96},
               (Rectangle){cx - height / 2, feet - height, height, height}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        ui_small(&a->ui, cx - gap * .43f, feet + 3, UI_TEXT, u8"%02d %s %d · %s", appearance, hairs[hair],
                 variant, appearance % 2 ? u8"여" : u8"남"); /* ui_small 호출의 후속 인자를 지정함: variant, appearance % 2 ? u8"여" : u8"남") */
    }
}
static int world_mouse(GameApp *a, int *x, int *y) { /* 화면 마우스를 카메라의 월드 좌표로 변환함 */
    Vector2 mouse = GetMousePosition(), world = GetScreenToWorld2D(mouse, game_gpu_screen_camera(a));
    *x = (int)floorf(world.x / 16);
    *y = (int)floorf(world.y / 16); /* 세로좌표(y): 정수 방향으로 내린 값 저장 */
    /* 위치로 이동하는 알림을 누를 때 뒤쪽 건물을 동시에 조작하지 않습니다. */
    for (int i = 0; i < a->toast_area_count; i++)
        if (CheckCollisionPointRec(mouse, a->toast_areas[i]))
            return 0; /* 0 반환 */
    if (game_tutorial_covers(a, mouse)) /* 튜토리얼 안내 창 위의 클릭 */
        return 0;
    return a->panel == PANEL_NONE && mouse.y > 135 + game_battle_header_height(a) &&
           mouse.y < GetScreenHeight() - 253 && /* if의 조건식에 mouse.y < GetScreenHeight() - 253 && 항목을 결합함 */
           mouse.x < GetScreenWidth() - 350;
}
static void overlay(GameApp *a) { /* overlay 함수의 처리 범위를 정의함 */
    int x, y;
    CorePlacementView preview;
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    int mouse_on_map = world_mouse(a, &x, &y);
    CoreBuildingView *outline = game_building(s, a->selected_building);
    if (outline) /* outline 조건에 따라 분기함 */
        DrawRectangleLinesEx(
            (Rectangle){outline->x * 16.0f, outline->y * 16.0f, outline->w * 16.0f, outline->h * 16.0f}, .7f,
            UI_GOLD); /* DrawRectangleLinesEx 호출의 후속 인자를 지정함: UI_GOLD) */
    if (a->demolish && mouse_on_map) {
        Rectangle tile = {x * 16.0f, y * 16.0f, 16, 16};
        DrawRectangleRec(tile, (Color){230, 40, 46, 100}); /* 지정 사각형 영역을 채움 */
        DrawRectangleLinesEx(tile, .7f, (Color){255, 75, 75, 255});
    }
    CoreBuildingView *selected = game_building(s, a->selected_building); /* 건물 조회값(selected): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
    int candidate = a->build_type >= 0 && mouse_on_map;
    if (candidate || selected) {
        CoreFacilityView facility; /* 시설 정보(facility) 저장 공간을 선언함 */
        int type = candidate ? a->build_type : selected->type;
        int bx = candidate ? x : selected->x, by = candidate ? y : selected->y;
        CoreExpansionBuildingInfo info; /* 동물종 정보(info) 저장 공간을 선언함 */
        core_expansion_building_info(type, &info);
        int rotation = candidate ? a->rotation : selected->rotation;
        int bw = (rotation & 1) ? info.h : info.w, bh = (rotation & 1) ? info.w : info.h; /* bw: 초기값으로 (rotation & 1) ? info.h : info.w, bh = (rotation & 1) ? info.w : info.h 이용 */
        if (candidate) {
            bx -= (bw - 1) / 2;
            by -= (bh - 1) / 2; /* by: (bh - 1) / 2 뺌 */
            a->build_preview_x = bx;
            a->build_preview_y = by; /* a의 build 미리보기 세로좌표(build_preview_y): by 저장 */
        }
        if (core_expansion_facility(s->world, candidate ? 0 : selected->id, type, bx, by, rotation,
                                    &facility) == CORE_OK) { /* if의 조건식에 &facility) == CORE_OK) { 항목을 결합함 */
            int radius = facility.range > 0 ? facility.range : facility.radius;
            if (radius > 0) {
                Vector2 center = {(bx + bw * .5f) * 16, (by + bh * .5f) * 16}; /* 2차원 벡터(center): 배열·구조체 초기 항목을 지정함 */
                Color color = facility.range ? SKYBLUE : GREEN;
                DrawCircleLinesV(center, radius * 16.0f, Fade(color, .7f));
                for (int yy = by - radius; yy < by + bh + radius; yy++) /* int yy = by - radius부터 yy < by + bh + radius 동안 반복함 */
                    for (int xx = bx - radius; xx < bx + bw + radius; xx++) {
                        if (xx < 0 || yy < 0 || xx >= s->summary.map_width || yy >= s->summary.map_height)
                            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                        int lx = bx + (bw - 1) / 2, rx = bx + bw / 2, ty = by + (bh - 1) / 2,
                            bot = by + bh / 2;
                        int distance = (xx < lx   ? lx - xx /* 거리(distance): 초기값으로 (xx < lx ? lx - xx 이용 */
                                        : xx > rx ? xx - rx
                                                  : 0) +
                                       (yy < ty    ? ty - yy /* int distance의 초기값·계산식을 이어 구성함 */
                                        : yy > bot ? yy - bot
                                                   : 0);
                        if (distance <= radius && /* distance <= radius && 조건에 따라 분기함 */
                            (!s->visibility || s->visibility[yy * s->summary.map_width + xx] >= 2)) {
                            DrawRectangle(xx * 16, yy * 16, 16, 16, Fade(color, .10f));
                            DrawRectangleLines(xx * 16, yy * 16, 16, 16, Fade(color, .20f)); /* DrawRectangleLines 함수를 호출함 */
                        }
                    }
            } /* 현재 조건·반복 블록의 처리를 마침 */
        }
    }
    if (a->build_type < 0 || !mouse_on_map) /* a->build_type < 0 || !mouse_on_map 조건에 따라 분기함 */
        return;
    {
        CoreBuildingDefView *d = &s->building_defs[a->build_type]; /* d: 초기값으로 &s->building_defs[a->build_type] 이용 */
        int bw = (a->rotation & 1) ? d->h : d->w, bh = (a->rotation & 1) ? d->w : d->h;
        x -= (bw - 1) / 2;
        y -= (bh - 1) / 2; /* 세로좌표(y): (bh - 1) / 2 뺌 */
        if (core_can_place_rotated(s->world, a->build_type, x, y, a->rotation, &preview) != CORE_OK)
            return;

        DrawRectangle(x * 16, y * 16, bw * 16, bh * 16, /* 단색 사각형을 그림 */
                      Fade(preview.result == CORE_PLACE_OK ? UI_GOOD : UI_BAD, 0.4f));
        Color ghost_tint=Fade(preview.result==CORE_PLACE_OK?WHITE:UI_BAD,.65f);
        if(d->kind_flags&CORE_EXP_ROAD) { /* d->kind_flags&CORE_EXP_ROAD 조건에 따라 분기함 */
            int quality=a->build_type==CORE_BLD_BRIDGE?3:a->build_type==CORE_BLD_PAVED_ROAD?4:a->build_type==CORE_BLD_STONE_ROAD?2:1;
            road_sprite(a,x,y,quality,ghost_tint,0);
            if(quality==3)road_sprite(a,x,y,quality,ghost_tint,1); /* quality==3 조건에 따라 분기함 */
        } else {
            CoreBuildingView temporary = {0};
            temporary.type = a->build_type; /* temporary의 종류(type): a의 build 종류(build_type) 저장 */
            temporary.x = x;
            temporary.y = y;
            temporary.w = bw; /* temporary의 너비(w): bw 저장 */
            temporary.h = bh;
            temporary.kind_flags = d->kind_flags;
            temporary.worker_slots = d->worker_slots; /* temporary의 직원정원(worker_slots): d의 직원정원(worker_slots) 저장 */
            temporary.resident_slots = d->resident_slots;
            temporary.rotation = a->rotation;
            temporary.state=CORE_BSTATE_ACTIVE; /* temporary의 상태(state): 코어 bstate 활성여부(CORE_BSTATE_ACTIVE) 저장 */
            temporary.completed_day=s->summary.day;
            (void)building_body(a,&temporary,ghost_tint,0); /* 건물 body 처리에 building_body 함수를 이용함 */
        }
        DrawRectangleLines(x * 16, y * 16, bw * 16, bh * 16,
                           preview.result == CORE_PLACE_OK ? UI_GOOD : UI_BAD); /* DrawRectangleLines 호출의 후속 인자를 지정함: preview.result == CORE_PLACE_OK ? UI_GOOD : UI_BAD) */
        if (preview.door_x >= 0 && !(d->kind_flags&(CORE_EXP_ROAD|CORE_EXP_WALL|CORE_EXP_GATE)))
            DrawRectangle(preview.door_x * 16, preview.door_y * 16, 16, 16, Fade(SKYBLUE, 0.6f));
        if (a->dragging) /* a->dragging 조건에 따라 분기함 */
            DrawLine(a->drag_x * 16 + 8, a->drag_y * 16 + 8, x * 16 + 8, y * 16 + 8, UI_GOLD); /* DrawLine 함수를 호출함 */
    }
}
static void bubble(GameApp *a, Vector2 anchor, int icon, int warning) { /* bubble 함수의 처리 범위를 정의함 */
    Vector2 p = GetWorldToScreen2D(anchor, game_gpu_screen_camera(a));
    Rectangle box = {p.x - 17, p.y - 37, 34, 30};
    if (p.x < 0 || p.y < 0 || p.x > GetScreenWidth() || p.y > GetScreenHeight()) /* p.x < 0 || p.y < 0 || p.x > GetScreenWidth() || p.y > GetScreenHeight() 조건에 따라 분기함 */
        return;
    DrawRectangleRounded(box, 0.25f, 4, (Color){255, 249, 225, 245});
    DrawRectangleRoundedLinesEx(box, 0.25f, 4, warning ? 3.0f : 1.0f, /* DrawRectangleRoundedLinesEx 함수를 호출함 */
                                warning ? RED : (Color){75, 52, 36, 255});
    DrawTriangle((Vector2){p.x - 4, p.y - 8}, (Vector2){p.x, p.y - 1}, (Vector2){p.x + 4, p.y - 8},
                 (Color){255, 249, 225, 245}); /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
    sprite(a->assets.status_icons, (Rectangle){icon % 6 * 64.0f, icon / 6 * 64.0f, 64, 64},
           (Rectangle){box.x + 4, box.y + 2, 26, 26}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
}
static void status_bubbles(GameApp *a) { /* 주민 욕구와 시설 근무 상태를 말풍선으로 표시함 */
    if (a->review && !game_review_interface_visible()) /* a->review && !game_review_interface_visible() 조건에 따라 분기함 */
        return;
    GameSession *s = &a->session;
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < s->building_count; i++) {
        CoreBuildingView *b = &s->buildings[i];
        Rectangle image = building_rect(a, b, building_texture(a, b)); /* 사각형(image): 초기값으로 building_rect 반환값 이용 */
        Vector2 anchor = {image.x + image.width / 2, image.y - 3};
        if (b->state != CORE_BSTATE_ACTIVE ||
            (s->visibility && !s->visibility[b->y * s->summary.map_width + b->x])) /* if의 조건식에 (s->visibility && !s->visibility[b->y * s->summary.map_width + b->x])) 항목을 결합함 */
            continue;
        if (b->worker_slots && (!b->workers || b->blocked_reason == CORE_DENY_REQUIREMENTS))
            bubble(a, anchor, 20, 1); /* bubble 함수를 호출함 */
        else if (b->working_now && (b->type==CORE_BLD_LOGGING_BASE || b->type==CORE_BLD_PEST_CONTROL)){
            Texture2D icon=a->assets.pest_icons[b->type==CORE_BLD_LOGGING_BASE?3:4];
            sprite(icon,(Rectangle){0,0,(float)icon.width,(float)icon.height},(Rectangle){anchor.x-6,anchor.y-12,12,12},WHITE); /* 스프라이트 처리에 sprite 함수를 이용함 */
        }else if (b->working_now && b->job_field >= 0)
            bubble(a, anchor, b->job_field, 0); /* bubble 함수를 호출함 */
    }
    for (i = 0; i < s->villager_count; i++) {
        CoreVillagerView *v = &s->villagers[i]; /* 주민 조회값(v): 초기값으로 &s->villagers[i] 이용 */
        GameActor *actor = game_actor(s, v->id);
        int icon = -1;
        Vector2 p; /* 2차원 벡터(p) 저장 공간을 선언함 */
        if (!actor)
            continue;
        int x = (int)floorf(actor->position.x), y = (int)floorf(actor->position.y); /* 가로좌표(x): 초기값으로 정수 방향으로 내린 값 이용 */
        if (x < 0 || y < 0 || x >= s->summary.map_width || y >= s->summary.map_height ||
            (s->visibility && !s->visibility[y * s->summary.map_width + x]))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        p = pixel(actor->position);
        p.y -= GAME_ACTOR_HEIGHT;
        if (v->state == CORE_VS_FLEE) /* v->state == CORE_VS_FLEE 조건에 따라 분기함 */
            icon = 19;
        else if (v->hunger < 40)
            icon = 12; /* 아이콘 번호(icon): 12 저장 */
        else if (v->flags & CORE_VF_SICK)
            icon = 14;
        else if (v->water < 30) /* 앞 조건이 아니면 v->water < 30 조건에 따라 분기함 */
            icon = 15;
        else if (v->state == CORE_VS_SLEEP)
            icon = 13; /* 아이콘 번호(icon): 13 저장 */
        else if (v->flags & CORE_VF_UNPAID)
            icon = 18;
        else if (v->happiness < 30) /* 앞 조건이 아니면 v->happiness < 30 조건에 따라 분기함 */
            icon = 16;
        else if (!v->home_id)
            icon = 17; /* 아이콘 번호(icon): 17 저장 */
        else if (v->rest < 25)
            icon = 13;
        if (icon < 0) /* icon < 0 조건에 따라 분기함 */
            continue;
        if (v->inside_building) {
            CoreBuildingView *b = game_building(s, v->inside_building); /* 건물 조회값(b): 초기값으로 식별자에 해당하는 건물 조회값 이용 */
            if (b) {
                Rectangle image = building_rect(a, b, building_texture(a, b));
                p = (Vector2){image.x + image.width / 2 + (i % 3 - 1) * 12, image.y - 17}; /* 2차원 벡터(p): (Vector2){image.x + image.width / 2 + (i % 3 - 1) * 12, image.y - 17} 저장 */
            }
        }
        bubble(a, p, icon, icon == 12 || icon == 14); /* bubble 함수를 호출함 */
    }
}
static void fog(GameApp *a) { /* 안개 관련 처리를 수행함 */
    GameSession *s = &a->session;
    if (!s->visibility)
        return; /* 현재 함수 처리를 끝냄 */
    Texture2D clouds = game_gpu_clouds(a);
    if (clouds.id) {
        Vector2 canvas = game_gpu_canvas_size(); /* 2차원 벡터(canvas): 초기값으로 game_gpu_canvas_size 반환값 이용 */
        DrawTexturePro(clouds, (Rectangle){0, 0, (float)clouds.width, -(float)clouds.height},
                       (Rectangle){0, 0, canvas.x, canvas.y}, (Vector2){0, 0}, 0, WHITE);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (!game_gpu_failed()) {
        /* 클래식은 GPU 풍경을 시작하지 않으므로 시야 칸을 원래 카메라에 직접 합성합니다. */
        Camera2D camera = a->camera;
        Vector2 top = GetScreenToWorld2D((Vector2){0, 0}, camera),
                bottom = /* Vector2 top의 초기값·계산식을 이어 구성함 */
                    GetScreenToWorld2D((Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()}, camera);
        int w = s->summary.map_width, h = s->summary.map_height;
        int x0 = (int)fmaxf(0, floorf(top.x / 16)), y0 = (int)fmaxf(0, floorf(top.y / 16)), /* x0: 초기값으로 두 값의 최댓값 이용 */
            x1 = (int)fminf((float)w, ceilf(bottom.x / 16)), y1 = (int)fminf((float)h, ceilf(bottom.y / 16));
        BeginMode2D(camera);
        for (int y = y0; y < y1; y++) /* int y = y0부터 y < y1 동안 반복함 */
            for (int x = x0; x < x1; x++) {
                int visibility = s->visibility[y * w + x];
                if (visibility < 2) /* visibility < 2 조건에 따라 분기함 */
                    DrawRectangleRec((Rectangle){x * 16.0f, y * 16.0f, 16, 16},
                                     visibility ? (Color){0, 0, 0, 95} : BLACK); /* DrawRectangleRec 호출의 후속 인자를 지정함: visibility ? (Color){0, 0, 0, 95} : BLACK) */
            }
        EndMode2D();
        return; /* 현재 함수 처리를 끝냄 */
    }
    /* 그래픽 오류 중에는 화면 전체를 덮어 숨은 정보를 드러내지 않습니다. */
    Vector2 canvas = game_gpu_canvas_size();
    if (canvas.x <= 0 || canvas.y <= 0)
        canvas = (Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()}; /* 2차원 벡터(canvas): (Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()} 저장 */
    DrawRectangleRec((Rectangle){0, 0, canvas.x, canvas.y}, (Color){45, 57, 65, 255});
}

void game_render_world(GameApp *a) { /* 지형·객체·효과·시야를 현재 카메라로 그림 */
    a->work_effect_count = 0;
    float time = (float)GetTime();
    int i; /* i 저장 공간을 선언함 */
    if (!a->session.world)
        return;
    /* 제목 배경의 시야 사본만 밝힙니다. 코어의 탐험 상태와 실제 게임은 바꾸지 않습니다. */
    if (!a->in_game && a->session.visibility)
        memset(a->session.visibility, 2, (size_t)a->session.cells);
    if(a->assets.dragon_skin!=a->session.summary.difficulty){ /* a->assets.dragon_skin!=a->session.summary.difficulty 조건에 따라 분기함 */
        game_gpu_forget_dragon();
        if(!game_assets_dragon(&a->assets,a->session.summary.difficulty))
            game_app_notice(a,u8"드래곤 전신 원화를 읽지 못했습니다. 에셋 파일을 확인하세요."); /* 화면에 표시할 알림 문구를 등록함 */
    }
    int gpu = game_gpu_begin(a);
    if (!gpu) /* gpu 중 0 또는 널인 값이 있는지 확인함 */
        ClearBackground(BLACK);
    game_gpu_object(GPU_MATERIAL_GRASS, 0, 0);
    BeginMode2D(gpu ? game_gpu_camera(a) : a->camera); /* 카메라의 이동·확대 변환을 적용함 */
    (void)prepare_ground(a);
    terrain(a);
    game_render_dragon_ground(a); /* 드래곤 지상 처리를 그림 (game_render_dragon_ground) */
    objects(a);
    if(a->session.dragon.air_state!=CORE_DRAGON_GROUNDED || a->session.dragon.state!=CORE_DRAGON_ACTIVE)
        game_render_dragon_air(a); /* 드래곤 공중 처리를 그림 (game_render_dragon_air) */
    livestock_proxies(a);
    corpses(a);
    EndMode2D(); /* 카메라 변환을 해제함 */
    if (gpu && !game_gpu_finish())
        game_app_notice(a, u8"GPU 풍경을 그리지 못했습니다.");
    if (gpu) /* gpu 조건에 따라 분기함 */
        game_gpu_overlay_begin();
    BeginMode2D(gpu ? game_gpu_camera(a) : a->camera);
    if (a->in_game) /* a->in_game 조건에 따라 분기함 */
        overlay(a);
    EndMode2D();
    Vector2 canvas = /* EndMode2D 호출의 후속 인자를 지정함: Vector2 canvas = */
        gpu ? game_gpu_canvas_size() : (Vector2){(float)GetScreenWidth(), (float)GetScreenHeight()};
    if (!a->in_game) {
        float dusk = .10f + .22f * (.5f - .5f * cosf(a->menu.time * .035f)); /* dusk: 초기값으로 .10f + .22f * (.5f - .5f * cosf(a->menu.time * .035f)) 이용 */
        if (a->settings.gfx_enhanced)
            DrawRectangle(0, 0, (int)canvas.x, (int)canvas.y, Fade((Color){24, 33, 67, 255}, dusk));
        if (gpu) /* gpu 조건에 따라 분기함 */
            game_gpu_overlay_end();
        return; /* 현재 함수 처리를 끝냄 */
    }
    /* GPU가 없을 때의 밤 덮개도 해 고도에 따라 서서히 짙어집니다. */
    if (!gpu && game_light_multiplier(a->session.summary.minute_of_day + a->session.tick_minutes) < .999f)
        DrawRectangle(0, 0, (int)canvas.x, (int)canvas.y,
                      (Color){0, 0, 0, (unsigned char)(255 * (1-game_light_multiplier(a->session.summary.minute_of_day+a->session.tick_minutes)))}); /* 빨강·초록·파랑·알파 채널로 색상을 지정함 */
    if (a->settings.gfx_weather &&
        (a->session.summary.weather == CORE_WEATHER_RAIN || a->session.summary.weather == CORE_WEATHER_SNOW ||
         a->session.summary.weather == CORE_WEATHER_STORM)) { /* if의 조건식에 a->session.summary.weather == CORE_WEATHER_STORM)) { 항목을 결합함 */
        int snow = a->session.summary.weather == CORE_WEATHER_SNOW;
        if (!snow)
            game_sound(&a->assets, SND_RAIN, a->settings.sfx_volume * .12f); /* game_sound 함수를 호출함 */
        /* GPU 경로에서는 구름 단계가 깊이가 다른 빗줄기·눈송이를 그리므로 예전 선 그리기는 생략합니다. */
        for (i = 0; !gpu && a->settings.gfx_weather && i < (!a->settings.gfx_enhanced || a->settings.low_effects ? 20 : a->settings.gfx_grass ? 120 : 60); i++) {
            float x = fmodf(i * 131.7f + time * 17, (float)(int)canvas.x);
            float y = fmodf(i * 83.3f + time * (snow ? 30 : 280), (float)(int)canvas.y); /* 세로좌표(y): 초기값으로 fmodf 반환값 이용 */
            if (snow)
                DrawCircleV((Vector2){x, y}, 1.5f, Fade(WHITE, 0.5f));
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                DrawLine((int)x, (int)y, (int)x - 3, (int)y + 9, Fade(SKYBLUE, 0.3f)); /* DrawLine 함수를 호출함 */
        }
    }
    CoreEventLayers layers = {0}; /* layers: 모든 필드를 0으로 초기화함 */
    (void)core_expansion_events(a->session.world, &layers);
    int effect = a->session.summary.nature_event;
    if (a->settings.gfx_enhanced && !a->settings.low_effects && a->settings.gfx_weather && /* a->settings.gfx_enhanced && !a->settings.low_effects && a->settings.gfx_weather && 조건에 따라 분기함 */
        effect == CORE_NATURE_STORM && fmodf(time, 7) < .16f) {
        game_sound(&a->assets, SND_THUNDER, a->settings.sfx_volume * .3f);
        float x = (int)canvas.x * .68f; /* 가로좌표(x): 초기값으로 (int)canvas.x * .68f 이용 */
        Vector2 last = {x, 0};
        for (int k = 1; k < 7; k++) {
            Vector2 next = {x + sinf(k * 2.7f) * 35, k * (int)canvas.y / 9.0f}; /* 2차원 벡터(next): 배열·구조체 초기 항목을 지정함 */
            DrawLineEx(last, next, 2, Fade(WHITE, .8f));
            last = next; /* 2차원 벡터(last): 2차원 벡터(next) 저장 */
        }
    }
    if (a->settings.gfx_enhanced && layers.plague_days) { /* a->settings.gfx_enhanced && layers.plague_days 조건에 따라 분기함 */
        for (int k = 0; k < (a->settings.low_effects ? 4 : 18); k++) {
            float x = fmodf(k * 173.0f + time * 9, (int)canvas.x + 80.0f) - 40,
                  y = fmodf(k * 97.0f + time * 3, (int)canvas.y + 80.0f) - 40; /* 세로좌표(y): fmodf(k * 97.0f + time * 3, (int)canvas.y + 80.0f) - 40 저장 */
            DrawCircleGradient((int)x, (int)y, 25, (Color){100, 155, 80, 22}, BLANK); /* DrawCircleGradient 함수를 호출함 */
        }
    }
    if (a->settings.gfx_enhanced && effect == CORE_NATURE_COLD_SNAP) /* a->settings.gfx_enhanced && effect == CORE_NATURE_COLD_SNAP 조건에 따라 분기함 */
        DrawRectangleLinesEx((Rectangle){1, 1, (int)canvas.x - 2.0f, (int)canvas.y - 2.0f},
                             a->settings.low_effects ? 3.0f : 10.0f, (Color){175, 225, 255, 65});
    if (a->settings.gfx_enhanced && !a->settings.low_effects && /* a->settings.gfx_enhanced && !a->settings.low_effects && 조건에 따라 분기함 */
        (effect == CORE_NATURE_BUMPER || effect == CORE_NATURE_DROUGHT || layers.economic_days))
        for (int k = 0; k < 20; k++) {
            float x = fmodf(k * 97.0f + time * 11, (float)(int)canvas.x), /* 가로좌표(x): 초기값으로 fmodf 반환값 이용 */
                  y = fmodf(k * 61.0f + time * 4, (float)(int)canvas.y);
            DrawCircleV((Vector2){x, y}, 1,
                        Fade(effect == CORE_NATURE_DROUGHT                        ? BROWN /* 기준 색상에 지정 알파 비율을 적용함 */
                             : layers.economic_event == CORE_NATURE_MINE_COLLAPSE ? GRAY
                                                                                  : GOLD,
                             .35f)); /* .35f)) 지정 필드의 초기값을 구성함 */
        }
    /* 안개는 불꽃·연기·날씨를 포함한 세계 층 뒤에 합성합니다. */
    fog(a);
    /* 합류 전·이탈 주민과 행상은 미탐험 공간에서도 표시하되 시야 자료는 바꾸지 않습니다. */
    BeginMode2D(gpu ? game_gpu_camera(a) : a->camera);
    if (a->session.wandering.state != CORE_MERCHANT_DORMANT) {
        CoreWanderingMerchantView *m = &a->session.wandering; /* m: 초기값으로 &a->session.wandering 이용 */
        int cell = m->y_milli / 1000 * a->session.summary.map_width + m->x_milli / 1000;
        if (cell >= 0 && cell < a->session.cells && a->session.visibility && a->session.visibility[cell] < 2)
            merchant_sprite(a); /* 상인 스프라이트 처리에 merchant_sprite 함수를 이용함 */
    }
    for (i = 0; i < a->session.villager_count; i++) {
        CoreVillagerView *v = &a->session.villagers[i]; /* 주민 조회값(v): 초기값으로 &a->session.villagers[i] 이용 */
        GameActor *unit = game_actor(&a->session, v->id);
        if (!unit || (!v->incoming && v->state != CORE_VS_LEAVING))
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int cell = (int)unit->position.y * a->session.summary.map_width + (int)unit->position.x;
        if (cell >= 0 && cell < a->session.cells && a->session.visibility && a->session.visibility[cell] < 2)
            villager(a, i); /* 주민 처리에 villager 함수를 이용함 */
    }
    EndMode2D();
    if (gpu) /* gpu 조건에 따라 분기함 */
        game_gpu_overlay_end();
    status_bubbles(a);
    game_loot_render(a); /* 전리품 처리를 그림 (game_loot_render) */
}
void game_world_input(GameApp *a, float delta) { /* 지도 이동·선택·건설·철거 입력을 처리함 */
    if (a->raid_alert_id) /* a->raid_alert_id 조건에 따라 분기함 */
        return;
    int x, y, inside = world_mouse(a, &x, &y);
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    if (a->panel != PANEL_NONE || !a->in_game)
        return;
    if (IsKeyPressed(KEY_SPACE)) /* IsKeyPressed(KEY_SPACE) 조건에 따라 분기함 */
        a->speed = a->speed ? 0 : 1;
    if (IsKeyPressed(KEY_ONE))
        a->speed = 1; /* a의 속도(speed): 1 저장 */
    if (IsKeyPressed(KEY_TWO))
        a->speed = 2;
    if (IsKeyPressed(KEY_THREE)) /* IsKeyPressed(KEY_THREE) 조건에 따라 분기함 */
        a->speed = 3;
    if (IsKeyPressed(KEY_FOUR))a->speed=4;
    if (IsKeyPressed(KEY_FIVE))a->speed=5; /* IsKeyPressed(KEY_FIVE) 조건에 따라 분기함 */
    if (IsKeyPressed(KEY_V))
        game_app_open(a, PANEL_VILLAGERS);
    if (IsKeyPressed(KEY_R)) { /* IsKeyPressed(KEY_R) 조건에 따라 분기함 */
        if (a->build_type >= 0)
            a->rotation = (a->rotation + 1) % 4;
        else if (a->selected_building) { /* 앞 조건이 아니면 a->selected_building 조건에 따라 분기함 */
            CoreBuildingView *b = game_building(s, a->selected_building);
            int32_t reason = 0;
            if (b) /* b 조건에 따라 분기함 */
                game_app_result(a, core_rotate_building(s->world, b->id, (b->rotation + 1) % 4, &reason),
                                reason, 1); /* game_app_result 호출의 후속 인자를 지정함: reason, 1) */
        }
    }
    if (IsKeyPressed(KEY_F1)) /* IsKeyPressed(KEY_F1) 조건에 따라 분기함 */
        game_app_open(a, PANEL_HELP);
    if (IsKeyPressed(KEY_X)) {
        a->demolish = !a->demolish; /* a의 철거(demolish): !a->demolish 저장 */
        a->build_type = -1;
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) { /* IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) 조건에 따라 분기함 */
        a->build_type = -1;
        a->demolish = 0;
        a->dragging = 0; /* a의 dragging: 0 저장 */
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (a->build_type >= 0 || a->demolish || a->dragging) { /* a->build_type >= 0 || a->demolish || a->dragging 조건에 따라 분기함 */
            a->build_type = -1;
            a->demolish = 0;
            a->dragging = 0; /* a의 dragging: 0 저장 */
        } else if (a->selection_kind || a->selected_building || a->selected_villager)
            game_select(a, 0, 0);
        else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            game_app_open(a, PANEL_PAUSE);
    }
    if (a->panel != PANEL_NONE) /* a->panel != PANEL_NONE 조건에 따라 분기함 */
        return;
    {
        float zoom = game_gpu_screen_camera(a).zoom; /* 확대율(zoom): 초기값으로 game_gpu_screen_camera(a).zoom 이용 */
        float amount = 230 * delta / zoom;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
            a->camera.target.x -= amount; /* a->camera.target.x: 수량(amount) 뺌 */
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
            a->camera.target.x += amount;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) /* IsKeyDown(KEY_W) || IsKeyDown(KEY_UP) 조건에 따라 분기함 */
            a->camera.target.y -= amount;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
            a->camera.target.y += amount; /* a->camera.target.y: 수량(amount) 더함 */
        if (a->settings.edge_scroll && IsWindowFocused() && inside) {
            if (GetMouseX() < 8)
                a->camera.target.x -= amount; /* a->camera.target.x: 수량(amount) 뺌 */
            if (GetMouseX() > GetScreenWidth() - 358)
                a->camera.target.x += amount;
            if (GetMouseY() < 122) /* GetMouseY() < 122 조건에 따라 분기함 */
                a->camera.target.y -= amount;
            if (GetMouseY() > GetScreenHeight() - 248)
                a->camera.target.y += amount; /* a->camera.target.y: 수량(amount) 더함 */
        }
        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
            Vector2 d = GetMouseDelta(); /* 2차원 벡터(d): 초기값으로 GetMouseDelta 반환값 이용 */
            a->camera.target.x -= d.x / zoom;
            a->camera.target.y -= d.y / zoom; /* a->camera.target.y: d.y / zoom 뺌 */
        }
        if (inside) {
            float wheel = GetMouseWheelMove(); /* wheel: 초기값으로 GetMouseWheelMove 반환값 이용 */
            if (wheel != 0) {
                Vector2 before = GetScreenToWorld2D(GetMousePosition(), game_gpu_screen_camera(a)), after;
                a->camera.zoom = fmaxf(1, fminf(6, a->camera.zoom + (wheel > 0 ? 1 : -1))); /* a->camera.zoom: 1·fminf(6, a->camera.zoom + (wheel… 중 큰 값 저장 */
                after = GetScreenToWorld2D(GetMousePosition(), game_gpu_screen_camera(a));
                a->camera.target.x += before.x - after.x;
                a->camera.target.y += before.y - after.y; /* a->camera.target.y: before.y - after.y 더함 */
            }
        }
        a->camera.target.x = fmaxf(0, fminf(s->summary.map_width * 16.0f, a->camera.target.x)); /* a->camera.target.x: 0·fminf(s->summary.map_width * 16.… 중 큰 값 저장 */
        a->camera.target.y = fmaxf(0, fminf(s->summary.map_height * 16.0f, a->camera.target.y));
    }
    if (!inside) { /* inside 중 0 또는 널인 값이 있는지 확인함 */
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
            a->dragging = 0;
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (a->build_type >= 0) {
        CoreBuildingDefView *d = &s->building_defs[a->build_type]; /* 2차원 벡터(d): 초기값으로 &s->building_defs[a->build_type] 이용 */
        int32_t reason = 0, id = 0;
        int rc;
        x -= ((a->rotation & 1 ? d->h : d->w) - 1) / 2; /* 가로좌표(x): ((a->rotation & 1 ? d->h : d->w) - 1) / 2 뺌 */
        y -= ((a->rotation & 1 ? d->w : d->h) - 1) / 2;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && d->line) {
            a->dragging = 1; /* a의 dragging: 1 저장 */
            a->drag_x = x;
            a->drag_y = y; /* a의 drag 세로좌표(drag_y): 세로좌표(y) 저장 */
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            if (d->line && a->dragging) /* d->line && a->dragging 조건에 따라 분기함 */
                rc = core_place_line_rotated(s->world, a->build_type, a->drag_x, a->drag_y, x, y, a->rotation,
                                             &id, &reason);
            else if (!d->line) /* 앞 조건이 아니면 d의 줄(line) 값이 비어 있는지 확인함 */
                rc = core_place_rotated(s->world, a->build_type, x, y, a->rotation, &id, &reason);
            else
                return; /* 현재 함수 처리를 끝냄 */
            a->dragging = 0;
            if (rc == CORE_OK)
                game_app_result(a, rc, reason, 1); /* 코어 명령의 성공·실패를 화면 알림으로 반영함 */
            if (rc == CORE_OK)
                game_sound(&a->assets, SND_PLACE, a->ui.volume);
            (void)game_session_refresh(s); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
            game_session_events(s);
        }
    } else if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) { /* 앞 조건이 아니면 IsMouseButtonReleased(MOUSE_BUTTON_LEFT) 조건에 따라 분기함 */
        int id = game_building_at(s, x, y);
        if (a->demolish) {
            int rc = id ? core_demolish(s->world, id) : core_remove_road(s->world, x, y); /* rc: 초기값으로 id ? core_demolish(s->world, id) : core_remove_road(s->world, x, y) 이용 */
            game_app_result(a, rc, 0, 0);
            (void)game_session_refresh(s);
            game_session_events(s); /* 게임세션 사건목록 처리에 game_session_events 함수를 이용함 */
        } else {
            Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), game_gpu_screen_camera(a));
            float best = 1000000; /* 최선값(best): 초기값으로 1000000 이용 */
            game_select(a, id ? 1 : 0, id);
            CoreWanderingMerchantView *m = &s->wandering;
            if (m->state != CORE_MERCHANT_DORMANT && /* m->state != CORE_MERCHANT_DORMANT && 조건에 따라 분기함 */
                CheckCollisionPointRec(
                    mouse, (Rectangle){m->x_milli * .016f - 12, m->y_milli * .016f - 24, 24, 24})) {
                best = 0; /* 최선값(best): 0 저장 */
                game_select(a, 5, m->visit_id);
            }
            for (int i = 0; i < s->actor_count; i++) { /* int i = 0부터 i < s->actor_count 동안 반복함 */
                GameActor *actor = &s->actors[i];
                CoreVillagerView *v = game_villager(s, actor->id);
                if (!v || v->inside_building) /* !v || v->inside_building 조건에 따라 분기함 */
                    continue;
                GameSpriteBox box =
                    game_actor_sprite(actor->position.x * 16, actor->position.y * 16, GAME_ACTOR_HEIGHT); /* actor 스프라이트 처리에 game_actor_sprite 함수를 이용함 */
                Rectangle hit = {box.x, box.y, box.w, box.h};
                float dx = mouse.x - hit.x - hit.width / 2, dy = mouse.y - hit.y - hit.height / 2,
                      distance = dx * dx + dy * dy; /* 거리(distance): dx * dx + dy * dy 저장 */
                if (CheckCollisionPointRec(mouse, hit) && distance < best) {
                    best = distance;
                    game_select(a, 2, v->id); /* 지도에서 대상 건물·주민을 선택함 */
                }
            }
            for (int i = 0; i < s->animal_count; i++) { /* int i = 0부터 i < s->animal_count 동안 반복함 */
                CoreAnimalView *animal = &s->animals[i];
                if (!animal->alive)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                int cell = animal->y_milli / 1000 * s->summary.map_width + animal->x_milli / 1000;
                if (s->visibility && s->visibility[cell] < 2)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                CoreAnimalInfo info;
                core_expansion_animal_info(animal->kind, &info);
                float width = info.width_milli * 16 / 1000.0f, height = info.height_milli * 16 / 1000.0f; /* 너비(width): 초기값으로 info.width_milli * 16 / 1000.0f, height = info.height_milli * 16 / 1000.0f 이용 */
                Vector2 feet = {s->animal_actors[i].position.x * 16, s->animal_actors[i].position.y * 16};
                Rectangle hit = {feet.x - width / 2, feet.y - height, width, height};
                float dx = mouse.x - hit.x - hit.width / 2, dy = mouse.y - hit.y - hit.height / 2, /* 가로차이(dx): 초기값으로 mouse.x - hit.x - hit.width / 2, dy = mouse.y - hit.y - hit.height / 2 이용 */
                      distance = dx * dx + dy * dy;
                if (CheckCollisionPointRec(mouse, hit) && distance < best) {
                    best = distance; /* 최선값(best): 거리(distance) 저장 */
                    game_select(a, 3, animal->id); /* 지도에서 대상 건물·주민을 선택함 */
                }
            }
            for (int i = 0; i < s->enemy_count; i++) { /* int i = 0부터 i < s->enemy_count 동안 반복함 */
                GameEnemy *enemy = &s->enemies[i];
                if (enemy->hp <= 0)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                int cell = (int)enemy->actor.position.y * s->summary.map_width + (int)enemy->actor.position.x;
                if (s->visibility && s->visibility[cell] < 2)
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                float width = enemy->info.width_milli * 16 / 1000.0f,
                      height = enemy->info.height_milli * 16 / 1000.0f;
                Rectangle hit = {enemy->actor.position.x * 16 - width / 2, /* 사각형(hit): 배열·구조체 초기 항목을 지정함 */
                                 enemy->actor.position.y * 16 - height, width, height};
                float dx = mouse.x - hit.x - hit.width / 2, dy = mouse.y - hit.y - hit.height / 2,
                      distance = dx * dx + dy * dy; /* 거리(distance): dx * dx + dy * dy 저장 */
                if (CheckCollisionPointRec(mouse, hit) && distance < best) {
                    best = distance;
                    game_select(a, 4, enemy->actor.id); /* 지도에서 대상 건물·주민을 선택함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
}

void game_render_uniform_preview(GameApp *a) { /* 직종 복장의 방향별 시트를 검토 화면에 그림 */
    const char *const directions[] = {u8"정면 · 화면 아래로", u8"오른쪽", u8"후면 · 화면 위로"};
    ClearBackground((Color){25, 33, 33, 255});
    ui_text(&a->ui, 24, 20, UI_GOLD, u8"금발 사냥꾼 · 방향별 활 동작4프레임"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    ui_small(&a->ui, 24, 56, UI_TEXT, u8"기존1번 금발의 얼굴·밝은 노란 머리 · 준비 / 당기기 / 발사 / 복귀");
    float cell = (GetScreenWidth() - 48.0f) / 12, row = (GetScreenHeight() - 170.0f) / 4;
    for (int d = 0; d < 3; d++) /* int d = 0부터 d < 3 동안 반복함 */
        ui_small(&a->ui, 24 + d * cell * 4, 94, UI_MUTED, "%s", directions[d]);
    for (int person = 0; person < 4; person++) {
        int outfit = person / 2, appearance = 2 + person % 2; /* 복장(outfit): 초기값으로 person / 2, appearance = 2 + person % 2 이용 */
        float y = 130 + person * row, height = fminf(cell - 8, row - 35);
        ui_small(&a->ui, 24, y, UI_GOLD, u8"%s · %s", outfit ? u8"수렵기지" : u8"야영지",
                 person % 2 ? u8"여성" : u8"남성"); /* ui_small 호출의 후속 인자를 지정함: person % 2 ? u8"여성" : u8"남성") */
        for (int d = 0; d < 3; d++)
            for (int f = 0; f < 4; f++) {
                float x = 24 + (d * 4 + f + .5f) * cell; /* 가로좌표(x): 초기값으로 24 + (d * 4 + f + .5f) * cell 이용 */
                sprite(a->assets.uniforms[outfit],
                       (Rectangle){(d * 8 + 4 + f) * 96.0f, appearance * 96.0f, 96, 96},
                       (Rectangle){x - height / 2, y + 28, height, height}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
            }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void game_render_farm_preview(GameApp *a) { /* 농업 시설의 계절·방향·성숙도 그림을 비교함 */
    const char *const names[] = {u8"경작지",           u8"농장", u8"관개농장", u8"과수원 · 조성 전",
                                 u8"과수원 · 조성 후", u8"텃밭"}; /* 이름목록(names)의 순서에 맞춰 u8"과수원 · 조성 후", u8"텃밭"} 초기 데이터를 배치함 */
    const char *const directions[] = {u8"정면", u8"오른쪽", u8"후면", u8"왼쪽"};
    ClearBackground((Color){25, 33, 33, 255});
    ui_text(&a->ui, 24, 20, UI_GOLD, u8"농장류 · 울타리와4방향 · 여름 원화"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    float cell = (GetScreenWidth() - 180.0f) / 4, row = (GetScreenHeight() - 110.0f) / 6;
    for (int d = 0; d < 4; d++)
        ui_small(&a->ui, 180 + d * cell + cell / 2 - 25, 66, UI_TEXT, "%s", directions[d]); /* 작은 글씨로 안내 문구를 표시함 */
    for (int item = 0; item < 6; item++) {
        int atlas_row = item == 3 ? 20 : item == 4 ? 13 : item == 5 ? 17 : item * 4 + 1;
        float y = 110 + item * row, height = fminf(row - 8, cell - 16); /* 세로좌표(y): 초기값으로 110 + item * row, height = fminf(row - 8, cell - 16) 이용 */
        ui_small(&a->ui, 24, y + row / 2, UI_GOLD, "%s", names[item]);
        for (int d = 0; d < 4; d++) {
            Rectangle target = {180 + d * cell + (cell - height) / 2, y, height, height}; /* 사각형(target): 배열·구조체 초기 항목을 지정함 */
            for (int ty = 0; ty < 3; ty++)
                for (int tx = 0; tx < 3; tx++)
                    DrawRectangleLinesEx((Rectangle){target.x + tx * height / 3, target.y + ty * height / 3, /* 지정 두께로 사각형 테두리를 그림 */
                                                     height / 3, height / 3},
                                         1, UI_EDGE);
            sprite(a->assets.farms, a->assets.farm_sources[atlas_row * 4 + d], target, WHITE); /* 스프라이트 처리에 sprite 함수를 이용함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
void game_render_effect_preview(GameApp *a) { /* 방향별 공격·근무 효과를 검토 화면에 그림 */
    ClearBackground((Color){25, 35, 35, 255});
    ui_text(&a->ui, 20, 16, UI_GOLD, u8"공격 이미지 · 위 / 오른쪽 / 아래 / 왼쪽 · 위쪽 공격은 인물 뒤"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    const char *const names[] = {u8"참격", u8"화살", u8"타격", u8"발톱",
                                 u8"불꽃", u8"냉기", u8"마법", u8"폭발"};
    float cell = (GetScreenWidth() - 180.0f) / 4, row = (GetScreenHeight() - 60.0f) / 8; /* 칸(cell): 초기값으로 (GetScreenWidth() - 180.0f) / 4, row = (GetScreenHeight() - 60.0f) / 8 이용 */
    for (int style = 0; style < 8; style++) {
        float y = 56 + style * row;
        ui_small(&a->ui, 18, y + row * .4f, UI_MUTED, "%s", names[style]); /* 작은 글씨로 안내 문구를 표시함 */
        for (int d = 0; d < 4; d++) {
            float x = 180 + (d + .5f) * cell, feet = y + row - 3;
            float angle = (float[]){-90, 0, 90, 180}[d], dx = (float[]){0, 1, 0, -1}[d], /* 각도(angle): 초기값으로 (float[]){-90, 0, 90, 180}[d], dx = (float[]){0, 1, 0, -1}[d] 이용 */
                  dy = (float[]){-1, 0, 1, 0}[d];
            Rectangle target = {x + dx * 30, feet - 35 + dy * 18, 64, 64};
            if (d == 0) /* d == 0 조건에 따라 분기함 */
                DrawTexturePro(a->assets.combat_fx, (Rectangle){256, style * 128.0f, 128, 128}, target,
                               (Vector2){32, 32}, angle, WHITE);
            GameSpriteFrame frame = /* DrawTexturePro 호출의 후속 인자를 지정함: GameSpriteFrame frame = */
                game_villager_frame(3, (int[]){FACE_UP, FACE_RIGHT, FACE_DOWN, FACE_LEFT}[d], 0, 0);
            sprite(a->assets.villagers,
                   (Rectangle){frame.column * 96.0f, frame.row * 96.0f, frame.flip ? -96.0f : 96.0f, 96}, /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                   (Rectangle){x - 32, feet - 64, 64, 64}, WHITE);
            if (d != 0)
                DrawTexturePro(a->assets.combat_fx, (Rectangle){256, style * 128.0f, 128, 128}, target, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                               (Vector2){32, 32}, angle, WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
        }
    }
} /* 현재 조건·반복 블록의 처리를 마침 */
