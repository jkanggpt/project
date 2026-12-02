/* assets.c — 메모리 로더를 써서 한글 경로에서도 리소스를 읽습니다. */
#include "assets.h"
#include "assets_index.h"
#include "rlgl.h" /* rlgl.h의 선언을 이용함 */
#include <castle_expansion.h>
#include <math.h>
#include <stdio.h> /* stdio.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

/* 외부 녹음 없이 정해진 잡음으로 비와 낮은 천둥을 합성합니다. */
static Sound weather_sound(int thunder) { /* 날씨 sound 관련 처리를 수행함 */
    unsigned count = thunder ? 88200 : 44100;
    float *samples = malloc(count * sizeof(float)); /* 표본수(samples): 초기값으로 할당한 메모리 포인터 이용 */
    Sound result = {0};
    if (!samples)
        return result; /* 결과(result) 반환 */
    unsigned random = 1234567;
    float low = 0;
    for (unsigned i = 0; i < count; i++) { /* unsigned i = 0부터 i < count 동안 반복함 */
        random = random * 1664525u + 1013904223u;
        float noise = (float)(random >> 8) / 8388608.0f - 1, t = i / 44100.0f;
        low = low * .985f + noise * .015f; /* 하한(low): low * .985f + noise * .015f 저장 */
        float envelope = thunder ? fminf(1, t * 35) * expf(-t * 2) : .2f;
        samples[i] = thunder ? (low * 6 + sinf(t * 83) * .06f) * envelope : noise * envelope; /* samples[i]: thunder ? (low * 6 + sinf(t * 83) * .06f) * envelope : noise * envelope 저장 */
    }
    result = LoadSoundFromWave((Wave){count, 44100, 32, 1, samples});
    free(samples); /* 표본수(samples)의 동적 메모리를 해제함 */
    return result;
}

