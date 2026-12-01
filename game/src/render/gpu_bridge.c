/* 화면 입력·게임 규칙을 바꾸지 않고 원화와 효과 자료를 모읍니다. */
#include "gpu_bridge.h"
#include "app.h"
#include "gpu.h"
#include "carried_lights.h"
#include "scene_profiles.h"
#include "sky.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct MaterialPair {
    Texture2D albedo, normal, surface;
    int borrowed_albedo;
} MaterialPair;
typedef struct Bridge {
    GameApp *app;
    CastleGpu *gpu;
    Texture2D albedo, normal, surface, scenery, contact_policy;
    RenderTexture2D overlay;
    unsigned char *terrain, *terrain_extra;
    size_t terrain_capacity;
    const void *terrain_world;
    int terrain_tick, terrain_revision;
    unsigned char water_temperature[65536];
    int active, material, error, reset_pending, boss_aux_enabled;
    uint32_t owner;
    float foot, time, emission_gate;
    const void *world;
    int world_tick;
    unsigned int frame;
    CastleGpuFrame config;
    CastleGpuStats checkpoint;
    size_t checkpoint_terrain;
    MaterialPair materials[512];
    char assets_directory[GAME_PATH_BYTES];
    size_t material_bytes;
    int material_count;
    unsigned int checkpoint_material_ids[512][3];
    uint64_t baked_sprites, calibrated_sprites, estimated_sprites;
    double begin_time, submit_ms, render_ms, clouds_ms;
    Rectangle cull;
    int lights_enabled, cursor_enabled;
} Bridge;
static Bridge bridge;
static void terrain_art(GameApp *app);
/* 밤 주변광과 게임 지역광 배율입니다. 어두운 밤에서 불빛이 분명히 보이도록 함께 조정합니다. */
#define GAME_NIGHT_AMBIENT .065f
#define GAME_LIGHT_GAIN 2.0f
/* 검수 장면 전용 상태입니다. 일반 게임은 실제 게임 시각만 사용합니다. */
static int review_enabled, review_phase, review_view, review_carried;
static float review_azimuth = 200, review_elevation = 42;
static const int review_minutes[4] = {1320, 400, 720, 1110};
static const char *const review_phase_names[5] = {u8"밤", u8"새벽", u8"낮", u8"해질녘", u8"날짜 시각"};
/* 검수 단계 4(날짜 시각)는 게임 규칙과 무관한 화면용 시계로 해·달의 계절 변화를 넘겨 봅니다. */
static int review_day = 6;
static float review_clock = 1080;
#define REVIEW_YEAR_DAYS 48
void game_gpu_review_enable(int enabled) {
    review_enabled = enabled;
    review_phase = 0;
    review_view = 0;
}
void game_gpu_review_set(int phase, int view, float azimuth, float elevation) {
    review_phase = phase >= 0 && phase <= 4 ? phase : 0;
    review_view = view & 7;
    review_azimuth = azimuth;
    review_elevation = fminf(85, fmaxf(8, elevation));
}
int game_gpu_review_view(void) { return review_view; }
void game_gpu_review_clock(int day_of_year, float minute) {
    review_day = ((day_of_year % REVIEW_YEAR_DAYS) + REVIEW_YEAR_DAYS) % REVIEW_YEAR_DAYS;
    review_clock = fminf(1439, fmaxf(0, minute));
}
static int review_fixed(void) { return review_enabled && review_phase < 4; }
static GameSky review_sky(void) { return game_sky(review_day, REVIEW_YEAR_DAYS, review_day, review_clock); }
int game_gpu_visual_minute(GameApp *app) {
    if (review_enabled)
        return review_phase < 4 ? review_minutes[review_phase] : (int)review_clock;
    return app->session.summary.minute_of_day;
}
/* 현재 날짜·시각(틱 사이 분까지)의 하늘입니다. 계절마다 해의 높이와 낮 길이가 달라집니다. */
static GameSky session_sky(GameApp *app) {
    GameSession *s = &app->session;
    int per_season = s->config.days_per_season > 0 ? s->config.days_per_season : 12;
    int seasons = s->config.seasons_per_year > 0 ? s->config.seasons_per_year : 4;
    int day_of_year = s->summary.season * per_season + s->summary.day_of_season - 1;
    float minute = (float)s->summary.minute_of_day + fminf(fmaxf(s->tick_minutes, 0), 10);
    return game_sky(day_of_year, per_season * seasons, s->summary.day - 1, minute);
}
/* 주민 수백 명이 매 프레임 묻기 때문에 같은 시각이면 계산을 다시 하지 않습니다. */
float game_gpu_darkness(GameApp *app) {
    static int last_tick = -1, last_review = -1;
    static float last_minutes = -1, last_value;
    int review = review_enabled ? review_phase : -1;
    int tick = review == 4 ? review_day : app->session.summary.tick;
    float minutes = review == 4 ? review_clock : app->session.tick_minutes;
    if (tick != last_tick || minutes != last_minutes || review != last_review) {
        last_tick = tick;
        last_minutes = minutes;
        last_review = review;
        last_value = review_fixed() ? game_carried_strength(review_minutes[review_phase])
                     : review == 4  ? review_sky().darkness
                                    : session_sky(app).darkness;
    }
    return last_value;
}
GameReviewStatus game_gpu_review_status(void) {
    CastleGpuStats s = castle_gpu_stats(bridge.gpu);
    GameReviewStatus out = {.phase_name = review_phase_names[review_phase],
                            .view = review_view,
                            .lights = s.lights,
                            .carried = review_carried,
                            .casters = s.casters,
                            .azimuth = review_azimuth,
                            .elevation = review_elevation};
    if (review_phase == 4) {
        GameSky sky = review_sky();
        out.clock = 1;
        out.day_of_year = review_day;
        out.minute = review_clock;
        /* 화면에는 북쪽 0°·동쪽 90° 나침반 방위로 보여 줍니다. */
        out.azimuth = fmodf((sky.moon_primary ? sky.moon_azimuth : sky.sun_azimuth) + 540.0f, 360.0f);
        out.elevation = sky.moon_primary ? sky.moon_elevation : sky.sun_elevation;
        out.moon = sky.moon_primary;
        out.moon_illumination = sky.moon_illumination;
    }
    return out;
}
GameGpuSample game_gpu_sample(void) {
    GameGpuSample out = {0};
    if (!bridge.gpu)
        return out;
    CastleGpuStats s = castle_gpu_stats(bridge.gpu);
    CastleGpuDevice d = castle_gpu_device();
    out.gpu_ms = s.fields_ms + s.geometry_ms + s.shadows_ms + s.lighting_ms + s.smoke_ms;
    out.timed_frame = (unsigned long long)s.timed_frame_id;
    out.texture_bytes = s.texture_bytes;
    out.buffer_bytes = s.buffer_bytes;
    out.lights = s.lights;
    out.casters = s.casters;
    out.sprites = s.sprites;
    out.submit_ms = bridge.submit_ms;
    out.render_ms = bridge.render_ms;
    out.clouds_ms = bridge.clouds_ms;
    out.software = d.software;
    snprintf(out.renderer, sizeof(out.renderer), "%s", d.renderer);
    return out;
}
void game_gpu_review_input(void) {
    if (!review_enabled)
        return;
    if (IsKeyPressed(KEY_F7))
        review_phase = (review_phase + 1) % 5;
    if (review_phase == 4) {
        /* [ ] 시각을 앞뒤로(누르는 동안 1초에 2시간, Shift는 8시간), - = 날짜를 하루씩 바꿉니다. */
        float step = fminf(.05f, GetFrameTime()) * (IsKeyDown(KEY_LEFT_SHIFT) ? 480.0f : 120.0f);
        if (IsKeyDown(KEY_RIGHT_BRACKET))
            review_clock += step;
        if (IsKeyDown(KEY_LEFT_BRACKET))
            review_clock -= step;
        if (review_clock >= 1440) {
            review_clock -= 1440;
            review_day = (review_day + 1) % REVIEW_YEAR_DAYS;
        }
        if (review_clock < 0) {
            review_clock += 1440;
            review_day = (review_day + REVIEW_YEAR_DAYS - 1) % REVIEW_YEAR_DAYS;
        }
        if (IsKeyPressed(KEY_EQUAL) || IsKeyPressedRepeat(KEY_EQUAL))
            review_day = (review_day + 1) % REVIEW_YEAR_DAYS;
        if (IsKeyPressed(KEY_MINUS) || IsKeyPressedRepeat(KEY_MINUS))
            review_day = (review_day + REVIEW_YEAR_DAYS - 1) % REVIEW_YEAR_DAYS;
    }
    if (IsKeyPressed(KEY_F8))
        review_view = (review_view + 1) % 8;
    float speed = fminf(.05f, GetFrameTime()) * 45;
    if (IsKeyDown(KEY_LEFT))
        review_azimuth -= speed;
    if (IsKeyDown(KEY_RIGHT))
        review_azimuth += speed;
    if (IsKeyDown(KEY_UP))
        review_elevation = fminf(85, review_elevation + speed);
    if (IsKeyDown(KEY_DOWN))
        review_elevation = fmaxf(8, review_elevation - speed);
}

static Texture2D load_texture(const char *root, const char *relative) {
    char path[GAME_PATH_BYTES];
    int size = 0;
    if (!game_join_path(path, sizeof(path), root, relative))
        return (Texture2D){0};
    unsigned char *data = game_read_bytes(path, &size);
    Image image = data ? LoadImageFromMemory(".png", data, size) : (Image){0};
    free(data);
    Texture2D result = image.data ? LoadTextureFromImage(image) : (Texture2D){0};
    if (image.data)
        UnloadImage(image);
    if (result.id)
        SetTextureFilter(result, TEXTURE_FILTER_POINT);
    return result;
}
int game_gpu_initialize(GameApp *app, const char *assets_directory) {
    memset(&bridge, 0, sizeof(bridge));
    bridge.app = app;
    snprintf(bridge.assets_directory, sizeof(bridge.assets_directory), "%s", assets_directory);
    bridge.gpu = castle_gpu_create();
    bridge.albedo = load_texture(assets_directory, "lighting_lab/pixel_albedo.png");
    bridge.normal = load_texture(assets_directory, "lighting_lab/pixel_normals.png");
    bridge.surface = load_texture(assets_directory, "lighting_lab/pixel_surface.png");
    bridge.scenery = load_texture(assets_directory, "lighting_lab/scenery_masks.png");
    bridge.contact_policy = load_texture(assets_directory, "lighting_lab/contact_policy.png");
    if (!bridge.gpu || !bridge.albedo.id || !bridge.normal.id || !bridge.surface.id || !bridge.scenery.id ||
        !bridge.contact_policy.id) {
        game_gpu_shutdown();
        return 0;
    }
    castle_gpu_scenery(bridge.gpu, bridge.scenery);
    castle_gpu_contact_policy(bridge.gpu, bridge.contact_policy);
    bridge.reset_pending = 1;
    return 1;
}
void game_gpu_new_world(void) {
    /* 같은 시드·주소·틱으로 다시 시작해도 이전 굴뚝의 입자를 넘기지 않습니다. */
    bridge.reset_pending = 1;
    bridge.time = 0;
}
int game_gpu_failed(void) { return bridge.error; }
void game_render_frame_begin(void) {
    /* 텍스처 대상/잘림 상태가 남으면 입력은 되지만 창에는 이전 그림만 남을 수 있습니다. */
    EndTextureMode();
    EndShaderMode();
    EndBlendMode();
    rlDisableDepthTest();
    rlEnableColorBlend();
    rlColorMask(true, true, true, true);
    rlDisableScissorTest();
    castle_gpu_screen_reset();
    BeginDrawing();
}
Rectangle game_gpu_cull_rect(void) { return bridge.cull; }
static int culled(Rectangle r) {
    return r.x + r.width < bridge.cull.x || r.y + r.height < bridge.cull.y ||
           r.x > bridge.cull.x + bridge.cull.width || r.y > bridge.cull.y + bridge.cull.height;
}
void game_gpu_shutdown(void) {
    if (bridge.active) {
        EndBlendMode();
        EndTextureMode();
        bridge.active = 0;
    }
    if (bridge.overlay.id)
        UnloadRenderTexture(bridge.overlay);
    if (bridge.albedo.id)
        UnloadTexture(bridge.albedo);
    if (bridge.normal.id)
        UnloadTexture(bridge.normal);
    if (bridge.surface.id)
        UnloadTexture(bridge.surface);
    if (bridge.scenery.id)
        UnloadTexture(bridge.scenery);
    if (bridge.contact_policy.id)
        UnloadTexture(bridge.contact_policy);
    for (int i = 0; i < 512; i++) {
        if (bridge.materials[i].albedo.id && !bridge.materials[i].borrowed_albedo)
            UnloadTexture(bridge.materials[i].albedo);
        if (bridge.materials[i].normal.id)
            UnloadTexture(bridge.materials[i].normal);
        if (bridge.materials[i].surface.id)
            UnloadTexture(bridge.materials[i].surface);
    }
    castle_gpu_destroy(bridge.gpu);
    free(bridge.terrain);
    free(bridge.terrain_extra);
    memset(&bridge, 0, sizeof(bridge));
}
/* 자산 목록을 압축하기 전에 해당 외형의 보조 텍스처부터 해제합니다. */
void game_gpu_forget_dragon(void) {
    if(!bridge.app)return;
    for(int i=0;i<bridge.app->assets.material_count;i++) {
        const GameMaterialBinding *m=&bridge.app->assets.materials[i];
        if(!strstr(m->albedo,"/boss/dragon_full/"))continue;
        MaterialPair *p=&bridge.materials[i];
        if(p->albedo.id){
            size_t bytes=(p->borrowed_albedo?0:(size_t)GetPixelDataSize(p->albedo.width,p->albedo.height,p->albedo.format))+
                GetPixelDataSize(p->normal.width,p->normal.height,p->normal.format)+GetPixelDataSize(p->surface.width,p->surface.height,p->surface.format);
            if(bridge.material_bytes>=bytes)bridge.material_bytes-=bytes;
            if(bridge.material_count>0)bridge.material_count--;
        }
        if(p->albedo.id && !p->borrowed_albedo)UnloadTexture(p->albedo);
        if(p->normal.id)UnloadTexture(p->normal);
        if(p->surface.id)UnloadTexture(p->surface);
        *p=(MaterialPair){0};
    }
    bridge.reset_pending=1;
}
int game_gpu_active(void) { return bridge.active; }
static int gpu_enabled(const GameApp *app) { return app->settings.gfx_enhanced; }
static CastleGpuFrame camera_frame(GameApp *app) {
    Vector2 origin = GetScreenToWorld2D((Vector2){0, 0}, app->camera);
    return (CastleGpuFrame){.width = GetScreenWidth(),
                            .height = GetScreenHeight(),
                            .pixel_scale = (int)fmaxf(1, fminf(6, floorf(app->camera.zoom + .5f))),
                            .origin = {origin.x, origin.y},
                            .scale = 1};
}
Camera2D game_gpu_screen_camera(GameApp *app) {
    if (!bridge.gpu || bridge.error || !gpu_enabled(app))
        return app->camera;
    CastleGpuFrame f = camera_frame(app);
    CastleGpuViewport v = castle_gpu_viewport(&f);
    if (!v.scale)
        return app->camera;
    return (Camera2D){
        .target = v.origin, .offset = {v.destination.x, v.destination.y}, .zoom = (float)v.scale};
}
Camera2D game_gpu_camera(GameApp *app) {
    Camera2D camera = game_gpu_screen_camera(app);
    if (bridge.gpu && !bridge.error && gpu_enabled(app)) {
        camera.offset = (Vector2){0, 0};
        camera.zoom = 1;
    }
    return camera;
}
Vector2 game_gpu_canvas_size(void) {
    return (Vector2){(float)bridge.overlay.texture.width, (float)bridge.overlay.texture.height};
}
void game_gpu_overlay_begin(void) {
    BeginTextureMode(bridge.overlay);
    ClearBackground(BLANK);
    rlSetBlendFactorsSeparate(0x0302, 0x0303, 1, 0x0303, 0x8006, 0x8006);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);
}
static void overlay_present(void) {
    CastleGpuViewport v = castle_gpu_viewport(&bridge.config);
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawTexturePro(bridge.overlay.texture, (Rectangle){0, 0, (float)v.width, -(float)v.height}, v.destination,
                   (Vector2){0, 0}, 0, WHITE);
    EndBlendMode();
}
void game_gpu_overlay_end(void) {
    EndBlendMode();
    EndTextureMode();
    overlay_present();
}
int game_gpu_begin(GameApp *app) {
    int boss_aux=app->settings.gfx_enhanced && !app->settings.low_effects;
    if(!boss_aux && bridge.boss_aux_enabled)game_gpu_forget_dragon();
    bridge.boss_aux_enabled=boss_aux;
    bridge.active = 0;
    if (!gpu_enabled(app)) {
        bridge.reset_pending = 1;
        return 0;
    }
    if (!bridge.gpu || bridge.error)
        return 0;
    int width = GetScreenWidth(), height = GetScreenHeight();
    if (width < 1 || height < 1)
        return 0;
    CastleGpuFrame camera = camera_frame(app);
    CastleGpuViewport viewport = castle_gpu_viewport(&camera);
    if (bridge.overlay.texture.width != viewport.width || bridge.overlay.texture.height != viewport.height) {
        if (bridge.overlay.id)
            UnloadRenderTexture(bridge.overlay);
        bridge.overlay = LoadRenderTexture(viewport.width, viewport.height);
        if (!bridge.overlay.id) {
            bridge.error = 1;
            return 0;
        }
        SetTextureFilter(bridge.overlay.texture, TEXTURE_FILTER_POINT);
    }
    GameSession *s = &app->session;
    size_t cells = (size_t)s->cells;
    if (cells > bridge.terrain_capacity) {
        unsigned char *replacement = realloc(bridge.terrain, cells);
        if (replacement)
            bridge.terrain = replacement;
        unsigned char *extra = realloc(bridge.terrain_extra, cells);
        if (extra)
            bridge.terrain_extra = extra;
        if (!replacement || !extra) {
            bridge.error = 1;
            return 0;
        }
        bridge.terrain_capacity = cells;
    }
    int terrain_changed = bridge.terrain_world != s->world || bridge.terrain_tick != s->summary.tick ||
                          bridge.terrain_revision != s->grid_revision;
    if (bridge.terrain_world != s->world) memset(bridge.water_temperature, 0, sizeof(bridge.water_temperature));
    if (terrain_changed) {
    memset(bridge.terrain_extra, 0, cells);
    for (size_t i = 0; i < cells; i++) {
        int water = s->terrain[i] == CORE_TERRAIN_WATER;
        int biome = s->exp_tiles ? s->exp_tiles[i].biome : 0;
        int id = s->exp_tiles ? s->exp_tiles[i].water_id : 0, cold = 0;
        if (water && id > 0 && id < 65536) {
            if (!bridge.water_temperature[id]) {
                CoreWaterView body;
                bridge.water_temperature[id] = core_expansion_water(s->world, id, &body) == CORE_OK && body.cold ? 3 : 2;
            }
            cold = bridge.water_temperature[id] == 3;
        }
        bridge.terrain_extra[i] = (unsigned char)(((biome & 15) << 1) | (cold << 5));
        bridge.terrain[i] = (unsigned char)(water                                ? 2
                                            : s->roads[i] == 1                   ? 5
                                            : s->roads[i] == 4                   ? 20
                                            : s->roads[i]                        ? 4
                                            : s->terrain[i] == CORE_TERRAIN_ROCK ? 8
                                                                                 : 1);
        if (s->roads[i] == 3)
            bridge.terrain[i] |= 64u;
        if (s->summary.season == CORE_SEASON_WINTER && !water)
            bridge.terrain[i] = (unsigned char)((bridge.terrain[i] & ~1u) | 32u);
        /* 미탐험 칸만 숨기고, 탐험한 땅과 맞닿은 한 칸은 구름 밑 여유 지면으로 남깁니다. */
        if (s->visibility && !s->visibility[i]) {
            int cx = (int)i % s->summary.map_width, cy = (int)i / s->summary.map_width, fringe = 0;
            for (int dy = -1; dy <= 1; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int x = cx + dx, y = cy + dy;
                    if (x >= 0 && y >= 0 && x < s->summary.map_width && y < s->summary.map_height &&
                        s->visibility[y * s->summary.map_width + x] >= 1)
                        fringe = 1;
                }
            if (!fringe)
                bridge.terrain[i] = 128;
        }
    }
    bridge.terrain_world = s->world; bridge.terrain_tick = s->summary.tick;
    bridge.terrain_revision = s->grid_revision;
    }
    float delta = app->automated ? 1.0f / 60 : fminf(.05f, GetFrameTime());
    if (app->automated || IsWindowFocused())
        bridge.time += delta;
    else
        delta = 0;
    /* 해·달은 날짜와 틱 사이 분까지 이어서 계산하므로 해질녘·새벽 밝기가 한 번에 바뀌지 않습니다.
       검수 장면은 고정 시각과 방향키로 정한 해 방향을 씁니다. */
    GameSky sky = review_enabled && review_phase == 4 ? review_sky() : session_sky(app);
    if (review_fixed()) {
        float dusk = game_carried_strength(review_minutes[review_phase]);
        float azimuth = review_azimuth * DEG2RAD;
        float elevation = (review_phase == 2 ? review_elevation : fminf(review_elevation, 14)) * DEG2RAD;
        int night = dusk >= .5f;
        sky.direction[0] = cosf(azimuth) * cosf(elevation);
        sky.direction[1] = sinf(azimuth) * cosf(elevation);
        sky.direction[2] = sinf(elevation);
        sky.elevation = elevation / DEG2RAD;
        sky.intensity = night ? 0.0f : 1.0f;
        int low = sky.elevation < 25;
        sky.color[0] = low ? .72f : .70f;
        sky.color[1] = low ? .49f : .67f;
        sky.color[2] = low ? .30f : .59f;
        sky.ambient = night ? GAME_NIGHT_AMBIENT : .50f - (.50f - GAME_NIGHT_AMBIENT) * .85f * dusk;
        sky.darkness = dusk;
    }
    /* 흐린 날·비·폭풍에는 햇빛(그림자)을 줄이고 하늘빛을 조금 낮춥니다. */
    float overcast = s->summary.weather == CORE_WEATHER_STORM  ? .85f
                     : s->summary.weather == CORE_WEATHER_RAIN ? .60f
                     : s->summary.weather == CORE_WEATHER_SNOW ? .45f
                                                               : 0;
    sky.intensity *= 1 - .72f * overcast;
    sky.ambient *= 1 - .18f * overcast;
    if (!review_enabled) {
        float base=game_light_multiplier(s->summary.minute_of_day+s->tick_minutes);
        /* 재질 조명은 제곱근 응답과 접촉 차폐를 거칩니다. 비광원 지면의 밤/낮 비0.42에 맞춥니다. */
        float dusk=(1-base)/.58f;
        sky.ambient=base*base*(.50f+.60f*dusk);
        sky.intensity*=base;
    }
    int sun_enabled = sky.intensity > .002f;
    /* 그래픽 설정. 검수 장면은 사용자 설정과 관계없이 모든 효과를 켭니다. */
    terrain_art(app);
    const GameSettings *g = &app->settings;
    int all = review_enabled;
    bridge.lights_enabled = all || g->gfx_lights;
    bridge.cursor_enabled = all || g->gfx_cursor_light;
    /* 지역 불빛을 끄면 밤에 아무것도 보이지 않으므로 밤 주변광을 조금 올립니다. */
    if (!bridge.lights_enabled)
        sky.ambient = fmaxf(sky.ambient, .15f);
    int weather = all || g->gfx_weather, grass = all || g->gfx_grass;
    review_carried = 0;
    bridge.config =
        (CastleGpuFrame){.width = width,
                         .height = height,
                         .world_seed = (uint32_t)s->summary.seed,
                         .reset_motion = bridge.reset_pending || bridge.world != s->world ||
                                         bridge.world_tick > s->summary.tick,
                         .pixel_scale = camera.pixel_scale,
                         .natural = 1,
                         .map_width = s->summary.map_width,
                         .map_height = s->summary.map_height,
                         .origin = {viewport.origin.x, viewport.origin.y},
                         .scale = 1,
                         .time = bridge.time,
                         .delta = delta,
                         .sun = {sky.direction[0], sky.direction[1], sky.direction[2], sky.elevation},
                         .sun_color = {sky.color[0], sky.color[1], sky.color[2]},
                         .sun_intensity = sun_enabled ? sky.intensity : 0,
                         /* 밤 주변광은 달빛 정도(0.065)이고 해 고도에 따라 연속으로 이어집니다. */
                         .ambient = sky.ambient,
                         /* 해가 움직여 고정 그림자를 새로 구울 때 한 프레임에 6조각씩만 갱신합니다. */
                         .cache_budget = 6,
                         .view = review_view,
                         .detail = 1.25f,
                         .sun_enabled = sun_enabled,
                         .shadows = all || g->gfx_shadows > 0,
                         .simple_shadows = !all && g->gfx_shadows == 1,
                         .foliage = all || g->gfx_foliage,
                         /* 상세 단계: 가장 멀리 본 1배율에서는 움직이는 풀 대신 정지한 풀을
                            지면에 그려 풀 생성·인스턴스 비용을 없앱니다. */
                         .grass = grass && camera.pixel_scale >= 2,
                         .static_grass = !grass || camera.pixel_scale < 2,
                         .grass_limit = camera.pixel_scale == 2 ? 6000 : 0,
                         .low_detail = camera.pixel_scale <= 1,
                         .water = all || g->gfx_water,
                         .rain = !weather                                   ? 0
                                 : s->summary.weather == CORE_WEATHER_STORM ? 1.0f
                                 : s->summary.weather == CORE_WEATHER_RAIN  ? .75f
                                                                            : 0,
                         .snow = weather && s->summary.weather == CORE_WEATHER_SNOW ? .85f : 0,
                         .simple_clouds = !(all || g->gfx_clouds),
                         .overcast = overcast,
                         .smoke = all || g->gfx_smoke};
    if (!castle_gpu_begin(bridge.gpu, &bridge.config)) {
        bridge.error = 1;
        return 0;
    }
    bridge.world = s->world;
    bridge.world_tick = s->summary.tick;
    bridge.reset_pending = 0;
    bridge.material = 0;
    bridge.owner = 0;
    bridge.foot = 0;
    bridge.emission_gate = 1;
    bridge.active = 1;
    bridge.begin_time = GetTime();
    {
        /* 화면이 조금 움직여도 차폐체 집합(정적 그림자 캐시 키)이 바뀌지 않도록 격자에 맞춥니다. */
        float x0 = floorf((viewport.origin.x - 256) / 512) * 512,
              y0 = floorf((viewport.origin.y - 256) / 512) * 512;
        float x1 = ceilf((viewport.origin.x + viewport.width + 256) / 512) * 512,
              y1 = ceilf((viewport.origin.y + viewport.height + 256) / 512) * 512;
        bridge.cull = (Rectangle){x0, y0, x1 - x0, y1 - y0};
    }
    bridge.frame++;
    game_gpu_overlay_begin();
    return 1;
}
void game_gpu_object(int material, uint32_t owner, float foot) {
    bridge.material = material;
    bridge.owner = owner;
    bridge.foot = foot;
    bridge.emission_gate = 1;
}
void game_gpu_emission(float gate) { bridge.emission_gate = fminf(1, fmaxf(0, gate)); }
static int same_rect(Rectangle a, Rectangle b) {
    return fabsf(a.x - b.x) < .1f && fabsf(a.y - b.y) < .1f && fabsf(fabsf(a.width) - b.width) < .1f &&
           fabsf(a.height - b.height) < .1f;
}
static const MaterialPair *material_pair(const GameMaterialBinding *m, Texture2D original) {
    size_t index = (size_t)(m - bridge.app->assets.materials);
    if (index >= 512 || m->divisor < 1)
        return NULL;
    MaterialPair *pair = &bridge.materials[index];
    if (pair->albedo.id && pair->normal.id && pair->surface.id)
        return pair;
    /* 읽기는 처음 사용할 때만 수행하며 메뉴 왕복 뒤에도 같은 자원을 재사용합니다. */
    pair->borrowed_albedo = strstr(m->albedo, "/boss/dragon_full/") != NULL;
    pair->albedo = pair->borrowed_albedo ? original : load_texture(bridge.assets_directory, m->albedo);
    pair->normal = load_texture(bridge.assets_directory, m->normal);
    pair->surface = load_texture(bridge.assets_directory, m->surface);
    if (!pair->albedo.id || !pair->normal.id || !pair->surface.id || pair->albedo.width != original.width ||
        pair->albedo.height != original.height || pair->normal.width != original.width / m->divisor ||
        pair->normal.height != original.height / m->divisor || pair->surface.width != pair->normal.width ||
        pair->surface.height != pair->normal.height) {
        fprintf(stderr, u8"스프라이트 재료를 읽지 못했습니다: %s\n", m->albedo);
        if (pair->albedo.id && !pair->borrowed_albedo)
            UnloadTexture(pair->albedo);
        if (pair->normal.id)
            UnloadTexture(pair->normal);
        if (pair->surface.id)
            UnloadTexture(pair->surface);
        *pair = (MaterialPair){0};
        bridge.error = 1;
        return NULL;
    }
    bridge.material_count++;
    bridge.material_bytes += (pair->borrowed_albedo ? 0 :
        (size_t)GetPixelDataSize(pair->albedo.width, pair->albedo.height, pair->albedo.format)) +
        GetPixelDataSize(pair->normal.width, pair->normal.height, pair->normal.format) +
        GetPixelDataSize(pair->surface.width, pair->surface.height, pair->surface.format);
    return pair;
}
static int sprite(Texture2D texture, Rectangle source, Rectangle destination, Color tint, int floor_sprite,
                  float angle) {
    if (!bridge.active || !texture.id)
        return 0;
    if (bridge.error)
        return 1;
    GameAssets *a = &bridge.app->assets;
    const GameMaterialBinding *binding = game_assets_material(a, texture);
    if (binding && !strcmp(binding->mode, "unlit"))
        return 0;
    for (int i = 0; i < 4; i++)
        if (texture.id == a->lighthouse_glow[i].id || texture.id == a->lighthouse_lamp[i].id)
            return 0;
    int kind = bridge.material;
    if (texture.id == a->trees.id)
        kind = GPU_MATERIAL_TREE;
    else if (texture.id == a->rocks.id)
        kind = GPU_MATERIAL_ROCK;
    else if (texture.id == a->biomes.id || texture.id == a->terrain.id || texture.id == a->snow.id ||
             texture.id == a->biome_edges.id || texture.id == a->curved_shores[0].id || texture.id == a->curved_shores[1].id ||
             texture.id == a->soil_markers.id) {
        int x = (int)floorf(destination.x / 16), y = (int)floorf(destination.y / 16),
            w = bridge.config.map_width;
        kind = x >= 0 && y >= 0 && x < w && y < bridge.config.map_height && (bridge.terrain[y * w + x] & 2)
                   ? GPU_MATERIAL_WATER
                   : GPU_MATERIAL_GRASS;
    } else if (texture.id == a->road_tiles.id || texture.id == a->roads.id ||
               texture.id == a->bridge_parts.id)
        kind = GPU_MATERIAL_ROAD;
    else if (texture.id == a->villagers.id || texture.id == a->enemies.id ||
             texture.id == a->animal_walk.id || texture.id == a->animal_swim.id ||
             texture.id == a->animal_attack.id)
        kind = GPU_MATERIAL_ACTOR;
    if (kind == GPU_MATERIAL_UNLIT)
        return 0;
    Rectangle calibrated = {0};
    float scale = 0;
    if (texture.id == a->turns[CORE_BLD_HOUSE][0].id && source.x == 0 && source.y == 0) {
        calibrated = (Rectangle){32, 30, 256, 282};
        scale = destination.width / 256;
    } else if (texture.id == a->trees.id && same_rect(source, (Rectangle){256, 0, 128, 128})) {
        calibrated = (Rectangle){352, 56, 256, 256};
        scale = destination.width / 256;
    } else if (texture.id == a->villagers.id && same_rect(source, (Rectangle){0, 0, 96, 96})) {
        calibrated = (Rectangle){656, 24, 288, 288};
        scale = destination.width / 288;
    } else if (texture.id == a->terrain.id && same_rect(source, (Rectangle){0, 0, 64, 64})) {
        calibrated = (Rectangle){32, 376, 256, 256};
        scale = 0;
    } else if (texture.id == a->roads.id && same_rect(source, (Rectangle){0, 0, 64, 64})) {
        calibrated = (Rectangle){352, 376, 256, 256};
        scale = 0;
    } else if (texture.id == a->rocks.id && same_rect(source, (Rectangle){128, 0, 128, 128})) {
        calibrated = (Rectangle){672, 376, 256, 256};
        scale = destination.width / 256;
    }
    int flip = source.width < 0;
    Texture2D normal = {0}, surface = {0};
    CastleGpuSprite s = {0};
    s.destination[0] = destination.x;
    s.destination[1] = destination.y;
    s.destination[2] = destination.width;
    s.destination[3] = destination.height;
    s.tint[0] = tint.r / 255.0f;
    s.tint[1] = tint.g / 255.0f;
    s.tint[2] = tint.b / 255.0f;
    s.tint[3] = tint.a / 255.0f;
    s.shape[0] = bridge.owner ? bridge.foot : destination.y + destination.height;
    s.shape[1] = destination.height * .72f;
    s.shape[2] = 1.25f;
    s.shape[3] = bridge.emission_gate;
    s.tags[0] = bridge.owner;
    s.tags[1] = (unsigned int)kind;
    s.tags[3] = bridge.owner * 7919u;
    if (texture.id == a->bridge_parts.id || texture.id == a->soil_markers.id)
        s.tags[2] = 2;
    /* 구운 재료가 있는 시트는 모든 프레임에 같은 규약을 써서 걷기·회전 중 명암이 바뀌지 않게 합니다.
       여섯 보정 표본은 구운 재료가 없는 경우와 실험실 비교 장면에만 남깁니다. */
    int boss_low = binding && bridge.app->settings.low_effects && strstr(binding->albedo, "/boss/dragon_full/");
    int baked = binding && !strcmp(binding->mode, "baked") && !boss_low;
    if (calibrated.width > 0 && !floor_sprite && !baked) {
        texture = bridge.albedo;
        normal = bridge.normal;
        surface = bridge.surface;
        source = calibrated;
        if (flip)
            source.width = -source.width;
        s.tags[2] = 1;
        s.shape[1] = scale;
        bridge.calibrated_sprites++;
    } else if (baked) {
        const MaterialPair *pair = material_pair(binding, texture);
        if (!pair)
            return 1;
        texture = pair->albedo;
        normal = pair->normal;
        surface = pair->surface;
        s.tags[2] |= 4u;
        bridge.baked_sprites++;
    } else if (!binding) {
        bridge.estimated_sprites++;
    }
    if (floor_sprite) {
        s.tags[0] = 0;
        s.tags[2] |= 8u;
        s.shape[0] = destination.y + destination.height;
        s.shape[1] = 1;
        s.shape[2] = angle * DEG2RAD;
    }
    s.source[0] = (source.x + (source.width < 0 ? -source.width : 0)) / texture.width;
    s.source[1] = source.y / texture.height;
    s.source[2] = source.width / texture.width;
    s.source[3] = source.height / texture.height;
    memcpy(s.normal_source, s.source, sizeof(s.source));
    return castle_gpu_sprite(bridge.gpu, texture, normal, surface, &s);
}
static void terrain_art(GameApp *app) {
    const MaterialPair *pair=NULL;
    if(!app->settings.low_effects)for(int i=0;i<app->assets.material_count;i++)
        if(app->assets.materials[i].texture_id==app->assets.biome_detail.id){
            pair=material_pair(&app->assets.materials[i],app->assets.biome_detail);break;
        }
    castle_gpu_terrain_art(bridge.gpu,pair?pair->albedo:(Texture2D){0},pair?pair->normal:(Texture2D){0},pair?pair->surface:(Texture2D){0});
}
int game_gpu_decal(Texture2D texture,Rectangle source,Rectangle destination,Color tint,float angle) {
    if(!bridge.active || !texture.id)return 0;
    if(bridge.error)return 1;
    CastleGpuSprite s={0};
    s.destination[0]=destination.x;s.destination[1]=destination.y;s.destination[2]=destination.width;s.destination[3]=destination.height;
    s.source[0]=(source.x+(source.width<0?-source.width:0))/texture.width;s.source[1]=source.y/texture.height;
    s.source[2]=source.width/texture.width;s.source[3]=source.height/texture.height;
    s.tint[0]=tint.r/255.0f;s.tint[1]=tint.g/255.0f;s.tint[2]=tint.b/255.0f;s.tint[3]=tint.a/255.0f;
    s.tags[2]=128u|8u;s.shape[2]=angle*DEG2RAD;
    return castle_gpu_sprite(bridge.gpu,texture,(Texture2D){0},(Texture2D){0},&s);
}
int game_gpu_sprite(Texture2D texture, Rectangle source, Rectangle destination, Color tint) {
    return sprite(texture, source, destination, tint, 0, 0);
}
int game_gpu_floor_sprite(Texture2D texture, Rectangle source, Rectangle destination, Color tint,
                          float angle) {
    return sprite(texture, source, destination, tint, 1, angle);
}
static void add_caster(uint32_t owner, int dynamic, int kind, float x, float y, float z, float rx, float ry,
                       float rz, float opacity, int contact) {
    if (!bridge.active)
        return;
    CastleGpuCaster c = {{x, y, z, 0},
                         {fmaxf(.1f, rx), fmaxf(.1f, ry), fmaxf(.1f, rz), opacity},
                         {x, y, rx, fmaxf(1, ry * .5f)},
                         {owner, (unsigned int)dynamic, (unsigned int)kind, (unsigned int)contact},
                         {0}};
    (void)castle_gpu_caster(bridge.gpu, &c);
}
static void candidate(CastleGpuLight light) {
    /* 그래픽 설정에서 지역 불빛을 끄면 등불·창·불의 빛을 넣지 않습니다(불꽃 그림은 남음). */
    if (!bridge.lights_enabled)
        return;
    light.color[3] *= GAME_LIGHT_GAIN;
    CastleGpuViewport v = castle_gpu_viewport(&bridge.config);
    float x = light.position[0], y = light.position[1] - light.position[2] * .9f, r = light.position[3];
    if (x + r < bridge.config.origin[0] || y + r < bridge.config.origin[1] ||
        x - r > bridge.config.origin[0] + v.width || y - r > bridge.config.origin[1] + v.height)
        return;
    if (!castle_gpu_light(bridge.gpu, &light))
        bridge.error = 1;
}
void game_gpu_moving_light(uint32_t owner, uint32_t identity, float x, float y, float z, float radius,
                           Color color, float strength) {
    if (!bridge.active || strength <= .001f)
        return;
    CastleGpuLight light = {{x, y + z * .9f, z, radius},
                            {color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, strength},
                            {owner, 0, 1, identity}};
    candidate(light);
}
void game_gpu_local_light(uint32_t owner, uint32_t identity, float x, float y, float z, float radius,
                          Color color, float strength) {
    if (!bridge.active || strength <= .001f)
        return;
    review_carried++;
    game_gpu_moving_light(owner, identity, x, y, z, radius, color, strength);
}
int game_gpu_lamp(Texture2D atlas, Rectangle source, Rectangle destination, Color tint, float foot,
                  float height, uint32_t owner) {
    if (!bridge.active || !atlas.id)
        return 0;
    CastleGpuSprite s = {0};
    s.destination[0] = destination.x;
    s.destination[1] = destination.y;
    s.destination[2] = destination.width;
    s.destination[3] = destination.height;
    /* 음수 폭은 좌우 반전입니다. 일반 원화와 같은 규약으로 시작 열을 옮깁니다. */
    s.source[0] = (source.x + (source.width < 0 ? -source.width : 0)) / atlas.width;
    s.source[1] = source.y / atlas.height;
    s.source[2] = source.width / atlas.width;
    s.source[3] = source.height / atlas.height;
    s.tint[0] = tint.r / 255.0f;
    s.tint[1] = tint.g / 255.0f;
    s.tint[2] = tint.b / 255.0f;
    s.tint[3] = tint.a / 255.0f;
    s.shape[0] = foot;
    s.shape[1] = height;
    s.tags[0] = owner;
    s.tags[1] = GPU_MATERIAL_UNLIT;
    return castle_gpu_sprite(bridge.gpu, atlas, (Texture2D){0}, (Texture2D){0}, &s);
}
Texture2D game_gpu_clouds(GameApp *app) {
    if (!bridge.gpu || bridge.error || !app->in_game || !gpu_enabled(app))
        return (Texture2D){0};
    double started = GetTime();
    Texture2D result = castle_gpu_clouds(bridge.gpu, app->session.visibility, app->session.summary.map_width,
                                         app->session.summary.map_height);
    bridge.clouds_ms = (GetTime() - started) * 1000;
    if (!result.id)
        bridge.error = 1;
    return result;
}
void game_gpu_building(GameApp *app, const CoreBuildingView *b, Rectangle picture) {
    if (!bridge.active)
        return;
    int w = bridge.config.map_width, known = 0, seen = 0;
    for (int y = b->y; y < b->y + b->h; y++)
        for (int x = b->x; x < b->x + b->w; x++)
            if (x >= 0 && y >= 0 && x < w && y < bridge.config.map_height) {
                int v = app->session.visibility ? app->session.visibility[y * w + x] : 2;
                known |= v > 0;
                seen |= v >= 1;
            }
    if (!known)
        return;
    if (culled((Rectangle){fminf(picture.x, b->x * 16.0f), fminf(picture.y, b->y * 16.0f),
                           fmaxf(picture.width, b->w * 16.0f), fmaxf(picture.height, b->h * 16.0f) + 16}))
        return;
    GameSceneProfile p;
    float darkness = game_gpu_darkness(app);
    int profiled = game_scene_profile(b, picture, bridge.time, &p);
    /* 받침 흙: 밭은 정돈된 이랑을 그대로 두고 바깥 가장자리만 풀어 주며, 건물은 원화 받침과 문 앞만 닳게
     * 합니다. */
    CastleGpuFootprint footprint = {{b->x * 16.0f, b->y * 16.0f, b->w * 16.0f, b->h * 16.0f},
                                    {.55f, (b->door_x + .5f) * 16, b->door_y * 16.0f + 2, 0}};
    if (b->kind_flags & CORE_EXP_PLOT) {
        footprint.settings[0] = .70f;
        footprint.settings[3] = 1;
    } else if (profiled) {
        footprint.rect[0] = p.ground.x - 2;
        footprint.rect[1] = p.ground.y - 1;
        footprint.rect[2] = p.ground.width + 4;
        footprint.rect[3] = p.ground.height + 3;
        footprint.settings[0] = b->state == CORE_BSTATE_ACTIVE ? .85f : .60f;
    }
    if (b->kind_flags & (CORE_EXP_WALL | CORE_EXP_GATE))
        footprint.settings[0] *= .6f;
    /* 풀 묶음은 점유 사각형이 아니라 실제 받침 안의 칸에서만 막아, 건물 둘레에 풀 없는 초록 상자가
       생기지 않습니다. 바닥 재료·길·눈·시야 자료는 그대로 둡니다. */
    for (int y = b->y; y < b->y + b->h; y++)
        for (int x = b->x; x < b->x + b->w; x++) {
            float cx = (x + .5f) * 16, cy = (y + .5f) * 16;
            if (x >= 0 && y >= 0 && x < w && y < bridge.config.map_height)
                bridge.terrain_extra[y * w + x] |= 1; /* 받침 흙을 계산할 건물 근처 */
            int inside = (b->kind_flags & CORE_EXP_PLOT) ||
                         (cx > footprint.rect[0] + 2 && cx < footprint.rect[0] + footprint.rect[2] - 2 &&
                          cy > footprint.rect[1] + 2 && cy < footprint.rect[1] + footprint.rect[3] - 2);
            if (inside && x >= 0 && y >= 0 && x < w && y < bridge.config.map_height &&
                bridge.terrain[y * w + x] != 128 && !(bridge.terrain[y * w + x] & 4u))
                bridge.terrain[y * w + x] |= 16u;
        }
    /* 원화를 그리는 조건(기준 칸 탐험)과 같을 때만 흙을 그려 그림 없는 흙 자국이 남지 않게 합니다. */
    if (!app->session.visibility || app->session.visibility[b->y * w + b->x])
        (void)castle_gpu_footprint(bridge.gpu, &footprint);
    if (!profiled)
        return;
    uint32_t owner = 0x10000000u | (uint32_t)b->id;
    for (int i = 0; i < p.volume_count; i++) {
        GameSceneVolume *v = &p.volumes[i];
        add_caster(owner, 0, v->kind, v->center.x, v->center.y, v->center.z, v->extent.x, v->extent.y,
                   v->extent.z, .94f, v->contact);
    }
    for (int i = 0; i < p.chimney_count; i++) {
        GameSceneChimney *c = &p.chimneys[i];
        add_caster(owner, 0, 0, c->position.x, c->position.y, c->position.z, c->extent.x, c->extent.y,
                   c->extent.z, .94f, 0);
        /* 미탐험(구름 아래) 건물의 연기·불빛이 새어 나와 숨은 정보를 드러내지 않게 합니다. */
        if (c->smoke && seen) {
            CastleGpuEmitter e = {{c->position.x, c->position.y, c->position.z + c->extent.z, 0}, {0}};
            e.settings[0] = (float)b->id;
            (void)castle_gpu_emitter(bridge.gpu, &e);
        }
    }
    for (int i = 0; i < p.light_count && seen; i++) {
        GameSceneLight *e = &p.lights[i];
        float power = e->strength * (e->kind == GAME_SCENE_FURNACE ? 1.0f : darkness);
        if (power < .001f)
            continue;
        CastleGpuLight light = {{e->position.x, e->position.y, e->position.z, e->radius},
                                {e->color.r / 255.0f, e->color.g / 255.0f, e->color.b / 255.0f, power},
                                {0, 0, 0, owner + (uint32_t)i}};
        candidate(light);
    }
}
void game_gpu_prop(GameApp *app, int cell, int type) {
    if (!bridge.active)
        return;
    GameSession *s = &app->session;
    if (cell < 0 || cell >= s->cells || (s->visibility && !s->visibility[cell]))
        return;
    int x = cell % s->summary.map_width, y = cell / s->summary.map_width;
    float size = type < 4 ? 34.0f : type < 8 ? 22.0f : 13.0f, cx = (x + .5f) * 16, foot = (y + .8f) * 16;
    if (type == 20) {
        CoreExpansionTileView *t = &s->exp_tiles[cell];
        int mature = core_expansion_tree_mature_age(t->tree_kind);
        size = t->tree_age < mature * 3 / 10 ? 12.0f
               : t->tree_age < mature        ? 25.0f
               : t->tree_kind == 2           ? 43.0f
                                             : 38.0f;
    }
    if (type == 21)
        size = 22;
    uint32_t owner = 0x20000000u | (uint32_t)(cell + 1);
    if (type == 20 || type < 4) {
        float height = size * .72f;
        add_caster(owner, 1, 1, cx, foot, height * .72f, size * .32f, size * .16f, height * .30f, .78f, 3);
        add_caster(owner, 0, 1, cx, foot, height * .25f, size * .045f, size * .045f, height * .25f, .86f, 0);
    } else if (type < 8 || type == 21)
        add_caster(owner, 0, 1, cx, foot, size * .20f, size * .33f, size * .17f, size * .20f, .90f, 1);
}
void game_gpu_actor(uint32_t owner, float x, float foot, float width, float height) {
    if (bridge.active)
        add_caster(owner, 1, 1, x, foot, height * .36f, width * .16f, width * .11f, height * .36f, .84f, 1);
}
/* 어두울 때 마우스 커서가 은은한 등불처럼 땅을 비춥니다. 화면 위·아래 패널이나 창 위에서는
   서서히 꺼지고, 해가 뜨면 어둠 정도에 맞춰 함께 사라집니다. 커서 높이 20화소에 떠 있는 빛입니다. */