static void keep_alpha(GameAssets *a, Image image, Texture2D texture) { /* 영주관 투명도 관련 처리를 수행함 */
    if (!texture.id)
        return;
    if (a->alpha_count >= 512) { /* a->alpha_count >= 512 조건에 따라 분기함 */
        a->missing++;
        return; /* 현재 함수 처리를 끝냄 */
    }
    size_t count = (size_t)image.width * image.height;
    unsigned char *bits = calloc((count + 7) / 8, 1); /* 비트목록(bits): 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    Color *colors = LoadImageColors(image);
    if (!bits || !colors) {
        free(bits); /* 비트목록(bits)의 동적 메모리를 해제함 */
        if (colors)
            UnloadImageColors(colors);
        a->missing++; /* a의 missing를 1 증가시킴 */
        return;
    }
    for (size_t i = 0; i < count; i++) /* size_t i = 0부터 i < count 동안 반복함 */
        if (colors[i].a >= 32)
            bits[i / 8] |= (unsigned char)(1u << (i % 8));
    UnloadImageColors(colors); /* UnloadImageColors 함수를 호출함 */
    a->alpha[a->alpha_count++] = (GameAlphaMask){texture.id, image.width, image.height, bits};
}
int game_texture_hit(const GameAssets *a, Texture2D texture, Rectangle source, float u, float v) { /* 텍스처 처리를 타격함 */
    if (!texture.id || u < 0 || u >= 1 || v < 0 || v >= 1)
        return 0;
    int x = (int)(source.x + (source.width < 0 ? 1 - u : u) * fabsf(source.width)), /* 가로좌표(x): 초기값으로 (int)(source.x + (source.width < 0 ? 1 - u : u) * fabsf(source.width)) 이용 */
        y = (int)(source.y + v * fabsf(source.height));
    for (int i = 0; i < a->alpha_count; i++)
        if (a->alpha[i].texture_id == texture.id) { /* a->alpha[i].texture_id == texture.id 조건에 따라 분기함 */
            const GameAlphaMask *m = &a->alpha[i];
            if (x < 0 || y < 0 || x >= m->width || y >= m->height)
                return 0; /* 0 반환 */
            size_t p = (size_t)y * m->width + x;
            return (m->bits[p / 8] >> (p % 8)) & 1; /* (m->bits[p / 8] >> (p % 8)) & 1 반환 */
        }
    return 0; /* 0 반환 */
}
static const CastleAssetRecord *asset_record(const char *name) { /* asset 기록 관련 처리를 수행함 */
    for (int i = 0; i < CASTLE_ASSET_COUNT; i++) /* int i = 0부터 i < CASTLE_ASSET_COUNT 동안 반복함 */
        if (!strcmp(CASTLE_ASSETS[i].id, name))
            return &CASTLE_ASSETS[i];
    return NULL; /* 널 포인터 반환 */
}
const GameMaterialBinding *game_assets_material(const GameAssets *a, Texture2D texture) { /* 에셋목록 재질 관련 처리를 수행함 */
    if (texture.id < 4096) /* texture.id < 4096 조건에 따라 분기함 */
        return a->material_by_texture[texture.id] ? &a->materials[a->material_by_texture[texture.id] - 1]
                                                  : NULL;
    for (int i = 0; i < a->material_count; i++) /* int i = 0부터 i < a->material_count 동안 반복함 */
        if (a->materials[i].texture_id == texture.id)
            return &a->materials[i];
    return NULL; /* 널 포인터 반환 */
}
static void keep_material(GameAssets *a, const char *id, Texture2D texture) { /* 영주관 재질 관련 처리를 수행함 */
    if (!texture.id) /* texture의 식별자(id) 값이 비어 있는지 확인함 */
        return;
    for (int i = 0; i < CASTLE_MATERIAL_COUNT; i++) {
        const CastleMaterialRecord *m = &CASTLE_MATERIALS[i]; /* m: 초기값으로 &CASTLE_MATERIALS[i] 이용 */
        if (strcmp(m->id, id))
            continue;
        if (a->material_count >= 512) { /* a->material_count >= 512 조건에 따라 분기함 */
            a->missing++;
            return; /* 현재 함수 처리를 끝냄 */
        }
        a->materials[a->material_count++] =
            (GameMaterialBinding){texture.id, m->albedo, m->normal, m->surface, m->mode, m->divisor}; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        if (texture.id < 4096)
            a->material_by_texture[texture.id] = (unsigned short)a->material_count;
        return; /* 현재 함수 처리를 끝냄 */
    }
}
static Texture2D atlas_texture(GameAssets *a, const char *dir, const char *id, Rectangle *regions, /* 아틀라스 텍스처 관련 처리를 수행함 */
                               int columns, int rows) {
    const CastleAssetRecord *record = asset_record(id);
    const char *name = record ? record->path : id; /* 이름(name): 초기값으로 record ? record->path : id 이용 */
    char path[GAME_PATH_BYTES];
    int n = 0;
    unsigned char *bytes; /* 바이트수(bytes) 저장 공간을 선언함 */
    Image image = {0};
    Texture2D result = {0};
    if (!game_join_path(path, sizeof(path), dir, name)) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        a->missing++;
        return result; /* 텍스처(result) 반환 */
    }
    bytes = game_read_bytes(path, &n);
    if (bytes) { /* bytes 조건에 따라 분기함 */
        image = LoadImageFromMemory(".png", bytes, n);
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    }
    if (!record || !image.data || image.width != record->width || image.height != record->height) {
        fprintf(stderr, "Invalid/missing texture: %s\n", name); /* 지정 스트림에 서식 문자열을 기록함 */
        a->missing++;
        if (image.data)
            UnloadImage(image); /* CPU 이미지 메모리를 해제함 */
        return result;
    }
    if (image.data) { /* image.data 조건에 따라 분기함 */
        if (regions)
            for (int r = 0; r < rows; r++)
                for (int c = 0; c < columns; c++) { /* int c = 0부터 c < columns 동안 반복함 */
                    Rectangle cell = {c * (image.width / (float)columns), r * (image.height / (float)rows),
                                      image.width / (float)columns, image.height / (float)rows};
                    Image frame = ImageFromImage(image, cell); /* 이미지(frame): 초기값으로 ImageFromImage 반환값 이용 */
                    Rectangle border = GetImageAlphaBorder(frame, .1f);
                    if (border.width < 1 || border.height < 1) {
                        a->missing++; /* a의 missing를 1 증가시킴 */
                        border = (Rectangle){0, 0, cell.width, cell.height}; /* 사각형(border): (Rectangle){0, 0, cell.width, cell.height} 저장 */
                    }
                    regions[r * columns + c] =
                        (Rectangle){cell.x + border.x, cell.y + border.y, border.width, border.height}; /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
                    UnloadImage(frame);
                }
        if (getenv("CASTLE_TRACE_ASSETS")) /* getenv("CASTLE_TRACE_ASSETS") 조건에 따라 분기함 */
            fprintf(stderr, "ASSET\t%s\t%d\t%d\t%d\t%d\n", name, image.width, image.height, columns, rows);
        result = LoadTextureFromImage(image);
        keep_alpha(a, image, result); /* 영주관 투명도 처리에 keep_alpha 함수를 이용함 */
        keep_material(a, id, result);
        UnloadImage(image);
        SetTextureFilter(result, TEXTURE_FILTER_POINT); /* 텍스처의 확대·축소 표본 방식을 설정함 */
    } else
        a->missing++;
    return result; /* 텍스처(result) 반환 */
}
static Texture2D texture(GameAssets *a, const char *dir, const char *name) { /* texture: 정규화 좌표로 텍스처를 표본 추출함 */
    return atlas_texture(a, dir, name, NULL, 0, 0); /* atlas_texture 반환값 반환 */
}
/* 선택한 외형만 보유합니다. 원화 24장(60MiB)을 다른 난이도와 중복 로드하지 않습니다. */
static void release_texture(GameAssets *a, Texture2D t) { /* 해제 텍스처 관련 처리를 수행함 */
    if(!t.id)return;
    for(int i=0;i<a->alpha_count;i++)if(a->alpha[i].texture_id==t.id){ /* int i=0부터 i<a->alpha_count 동안 반복함 */
        free(a->alpha[i].bits);
        memmove(a->alpha+i,a->alpha+i+1,(size_t)(a->alpha_count-i-1)*sizeof(a->alpha[0]));
        a->alpha_count--;break; /* a->alpha_count--를 1 감소시킴 */
    }
    for(int i=0;i<a->material_count;i++)if(a->materials[i].texture_id==t.id){
        memmove(a->materials+i,a->materials+i+1,(size_t)(a->material_count-i-1)*sizeof(a->materials[0])); /* a->materials+i+1 내용을 a->materials+i로 복사함 */
        a->material_count--;break;
    }
    UnloadTexture(t); /* GPU 텍스처를 해제함 */
}
int game_assets_dragon(GameAssets *a,int skin) { /* 에셋목록 드래곤 관련 처리를 수행함 */
    if(skin<0 || skin>2)return 0; /* skin<0 || skin>2 조건에 따라 분기함 */
    if(a->dragon_skin==skin)return a->dragon[0][0].id!=0;
    for(int d=0;d<3;d++)for(int m=0;m<8;m++){
        release_texture(a,a->dragon[d][m]);a->dragon[d][m]=(Texture2D){0}; /* 해제 텍스처 처리에 release_texture 함수를 이용함 */
    }
    memset(a->material_by_texture,0,sizeof(a->material_by_texture));
    for(int i=0;i<a->material_count;i++)if(a->materials[i].texture_id<4096) /* int i=0부터 i<a->material_count 동안 반복함 */
        a->material_by_texture[a->materials[i].texture_id]=(unsigned short)(i+1);
    const char *skins[3]={"red","ancient","black"},*dirs[3]={"front","side","back"};
    const char *motions[8]={"flight","landing","ground_idle","ground_attack","takeoff","breath","roar","death"}; /* *motions[8]: 배열·구조체 초기 항목을 지정함 */
    int okay=1;
    for(int d=0;d<3;d++)for(int m=0;m<8;m++){
        char id[128];snprintf(id,sizeof(id),"boss.dragon_full.%s.%s.%s",skins[skin],dirs[d],motions[m]); /* id[128] 저장 공간을 선언함 */
        a->dragon[d][m]=texture(a,a->directory,id);
        okay &= a->dragon[d][m].id!=0; /* okay: a->dragon[d][m].id!=0 공통 비트를 남김 */
    }
    a->dragon_skin=skin;
    return okay; /* okay 반환 */
}
int game_assets_load(GameAssets *a, const char *dir, int audio) { /* game_assets_load: 실행 에셋과 텍스처를 불러옴 */
    static const char *const sounds[SND_COUNT] = {"audio.click_002",        "audio.drop_002", /* static const char *const sounds[SND_COUNT]: 배열·구조체 초기 항목을 지정함 */
                                                  "audio.error_004",        "audio.impactBell_heavy_000",
                                                  "audio.drawKnife1",       "audio.impactSoft_medium_000",
                                                  "audio.confirmation_002", "audio.maximize_006"}; /* sounds의 순서에 맞춰 "audio.confirmation_002", "audio.maximize_006"} 초기 데이터를 배치함 */
    char path[GAME_PATH_BYTES], name[160];
    int i, n = 0, count = 0, *codepoints;
    unsigned char *bytes; /* 바이트수(bytes) 저장 공간을 선언함 */
    memset(a, 0, sizeof(*a));
    a->dragon_skin = -1;
    snprintf(a->directory, sizeof(a->directory), "%s", dir); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    const CastleAssetRecord *font_record = asset_record("font.korean");
    if (!font_record || !game_join_path(path, sizeof(path), dir, font_record->path))
        return 0; /* 0 반환 */
    bytes = game_read_bytes(path, &n);
    if (!bytes)
        return 0; /* 0 반환 */
    codepoints = (int *)malloc(12000 * sizeof(int));
    if (!codepoints) {
        free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
        return 0;
    }
    for (i = 32; i < 127; i++) /* i = 32부터 i < 127 동안 반복함 */
        codepoints[count++] = i;
    codepoints[count++] = 0xB7;
    codepoints[count++] = 0xD7; /* codepoints[count++]: 0xD7 저장 */
    codepoints[count++] = 0xB0;
    codepoints[count++] = 0x2190;
    codepoints[count++] = 0x2192; /* codepoints[count++]: 0x2192 저장 */
    for (i = 0x3131; i <= 0x3163; i++)
        codepoints[count++] = i;
    for (i = 0xAC00; i <= 0xD7A3; i++) /* i = 0xAC00부터 i <= 0xD7A3 동안 반복함 */
        codepoints[count++] = i;
    /* 한글 완성형 전체를 넣어 주민 이름과 사용자가 붙인 이름도 표시합니다. */
    a->font = LoadFontFromMemory(".ttf", bytes, n, 24, codepoints, count);
    free(codepoints);
    free(bytes); /* 바이트수(bytes)의 동적 메모리를 해제함 */
    if (!a->font.texture.id)
        return 0;
    SetTextureFilter(a->font.texture, TEXTURE_FILTER_POINT); /* 텍스처의 확대·축소 표본 방식을 설정함 */
    a->carried_lights = texture(a, dir, "lighting.carried");
    a->stationary_fires = texture(a, dir, "lighting.stationary");
    a->rat_idle=texture(a,dir,"animals.rat_idle");a->rat_walk=texture(a,dir,"animals.rat_walk"); /* a의 rat_idle: 텍스처 표본값 저장 */
    a->rat_variant_idle=texture(a,dir,"animals.rat_variant_idle");a->rat_variant_walk=texture(a,dir,"animals.rat_variant_walk");
    a->rat_remove=texture(a,dir,"effects.rat_remove");a->dragon_shadow=texture(a,dir,"boss.dragon_shadow");
    const char *ground_names[3]={"landing_dust","takeoff_dust","ground_impact"}; /* *ground_names[3]: 배열·구조체 초기 항목을 지정함 */
    for(int k=0;k<3;k++){snprintf(name,sizeof(name),"boss.dragon_%s",ground_names[k]);a->dragon_ground_fx[k]=texture(a,dir,name);}
    const char *pest_names[5]={"icon_rat","icon_pest_control","icon_pest_patrol","status_logging_base","status_pest_control"};
    for(int k=0;k<5;k++){snprintf(name,sizeof(name),"ui.%s",pest_names[k]);a->pest_icons[k]=texture(a,dir,name);} /* int k=0부터 k<5 동안 반복함 */
    a->livestock_portraits=texture(a,dir,"ui.livestock_portraits");
    a->dragon_medals=texture(a,dir,"ui.dragon_medals");
    a->dragon_raid_icon=texture(a,dir,"ui.icon_dragon_raid"); /* a의 드래곤 습격 icon(dragon_raid_icon): 텍스처 표본값 저장 */
    a->event_forecast=texture(a,dir,"ui.event_forecast"); /* 예보 목록의 새 아이콘을 불러옴 */ /* a의 드래곤 습격 icon(dragon_raid_icon): 텍스처 표본값 저장 */
    a->wyvern = texture(a, dir, "boss.wyvern");
    a->boss_fx = texture(a, dir, "boss.effects");
    a->boss_tokens = texture(a, dir, "boss.tokens"); /* a의 boss_tokens: 텍스처 표본값 저장 */
    a->terrain = texture(a, dir, "terrain.terrain");
    a->roads = texture(a, dir, "roads.base");
    a->snow = texture(a, dir, "terrain.snow"); /* a의 눈(snow): 텍스처 표본값 저장 */
    a->props = texture(a, dir, "terrain.props");
    a->construction = texture(a, dir, "buildings.construction");
    a->villagers = texture(a, dir, "units.villagers"); /* a의 주민목록(villagers): 텍스처 표본값 저장 */
    a->enemies = texture(a, dir, "units.enemies_walk");
    a->arrow = texture(a, dir, "effects.arrow");
    if (a->villagers.id && (a->villagers.width != 1152 || a->villagers.height != 4608)) { /* a->villagers.id && (a->villagers.width != 1152 || a->villagers.height != 4608) 조건에 따라 분기함 */
        fprintf(stderr, "Incompatible villager atlas: expected 1152x4608\n");
        a->missing++; /* a의 missing를 1 증가시킴 */
    }
    a->status_icons = texture(a, dir, "ui.status_icons");
    a->life_icons = texture(a, dir, "ui.life_icons"); /* a의 life_icons: 텍스처 표본값 저장 */
    a->rocks = texture(a, dir, "terrain.rocks");
    a->merchant = texture(a, dir, "units.merchant");
    a->observatory_motion = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        atlas_texture(a, dir, "buildings.observatory_motion", a->observatory_sources, 4, 16);
    a->soil_markers = texture(a, dir, "terrain.soil_markers");
    a->merchant_portrait = texture(a, dir, "ui.merchant_portrait"); /* a의 상인 portrait(merchant_portrait): 텍스처 표본값 저장 */
    a->fishing_boats = texture(a, dir, "boats.fishing_idle");
    a->bridge_parts = texture(a, dir, "roads.bridges");
    a->ore_soil = texture(a, dir, "terrain.ore_soil"); /* a의 광석 soil(ore_soil): 텍스처 표본값 저장 */
    static const char *const uniform_names[5] = {"camp", "lodge", "barracks", "garrison", "pest_control"};
    for (i = 0; i < 5; i++) {
        snprintf(name, sizeof(name), "units.uniform_%s", uniform_names[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        a->uniforms[i] = texture(a, dir, name);
    }
    a->animals = texture(a, dir, "animals.idle"); /* a의 동물목록(animals): 텍스처 표본값 저장 */
    a->animal_walk = texture(a, dir, "animals.walk");
    a->wall_links = texture(a, dir, "buildings.wall_links");
    a->land_shore=texture(a,dir,"terrain.land_shore_blend"); /* a의 땅 물가(land_shore): 텍스처 표본값 저장 */
    a->biome_detail=texture(a,dir,"terrain.biome_gpu_detail");
    a->biomes = texture(a, dir, "terrain.biomes");
    a->gates = texture(a, dir, "buildings.gates"); /* a의 성문(gates): 텍스처 표본값 저장 */
    a->farms = atlas_texture(a, dir, "buildings.farms", a->farm_sources, 4, 21);
    a->portraits = texture(a, dir, "ui.portraits");
    a->combat_fx = texture(a, dir, "effects.combat"); /* a의 교전 fx(combat_fx): 텍스처 표본값 저장 */
    a->factions = texture(a, dir, "ui.factions");
    a->work_effects = texture(a, dir, "effects.work");
    a->greenhouse_turns = atlas_texture(a, dir, "buildings.greenhouse_turns", a->greenhouse_sources, 4, 4); /* a의 greenhouse_turns: atlas_texture 반환값 저장 */
    a->raider_attack = texture(a, dir, "units.enemies_attack");
    a->animal_babies = texture(a, dir, "animals.young");
    a->irrigated_previews = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        atlas_texture(a, dir, "buildings.irrigated_previews", a->irrigated_preview_sources, 4, 4);
    a->harvest_phases = texture(a, dir, "buildings.field_harvest_phases");
    a->territory_icon = texture(a, dir, "ui.icon_territory"); /* a의 territory_icon: 텍스처 표본값 저장 */
    a->clinic_icon = texture(a, dir, "ui.icon_clinic");
    a->fishing_icons = texture(a, dir, "ui.icon_fishing_states");
    for (int r = 0; r < 4; r++) { /* int r = 0부터 r < 4 동안 반복함 */
        Texture2D *targets[6] = {&a->windmill_blades[r], &a->windmill_previews[r], &a->irrigated_wheel[r],
                                 &a->lighthouse_lamp[r], &a->lighthouse_glow[r],   &a->boat_wake[r]};
        const char *keys[6] = {"windmill_blades", "windmill_preview", "irrigated_wheel", /* *keys[6]: 배열·구조체 초기 항목을 지정함 */
                               "lighthouse_lamp", "lighthouse_glow",  "boat_wake"};
        for (int k = 0; k < 6; k++) {
            snprintf(name, sizeof(name), "%s.%s.%d", k == 5 ? "boats" : "buildings", keys[k], r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            *targets[k] = k == 1 ? atlas_texture(a, dir, name, &a->windmill_preview_sources[r], 1, 1)
                                 : texture(a, dir, name); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
        }
        for (int kind = 0; kind < 2; kind++) {
            snprintf(name, sizeof(name), "boats.fishing_%s_boat.%d", kind ? "large" : "small", r); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
            a->boats[kind][r] = atlas_texture(a, dir, name, a->boat_sources[kind][r], 4, 1);
            snprintf(name, sizeof(name), "boats.%s_net.%d", kind ? "large" : "small", r);
            a->nets[kind][r] = atlas_texture(a, dir, name, a->net_sources[kind][r], 8, 1); /* a->nets[kind][r]: atlas_texture 반환값 저장 */
        }
    }
    a->trees = texture(a, dir, "terrain.trees"); /* a의 나무목록(trees): 텍스처 표본값 저장 */
    a->biome_edges = texture(a, dir, "terrain.biome_edges");
    for(int page=0;page<2;page++){snprintf(name,sizeof(name),"terrain.curved_shores.%d",page);a->curved_shores[page]=texture(a,dir,name);}
    a->road_tiles = texture(a, dir, "roads.connections"); /* a의 도로 타일목록(road_tiles): 텍스처 표본값 저장 */
    a->animal_swim = texture(a, dir, "animals.swim");
    a->animal_attack = texture(a, dir, "animals.attack");
    a->animal_variant_walk = texture(a, dir, "animals.variants.walk"); /* a의 동물 variant 걷기(animal_variant_walk): 텍스처 표본값 저장 */
    a->animal_variant_attack = texture(a, dir, "animals.variants.attack");
    a->animal_variant_swim = texture(a, dir, "animals.variants.swim");
    for (i = 0; i < 6; i++) { /* i = 0부터 i < 6 동안 반복함 */
        snprintf(name, sizeof(name), "buildings.manor.%d", i);
        a->manors[i] = texture(a, dir, name); /* a->manors[i]: 텍스처 표본값 저장 */
    }
    for (i = 0; i < CORE_BLD_COUNT; i++) {
        CoreExpansionBuildingInfo info; /* 정보(info) 저장 공간을 선언함 */
        int rot;
        (void)core_expansion_building_info(i, &info);
        for (rot = 0; rot < 4; rot++) { /* rot = 0부터 rot < 4 동안 반복함 */
            (void)snprintf(name, sizeof(name), "buildings.%s.%d", info.key, rot);
            /* 네 방향 모두 실제 알파 영역을 저장해 그림과 피팅의 기준을 맞춤 */
            int trim=i!=CORE_BLD_KEEP && !(info.flags&(CORE_EXP_ROAD|CORE_EXP_WALL|CORE_EXP_GATE|CORE_EXP_PLOT));
            a->turns[i][rot]=atlas_texture(a,dir,name,trim?&a->building_sources[i][rot]:NULL,1,1);
            if(!trim)a->building_sources[i][rot]=(Rectangle){0,0,(float)a->turns[i][rot].width,(float)a->turns[i][rot].height}; /* 별도 시트 건물은 원래 셀 좌표를 유지함 */
        }
        a->buildings[i] = a->turns[i][0]; /* a->buildings[i]: a->turns[i][0] 저장 */
    }
    for (i = 0; i < CORE_RES_COUNT; i++) {
        (void)snprintf(name, sizeof(name), "ui.resources.%s", core_expansion_resource_key(i)); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        a->resources[i] = texture(a, dir, name);
    }
    if (audio) { /* audio 조건에 따라 분기함 */
        InitAudioDevice();
        a->audio_ready = IsAudioDeviceReady();
        if (a->audio_ready) /* a->audio_ready 조건에 따라 분기함 */
            for (i = 0; i < SND_COUNT; i++) {
                if (i == SND_RAIN || i == SND_THUNDER) {
                    a->sounds[i] = weather_sound(i == SND_THUNDER); /* a->sounds[i]: weather_sound 반환값 저장 */
                    continue;
                }
                Wave wave = {0}; /* wave: 모든 필드를 0으로 초기화함 */
                const CastleAssetRecord *sound_record = asset_record(sounds[i]);
                if (!sound_record || !game_join_path(path, sizeof(path), dir, sound_record->path))
                    continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                bytes = game_read_bytes(path, &n);
                if (bytes) {
                    wave = LoadWaveFromMemory(".ogg", bytes, n); /* wave: LoadWaveFromMemory 반환값 저장 */
                    free(bytes);
                }
                if (wave.data) { /* wave.data 조건에 따라 분기함 */
                    a->sounds[i] = LoadSoundFromWave(wave);
                    UnloadWave(wave); /* UnloadWave 함수를 호출함 */
                }
            }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (a->missing)
        fprintf(stderr, "Missing art assets: %d\n", a->missing);
    return a->missing == 0; /* a->missing == 0 반환 */
}
void game_assets_free(GameAssets *a) { /* game_assets_free: 불러온 텍스처와 음원을 해제함 */
    UnloadTexture(a->land_shore);UnloadTexture(a->biome_detail); /* GPU 텍스처를 해제함 */
    for(int page=0;page<2;page++) if(a->curved_shores[page].id) UnloadTexture(a->curved_shores[page]);
    for (int direction=0;direction<3;direction++) for(int motion=0;motion<8;motion++)
        if(a->dragon[direction][motion].id) UnloadTexture(a->dragon[direction][motion]); /* a->dragon[direction][motion].id 조건에 따라 분기함 */
    UnloadTexture(a->rat_idle);UnloadTexture(a->rat_walk);UnloadTexture(a->rat_variant_idle);UnloadTexture(a->rat_variant_walk);UnloadTexture(a->rat_remove);UnloadTexture(a->dragon_shadow);
    for(int k=0;k<3;k++)UnloadTexture(a->dragon_ground_fx[k]);
    for(int k=0;k<5;k++)UnloadTexture(a->pest_icons[k]); /* int k=0부터 k<5 동안 반복함 */
    UnloadTexture(a->livestock_portraits);UnloadTexture(a->dragon_medals);UnloadTexture(a->dragon_raid_icon);
    UnloadTexture(a->event_forecast); /* 예보 시트의 GPU 메모리를 해제함 */
    if(a->wyvern.id) UnloadTexture(a->wyvern);
    if(a->boss_fx.id) UnloadTexture(a->boss_fx); /* a->boss_fx.id 조건에 따라 분기함 */
    if(a->boss_tokens.id) UnloadTexture(a->boss_tokens);
    if (a->work_effects.id)
        UnloadTexture(a->work_effects); /* GPU 텍스처를 해제함 */
    if (a->carried_lights.id)
        UnloadTexture(a->carried_lights);
    if (a->stationary_fires.id) /* a->stationary_fires.id 조건에 따라 분기함 */
        UnloadTexture(a->stationary_fires);
    UnloadTexture(a->irrigated_previews);
    for (int m = 0; m < a->alpha_count; m++) /* int m = 0부터 m < a->alpha_count 동안 반복함 */
        free(a->alpha[m].bits);
    a->alpha_count = 0;
    UnloadTexture(a->harvest_phases); /* GPU 텍스처를 해제함 */
    UnloadTexture(a->territory_icon);
    UnloadTexture(a->clinic_icon);
    UnloadTexture(a->fishing_icons); /* GPU 텍스처를 해제함 */
    for (int r = 0; r < 4; r++) {
        UnloadTexture(a->windmill_blades[r]);
        UnloadTexture(a->windmill_previews[r]); /* GPU 텍스처를 해제함 */
        UnloadTexture(a->irrigated_wheel[r]);
        UnloadTexture(a->lighthouse_lamp[r]);
        UnloadTexture(a->lighthouse_glow[r]); /* GPU 텍스처를 해제함 */
        UnloadTexture(a->boat_wake[r]);
        for (int k = 0; k < 2; k++) {
            UnloadTexture(a->boats[k][r]); /* GPU 텍스처를 해제함 */
            UnloadTexture(a->nets[k][r]); /* GPU 텍스처를 해제함 */
        }
    }
    UnloadTexture(a->merchant); /* GPU 텍스처를 해제함 */
    UnloadTexture(a->observatory_motion);
    UnloadTexture(a->soil_markers);
    UnloadTexture(a->merchant_portrait); /* GPU 텍스처를 해제함 */
    UnloadTexture(a->fishing_boats);
    UnloadTexture(a->bridge_parts);
    UnloadTexture(a->ore_soil); /* GPU 텍스처를 해제함 */
    if (a->portraits.id)
        UnloadTexture(a->portraits);
    if (a->combat_fx.id) /* a->combat_fx.id 조건에 따라 분기함 */
        UnloadTexture(a->combat_fx);
    if (a->factions.id)
        UnloadTexture(a->factions); /* GPU 텍스처를 해제함 */
    if (a->life_icons.id)
        UnloadTexture(a->life_icons);
    if (a->rocks.id) /* a->rocks.id 조건에 따라 분기함 */
        UnloadTexture(a->rocks);
    for (int k = 0; k < 5; k++)
        if (a->uniforms[k].id) /* a->uniforms[k].id 조건에 따라 분기함 */
            UnloadTexture(a->uniforms[k]);
    if (a->gates.id)
        UnloadTexture(a->gates); /* GPU 텍스처를 해제함 */
    if (a->farms.id)
        UnloadTexture(a->farms);
    if (a->greenhouse_turns.id) /* a->greenhouse_turns.id 조건에 따라 분기함 */
        UnloadTexture(a->greenhouse_turns);
    if (a->raider_attack.id)
        UnloadTexture(a->raider_attack); /* GPU 텍스처를 해제함 */
    if (a->animal_babies.id)
        UnloadTexture(a->animal_babies);
    int i; /* i 저장 공간을 선언함 */
    if (a->trees.id)
        UnloadTexture(a->trees);
    if (a->biome_edges.id) /* a->biome_edges.id 조건에 따라 분기함 */
        UnloadTexture(a->biome_edges);
    if (a->road_tiles.id)
        UnloadTexture(a->road_tiles); /* GPU 텍스처를 해제함 */
    if (a->animal_swim.id)
        UnloadTexture(a->animal_swim);
    if (a->animal_attack.id) /* a->animal_attack.id 조건에 따라 분기함 */
        UnloadTexture(a->animal_attack);
    UnloadTexture(a->animal_variant_walk);
    UnloadTexture(a->animal_variant_attack); /* GPU 텍스처를 해제함 */
    UnloadTexture(a->animal_variant_swim);
    for (i = 0; i < 6; i++)
        if (a->manors[i].id) /* a->manors[i].id 조건에 따라 분기함 */
            UnloadTexture(a->manors[i]);
    if (a->terrain.id)
        UnloadTexture(a->terrain); /* GPU 텍스처를 해제함 */
    if (a->roads.id)
        UnloadTexture(a->roads);
    if (a->snow.id) /* a->snow.id 조건에 따라 분기함 */
        UnloadTexture(a->snow);
    if (a->props.id)
        UnloadTexture(a->props); /* GPU 텍스처를 해제함 */
    if (a->construction.id)
        UnloadTexture(a->construction);
    if (a->villagers.id) /* a->villagers.id 조건에 따라 분기함 */
        UnloadTexture(a->villagers);
    if (a->enemies.id)
        UnloadTexture(a->enemies); /* GPU 텍스처를 해제함 */
    if (a->arrow.id)
        UnloadTexture(a->arrow);
    for (i = 0; i < CORE_BLD_COUNT; i++) { /* i = 0부터 i < CORE_BLD_COUNT 동안 반복함 */
        int rot;
        for (rot = 0; rot < 4; rot++)
            if (a->turns[i][rot].id) /* a->turns[i][rot].id 조건에 따라 분기함 */
                UnloadTexture(a->turns[i][rot]);
    }
    if (a->status_icons.id) /* a->status_icons.id 조건에 따라 분기함 */
        UnloadTexture(a->status_icons);
    if (a->animals.id)
        UnloadTexture(a->animals); /* GPU 텍스처를 해제함 */
    if (a->animal_walk.id)
        UnloadTexture(a->animal_walk);
    if (a->wall_links.id) /* a->wall_links.id 조건에 따라 분기함 */
        UnloadTexture(a->wall_links);
    if (a->biomes.id)
        UnloadTexture(a->biomes); /* GPU 텍스처를 해제함 */
    for (i = 0; i < CORE_RES_COUNT; i++)
        if (a->resources[i].id)
            UnloadTexture(a->resources[i]); /* GPU 텍스처를 해제함 */
    if (a->font.texture.id)
        UnloadFont(a->font);
    if (a->audio_ready) { /* a->audio_ready 조건에 따라 분기함 */
        for (i = 0; i < SND_COUNT; i++)
            if (a->sounds[i].frameCount) {
                StopSound(a->sounds[i]); /* StopSound 함수를 호출함 */
                UnloadSound(a->sounds[i]);
            }
        CloseAudioDevice(); /* CloseAudioDevice 함수를 호출함 */
    }
    memset(a, 0, sizeof(*a)); /* a 메모리를 0으로 채움 */
}
void game_sound(GameAssets *a, int sound, float volume) { /* game_sound 함수의 처리 범위를 정의함 */
    double now, gap = sound == SND_RAIN ? .95 : sound == SND_THUNDER ? 6.5 : sound == SND_ALARM ? 1.5 : 0.08; /* 종료 조건을 뒤에서 검사하는 반복을 시작함 */
    if (!a->audio_ready || sound < 0 || sound >= SND_COUNT || !a->sounds[sound].frameCount)
        return;
    now = GetTime(); /* now: 시작 이후 실시간 초 저장 */
    if (now - a->last_sound[sound] < gap)
        return;
    a->last_sound[sound] = now; /* a->last_sound[sound]: now 저장 */
    SetSoundVolume(a->sounds[sound], volume);
    PlaySound(a->sounds[sound]); /* PlaySound 함수를 호출함 */
}
int game_screenshot(const char *path) { /* game_screenshot 함수의 처리 범위를 정의함 */
    /* raylib 5.5의 화면 로더는 Windows에서 DPI를 중복 곱합니다.
     * 논리 창 크기 대신 실제 프레임버퍼 크기로 읽어 검은 여백을 피합니다. */
    Image image = {0};
    int n = 0, ok = 0;
    unsigned char *bytes; /* 바이트수(bytes) 저장 공간을 선언함 */
    image.width = GetRenderWidth();
    image.height = GetRenderHeight();
    image.mipmaps = 1; /* image의 mipmaps: 1 저장 */
    image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    image.data = rlReadScreenPixels(image.width, image.height);
    if (!image.data) /* image의 데이터(data) 값이 비어 있는지 확인함 */
        return 0;
    bytes = ExportImageToMemory(image, ".png", &n);
    if (bytes) { /* bytes 조건에 따라 분기함 */
        ok = game_write_bytes(path, bytes, (size_t)n);
        MemFree(bytes); /* raylib에서 할당한 메모리를 해제함 */
    }
    if (!ok)
        fprintf(stderr, u8"스크린숏 저장 실패: %s\n", path); /* 지정 스트림에 서식 문자열을 기록함 */
    UnloadImage(image);
    return ok; /* 성공여부(ok) 반환 */
}