static void cursor_light(GameApp *app) {
    static float glow;
    Vector2 mouse = GetMousePosition();
    int screen_w = GetScreenWidth(), screen_h = GetScreenHeight();
    int world = IsCursorOnScreen() && !app->automated && mouse.x >= 0 && mouse.y >= 0 && mouse.x < screen_w &&
                mouse.y < screen_h;
    if (!review_enabled)
        world = world && app->in_game && app->panel == PANEL_NONE && mouse.y >= 132 &&
                mouse.y < screen_h - 248 && mouse.x < screen_w - 350;
    float delta = fminf(.05f, GetFrameTime());
    glow += ((world ? 1.0f : 0.0f) - glow) * fminf(1, delta * 8);
    float strength = glow * game_gpu_darkness(app);
    if (strength < .01f)
        return;
    Vector2 p = GetScreenToWorld2D(mouse, game_gpu_screen_camera(app));
    CastleGpuLight light = {
        {p.x, p.y + 18, 20, 96}, {1.0f, .82f, .58f, 1.05f * strength}, {0, 0, 1, 0xfffff0}};
    (void)castle_gpu_light(bridge.gpu, &light);
}
int game_gpu_finish(void) {
    if (!bridge.active)
        return 0;
    double finish_started = GetTime();
    bridge.submit_ms = (finish_started - bridge.begin_time) * 1000;
    EndBlendMode();
    EndTextureMode();
    bridge.active = 0;
    if (review_enabled && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 p = GetScreenToWorld2D(GetMousePosition(), game_gpu_screen_camera(bridge.app));
        /* 움직이는 빛(tags[2]=1)이어야 고정 그림자 캐시를 매 프레임 무효화하지 않습니다. */
        CastleGpuLight light = {{p.x, p.y + 18, 20, 72}, {1.1f, .65f, .25f, 1.1f}, {0, 0, 1, 0xfffff1}};
        (void)castle_gpu_light(bridge.gpu, &light);
    } else if (bridge.cursor_enabled)
        cursor_light(bridge.app);
    castle_gpu_terrain_layers(bridge.gpu, bridge.terrain, bridge.terrain_extra, bridge.config.map_width,
                              bridge.config.map_height);
    if (!castle_gpu_render(bridge.gpu)) {
        bridge.error = 1;
        return 0;
    }
    castle_gpu_present(bridge.gpu, (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()});
    overlay_present();
    bridge.render_ms = (GetTime() - finish_started) * 1000;
    return 1;
}
void game_gpu_report(void) {
    castle_gpu_screen_report();
    if (!bridge.gpu)
        return;
    CastleGpuStats s = castle_gpu_stats(bridge.gpu);
    printf("GAME GPU: software=%d frames=%llu fields_ms=%.3f geometry_ms=%.3f shadows_ms=%.3f "
           "lighting_ms=%.3f smoke_ms=%.3f textures=%zu buffers=%zu live=%u static_updates=%llu "
           "logical=%dx%d pixel_scale=%d emitters=%d smoke_particles=%d lights=%d\n",
           s.software, (unsigned long long)s.frames, s.fields_ms, s.geometry_ms, s.shadows_ms, s.lighting_ms,
           s.smoke_ms, s.texture_bytes, s.buffer_bytes, s.live_objects, (unsigned long long)s.static_updates,
           s.logical_width, s.logical_height, s.pixel_scale, s.emitters, s.smoke_particles, s.lights);
    printf("GAME MATERIALS: pairs=%d bytes=%zu baked=%llu calibrated=%llu estimated=%llu\n",
           bridge.material_count, bridge.material_bytes, (unsigned long long)bridge.baked_sprites,
           (unsigned long long)bridge.calibrated_sprites, (unsigned long long)bridge.estimated_sprites);
}
int game_gpu_validate(void) { return castle_gpu_validate(bridge.gpu); }
unsigned int game_gpu_live_resources(void) { return castle_gpu_live_objects(); }
int game_gpu_transition_checkpoint(int first) {
    if (!bridge.gpu || bridge.error)
        return 1;
    CastleGpuStats current = castle_gpu_stats(bridge.gpu);
    int error = !first && (current.live_objects != bridge.checkpoint.live_objects ||
                           current.texture_bytes != bridge.checkpoint.texture_bytes ||
                           current.buffer_bytes != bridge.checkpoint.buffer_bytes ||
                           bridge.terrain_capacity != bridge.checkpoint_terrain);
    /* 무작위 제목 세계는 처음 보는 재료를 캐시에 더합니다. 기존 ID 보존과 실제 총량을 검사해
       정상적인 새 항목과 중복 할당·누수를 구분합니다. 슬롯은 자산 원장 개수로 제한합니다. */
    int counted = 0, added = 0;
    size_t bytes = 0;
    for (int i = 0; i < 512; i++) {
        MaterialPair *p = &bridge.materials[i];
        unsigned int ids[3] = {p->albedo.id, p->normal.id, p->surface.id};
        for (int j = 0; j < 3; j++) {
            unsigned int old = bridge.checkpoint_material_ids[i][j];
            if (!first && old && old != ids[j])
                error = 1;
            bridge.checkpoint_material_ids[i][j] = ids[j];
        }
        if (!p->albedo.id) {
            error |= p->normal.id != 0 || p->surface.id != 0;
            continue;
        }
        error |= !bridge.app || i >= bridge.app->assets.material_count;
        counted++;
        if (!p->borrowed_albedo)
            bytes += GetPixelDataSize(p->albedo.width, p->albedo.height, p->albedo.format);
        if (p->normal.id)
            bytes += GetPixelDataSize(p->normal.width, p->normal.height, p->normal.format);
        if (p->surface.id)
            bytes += GetPixelDataSize(p->surface.width, p->surface.height, p->surface.format);
    }
    error |= counted != bridge.material_count || bytes != bridge.material_bytes;
    added = counted;
    bridge.checkpoint = current;
    bridge.checkpoint_terrain = bridge.terrain_capacity;
    printf("GPU TRANSITION: objects=%u textures=%zu buffers=%zu terrain=%zu pairs=%d material_bytes=%zu "
           "verified_pairs=%d error=%d\n",
           current.live_objects, current.texture_bytes, current.buffer_bytes, bridge.terrain_capacity,
           bridge.material_count, bridge.material_bytes, added, error);
    return error;
}
