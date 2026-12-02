/* 소프트웨어 OpenGL도 기능 검사는 가능하지만 하드웨어 성능으로 기록하지 않습니다. */
#include "gpu.h"
#include "external/glad.h"
#include "rlgl.h" /* rlgl.h의 선언을 이용함 */
#include <stdio.h>
#include <math.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
#include <string.h>
#include "common_glsl.h"
#include "shadows_glsl.h" /* shadows_glsl.h의 선언을 이용함 */
#include "fields_cs.h"
#include "geometry_vs.h"
#include "geometry_fs.h" /* geometry_fs.h의 선언을 이용함 */
#include "grass_cs.h"
#include "particles_cs.h"
#include "smoke_vs.h" /* smoke_vs.h의 선언을 이용함 */
#include "smoke_fs.h"
#include "bins_cs.h"
#include "cache_cs.h" /* cache_cs.h의 선언을 이용함 */
#include "lighting_cs.h"
#include "terrain_glsl.h"
#include "terrain_cs.h" /* terrain_cs.h의 선언을 이용함 */
#include "terrain_vs.h"
#include "terrain_fs.h"
#include "meadow_cs.h" /* meadow_cs.h의 선언을 이용함 */
#include "smoke_composite_cs.h"
#include "contacts_cs.h"
#include "light_bins_cs.h" /* light_bins_cs.h의 선언을 이용함 */
#include "fog_cs.h"

#define GPU_GRASS_LIMIT 16384
#define GPU_PARTICLES 2048 /* GPU 입자(GPU_PARTICLES) 상수를 2048로 정의함 */
#define GPU_TILE_STRIDE 130
/* 칸별 광원 목록 한도. 넘으면 그 칸만 전체 광원을 순회합니다. */
#define GPU_LIGHT_TILE_LIMIT 254
#define GPU_SHADOW_LIGHTS 16
#define GPU_CHUNK 128 /* GPU_CHUNK 상수를 128로 정의함 */
/* 지형 장 아틀라스 한 변의 최대 칸 수(32칸 = 4096화소, RGBA16F 128MiB)와 장 수 한도입니다. */
#define GPU_PAGE_SIDE_LIMIT 32
#define GPU_PAGE_LIMIT (GPU_PAGE_SIDE_LIMIT * GPU_PAGE_SIDE_LIMIT)
#define GPU_TIMER_COUNT 5 /* GPU timer 개수(GPU_TIMER_COUNT) 상수를 5로 정의함 */
#define GPU_TIMER_FRAMES 4

#ifdef _WIN32
/* 전환형 노트북에서는 기본적으로 고성능 GPU를 요청하며 실제 선택은 로그로 확인합니다. */
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

typedef struct GpuBatch {
    Texture2D texture, normal, surface;
    int first, count, color_only; /* 첫값(first)·개수(count)·색상 only(color_only) 저장 공간을 선언함 */
} GpuBatch;
typedef struct GpuBuffer {
    unsigned int id; /* 식별자(id) 저장 공간을 선언함 */
    size_t bytes;
} GpuBuffer;
typedef struct GpuProgram { /* GpuProgram 구조체의 멤버 구성을 정의함 */
    unsigned int id;
} GpuProgram;
typedef struct GpuContactEntry { /* GpuContactEntry 구조체의 멤버 구성을 정의함 */
    uint64_t key, used;
    unsigned int revision; /* 개정번호(revision) 저장 공간을 선언함 */
} GpuContactEntry;
typedef struct GpuOwnerEntry {
    uint32_t owner; /* owner 저장 공간을 선언함 */
    int sprite;
} GpuOwnerEntry;
struct CastleGpu { /* CastleGpu 구조체의 멤버 구성을 정의함 */
    CastleGpuFrame frame;
    CastleGpuStats stats;
    CastleGpuSprite *sprites; /* 스프라이트목록(sprites) 저장 공간을 선언함 */
    CastleGpuCaster *casters;
    CastleGpuLight *lights, *light_scratch;
    uint64_t *light_keys; /* 광원 keys(light_keys) 저장 공간을 선언함 */
    int light_scratch_capacity;
    CastleGpuEmitter *emitters;
    CastleGpuFootprint *footprints; /* footprints 저장 공간을 선언함 */
    int footprint_count, footprint_capacity;
    GpuBuffer footprint_buffer;
    /* 지도 칸(16화소)마다 닿는 받침 번호 최대 세 개(uvec4: 개수, 번호×3)입니다. 지형 화소가 화면의 모든
       받침을 돌지 않게 합니다. 개수가 3을 넘는 칸만 전체를 돕니다. */
    uint32_t *footprint_cells;
    size_t footprint_cell_count;
    uint64_t footprint_key; /* footprint 키(footprint_key) 저장 공간을 선언함 */
    GpuBuffer footprint_cell_buffer;
    /* 물 장애물·바람 밀기에 필요한 작은 차폐체만 모은 목록. 화소마다 전체 차폐체를 돌지 않게 합니다. */
    CastleGpuCaster *water_casters, *wind_casters;
    int water_count, wind_count, water_capacity, wind_capacity;
    GpuBuffer water_buffer, wind_buffer; /* 물 버퍼(water_buffer)·바람 버퍼(wind_buffer) 저장 공간을 선언함 */
    GpuBatch *batches;
    int sprite_count, caster_count, emitter_count, batch_count, light_count;
    int sprite_capacity, caster_capacity, emitter_capacity, batch_capacity, light_capacity, light_stride; /* 스프라이트 용량(sprite_capacity)·차폐체 용량(caster_capacity)·emitter 용량(emitter_capacity)·batch 용량(batch_capacity)·광원 용량… 저장 공간을 선언함 */
    GpuBuffer sprite_buffer, caster_buffer, light_buffer, emitter_buffer, terrain_buffer;
    GpuBuffer grass_buffer, command_buffer, particle_buffer, tile_buffer;
    GpuBuffer page_buffer, light_tiles, static_tiles, fog_buffer; /* 페이지 버퍼(page_buffer)·광원 타일목록(light_tiles)·static 타일목록(static_tiles)·안개 버퍼(fog_buffer) 저장 공간을 선언함 */
    unsigned int *fog_words;
    size_t fog_capacity;
    Texture2D fog_layer, cloud_noise; /* 텍스처(fog_layer)·구름 잡음(cloud_noise) 저장 공간을 선언함 */
    GpuBuffer grass_counts, grass_offsets, grass_sums, grass_group_offsets;
    GpuBuffer contact_columns;
    unsigned char *terrain; /* 지형(terrain) 저장 공간을 선언함 */
    unsigned int *terrain_words;
    size_t terrain_bytes;
    Texture2D gbuffer[4], output, depth, wind, waves, sun_cache, point_cache, white; /* gbuffer[4]·출력(output)·깊이(depth)·바람(wind)·waves·sun 캐시(sun_cache)·점 캐시(point_cache)·white 저장 공간을 선언함 */
    Texture2D scenery,biome_art,biome_normal,biome_surface;
    Texture2D contact_policy, contact_atlas, contact_front;
    GpuContactEntry contact_entries[512]; /* contact_entries[512] 저장 공간을 선언함 */
    GpuOwnerEntry *owner_table;
    int owner_capacity;
    unsigned int contact_revision; /* 접점 개정번호(contact_revision) 저장 공간을 선언함 */
    float grass_density;
    uint32_t seed_value;
    int seed_valid; /* 시드 유효성(seed_valid) 저장 공간을 선언함 */
    Texture2D smoke_layer;
    unsigned int smoke_framebuffer;
    Texture2D terrain_fields; /* 텍스처(terrain_fields) 저장 공간을 선언함 */
    uint32_t *page_table;
    /* 지형 장 아틀라스: 한 변 page_side 칸(128화소 청크)으로 화면에 보이는 청크 수에 맞춰 커집니다. */
    int page_columns, page_rows, page_side, page_keys[GPU_PAGE_LIMIT];
    unsigned char page_dirty[GPU_PAGE_LIMIT];
    uint64_t page_used[GPU_PAGE_LIMIT]; /* page_used[GPU_PAGE_LIMIT] 저장 공간을 선언함 */
    unsigned int framebuffer, output_framebuffer, vao;
    GpuProgram fields, geometry, grass, particles, bins, cache, lighting, smoke;
    GpuProgram terrain_compute, terrain_graphics; /* 지형 컴퓨트(terrain_compute)·지형 graphics(terrain_graphics) 저장 공간을 선언함 */
    GpuProgram meadow;
    GpuProgram smoke_composite;
    GpuProgram contacts, light_bins, fog; /* 접점목록(contacts)·광원 bins(light_bins)·안개(fog) 저장 공간을 선언함 */
    unsigned int timers[GPU_TIMER_FRAMES][GPU_TIMER_COUNT];
    uint64_t timer_frame_ids[GPU_TIMER_FRAMES];
    int timer_frame, width, height, world_width, world_height, chunks_x, chunks_y; /* timer 프레임(timer_frame)·너비(width)·높이(height)·월드 너비(world_width)·월드 높이(world_height)·chunks 가로좌표(chunks_x)·chun… 저장 공간을 선언함 */
    int tile_width, tile_height;
    float tile_origin[2];
    unsigned char *valid_chunks; /* 유효성 chunks(valid_chunks) 저장 공간을 선언함 */
    uint64_t static_key, terrain_key;
    int failed, reported; /* failed·reported 저장 공간을 선언함 */
};

_Static_assert(sizeof(CastleGpuSprite) == 112, "GPU sprite layout");
_Static_assert(sizeof(CastleGpuCaster) == 80, "GPU caster layout"); /* _Static_assert 함수를 호출함 */
_Static_assert(sizeof(CastleGpuLight) == 48, "GPU light layout");
_Static_assert(sizeof(CastleGpuEmitter) == 32, "GPU emitter layout");

static unsigned int objects; /* objects 저장 공간을 선언함 */
/* 해제와 실제 GPU 메모리 검사는 같은 버퍼 목록을 사용합니다. */
static size_t buffer_inventory(CastleGpu *gpu, GpuBuffer **out) { /* 버퍼 재고목록 관련 처리를 수행함 */
    GpuBuffer *items[] = {&gpu->sprite_buffer, &gpu->caster_buffer, &gpu->light_buffer,
                         &gpu->emitter_buffer, &gpu->terrain_buffer, &gpu->grass_buffer, /* GpuBuffer *items[]의 초기값·계산식을 이어 구성함 */
                         &gpu->command_buffer, &gpu->particle_buffer, &gpu->tile_buffer,
                         &gpu->page_buffer, &gpu->grass_counts, &gpu->grass_offsets,
                         &gpu->grass_sums, &gpu->grass_group_offsets, &gpu->contact_columns, /* GpuBuffer *items[]의 초기값·계산식을 이어 구성함 */
                         &gpu->light_tiles, &gpu->static_tiles, &gpu->fog_buffer,
                         &gpu->footprint_buffer, &gpu->water_buffer, &gpu->wind_buffer,
                         &gpu->footprint_cell_buffer}; /* GpuBuffer *items[]의 초기값·계산식을 이어 구성함 */
    _Static_assert(sizeof(items) / sizeof(items[0]) <= 32, "GPU buffer inventory capacity");
    memcpy(out, items, sizeof(items));
    return sizeof(items) / sizeof(items[0]); /* sizeof(items) / sizeof(items[0]) 반환 */
}
int castle_gpu_validate_buffers(CastleGpu *gpu) { /* castle GPU 검증 buffers 관련 처리를 수행함 */
    if (!gpu || gpu->failed) /* !gpu || gpu->failed 조건에 따라 분기함 */
        return 1;
    GpuBuffer *items[32];
    size_t count = buffer_inventory(gpu, items), bytes = 0; /* 개수(count): 초기값으로 buffer_inventory(gpu, items), bytes = 0 이용 */
    GLint previous = 0;
    int error = 0;
    glGetIntegerv(GL_SHADER_STORAGE_BUFFER_BINDING, &previous); /* 현재 OpenGL 정수 상태를 읽음 */
    for (size_t i = 0; i < count; i++) {
        GpuBuffer *b = items[i];
        if (!b->id) { /* b의 식별자(id) 값이 비어 있는지 확인함 */
            error |= b->bytes != 0;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        GLint64 physical = 0;
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, b->id); /* 지정 용도의 GPU 버퍼를 바인딩함 */
        glGetBufferParameteri64v(GL_SHADER_STORAGE_BUFFER, GL_BUFFER_SIZE, &physical);
        error |= physical < 0 || (uint64_t)physical != b->bytes;
        bytes += b->bytes; /* 바이트수(bytes): b의 바이트수(bytes) 더함 */
    }
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, (GLuint)previous);
    error |= bytes != gpu->stats.buffer_bytes || glGetError() != GL_NO_ERROR; /* 오류(error): bytes != gpu->stats.buffer_bytes || glGetError() != GL_NO_ERROR 비트 표식을 합침 */
    return error;
}
CastleGpuViewport castle_gpu_viewport(const CastleGpuFrame *frame) { /* castle GPU 뷰포트 관련 처리를 수행함 */
    CastleGpuViewport v = {0};
    if (!frame || frame->width < 1 || frame->height < 1)
        return v; /* v 반환 */
    v.scale = frame->pixel_scale > 0 ? frame->pixel_scale : 1;
    if (v.scale > 6)
        v.scale = 6; /* v의 배율(scale): 6 저장 */
    v.width = frame->width / v.scale;
    v.height = frame->height / v.scale;
    v.destination = (Rectangle){(float)((frame->width - v.width * v.scale) / 2), /* v의 대상(destination): (Rectangle){(float)((frame->width - v.width * v.scale) / 2) 저장 */
                                (float)((frame->height - v.height * v.scale) / 2), (float)(v.width * v.scale),
                                (float)(v.height * v.scale)};
    v.origin = (Vector2){frame->origin[0], frame->origin[1]}; /* v의 원점(origin): (Vector2){frame->origin[0], frame->origin[1]} 저장 */
    if (frame->pixel_scale > 0) {
        v.origin.x = floorf(v.origin.x + .5f);
        v.origin.y = floorf(v.origin.y + .5f); /* v.origin.y: 정수 방향으로 내린 값 저장 */
    }
    return v; /* v 반환 */
}
Vector2 castle_gpu_screen_to_world(const CastleGpuFrame *frame, Vector2 point) { /* castle GPU 화면 to 월드 관련 처리를 수행함 */
    CastleGpuViewport v = castle_gpu_viewport(frame); /* v: 초기값으로 castle_gpu_viewport 반환값 이용 */
    float scale = frame->pixel_scale > 0 ? (float)v.scale : frame->scale;
    return (Vector2){v.origin.x + (point.x - v.destination.x) / scale,
                     v.origin.y + (point.y - v.destination.y) / scale}; /* return 호출의 후속 인자를 지정함: v.origin.y + (point.y - v.destination.y) / scale} */
}
Vector2 castle_gpu_world_to_screen(const CastleGpuFrame *frame, Vector2 point) { /* castle GPU 월드 to 화면 관련 처리를 수행함 */
    CastleGpuViewport v = castle_gpu_viewport(frame); /* v: 초기값으로 castle_gpu_viewport 반환값 이용 */
    float scale = frame->pixel_scale > 0 ? (float)v.scale : frame->scale;
    return (Vector2){v.destination.x + (point.x - v.origin.x) * scale,
                     v.destination.y + (point.y - v.origin.y) * scale}; /* return 호출의 후속 인자를 지정함: v.destination.y + (point.y - v.origin.y) * scale} */
}
unsigned int castle_gpu_live_objects(void) { return objects; }
void castle_gpu_screen_reset(void) { /* castle GPU 화면 처리를 초기화함 */
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDrawBuffer(GL_BACK);
    glReadBuffer(GL_BACK); /* glReadBuffer 함수를 호출함 */
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
}
void castle_gpu_screen_report(void) { /* castle GPU 화면 보고서 관련 처리를 수행함 */
    GLint draw = 0, read = 0, draw_buffer = 0, read_buffer = 0, viewport[4] = {0};
    GLboolean mask[4];
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &draw); /* 현재 OpenGL 정수 상태를 읽음 */
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &read);
    glGetIntegerv(GL_DRAW_BUFFER, &draw_buffer);
    glGetIntegerv(GL_READ_BUFFER, &read_buffer); /* 현재 OpenGL 정수 상태를 읽음 */
    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetBooleanv(GL_COLOR_WRITEMASK, mask);
    fprintf(stderr, "SCREEN STATE: draw=%d read=%d buffers=%x/%x viewport=%d,%d,%d,%d mask=%d%d%d%d scissor=%d error=%u\n", /* 지정 스트림에 서식 문자열을 기록함 */
            draw, read, draw_buffer, read_buffer, viewport[0], viewport[1], viewport[2], viewport[3],
            mask[0], mask[1], mask[2], mask[3], glIsEnabled(GL_SCISSOR_TEST), glGetError()); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
}
CastleGpuDevice castle_gpu_device(void) { /* castle_gpu_device 함수의 처리 범위를 정의함 */
    CastleGpuDevice d = {0}; /* d: 모든 필드를 0으로 초기화함 */
    snprintf(d.vendor, sizeof(d.vendor), "%s", glGetString(GL_VENDOR));
    snprintf(d.renderer, sizeof(d.renderer), "%s", glGetString(GL_RENDERER));
    snprintf(d.version, sizeof(d.version), "%s", glGetString(GL_VERSION)); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    d.software = strstr(d.renderer, "llvmpipe") != NULL || strstr(d.renderer, "softpipe") != NULL ||
                 strstr(d.renderer, "Software") != NULL;
    return d; /* d 반환 */
}
void castle_gpu_terrain_art(CastleGpu *gpu,Texture2D albedo,Texture2D normal,Texture2D surface) { /* castle GPU 지형 아트도구 관련 처리를 수행함 */
    if(gpu){gpu->biome_art=albedo;gpu->biome_normal=normal;gpu->biome_surface=surface;} /* gpu 조건에 따라 분기함 */
}
void castle_gpu_scenery(CastleGpu *gpu, Texture2D atlas) { /* castle_gpu_scenery 함수의 처리 범위를 정의함 */
    if (gpu) /* gpu 조건에 따라 분기함 */
        gpu->scenery = atlas;
}
void castle_gpu_contact_policy(CastleGpu *gpu, Texture2D policy) { /* castle GPU 접점 policy 관련 처리를 수행함 */
    if (gpu)
        gpu->contact_policy = policy; /* gpu의 텍스처(contact_policy): 텍스처(policy) 저장 */
}
int castle_gpu_available(char *message, size_t bytes) { /* castle GPU 가용량 관련 처리를 수행함 */
    GLint major = 0, minor = 0, images = 0, buffers = 0; /* major: 초기값으로 0, minor = 0, images = 0, buffers = 0 이용 */
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    glGetIntegerv(GL_MAX_COMPUTE_IMAGE_UNIFORMS, &images); /* 현재 OpenGL 정수 상태를 읽음 */
    glGetIntegerv(GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS, &buffers);
    if (major < 4 || (major == 4 && minor < 3) || !glDispatchCompute || !glMemoryBarrier || images < 5 ||
        buffers < 8) { /* if의 조건식에 buffers < 8) { 항목을 결합함 */
        (void)snprintf(message, bytes, u8"OpenGL 4.3 컴퓨트와 이미지 5개·버퍼 바인딩 8개가 필요합니다.");
        return 0; /* 0 반환 */
    }
    if (bytes)
        message[0] = 0; /* message[0]: 0 저장 */
    return 1;
}
int castle_gpu_check_compute(void) { /* castle GPU 검사 컴퓨트 관련 처리를 수행함 */
    char message[192];
    if (!castle_gpu_available(message, sizeof(message))) {
        fprintf(stderr, "%s\n", message); /* 지정 스트림에 서식 문자열을 기록함 */
        return 1;
    }
    const char *source = "#version 430\nlayout(local_size_x=64) in;" /* 원본(source): 초기값으로 "#version 430\nlayout(local_size_x=64) in;" 이용 */
                         "layout(std430,binding=0) buffer Values{uint values[];};"
                         "void main(){uint i=gl_GlobalInvocationID.x;values[i]=i*i+17u;}";
    unsigned int shader = rlCompileShader(source, RL_COMPUTE_SHADER); /* 셰이더(shader): 초기값으로 rlCompileShader 반환값 이용 */
    unsigned int program = shader ? rlLoadComputeShaderProgram(shader) : 0;
    if (shader)
        glDeleteShader(shader); /* glDeleteShader 함수를 호출함 */
    if (!program)
        return 1;
    unsigned int buffer = rlLoadShaderBuffer(64 * sizeof(uint32_t), NULL, RL_DYNAMIC_COPY); /* 버퍼(buffer): 초기값으로 rlLoadShaderBuffer 반환값 이용 */
    rlEnableShader(program);
    rlBindShaderBuffer(buffer, 0);
    rlComputeShaderDispatch(1, 1, 1); /* rlComputeShaderDispatch 함수를 호출함 */
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);
    uint32_t values[64] = {0};
    rlReadShaderBuffer(buffer, values, sizeof(values), 0); /* rlReadShaderBuffer 함수를 호출함 */
    rlDisableShader();
    int errors = 0;
    for (unsigned int i = 0; i < 64; i++) /* unsigned int i = 0부터 i < 64 동안 반복함 */
        errors += values[i] != i * i + 17u;
    rlUnloadShaderBuffer(buffer);
    rlUnloadShaderProgram(program); /* rlUnloadShaderProgram 함수를 호출함 */
    printf("GPU COMPUTE: renderer=%s version=%s values=64 errors=%d\n", glGetString(GL_RENDERER),
           glGetString(GL_VERSION), errors);
    return errors ? 1 : 0; /* errors ? 1 : 0 반환 */
}

static uint64_t hash_bytes(uint64_t hash, const void *data, size_t bytes) { /* hash_bytes: 바이트열을 기존 해시에 누적함 */
    const unsigned char *p = data; /* p: 초기값으로 데이터(data) 이용 */
    for (size_t i = 0; i < bytes; i++) {
        hash ^= p[i];
        hash *= UINT64_C(1099511628211); /* 해시(hash): UINT64_C 반환값 곱함 */
    }
    return hash; /* 해시(hash) 반환 */
}
static int reserve(void **memory, int *capacity, int count, size_t stride) { /* reserve 함수의 처리 범위를 정의함 */
    if (count <= *capacity) /* count <= *capacity 조건에 따라 분기함 */
        return 1;
    int next = *capacity ? *capacity * 2 : 128;
    if (next < count) /* next < count 조건에 따라 분기함 */
        next = count;
    if (next > 1000000)
        return 0; /* 0 반환 */
    void *replacement = realloc(*memory, (size_t)next * stride);
    if (!replacement)
        return 0; /* 0 반환 */
    *memory = replacement;
    *capacity = next;
    return 1; /* 1 반환 */
}
static int buffer_reserve(CastleGpu *gpu, GpuBuffer *buffer, size_t bytes) { /* 버퍼 처리를 공간을 확보함 */
    if (bytes <= buffer->bytes) /* bytes <= buffer->bytes 조건에 따라 분기함 */
        return 1;
    if (buffer->id) {
        rlUnloadShaderBuffer(buffer->id); /* rlUnloadShaderBuffer 함수를 호출함 */
        objects--;
        gpu->stats.buffer_bytes -= buffer->bytes; /* gpu->stats.buffer_bytes: buffer의 바이트수(bytes) 뺌 */
    }
    buffer->id = rlLoadShaderBuffer((unsigned int)bytes, NULL, RL_DYNAMIC_COPY);
    buffer->bytes = buffer->id ? bytes : 0; /* buffer의 바이트수(bytes): buffer->id ? bytes : 0 저장 */
    if (buffer->id) {
        objects++;
        gpu->stats.buffer_bytes += bytes; /* gpu->stats.buffer_bytes: 바이트수(bytes) 더함 */
    }
    return buffer->id != 0; /* buffer->id != 0 반환 */
}
static void buffer_free(CastleGpu *gpu, GpuBuffer *buffer) { /* 버퍼 처리를 해제함 */
    if (buffer->id) { /* buffer->id 조건에 따라 분기함 */
        rlUnloadShaderBuffer(buffer->id);
        objects--;
        gpu->stats.buffer_bytes -= buffer->bytes; /* gpu->stats.buffer_bytes: buffer의 바이트수(bytes) 뺌 */
    }
    memset(buffer, 0, sizeof(*buffer)); /* 버퍼(buffer) 메모리를 0으로 채움 */
}
/* 구름용 이음매 없는 잡음 지도: 주기 기울기 잡음의 다중 옥타브 합 네 채널(RGBA 32비트 부동소수).
   R 큰 덩이, G 중간, B 작은 결, A 휘게 하는 장. 셰이더는 서로 다른 크기·비율로 겹쳐 반복을 숨깁니다. */
static uint32_t noise_hash(uint32_t x) { /* 잡음 해시 관련 처리를 수행함 */
    x ^= x >> 16;
    x *= 0x7feb352du; /* 가로좌표(x): 0x7feb352du 곱함 */
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16); /* x ^ (x >> 16) 반환 */
}
static float noise_corner(int x, int y, int period, uint32_t salt, float dx, float dy) { /* 잡음 corner 관련 처리를 수행함 */
    x = ((x % period) + period) % period; /* 가로좌표(x): ((x % period) + period) % period 저장 */
    y = ((y % period) + period) % period;
    float angle = (float)(noise_hash((uint32_t)x * 0x9e3779b9u ^ (uint32_t)y * 0x85ebca6bu ^ salt) & 1023u) *
                  (6.2831853f / 1024.0f); /* float angle의 초기값·계산식을 이어 구성함 */
    return cosf(angle) * dx + sinf(angle) * dy;
}
static float noise_periodic(float x, float y, int period, uint32_t salt) { /* 잡음 periodic 관련 처리를 수행함 */
    int ix = (int)floorf(x), iy = (int)floorf(y);
    float fx = x - ix, fy = y - iy;
    float ux = fx * fx * fx * (fx * (fx * 6 - 15) + 10), uy = fy * fy * fy * (fy * (fy * 6 - 15) + 10); /* ux: 초기값으로 fx * fx * fx * (fx * (fx * 6 - 15) + 10), uy = fy * fy * fy * (fy * (fy *… 이용 */
    float a = noise_corner(ix, iy, period, salt, fx, fy), b = noise_corner(ix + 1, iy, period, salt, fx - 1, fy);
    float c = noise_corner(ix, iy + 1, period, salt, fx, fy - 1),
          d = noise_corner(ix + 1, iy + 1, period, salt, fx - 1, fy - 1); /* d: noise_corner 반환값 저장 */
    float top = a + (b - a) * ux, bottom = c + (d - c) * ux;
    return (top + (bottom - top) * uy) * .72f + .5f; /* (top + (bottom - top) * uy) * .72f + .5f 반환 */
}
static float noise_fbm(float u, float v, int base, int octaves, uint32_t salt) { /* 잡음 fbm 관련 처리를 수행함 */
    float sum = 0, amplitude = .5f, total = 0; /* 합계(sum): 초기값으로 0, amplitude = .5f, total = 0 이용 */
    for (int o = 0; o < octaves; o++) {
        int period = base << o;
        sum += amplitude * noise_periodic(u * period, v * period, period, salt + (uint32_t)o * 977u); /* 합계(sum): amplitude * noise_periodic(u * period, v * period, period, salt + (uint32… 더함 */
        total += amplitude;
        amplitude *= .52f; /* amplitude: .52f 곱함 */
    }
    return sum / total; /* sum / total 반환 */
}
static Texture2D cloud_noise_new(CastleGpu *gpu) { /* 구름 잡음 처리를 생성함 */
    enum { SIZE = 256 }; /* 열거형의 멤버 구성을 정의함 */
    float *pixels = malloc((size_t)SIZE * SIZE * 4 * sizeof(float));
    if (!pixels)
        return (Texture2D){0}; /* (Texture2D){0} 반환 */
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            float u = (x + .5f) / SIZE, v = (y + .5f) / SIZE; /* u: 초기값으로 (x + .5f) / SIZE, v = (y + .5f) / SIZE 이용 */
            float *p = &pixels[(y * SIZE + x) * 4];
            p[0] = noise_fbm(u, v, 4, 5, 0x51a3u);
            p[1] = noise_fbm(u, v, 8, 4, 0x9e2du); /* p[1]: noise_fbm 반환값 저장 */
            p[2] = noise_fbm(u, v, 16, 3, 0x2b7fu);
            p[3] = noise_fbm(u, v, 3, 3, 0x7c11u); /* p[3]: noise_fbm 반환값 저장 */
        }
    Texture2D texture = {0};
    texture.id = rlLoadTexture(pixels, SIZE, SIZE, PIXELFORMAT_UNCOMPRESSED_R32G32B32A32, 1); /* texture의 식별자(id): rlLoadTexture 반환값 저장 */
    free(pixels);
    if (texture.id) {
        texture.width = texture.height = SIZE; /* texture의 너비(width): texture.height = SIZE 저장 */
        texture.mipmaps = 1;
        texture.format = PIXELFORMAT_UNCOMPRESSED_R32G32B32A32;
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR); /* 텍스처의 확대·축소 표본 방식을 설정함 */
        SetTextureWrap(texture, TEXTURE_WRAP_REPEAT);
        objects++;
        gpu->stats.texture_bytes += (size_t)SIZE * SIZE * 16; /* gpu->stats.texture_bytes: (size_t)SIZE * SIZE * 16 더함 */
    }
    return texture; /* 텍스처(texture) 반환 */
}
static Texture2D texture_new(CastleGpu *gpu, int width, int height, int format) { /* 텍스처 처리를 생성함 */
    Texture2D texture = {0}; /* 텍스처(texture): 모든 필드를 0으로 초기화함 */
    texture.id = rlLoadTexture(NULL, width, height, format, 1);
    if (texture.id) {
        texture.width = width; /* texture의 너비(width): 너비(width) 저장 */
        texture.height = height;
        texture.mipmaps = 1;
        texture.format = format; /* texture의 형식(format): 형식(format) 저장 */
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
        SetTextureWrap(texture, TEXTURE_WRAP_CLAMP);
        objects++; /* objects를 1 증가시킴 */
        gpu->stats.texture_bytes += (size_t)width * height * (size_t)GetPixelDataSize(1, 1, format);
    }
    return texture; /* 텍스처(texture) 반환 */
}
static void texture_free(CastleGpu *gpu, Texture2D *texture) { /* 텍스처 처리를 해제함 */
    if (texture->id) { /* texture->id 조건에 따라 분기함 */
        gpu->stats.texture_bytes -=
            (size_t)texture->width * texture->height * (size_t)GetPixelDataSize(1, 1, texture->format);
        rlUnloadTexture(texture->id); /* rlUnloadTexture 함수를 호출함 */
        objects--;
    }
    memset(texture, 0, sizeof(*texture)); /* 텍스처(texture) 메모리를 0으로 채움 */
}
static size_t lines_size(const char *const *lines) { /* 줄목록 크기 관련 처리를 수행함 */
    size_t n = 0; /* n: 초기값으로 0 이용 */
    for (int i = 0; lines[i]; i++)
        n += strlen(lines[i]);
    return n; /* n 반환 */
}
static char *shader_source(const char *const *lines, int shadows) { /* 셰이더 원본 관련 처리를 수행함 */
    size_t bytes = 32 + lines_size(GPU_common_glsl) + lines_size(lines) + /* 바이트수(bytes): 초기값으로 32 + lines_size(GPU_common_glsl) + lines_size(lines) + 이용 */
                   ((shadows & 1) ? lines_size(GPU_shadows_glsl) : 0) +
                   ((shadows & 2) ? lines_size(GPU_terrain_glsl) : 0);
    char *source = malloc(bytes); /* 원본(source): 초기값으로 할당한 메모리 포인터 이용 */
    if (!source)
        return NULL;
    strcpy(source, "#version 430\n"); /* 널 문자를 포함해 문자열을 복사함 */
    const char *const *parts[4] = {GPU_common_glsl, (shadows & 1) ? GPU_shadows_glsl : NULL,
                                   (shadows & 2) ? GPU_terrain_glsl : NULL, lines};
    size_t at = strlen(source); /* at: 초기값으로 문자열 바이트 길이 이용 */
    for (int part = 0; part < 4; part++)
        if (parts[part])
            for (int i = 0; parts[part][i]; i++) { /* int i = 0부터 parts[part][i] 동안 반복함 */
                size_t n = strlen(parts[part][i]);
                memcpy(source + at, parts[part][i], n);
                at += n; /* at: n 더함 */
            }
    source[at] = 0;
    return source; /* 원본(source) 반환 */
}
static unsigned int stage_compile(const char *const *lines, int type, int shadows) {
    char *source = shader_source(lines, shadows); /* 원본(source): 초기값으로 shader_source 반환값 이용 */
    if (!source)
        return 0;
    unsigned int shader = rlCompileShader(source, type); /* 셰이더(shader): 초기값으로 rlCompileShader 반환값 이용 */
    free(source);
    return shader; /* 셰이더(shader) 반환 */
}
static GpuProgram program_compute(const char *const *lines, int shadows) { /* 셰이더프로그램 컴퓨트 관련 처리를 수행함 */
    unsigned int shader = stage_compile(lines, RL_COMPUTE_SHADER, shadows); /* 셰이더(shader): 초기값으로 stage_compile 반환값 이용 */
    unsigned int program = shader ? rlLoadComputeShaderProgram(shader) : 0;
    if (shader)
        glDeleteShader(shader); /* glDeleteShader 함수를 호출함 */
    if (program)
        objects++;
    return (GpuProgram){program}; /* (GpuProgram){program} 반환 */
}
static GpuProgram program_graphics_flags(const char *const *vertex, const char *const *fragment, int flags) { /* 셰이더프로그램 graphics 표식 관련 처리를 수행함 */
    unsigned int vs = stage_compile(vertex, RL_VERTEX_SHADER, 0), /* vs: 초기값으로 stage_compile 반환값 이용 */
                 fs = stage_compile(fragment, RL_FRAGMENT_SHADER, flags);
    unsigned int program = vs && fs ? rlLoadShaderProgram(vs, fs) : 0;
    if (vs) /* vs 조건에 따라 분기함 */
        glDeleteShader(vs);
    if (fs)
        glDeleteShader(fs); /* glDeleteShader 함수를 호출함 */
    if (program)
        objects++;
    return (GpuProgram){program}; /* (GpuProgram){program} 반환 */
}
static GpuProgram program_graphics(const char *const *vertex, const char *const *fragment) { /* 셰이더프로그램 graphics 관련 처리를 수행함 */
    return program_graphics_flags(vertex, fragment, 0); /* program_graphics_flags 반환값 반환 */
}
static void program_free(GpuProgram *program) { /* 셰이더프로그램 처리를 해제함 */
    if (program->id) { /* program->id 조건에 따라 분기함 */
        rlUnloadShaderProgram(program->id);
        objects--;
        program->id = 0; /* program의 식별자(id): 0 저장 */
    }
}
static void uniform_i(GpuProgram p, const char *name, int value) { /* uniform_i: 정수 uniform 값을 GPU 셰이더에 전달함 */
    glUniform1i(glGetUniformLocation(p.id, name), value);
}
static void uniform_f(GpuProgram p, const char *name, float value) { /* uniform_f: 실수 uniform 값을 GPU 셰이더에 전달함 */
    glUniform1f(glGetUniformLocation(p.id, name), value);
}
static void uniform_v2(GpuProgram p, const char *name, float x, float y) { /* uniform_v2: 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
    glUniform2f(glGetUniformLocation(p.id, name), x, y);
}
static void sampler(GpuProgram p, const char *name, Texture2D texture, int slot) { /* sampler: 텍스처를 표본 슬롯과 uniform에 연결함 */
    glActiveTexture((GLenum)(GL_TEXTURE0 + slot));
    glBindTexture(GL_TEXTURE_2D, texture.id);
    uniform_i(p, name, slot); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
}
/* 주 방향광(해 또는 달)의 색·세기와 구름 노을빛 정도입니다. 세기를 주지 않은 실험실 장면은
   예전처럼 고도와 sun_enabled 로 정합니다. */
static float unit_step(float edge0, float edge1, float x) { /* unit 단계 관련 처리를 수행함 */
    float t = fminf(1, fmaxf(0, (x - edge0) / (edge1 - edge0)));
    return t * t * (3 - 2 * t); /* t * t * (3 - 2 * t) 반환 */
}
static float sun_light(const CastleGpuFrame *frame, float color[3], float *warm) { /* sun 광원 관련 처리를 수행함 */
    float intensity = frame->sun_intensity; /* intensity: 초기값으로 frame의 sun_intensity 이용 */
    if (intensity <= 0) {
        int low = frame->sun[3] < 25.0f;
        color[0] = low ? .72f : .70f; /* color[0]: low ? .72f : .70f 저장 */
        color[1] = low ? .49f : .67f;
        color[2] = low ? .30f : .59f;
        intensity = frame->sun_enabled ? 1.0f : 0.0f; /* intensity: frame->sun_enabled ? 1.0f : 0.0f 저장 */
        if (warm)
            *warm = frame->sun_enabled ? 1 - unit_step(12, 26, frame->sun[3]) : 0;
        return intensity; /* intensity 반환 */
    }
    for (int i = 0; i < 3; i++)
        color[i] = frame->sun_color[i]; /* color[i]: frame->sun_color[i] 저장 */
    if (warm)
        *warm = fminf(1, fmaxf(0, (color[0] - color[2] - .11f) / .52f)) * fminf(1, intensity * 3);
    return frame->sun_enabled ? intensity : 0; /* frame->sun_enabled ? intensity : 0 반환 */
}
static void seed_update(CastleGpu *gpu) { /* 시드 처리를 갱신함 */
    int changed = !gpu->seed_valid || gpu->seed_value != gpu->frame.world_seed; /* 변경여부(changed): 초기값으로 !gpu->seed_valid || gpu->seed_value != gpu->frame.world_seed 이용 */
    if (changed) {
        GpuProgram *programs[] = {&gpu->fields,           &gpu->geometry,   &gpu->grass,
                                  &gpu->particles,        &gpu->bins,       &gpu->cache, /* GpuProgram *programs[]의 초기값·계산식을 이어 구성함 */
                                  &gpu->lighting,         &gpu->smoke,      &gpu->terrain_compute,
                                  &gpu->terrain_graphics, &gpu->meadow,     &gpu->contacts,
                                  &gpu->smoke_composite,  &gpu->light_bins, &gpu->fog}; /* GpuProgram *programs[]의 초기값·계산식을 이어 구성함 */
        for (size_t i = 0; i < sizeof(programs) / sizeof(programs[0]); i++) {
            glUseProgram(programs[i]->id);
            glUniform1ui(glGetUniformLocation(programs[i]->id, "uWorldSeed"), gpu->frame.world_seed); /* glUniform1ui 함수를 호출함 */
        }
        gpu->seed_value = gpu->frame.world_seed;
        gpu->seed_valid = 1; /* gpu의 시드 유효성(seed_valid): 1 저장 */
        memset(gpu->page_dirty, 1, sizeof(gpu->page_dirty));
        gpu->static_key = 0; /* gpu의 static 키(static_key): 0 저장 */
    }
    if (changed || gpu->frame.reset_motion) {
        uint32_t zero = 0; /* zero: 초기값으로 0 이용 */
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, gpu->particle_buffer.id);
        glClearBufferData(GL_SHADER_STORAGE_BUFFER, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &zero);
        glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
    }
}
static void timer_start(CastleGpu *gpu, int phase) { /* timer 처리를 시작함 */
    if (phase == 0)
        gpu->timer_frame_ids[gpu->timer_frame] = gpu->stats.frames;
    glBeginQuery(GL_TIME_ELAPSED, gpu->timers[gpu->timer_frame][phase]); /* glBeginQuery 함수를 호출함 */
}
static void timer_end(void) { glEndQuery(GL_TIME_ELAPSED); } /* timer 처리를 종료함 */
static void timer_poll(CastleGpu *gpu) { /* timer_poll 함수의 처리 범위를 정의함 */
    gpu->timer_frame = (gpu->timer_frame + 1) % GPU_TIMER_FRAMES;
    double *times[GPU_TIMER_COUNT] = {&gpu->stats.fields_ms, &gpu->stats.geometry_ms, &gpu->stats.shadows_ms,
                                      &gpu->stats.lighting_ms, &gpu->stats.smoke_ms}; /* double *times[GPU_TIMER_COUNT]의 초기값·계산식을 이어 구성함 */
    if (gpu->stats.frames < GPU_TIMER_FRAMES)
        return;
    for (int i = 0; i < GPU_TIMER_COUNT; i++) { /* int i = 0부터 i < GPU_TIMER_COUNT 동안 반복함 */
        GLint available = 0;
        glGetQueryObjectiv(gpu->timers[gpu->timer_frame][i], GL_QUERY_RESULT_AVAILABLE, &available);
        if (!available) /* 가용량(available) 중 0 또는 널인 값이 있는지 확인함 */
            return;
    }
    for (int i = 0; i < GPU_TIMER_COUNT; i++) { /* int i = 0부터 i < GPU_TIMER_COUNT 동안 반복함 */
        GLuint64 elapsed = 0;
        glGetQueryObjectui64v(gpu->timers[gpu->timer_frame][i], GL_QUERY_RESULT, &elapsed);
        *times[i] = (double)elapsed / 1000000.0; /* *times[i]: (double)elapsed / 1000000.0 저장 */
    }
    gpu->stats.timed_frames++;
    gpu->stats.timed_frame_id = gpu->timer_frame_ids[gpu->timer_frame]; /* gpu->stats.timed_frame_id: gpu->timer_frame_ids[gpu->timer_frame] 저장 */
}
CastleGpu *castle_gpu_create(void) { /* castle GPU 처리를 생성함 */
    char message[192]; /* message[192] 저장 공간을 선언함 */
    if (!castle_gpu_available(message, sizeof(message))) {
        fprintf(stderr, "%s\n", message);
        return NULL; /* 널 포인터 반환 */
    }
    CastleGpu *gpu = calloc(1, sizeof(*gpu));
    if (!gpu) /* gpu 중 0 또는 널인 값이 있는지 확인함 */
        return NULL;
    gpu->stats.software = castle_gpu_device().software;
    gpu->fields = program_compute(GPU_fields_cs, 0); /* gpu의 fields: program_compute 반환값 저장 */
    gpu->geometry = program_graphics(GPU_geometry_vs, GPU_geometry_fs);
    gpu->grass = program_compute(GPU_grass_cs, 0);
    gpu->particles = program_compute(GPU_particles_cs, 0); /* gpu의 입자(particles): program_compute 반환값 저장 */
    gpu->bins = program_compute(GPU_bins_cs, 1);
    gpu->cache = program_compute(GPU_cache_cs, 1);
    gpu->lighting = program_compute(GPU_lighting_cs, 1); /* gpu의 조명(lighting): program_compute 반환값 저장 */
    gpu->smoke = program_graphics(GPU_smoke_vs, GPU_smoke_fs);
    gpu->terrain_compute = program_compute(GPU_terrain_cs, 2);
    gpu->terrain_graphics = program_graphics_flags(GPU_terrain_vs, GPU_terrain_fs, 2); /* gpu의 지형 graphics(terrain_graphics): program_graphics_flags 반환값 저장 */
    gpu->meadow = program_compute(GPU_meadow_cs, 2);
    gpu->smoke_composite = program_compute(GPU_smoke_composite_cs, 0);
    gpu->contacts = program_compute(GPU_contacts_cs, 0); /* gpu의 접점목록(contacts): program_compute 반환값 저장 */
    gpu->light_bins = program_compute(GPU_light_bins_cs, 0);
    gpu->fog = program_compute(GPU_fog_cs, 0);
    if (!gpu->fields.id || !gpu->geometry.id || !gpu->grass.id || !gpu->particles.id || !gpu->bins.id || /* !gpu->fields.id || !gpu->geometry.id || !gpu->grass.id || !gpu->particles.id || !gpu->bins.id || 조건에 따라 분기함 */
        !gpu->cache.id || !gpu->lighting.id || !gpu->smoke.id || !gpu->terrain_compute.id ||
        !gpu->terrain_graphics.id || !gpu->meadow.id || !gpu->smoke_composite.id || !gpu->contacts.id ||
        !gpu->light_bins.id || !gpu->fog.id) { /* if의 조건식에 !gpu->light_bins.id || !gpu->fog.id) { 항목을 결합함 */
        castle_gpu_destroy(gpu);
        return NULL; /* 널 포인터 반환 */
    }
    glGenVertexArrays(1, &gpu->vao);
    if (gpu->vao) /* gpu->vao 조건에 따라 분기함 */
        objects++;
    glGenQueries(GPU_TIMER_COUNT * GPU_TIMER_FRAMES, &gpu->timers[0][0]);
    objects += GPU_TIMER_COUNT * GPU_TIMER_FRAMES; /* objects: GPU_TIMER_COUNT * GPU_TIMER_FRAMES 더함 */
    gpu->wind = texture_new(gpu, 128, 128, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    gpu->waves = texture_new(gpu, 256, 256, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    gpu->cloud_noise = cloud_noise_new(gpu); /* gpu의 구름 잡음(cloud_noise): cloud_noise_new 반환값 저장 */
    SetTextureFilter(gpu->wind, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(gpu->waves, TEXTURE_FILTER_BILINEAR);
    gpu->white = texture_new(gpu, 1, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* gpu의 white: texture_new 반환값 저장 */
    unsigned char white[4] = {255, 255, 255, 255};
    UpdateTexture(gpu->white, white);
    int ready = gpu->vao && gpu->wind.id && gpu->waves.id && gpu->white.id && gpu->cloud_noise.id && /* ready: 초기값으로 gpu->vao && gpu->wind.id && gpu->waves.id && gpu->white.id && gpu->cloud_… 이용 */
                reserve((void **)&gpu->lights, &gpu->light_capacity, 128, sizeof(*gpu->lights));
    ready = ready && buffer_reserve(gpu, &gpu->light_buffer, sizeof(CastleGpuLight) * 128) &&
            buffer_reserve(gpu, &gpu->grass_buffer, GPU_GRASS_LIMIT * sizeof(CastleGpuSprite)); /* 버퍼 처리를 공간을 확보함 (buffer_reserve) */
    ready = ready && buffer_reserve(gpu, &gpu->command_buffer, 16) &&
            buffer_reserve(gpu, &gpu->particle_buffer, GPU_PARTICLES * 48);
    if (!ready) { /* ready 중 0 또는 널인 값이 있는지 확인함 */
        castle_gpu_destroy(gpu);
        return NULL; /* 널 포인터 반환 */
    }
    unsigned char *empty_particles = calloc(GPU_PARTICLES, 48);
    if (!empty_particles) { /* 빈공간 입자(empty_particles) 중 0 또는 널인 값이 있는지 확인함 */
        castle_gpu_destroy(gpu);
        return NULL; /* 널 포인터 반환 */
    }
    rlUpdateShaderBuffer(gpu->particle_buffer.id, empty_particles, GPU_PARTICLES * 48, 0);
    free(empty_particles); /* 빈공간 입자(empty_particles)의 동적 메모리를 해제함 */
    printf("GPU RENDERER: vendor=%s renderer=%s software=%d OpenGL=%s\n", glGetString(GL_VENDOR),
           glGetString(GL_RENDERER), gpu->stats.software, glGetString(GL_VERSION));
    return gpu; /* gpu 반환 */
}
static void targets_free(CastleGpu *gpu) { /* 목표목록 처리를 해제함 */
    for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
        texture_free(gpu, &gpu->gbuffer[i]);
    texture_free(gpu, &gpu->output);
    texture_free(gpu, &gpu->smoke_layer); /* 텍스처 처리를 해제함 (texture_free) */
    if (gpu->smoke_framebuffer) {
        glDeleteFramebuffers(1, &gpu->smoke_framebuffer);
        gpu->smoke_framebuffer = 0; /* gpu의 연기 프레임버퍼(smoke_framebuffer): 0 저장 */
        objects--;
    }
    if (gpu->depth.id) { /* gpu->depth.id 조건에 따라 분기함 */
        rlUnloadTexture(gpu->depth.id);
        gpu->stats.texture_bytes -= (size_t)gpu->depth.width * gpu->depth.height * 4;
        objects--; /* objects--를 1 감소시킴 */
        memset(&gpu->depth, 0, sizeof(gpu->depth));
    }
    if (gpu->framebuffer) { /* gpu->framebuffer 조건에 따라 분기함 */
        glDeleteFramebuffers(1, &gpu->framebuffer);
        gpu->framebuffer = 0;
        objects--; /* objects--를 1 감소시킴 */
    }
    if (gpu->output_framebuffer) {
        glDeleteFramebuffers(1, &gpu->output_framebuffer); /* glDeleteFramebuffers 함수를 호출함 */
        gpu->output_framebuffer = 0;
        objects--; /* objects--를 1 감소시킴 */
    }
}
void castle_gpu_destroy(CastleGpu *gpu) { /* castle GPU 처리를 해제함 */
    if (!gpu)
        return;
    targets_free(gpu); /* 목표목록 처리를 해제함 (targets_free) */
    texture_free(gpu, &gpu->fog_layer);
    texture_free(gpu, &gpu->cloud_noise);
    texture_free(gpu, &gpu->wind); /* 텍스처 처리를 해제함 (texture_free) */
    texture_free(gpu, &gpu->waves);
    texture_free(gpu, &gpu->white);
    texture_free(gpu, &gpu->sun_cache); /* 텍스처 처리를 해제함 (texture_free) */
    texture_free(gpu, &gpu->point_cache);
    texture_free(gpu, &gpu->terrain_fields);
    texture_free(gpu, &gpu->contact_atlas); /* 텍스처 처리를 해제함 (texture_free) */
    texture_free(gpu, &gpu->contact_front);
    GpuBuffer *buffers[32];
    size_t buffer_count = buffer_inventory(gpu, buffers); /* 버퍼 개수(buffer_count): 초기값으로 buffer_inventory 반환값 이용 */
    for (size_t i = 0; i < buffer_count; i++)
        buffer_free(gpu, buffers[i]);
    GpuProgram *programs[] = { /* *programs[]: 배열·구조체 초기 항목을 지정함 */
        &gpu->fields, &gpu->geometry,        &gpu->grass,    &gpu->particles,       &gpu->bins,
        &gpu->cache,  &gpu->lighting,        &gpu->smoke,    &gpu->terrain_compute, &gpu->terrain_graphics,
        &gpu->meadow, &gpu->smoke_composite, &gpu->contacts, &gpu->light_bins,      &gpu->fog}; /* GpuProgram *programs[]의 초기값·계산식을 이어 구성함 */
    for (size_t i = 0; i < sizeof(programs) / sizeof(programs[0]); i++)
        program_free(programs[i]);
    if (gpu->vao) { /* gpu->vao 조건에 따라 분기함 */
        glDeleteVertexArrays(1, &gpu->vao);
        objects--; /* objects--를 1 감소시킴 */
    }
    if (gpu->timers[0][0]) {
        glDeleteQueries(GPU_TIMER_COUNT * GPU_TIMER_FRAMES, &gpu->timers[0][0]); /* glDeleteQueries 함수를 호출함 */
        objects -= GPU_TIMER_COUNT * GPU_TIMER_FRAMES;
    }
    free(gpu->lights); /* gpu의 광원목록(lights)의 동적 메모리를 해제함 */
    free(gpu->water_casters);
    free(gpu->wind_casters);
    free(gpu->light_scratch); /* gpu의 광원 scratch(light_scratch)의 동적 메모리를 해제함 */
    free(gpu->light_keys);
    free(gpu->footprints);
    free(gpu->footprint_cells); /* gpu의 footprint 전체칸수(footprint_cells)의 동적 메모리를 해제함 */
    free(gpu->fog_words);
    free(gpu->sprites);
    free(gpu->casters); /* gpu의 차폐체목록(casters)의 동적 메모리를 해제함 */
    free(gpu->emitters);
    free(gpu->batches);
    free(gpu->terrain); /* gpu의 지형(terrain)의 동적 메모리를 해제함 */
    free(gpu->terrain_words);
    free(gpu->valid_chunks);
    free(gpu->page_table); /* gpu의 페이지 table(page_table)의 동적 메모리를 해제함 */
    free(gpu->owner_table);
    free(gpu); /* gpu의 동적 메모리를 해제함 */
}
static int targets_resize(CastleGpu *gpu, int width, int height) { /* 목표목록 처리를 크기를 맞춤 */
    if (width == gpu->width && height == gpu->height) /* width == gpu->width && height == gpu->height 조건에 따라 분기함 */
        return 1;
    targets_free(gpu);
    gpu->width = width; /* gpu의 너비(width): 너비(width) 저장 */
    gpu->height = height;
    for (int i = 0; i < 4; i++)
        gpu->gbuffer[i] = /* for의 조건식에 gpu->gbuffer[i] = 항목을 결합함 */
            texture_new(gpu, width, height,
                        i == 1 ? PIXELFORMAT_UNCOMPRESSED_R16G16B16A16 : PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    gpu->output = texture_new(gpu, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* gpu의 출력(output): texture_new 반환값 저장 */
    gpu->smoke_layer = texture_new(gpu, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    gpu->depth = (Texture2D){rlLoadTextureDepth(width, height, false), width, height, 1, 0};
    if (gpu->depth.id) { /* gpu->depth.id 조건에 따라 분기함 */
        objects++;
        gpu->stats.texture_bytes += (size_t)width * height * 4; /* gpu->stats.texture_bytes: (size_t)width * height * 4 더함 */
    }
    glGenFramebuffers(1, &gpu->framebuffer);
    if (gpu->framebuffer) /* gpu->framebuffer 조건에 따라 분기함 */
        objects++;
    glBindFramebuffer(GL_FRAMEBUFFER, gpu->framebuffer);
    for (int i = 0; i < 4; i++) /* int i = 0부터 i < 4 동안 반복함 */
        glFramebufferTexture2D(GL_FRAMEBUFFER, (GLenum)(GL_COLOR_ATTACHMENT0 + i), GL_TEXTURE_2D,
                               gpu->gbuffer[i].id, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, gpu->depth.id, 0); /* glFramebufferTexture2D 함수를 호출함 */
    const GLenum attachments[4] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2,
                                   GL_COLOR_ATTACHMENT3};
    glDrawBuffers(4, attachments); /* glDrawBuffers 함수를 호출함 */
    int okay = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenFramebuffers(1, &gpu->output_framebuffer);
    if (gpu->output_framebuffer) /* gpu->output_framebuffer 조건에 따라 분기함 */
        objects++;
    glBindFramebuffer(GL_FRAMEBUFFER, gpu->output_framebuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gpu->output.id, 0); /* glFramebufferTexture2D 함수를 호출함 */
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    okay = okay && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glGenFramebuffers(1, &gpu->smoke_framebuffer); /* glGenFramebuffers 함수를 호출함 */
    if (gpu->smoke_framebuffer)
        objects++;
    glBindFramebuffer(GL_FRAMEBUFFER, gpu->smoke_framebuffer); /* 그리기 또는 읽기용 프레임버퍼를 선택함 */
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gpu->smoke_layer.id, 0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    okay = okay && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE; /* okay: okay && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLE… 저장 */
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return okay; /* okay 반환 */
}
static int world_resize(CastleGpu *gpu, int width, int height) { /* 크기조정 관련 처리를 수행함 */
    if (width == gpu->world_width && height == gpu->world_height) /* width == gpu->world_width && height == gpu->world_height 조건에 따라 분기함 */
        return 1;
    texture_free(gpu, &gpu->sun_cache);
    texture_free(gpu, &gpu->point_cache); /* 텍스처 처리를 해제함 (texture_free) */
    free(gpu->valid_chunks);
    gpu->valid_chunks = NULL;
    gpu->world_width = width; /* gpu의 월드 너비(world_width): 너비(width) 저장 */
    gpu->world_height = height;
    gpu->chunks_x = (width + GPU_CHUNK - 1) / GPU_CHUNK;
    gpu->chunks_y = (height + GPU_CHUNK - 1) / GPU_CHUNK; /* gpu의 chunks 세로좌표(chunks_y): (height + GPU_CHUNK - 1) / GPU_CHUNK 저장 */
    gpu->valid_chunks = calloc((size_t)gpu->chunks_x * gpu->chunks_y, 1);
    gpu->sun_cache = texture_new(gpu, width, height, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
    gpu->point_cache = texture_new(gpu, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* gpu의 점 캐시(point_cache): texture_new 반환값 저장 */
    gpu->static_key = 0;
    return gpu->valid_chunks && gpu->sun_cache.id && gpu->point_cache.id; /* gpu->valid_chunks && gpu->sun_cache.id && gpu->point_cache.id 반환 */
}
int castle_gpu_begin(CastleGpu *gpu, const CastleGpuFrame *frame) { /* castle GPU 처리를 시작함 */
    if (!gpu || frame->width < 1 || frame->height < 1 || frame->map_width < 1 || frame->map_height < 1) /* !gpu || frame->width < 1 || frame->height < 1 || frame->map_width < 1 || frame->map_height < 1 조건에 따라 분기함 */
        return 0;
    gpu->frame = *frame;
    if (frame->pixel_scale > 0) { /* frame->pixel_scale > 0 조건에 따라 분기함 */
        CastleGpuViewport v = castle_gpu_viewport(frame);
        gpu->frame.origin[0] = v.origin.x;
        gpu->frame.origin[1] = v.origin.y; /* gpu->frame.origin[1]: v.origin.y 저장 */
        gpu->frame.scale = 1;
    }
    gpu->sprite_count = 0; /* gpu의 스프라이트 개수(sprite_count): 0 저장 */
    gpu->caster_count = 0;
    gpu->emitter_count = 0;
    gpu->footprint_count = 0; /* gpu의 footprint 개수(footprint_count): 0 저장 */
    gpu->batch_count = 0;
    gpu->light_count = 0;
    gpu->failed = 0; /* gpu의 failed: 0 저장 */
    return 1;
}
int castle_gpu_sprite(CastleGpu *gpu, Texture2D texture, Texture2D normal, Texture2D surface, /* castle GPU 스프라이트 관련 처리를 수행함 */
                      const CastleGpuSprite *sprite) {
    if (!gpu || !texture.id)
        return 0; /* 0 반환 */
    if (gpu->frame.natural && (sprite->tags[2] & 2u) == 0 &&
        (sprite->tags[1] == GPU_MATERIAL_GRASS || sprite->tags[1] == GPU_MATERIAL_ROAD ||
         sprite->tags[1] == GPU_MATERIAL_WATER)) /* if의 조건식에 sprite->tags[1] == GPU_MATERIAL_WATER)) 항목을 결합함 */
        return 1;
    if (!reserve((void **)&gpu->sprites, &gpu->sprite_capacity, gpu->sprite_count + 1, sizeof(*sprite))) {
        gpu->failed = 1; /* gpu의 failed: 1 저장 */
        return 0;
    }
    GpuBatch *batch = gpu->batch_count ? &gpu->batches[gpu->batch_count - 1] : NULL; /* batch: 초기값으로 gpu->batch_count ? &gpu->batches[gpu->batch_count - 1] : NULL 이용 */
    if (!batch || batch->texture.id != texture.id || batch->normal.id != normal.id ||
        batch->surface.id != surface.id || batch->color_only != ((sprite->tags[2]&128u)!=0)) {
        if (!reserve((void **)&gpu->batches, &gpu->batch_capacity, gpu->batch_count + 1, sizeof(*batch))) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
            gpu->failed = 1;
            return 0; /* 0 반환 */
        }
        batch = &gpu->batches[gpu->batch_count++];
        *batch = (GpuBatch){texture, normal, surface, gpu->sprite_count, 0, (sprite->tags[2]&128u)!=0}; /* batch: (GpuBatch){texture, normal, surface, gpu->sprite_count, 0, (sprite->tags[… 저장 */
    }
    CastleGpuSprite copy = *sprite;
    if (gpu->frame.pixel_scale > 0) { /* gpu->frame.pixel_scale > 0 조건에 따라 분기함 */
        float center = copy.destination[0] + copy.destination[2] * .5f;
        copy.destination[0] += floorf(center + .5f) - center;
        copy.destination[1] += floorf(copy.shape[0] + .5f) - copy.shape[0]; /* copy.destination[1]: floorf(copy.shape[0] + .5f) - copy.shape[0] 더함 */
        copy.shape[0] = floorf(copy.shape[0] + .5f);
    }
    gpu->sprites[gpu->sprite_count++] = copy; /* gpu->sprites[gpu->sprite_count++]: 복사(copy) 저장 */
    batch->count++;
    return 1; /* 1 반환 */
}
int castle_gpu_caster(CastleGpu *gpu, const CastleGpuCaster *caster) { /* castle GPU 차폐체 관련 처리를 수행함 */
    if (!gpu || /* !gpu || 조건에 따라 분기함 */
        !reserve((void **)&gpu->casters, &gpu->caster_capacity, gpu->caster_count + 1, sizeof(*caster))) {
        if (gpu)
            gpu->failed = 1; /* gpu의 failed: 1 저장 */
        return 0;
    }
    gpu->casters[gpu->caster_count++] = *caster; /* gpu->casters[gpu->caster_count++]: 차폐체(caster) 저장 */
    return 1;
}
int castle_gpu_light(CastleGpu *gpu, const CastleGpuLight *light) { /* castle GPU 광원 관련 처리를 수행함 */
    if (!gpu || !light || gpu->light_count >= 0xffffff ||
        !reserve((void **)&gpu->lights, &gpu->light_capacity, gpu->light_count + 1, sizeof(*light))) {
        if (gpu) /* gpu 조건에 따라 분기함 */
            gpu->failed = 1;
        return 0; /* 0 반환 */
    }
    gpu->lights[gpu->light_count++] = *light;
    return 1; /* 1 반환 */
}
/* 받침 칸 목록을 받침이 바뀐 프레임에만 다시 만들어 올립니다. 받침 영향(사각형 ±12화소, 문 앞 포함)이
   닿는 모든 칸에 번호를 넣습니다. */
static int footprint_cells_update(CastleGpu *gpu) { /* footprint 전체칸수 처리를 갱신함 */
    int width = gpu->frame.map_width, height = gpu->frame.map_height;
    if (width <= 0 || height <= 0) /* width <= 0 || height <= 0 조건에 따라 분기함 */
        return 1;
    uint64_t key = hash_bytes(UINT64_C(1469598103934665603), &width, sizeof(width));
    key = hash_bytes(key, &height, sizeof(height)); /* 키(key): 바이트열을 누적한 해시 저장 */
    key = hash_bytes(key, gpu->footprints, (size_t)gpu->footprint_count * sizeof(*gpu->footprints));
    size_t cells = (size_t)width * (size_t)height;
    if (key == gpu->footprint_key && cells == gpu->footprint_cell_count && gpu->footprint_cell_buffer.id) /* key == gpu->footprint_key && cells == gpu->footprint_cell_count && gpu->footprint_cell_buffer.id 조건에 따라 분기함 */
        return 1;
    if (cells != gpu->footprint_cell_count) {
        uint32_t *grid = realloc(gpu->footprint_cells, cells * 4 * sizeof(*grid)); /* 격자(grid): 초기값으로 크기를 바꾼 메모리 포인터 이용 */
        if (!grid)
            return 0;
        gpu->footprint_cells = grid; /* gpu의 footprint 전체칸수(footprint_cells): 격자(grid) 저장 */
        gpu->footprint_cell_count = cells;
    }
    memset(gpu->footprint_cells, 0, cells * 4 * sizeof(*gpu->footprint_cells)); /* gpu의 footprint 전체칸수(footprint_cells) 메모리를 0으로 채움 */
    for (int i = 0; i < gpu->footprint_count; i++) {
        const float *r = gpu->footprints[i].rect;
        int x0 = (int)floorf((r[0] - 13) / 16), y0 = (int)floorf((r[1] - 13) / 16); /* x0: 초기값으로 정수 방향으로 내린 값 이용 */
        int x1 = (int)floorf((r[0] + r[2] + 13) / 16), y1 = (int)floorf((r[1] + r[3] + 13) / 16);
        if (x0 < 0)
            x0 = 0; /* x0: 0 저장 */
        if (y0 < 0)
            y0 = 0;
        if (x1 >= width) /* x1 >= width 조건에 따라 분기함 */
            x1 = width - 1;
        if (y1 >= height)
            y1 = height - 1; /* y1: height - 1 저장 */
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                uint32_t *entry = &gpu->footprint_cells[((size_t)y * (size_t)width + (size_t)x) * 4]; /* entry: 초기값으로 &gpu->footprint_cells[((size_t)y * (size_t)width + (size_t)x) * 4] 이용 */
                if (entry[0] < 3)
                    entry[1 + entry[0]] = (uint32_t)i;
                entry[0]++; /* entry[0]를 1 증가시킴 */
            }
    }
    if (!buffer_reserve(gpu, &gpu->footprint_cell_buffer, cells * 4 * sizeof(uint32_t))) /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return 0;
    rlUpdateShaderBuffer(gpu->footprint_cell_buffer.id, gpu->footprint_cells,
                         (unsigned int)(cells * 4 * sizeof(uint32_t)), 0); /* rlUpdateShaderBuffer 호출의 후속 인자를 지정함: (unsigned int)(cells * 4 * sizeof(uint32_t)), 0) */
    gpu->footprint_key = key;
    return 1; /* 1 반환 */
}
int castle_gpu_footprint(CastleGpu *gpu, const CastleGpuFootprint *footprint) { /* castle_gpu_footprint 함수의 처리 범위를 정의함 */
    if (!gpu || !footprint || /* !gpu || !footprint || 조건에 따라 분기함 */
        !reserve((void **)&gpu->footprints, &gpu->footprint_capacity, gpu->footprint_count + 1,
                 sizeof(*footprint))) {
        if (gpu) /* gpu 조건에 따라 분기함 */
            gpu->failed = 1;
        return 0; /* 0 반환 */
    }
    gpu->footprints[gpu->footprint_count++] = *footprint;
    return 1; /* 1 반환 */
}
int castle_gpu_emitter(CastleGpu *gpu, const CastleGpuEmitter *emitter) { /* castle_gpu_emitter 함수의 처리 범위를 정의함 */
    if (!gpu || /* !gpu || 조건에 따라 분기함 */
        !reserve((void **)&gpu->emitters, &gpu->emitter_capacity, gpu->emitter_count + 1, sizeof(*emitter))) {
        if (gpu)
            gpu->failed = 1; /* gpu의 failed: 1 저장 */
        return 0;
    }
    gpu->emitters[gpu->emitter_count++] = *emitter; /* gpu->emitters[gpu->emitter_count++]: emitter 저장 */
    return 1;
}
void castle_gpu_terrain(CastleGpu *gpu, const unsigned char *cells, int width, int height) { /* castle GPU 지형 관련 처리를 수행함 */
    castle_gpu_terrain_layers(gpu, cells, NULL, width, height);
}
/* extra는 지형 칸 단어의 8~15비트에 들어가는 보조 표식(예: 건물 근처)입니다. */
void castle_gpu_terrain_layers(CastleGpu *gpu, const unsigned char *cells, const unsigned char *extra, int width, /* castle GPU 지형 layers 관련 처리를 수행함 */
                               int height) {
    if (!gpu || !cells || width < 1 || height < 1) /* !gpu || !cells || width < 1 || height < 1 조건에 따라 분기함 */
        return;
    size_t bytes = (size_t)width * height;
    uint64_t key = hash_bytes(UINT64_C(1469598103934665603), cells, bytes); /* 키(key): 초기값으로 바이트열을 누적한 해시 이용 */
    if (extra)
        key = hash_bytes(key, extra, bytes);
    if (key == gpu->terrain_key && bytes == gpu->terrain_bytes) /* key == gpu->terrain_key && bytes == gpu->terrain_bytes 조건에 따라 분기함 */
        return;
    if (bytes != gpu->terrain_bytes) {
        memset(gpu->page_dirty, 1, sizeof(gpu->page_dirty)); /* gpu의 페이지 갱신필요(page_dirty) 메모리를 1으로 채움 */
        unsigned char *replacement = malloc(bytes);
        unsigned int *words = calloc(bytes, sizeof(*words));
        if (!replacement || !words) { /* replacement·words 중 0 또는 널인 값이 있는지 확인함 */
            free(replacement);
            free(words);
            gpu->failed = 1; /* gpu의 failed: 1 저장 */
            return;
        }
        free(gpu->terrain); /* gpu의 지형(terrain)의 동적 메모리를 해제함 */
        free(gpu->terrain_words);
        gpu->terrain = replacement;
        gpu->terrain_words = words; /* gpu의 지형 words(terrain_words): words 저장 */
        gpu->terrain_bytes = bytes;
    } else if (gpu->page_table) {
        for (size_t i = 0; i < bytes; i++) { /* size_t i = 0부터 i < bytes 동안 반복함 */
            unsigned int word = cells[i] | (extra ? (unsigned int)extra[i] << 8 : 0u);
            if (gpu->terrain_words[i] == word)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int x = (int)(i % (size_t)width) * 16, y = (int)(i / (size_t)width) * 16;
            for (int page = 0; page < gpu->page_side * gpu->page_side; page++) {
                int page_key = gpu->page_keys[page] - 1; /* 페이지 키(page_key): 초기값으로 gpu->page_keys[page] - 1 이용 */
                if (page_key < 0)
                    continue;
                int px = page_key % gpu->page_columns * GPU_CHUNK, /* px: 초기값으로 page_key % gpu->page_columns * GPU_CHUNK 이용 */
                    py = page_key / gpu->page_columns * GPU_CHUNK;
                if (x + 16 >= px - 32 && x <= px + GPU_CHUNK + 32 && y + 16 >= py - 32 &&
                    y <= py + GPU_CHUNK + 32) /* if의 조건식에 y <= py + GPU_CHUNK + 32) 항목을 결합함 */
                    gpu->page_dirty[page] = 1; /* gpu->page_dirty[page]: 1 저장 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    memcpy(gpu->terrain, cells, bytes);
    for (size_t i = 0; i < bytes; i++)
        gpu->terrain_words[i] = cells[i] | (extra ? (unsigned int)extra[i] << 8 : 0u); /* gpu->terrain_words[i]: cells[i] | (extra ? (unsigned int)extra[i] << 8 : 0u) 저장 */
    if (!buffer_reserve(gpu, &gpu->terrain_buffer, bytes * sizeof(unsigned int))) {
        gpu->failed = 1;
        return; /* 현재 함수 처리를 끝냄 */
    }
    rlUpdateShaderBuffer(gpu->terrain_buffer.id, gpu->terrain_words,
                         (unsigned int)(bytes * sizeof(unsigned int)), 0); /* rlUpdateShaderBuffer 호출의 후속 인자를 지정함: (unsigned int)(bytes * sizeof(unsigned int)), 0) */
    gpu->terrain_key = key;
}
static void terrain_uniforms(CastleGpu *gpu, GpuProgram program) { /* 지형 uniforms 관련 처리를 수행함 */
    glUseProgram(program.id);
    rlBindShaderBuffer(gpu->terrain_buffer.id, 3);
    rlBindShaderBuffer(gpu->page_buffer.id, 4); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
    glUniform2i(glGetUniformLocation(program.id, "uMapCells"), gpu->frame.map_width, gpu->frame.map_height);
    glUniform2i(glGetUniformLocation(program.id, "uFieldChunks"), gpu->page_columns, gpu->page_rows);
    uniform_i(program, "uPageSide", gpu->page_side); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    sampler(program, "uTerrainFields", gpu->terrain_fields, 5);
}
static int terrain_update(CastleGpu *gpu) { /* 지형 처리를 갱신함 */
    int columns = (gpu->world_width + 127) / 128, rows = (gpu->world_height + 127) / 128;
    float right = gpu->frame.origin[0] + gpu->width / gpu->frame.scale;
    float bottom = gpu->frame.origin[1] + gpu->height / gpu->frame.scale; /* 하단(bottom): 초기값으로 gpu->frame.origin[1] + gpu->height / gpu->frame.scale 이용 */
    int x0 = (int)fmaxf(0, floorf((gpu->frame.origin[0] - 24) / 128));
    int y0 = (int)fmaxf(0, floorf((gpu->frame.origin[1] - 24) / 128));
    int x1 = (int)fminf((float)columns - 1, floorf((right + 24) / 128)); /* x1: 초기값으로 (float)columns - 1·floorf((right + 24) / 128) 중 작은 값 이용 */
    int y1 = (int)fminf((float)rows - 1, floorf((bottom + 24) / 128));
    /* 멀리 본 화면(1배율)에서도 보이는 청크가 모두 아틀라스에 들어가도록 한 변을 8→16→24→32칸으로
       늘립니다. 넘치면 화면 지형을 매 화소 다시 계산해야 해서 멀리 볼 때 크게 느려졌습니다.
       줄이지는 않아 확대·축소를 오갈 때 다시 계산하지 않습니다. */
    int needed = (x1 >= x0 && y1 >= y0) ? (x1 - x0 + 1) * (y1 - y0 + 1) : 0, side = gpu->page_side;
    if (side < 8)
        side = 8; /* side: 8 저장 */
    while (side < GPU_PAGE_SIDE_LIMIT && side * side < needed)
        side += 8;
    if (columns != gpu->page_columns || rows != gpu->page_rows || side != gpu->page_side) { /* columns != gpu->page_columns || rows != gpu->page_rows || side != gpu->page_side 조건에 따라 분기함 */
        uint32_t *table = calloc((size_t)columns * rows, sizeof(*table));
        if (!table)
            return 0; /* 0 반환 */
        free(gpu->page_table);
        gpu->page_table = table;
        gpu->page_columns = columns; /* gpu의 페이지 열수(page_columns): 열수(columns) 저장 */
        gpu->page_rows = rows;
        memset(gpu->page_keys, 0, sizeof(gpu->page_keys));
        memset(gpu->page_used, 0, sizeof(gpu->page_used)); /* gpu의 페이지 사용량(page_used) 메모리를 0으로 채움 */
        memset(gpu->page_dirty, 1, sizeof(gpu->page_dirty));
        if (side != gpu->page_side)
            texture_free(gpu, &gpu->terrain_fields); /* 텍스처 처리를 해제함 (texture_free) */
        gpu->page_side = side;
    }
    int capacity = side * side; /* 용량(capacity): 초기값으로 side * side 이용 */
    if (!gpu->terrain_fields.id)
        gpu->terrain_fields = texture_new(gpu, side * GPU_CHUNK, side * GPU_CHUNK, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16);
    if (!gpu->terrain_fields.id || /* !gpu->terrain_fields.id || 조건에 따라 분기함 */
        !buffer_reserve(gpu, &gpu->page_buffer, (size_t)columns * rows * sizeof(uint32_t)))
        return 0;
    terrain_uniforms(gpu, gpu->terrain_compute); /* 지형 uniforms 처리에 terrain_uniforms 함수를 이용함 */
    rlBindImageTexture(gpu->terrain_fields.id, 0, gpu->terrain_fields.format, false);
    int cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, selected = 0;
    uint64_t stamp = gpu->stats.frames + 1; /* stamp: 초기값으로 gpu->stats.frames + 1 이용 */
    /* 가까운 청크를 먼저 고정해 아틀라스 한도를 넘는 화면(아주 큰 해상도)에서도 가운데를 지킵니다. */
    for (int ring = 0; ring <= columns + rows && selected < capacity; ring++)
        for (int y = y0; y <= y1 && selected < capacity; y++)
            for (int x = x0; x <= x1 && selected < capacity; x++) { /* int x = x0부터 x <= x1 && selected < capacity 동안 반복함 */
                if (abs(x - cx) > ring || abs(y - cy) > ring || (abs(x - cx) != ring && abs(y - cy) != ring))
                    continue;
                int key = y * columns + x, slot = (int)gpu->page_table[key] - 1; /* 키(key): 초기값으로 y * columns + x, slot = (int)gpu->page_table[key] - 1 이용 */
                if (slot < 0) {
                    uint64_t oldest = UINT64_MAX;
                    for (int i = 0; i < capacity; i++) /* int i = 0부터 i < capacity 동안 반복함 */
                        if (gpu->page_used[i] < oldest) {
                            oldest = gpu->page_used[i];
                            slot = i; /* 슬롯(slot): i 저장 */
                        }
                    if (gpu->page_keys[slot])
                        gpu->page_table[gpu->page_keys[slot] - 1] = 0; /* gpu->page_table[gpu->page_keys[slot] - 1]: 0 저장 */
                    gpu->page_keys[slot] = key + 1;
                    gpu->page_table[key] = (uint32_t)slot + 1;
                    gpu->page_dirty[slot] = 1; /* gpu->page_dirty[slot]: 1 저장 */
                }
                gpu->page_used[slot] = stamp;
                selected++; /* 선택값(selected)를 1 증가시킴 */
                if (!gpu->page_dirty[slot])
                    continue;
                glUniform2i(glGetUniformLocation(gpu->terrain_compute.id, "uChunk"), x, y); /* glUniform2i 함수를 호출함 */
                glUniform2i(glGetUniformLocation(gpu->terrain_compute.id, "uPageOffset"), slot % side * GPU_CHUNK,
                            slot / side * GPU_CHUNK);
                rlComputeShaderDispatch(GPU_CHUNK / 8, GPU_CHUNK / 8, 1); /* rlComputeShaderDispatch 함수를 호출함 */
                gpu->page_dirty[slot] = 0;
            }
    rlUpdateShaderBuffer(gpu->page_buffer.id, gpu->page_table, /* rlUpdateShaderBuffer 함수를 호출함 */
                         (unsigned int)((size_t)columns * rows * sizeof(uint32_t)), 0);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT |
                    GL_SHADER_STORAGE_BARRIER_BIT); /* glMemoryBarrier 호출의 후속 인자를 지정함: GL_SHADER_STORAGE_BARRIER_BIT) */
    return 1;
}
static int contacts_update(CastleGpu *gpu) { /* 접점목록 처리를 갱신함 */
    if (!gpu->contact_policy.id)
        return 1;
    if (!gpu->contact_atlas.id) /* !gpu->contact_atlas.id 조건에 따라 분기함 */
        gpu->contact_atlas = texture_new(gpu, 4096, 4096, PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
    if (!gpu->contact_front.id)
        gpu->contact_front = texture_new(gpu, 256, 512, PIXELFORMAT_UNCOMPRESSED_R16G16B16A16); /* gpu의 접점 front(contact_front): texture_new 반환값 저장 */
    if (!gpu->contact_atlas.id || !gpu->contact_front.id ||
        !buffer_reserve(gpu, &gpu->contact_columns, 257 * 2 * sizeof(float)))
        return 0; /* 0 반환 */
    int capacity = 16;
    while (capacity < gpu->sprite_count * 2)
        capacity *= 2; /* 용량(capacity): 2 곱함 */
    if (capacity > gpu->owner_capacity) {
        GpuOwnerEntry *table = realloc(gpu->owner_table, (size_t)capacity * sizeof(*table));
        if (!table) /* table 중 0 또는 널인 값이 있는지 확인함 */
            return 0;
        gpu->owner_table = table;
        gpu->owner_capacity = capacity; /* gpu의 owner 용량(owner_capacity): 용량(capacity) 저장 */
    }
    memset(gpu->owner_table, 0, (size_t)gpu->owner_capacity * sizeof(*gpu->owner_table));
    GpuProgram p = gpu->contacts; /* p: 초기값으로 gpu의 접점목록(contacts) 이용 */
    glUseProgram(p.id);
    rlBindShaderBuffer(gpu->contact_columns.id, 0);
    rlBindImageTexture(gpu->contact_atlas.id, 0, gpu->contact_atlas.format, false); /* rlBindImageTexture 함수를 호출함 */
    rlBindImageTexture(gpu->contact_front.id, 1, gpu->contact_front.format, false);
    sampler(p, "uContactPolicy", gpu->contact_policy, 1);
    for (int batch_index = 0; batch_index < gpu->batch_count; batch_index++) { /* int batch_index = 0부터 batch_index < gpu->batch_count 동안 반복함 */
        GpuBatch *batch = &gpu->batches[batch_index];
        for (int i = batch->first; i < batch->first + batch->count; i++) {
            CastleGpuSprite *s = &gpu->sprites[i]; /* s: 초기값으로 &gpu->sprites[i] 이용 */
            uint32_t owner = s->tags[0], kind = s->tags[1];
            if (!owner || (kind != 1 && kind != 2 && kind != 3 && kind != 6))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            float source[4];
            memcpy(source, s->source, sizeof(source));
            if (source[2] < 0) { /* source[2] < 0 조건에 따라 분기함 */
                source[0] += source[2];
                source[2] = -source[2]; /* source[2]: -source[2] 저장 */
            }
            uint64_t key =
                hash_bytes(UINT64_C(1469598103934665603), &batch->texture.id, sizeof(unsigned int)); /* 바이트열을 기존 해시에 누적함 */
            key = hash_bytes(key, source, sizeof(source));
            key = hash_bytes(key, &kind, sizeof(kind));
            if (!key) /* 키(key) 중 0 또는 널인 값이 있는지 확인함 */
                key = 1;
            int slot = -1, free_slot = -1;
            uint64_t oldest = UINT64_MAX; /* oldest: 초기값으로 uint64 최댓값(UINT64_MAX) 이용 */
            for (int entry = 0; entry < 512; entry++) {
                if (gpu->contact_entries[entry].key == key) {
                    slot = entry; /* 슬롯(slot): entry 저장 */
                    break;
                }
                if (gpu->contact_entries[entry].used < oldest) { /* gpu->contact_entries[entry].used < oldest 조건에 따라 분기함 */
                    oldest = gpu->contact_entries[entry].used;
                    free_slot = entry; /* 해제 슬롯(free_slot): entry 저장 */
                }
            }
            if (slot < 0) { /* slot < 0 조건에 따라 분기함 */
                if (free_slot < 0 || oldest == gpu->stats.frames + 1)
                    continue;
                slot = free_slot; /* 슬롯(slot): 해제 슬롯(free_slot) 저장 */
                gpu->contact_entries[slot].key = key;
                gpu->contact_entries[slot].revision = ++gpu->contact_revision;
                sampler(p, "uSourceTexture", batch->texture, 0); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
                glUniform4fv(glGetUniformLocation(p.id, "uSource"), 1, source);
                uniform_i(p, "uKind", (int)kind);
                glUniform2i(glGetUniformLocation(p.id, "uPage"), slot % 16 * 256, slot / 16 * 128); /* glUniform2i 함수를 호출함 */
                for (int pass = 0; pass < 3; pass++) {
                    uniform_i(p, "uPass", pass);
                    rlComputeShaderDispatch(pass == 2 ? 512 : pass == 1 ? 1 : 4, 1, 1); /* rlComputeShaderDispatch 함수를 호출함 */
                    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_SHADER_IMAGE_ACCESS_BARRIER_BIT |
                                    GL_TEXTURE_FETCH_BARRIER_BIT); /* glMemoryBarrier 호출의 후속 인자를 지정함: GL_TEXTURE_FETCH_BARRIER_BIT) */
                }
            }
            gpu->contact_entries[slot].used = gpu->stats.frames + 1; /* gpu->contact_entries[slot].used: gpu->stats.frames + 1 저장 */
            s->contact_profile[0] = (float)(slot + 1);
            s->contact_profile[1] = s->source[2] < 0 ? 1.0f : 0.0f;
            s->contact_profile[2] = 2; /* s->contact_profile[2]: 2 저장 */
            s->contact_profile[3] = (float)gpu->contact_entries[slot].revision;
            unsigned int index = (owner * 2654435761u) & (unsigned int)(gpu->owner_capacity - 1);
            while (gpu->owner_table[index].owner && gpu->owner_table[index].owner != owner) /* gpu->owner_table[index].owner && gpu->owner_table[index].owner != owner인 동안 반복함 */
                index = (index + 1) & (unsigned int)(gpu->owner_capacity - 1);
            GpuOwnerEntry *entry = &gpu->owner_table[index];
            if (entry->owner) { /* entry->owner 조건에 따라 분기함 */
                CastleGpuSprite *previous = &gpu->sprites[entry->sprite];
                if (previous->destination[2] * previous->destination[3] >
                    s->destination[2] * s->destination[3]) /* if의 조건식에 s->destination[2] * s->destination[3]) 항목을 결합함 */
                    continue;
            }
            *entry = (GpuOwnerEntry){owner, i}; /* entry: (GpuOwnerEntry){owner, i} 저장 */
        }
    }
    for (int i = 0; i < gpu->caster_count; i++) { /* int i = 0부터 i < gpu->caster_count 동안 반복함 */
        CastleGpuCaster *c = &gpu->casters[i];
        unsigned int index = (c->tags[0] * 2654435761u) & (unsigned int)(gpu->owner_capacity - 1);
        while (gpu->owner_table[index].owner && gpu->owner_table[index].owner != c->tags[0]) /* gpu->owner_table[index].owner && gpu->owner_table[index].owner != c->tags[0]인 동안 반복함 */
            index = (index + 1) & (unsigned int)(gpu->owner_capacity - 1);
        if (!gpu->owner_table[index].owner)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int elevated = c->center[2] - c->extent[2] > 1.0f;
        if (c->tags[2] == 2 || (elevated && c->tags[2] != 1)) {
            c->tags[3] &= ~1u; /* c->tags[3]: ~1u 공통 비트를 남김 */
            continue;
        }
        CastleGpuSprite *s = &gpu->sprites[gpu->owner_table[index].sprite]; /* s: 초기값으로 &gpu->sprites[gpu->owner_table[index].sprite] 이용 */
        memcpy(c->contact_profile, s->contact_profile, sizeof(c->contact_profile));
        c->contact[0] = s->destination[0] + s->destination[2] * .5f;
        c->contact[1] = s->destination[1] + s->destination[3]; /* c->contact[1]: s->destination[1] + s->destination[3] 저장 */
        c->contact[2] = c->contact[3] = s->destination[2] / 64.0f;
        if (elevated) {
            c->contact_profile[2] = 0; /* c->contact_profile[2]: 0 저장 */
            c->tags[3] &= ~1u;
        } else
            c->tags[3] |= 1u; /* c->tags[3]: 1u 비트 표식을 합침 */
    }
    return 1; /* 1 반환 */
}
/* 물 거품 장애물(물 근처의 낮은 접지 차폐체)과 풀 밀기(화면 안의 움직이는 작은 차폐체)만 고릅니다. */
static int small_contact(const CastleGpuCaster *c) { /* small 접점 관련 처리를 수행함 */
    return c->contact_profile[0] > .5f && c->contact_profile[2] > 0 && c->extent[2] <= 14.0f; /* c->contact_profile[0] > .5f && c->contact_profile[2] > 0 && c->extent[2] … 반환 */
}
static int near_water(const CastleGpu *gpu, float x, float y) { /* 가까운거리 물 관련 처리를 수행함 */
    if (!gpu->terrain || gpu->frame.map_width < 1) /* !gpu->terrain || gpu->frame.map_width < 1 조건에 따라 분기함 */
        return 0;
    int cx = (int)floorf(x / 16), cy = (int)floorf(y / 16);
    for (int dy = -2; dy <= 2; dy++) /* int dy = -2부터 dy <= 2 동안 반복함 */
        for (int dx = -2; dx <= 2; dx++) {
            int xx = cx + dx, yy = cy + dy;
            if (xx >= 0 && yy >= 0 && xx < gpu->frame.map_width && yy < gpu->frame.map_height && /* xx >= 0 && yy >= 0 && xx < gpu->frame.map_width && yy < gpu->frame.map_height && 조건에 따라 분기함 */
                (size_t)(yy * gpu->frame.map_width + xx) < gpu->terrain_bytes &&
                (gpu->terrain[yy * gpu->frame.map_width + xx] & 2u))
                return 1; /* 1 반환 */
        }
    return 0; /* 0 반환 */
}
static int compact_casters(CastleGpu *gpu) { /* compact 차폐체목록 관련 처리를 수행함 */
    gpu->water_count = gpu->wind_count = 0; /* gpu의 물 개수(water_count): gpu->wind_count = 0 저장 */
    float x0 = gpu->frame.origin[0] - 24, y0 = gpu->frame.origin[1] - 24,
          x1 = gpu->frame.origin[0] + gpu->width / fmaxf(gpu->frame.scale, .001f) + 24,
          y1 = gpu->frame.origin[1] + gpu->height / fmaxf(gpu->frame.scale, .001f) + 48; /* y1: gpu->frame.origin[1] + gpu->height / fmaxf(gpu->frame.scale, .001f) + 48 저장 */
    for (int i = 0; i < gpu->caster_count; i++) {
        const CastleGpuCaster *c = &gpu->casters[i];
        if (!small_contact(c)) /* !small_contact(c) 조건에 따라 분기함 */
            continue;
        if (c->contact[0] > x0 - 40 && c->contact[0] < x1 + 40 && c->contact[1] > y0 - 40 &&
            c->contact[1] < y1 + 40 && near_water(gpu, c->contact[0], c->contact[1])) { /* if의 조건식에 c->contact[1] < y1 + 40 && near_water(gpu, c->contact[0], c->contact[1])) { 항목을 결합함 */
            if (!reserve((void **)&gpu->water_casters, &gpu->water_capacity, gpu->water_count + 1, sizeof(*c)))
                return 0;
            gpu->water_casters[gpu->water_count++] = *c; /* gpu->water_casters[gpu->water_count++]: c 저장 */
        }
        if (c->tags[1] && c->tags[2] == 1 && c->contact[0] > x0 && c->contact[0] < x1 && c->contact[1] > y0 &&
            c->contact[1] < y1) { /* if의 조건식에 c->contact[1] < y1) { 항목을 결합함 */
            if (!reserve((void **)&gpu->wind_casters, &gpu->wind_capacity, gpu->wind_count + 1, sizeof(*c)))
                return 0;
            gpu->wind_casters[gpu->wind_count++] = *c; /* gpu->wind_casters[gpu->wind_count++]: c 저장 */
        }
    }
    /* 움직임으로 목록이 조금 달라져도 매 프레임 GPU 버퍼를 다시 만들지 않습니다. */
    int ok = buffer_reserve(gpu, &gpu->water_buffer,
                            (size_t)(gpu->water_capacity ? gpu->water_capacity : 1) * sizeof(CastleGpuCaster)) &&
             buffer_reserve(gpu, &gpu->wind_buffer, /* 버퍼 처리를 공간을 확보함 (buffer_reserve) */
                            (size_t)(gpu->wind_capacity ? gpu->wind_capacity : 1) * sizeof(CastleGpuCaster));
    if (ok && gpu->water_count)
        rlUpdateShaderBuffer(gpu->water_buffer.id, gpu->water_casters, /* rlUpdateShaderBuffer 함수를 호출함 */
                             (unsigned int)((size_t)gpu->water_count * sizeof(CastleGpuCaster)), 0);
    if (ok && gpu->wind_count)
        rlUpdateShaderBuffer(gpu->wind_buffer.id, gpu->wind_casters, /* rlUpdateShaderBuffer 함수를 호출함 */
                             (unsigned int)((size_t)gpu->wind_count * sizeof(CastleGpuCaster)), 0);
    return ok; /* 성공여부(ok) 반환 */
}
static int compare_key(const void *a, const void *b) { /* compare 키 관련 처리를 수행함 */
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b; /* 가로좌표(x): 초기값으로 *(const uint64_t *)a, y = *(const uint64_t *)b 이용 */
    return x < y ? -1 : x > y;
}
/* 자세한 동적 그림자 예산(앞 16개)을 화면 가운데에 가까운 고정 광원에 줍니다. 이동 등불은 뒤에 두고
   간략 차폐를 씁니다. 거리를 48화소 단위로 묶고 안정된 번호로 동률을 풀어 화면 이동 중 순서가 덜 바뀝니다.
   어떤 광원도 버리지 않으며 순서만 바꿉니다. */
static int order_lights(CastleGpu *gpu) { /* order 광원목록 관련 처리를 수행함 */
    if (gpu->light_count <= GPU_SHADOW_LIGHTS)
        return 1; /* 1 반환 */
    if (gpu->light_scratch_capacity < gpu->light_count) {
        CastleGpuLight *scratch = realloc(gpu->light_scratch, (size_t)gpu->light_count * sizeof(*scratch));
        if (scratch) /* scratch 조건에 따라 분기함 */
            gpu->light_scratch = scratch;
        uint64_t *keys = realloc(gpu->light_keys, (size_t)gpu->light_count * sizeof(*keys));
        if (keys) /* keys 조건에 따라 분기함 */
            gpu->light_keys = keys;
        if (!scratch || !keys)
            return 0; /* 0 반환 */
        gpu->light_scratch_capacity = gpu->light_count;
    }
    float cx = gpu->frame.origin[0] + gpu->width * .5f / fmaxf(gpu->frame.scale, .001f), /* cx: 초기값으로 gpu->frame.origin[0] + gpu->width * .5f / fmaxf(gpu->frame.scale, .001f) 이용 */
          cy = gpu->frame.origin[1] + gpu->height * .5f / fmaxf(gpu->frame.scale, .001f);
    for (int i = 0; i < gpu->light_count; i++) {
        const CastleGpuLight *l = &gpu->lights[i]; /* l: 초기값으로 &gpu->lights[i] 이용 */
        float dx = l->position[0] - cx, dy = l->position[1] - l->position[2] * .9f - cy;
        uint64_t band = (uint64_t)fminf(65535, sqrtf(dx * dx + dy * dy) / 48);
        uint64_t moving = (l->tags[2] & 1u) != 0; /* moving: 초기값으로 (l->tags[2] & 1u) != 0 이용 */
        gpu->light_keys[i] = moving << 63 | band << 47 | (uint64_t)(l->tags[3] & 0x7fffffu) << 24 | (uint64_t)i;
    }
    qsort(gpu->light_keys, (size_t)gpu->light_count, sizeof(*gpu->light_keys), compare_key); /* 비교 함수가 정한 순서로 배열을 정렬함 */
    for (int i = 0; i < gpu->light_count; i++)
        gpu->light_scratch[i] = gpu->lights[gpu->light_keys[i] & 0xffffffu];
    memcpy(gpu->lights, gpu->light_scratch, (size_t)gpu->light_count * sizeof(*gpu->lights)); /* gpu의 광원 scratch(light_scratch) 내용을 gpu의 광원목록(lights)로 복사함 */
    return 1;
}
static void shadow_uniforms(CastleGpu *gpu, GpuProgram program) { /* 그림자 uniforms 관련 처리를 수행함 */
    glUseProgram(program.id);
    rlBindShaderBuffer(gpu->caster_buffer.id, 0);
    rlBindShaderBuffer(gpu->light_buffer.id, 1); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
    rlBindShaderBuffer(gpu->tile_buffer.id, 2);
    rlBindShaderBuffer(gpu->static_tiles.id, 4);
    uniform_i(program, "uCasterCount", gpu->caster_count); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(program, "uLightCount", gpu->light_count);
    uniform_i(program, "uSunEnabled", gpu->frame.sun_enabled);
    glUniform3fv(glGetUniformLocation(program.id, "uSunDirection"), 1, gpu->frame.sun); /* glUniform3fv 함수를 호출함 */
    uniform_v2(program, "uTileOrigin", gpu->tile_origin[0], gpu->tile_origin[1]);
    glUniform2i(glGetUniformLocation(program.id, "uTileSize"), gpu->tile_width, gpu->tile_height);
    sampler(program, "uShadowWind", gpu->wind, 6); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
    uniform_v2(program, "uShadowMap", (float)gpu->world_width, (float)gpu->world_height);
    uniform_f(program, "uShadowTime", gpu->frame.time);
    uniform_i(program, "uShadowFoliage", gpu->frame.foliage); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    sampler(program, "uContacts", gpu->contact_atlas.id ? gpu->contact_atlas : gpu->white, 7);
    sampler(program, "uContactFront", gpu->contact_front.id ? gpu->contact_front : gpu->white, 8); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
}
static void geometry_uniforms(CastleGpu *gpu) { /* geometry_uniforms 함수의 처리 범위를 정의함 */
    GpuProgram p = gpu->geometry; /* p: 초기값으로 gpu의 geometry 이용 */
    glUseProgram(p.id);
    uniform_v2(p, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]);
    uniform_v2(p, "uViewport", (float)gpu->width, (float)gpu->height); /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
    uniform_v2(p, "uMap", (float)gpu->world_width, (float)gpu->world_height);
    uniform_f(p, "uScale", gpu->frame.scale);
    uniform_f(p, "uTime", gpu->frame.time); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_f(p, "uDetail", gpu->frame.detail);
    uniform_i(p, "uFoliage", gpu->frame.foliage);
    uniform_i(p, "uWater", gpu->frame.water); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(p, "uNatural", gpu->frame.natural);
    sampler(p, "uWind", gpu->wind, 3);
    sampler(p, "uWaves", gpu->waves, 4); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
    glBindVertexArray(gpu->vao);
}
static int inside_box(const CastleGpuCaster *c, const float *point) { /* inside 영역 관련 처리를 수행함 */
    float x = point[0] - c->center[0], y = point[1] - c->center[1], z = point[2] - c->center[2];
    if (c->tags[2] == 1) {
        float q = x * x / (c->extent[0] * c->extent[0]) + y * y / (c->extent[1] * c->extent[1]) + /* q: 초기값으로 x * x / (c->extent[0] * c->extent[0]) + y * y / (c->extent[1] * c->extent… 이용 */
                  z * z / (c->extent[2] * c->extent[2]);
        return q < 1; /* q < 1 반환 */
    }
    if (fabsf(x) > c->extent[0] || fabsf(y) > c->extent[1])
        return 0; /* 0 반환 */
    return c->tags[2] == 2 ? z >= 0 && z <= c->extent[2] * (1 - fabsf(y) / c->extent[1])
                           : fabsf(z) <= c->extent[2]; /* if의 조건식에 : fabsf(z) <= c->extent[2] 항목을 결합함 */
}
static void cache_update(CastleGpu *gpu) { /* 캐시 처리를 갱신함 */
    uint64_t key = UINT64_C(1469598103934665603); /* 키(key): 초기값으로 UINT64_C 반환값 이용 */
    key = hash_bytes(key, gpu->frame.sun, 3 * sizeof(float));
    key = hash_bytes(key, &gpu->frame.sun_enabled, sizeof(int));
    for (int i = 0; i < gpu->caster_count; i++) /* int i = 0부터 i < gpu->caster_count 동안 반복함 */
        if (!gpu->casters[i].tags[1])
            key = hash_bytes(key, &gpu->casters[i], sizeof(gpu->casters[i]));
    int cached = gpu->light_count < 4 ? gpu->light_count : 4; /* 캐시된(cached): 초기값으로 gpu->light_count < 4 ? gpu->light_count : 4 이용 */
    for (int i = 0; i < cached; i++) {
        if ((gpu->lights[i].tags[2] & 1u) != 0)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        key = hash_bytes(key, &i, sizeof(i));
        key = hash_bytes(key, gpu->lights[i].position, sizeof(gpu->lights[i].position));
        key = hash_bytes(key, gpu->lights[i].tags, sizeof(gpu->lights[i].tags)); /* 키(key): 바이트열을 누적한 해시 저장 */
    }
    /* 해가 움직여 키가 바뀌면 이미 계산한 청크는 "오래됨(2)"으로 두고 한 프레임에 몇 개씩만 다시 계산합니다.
       한 번도 계산하지 않은 청크(0)는 바로 계산하므로 빈 그림자가 보이지 않습니다. */
    if (key != gpu->static_key) {
        for (int i = 0; i < gpu->chunks_x * gpu->chunks_y; i++)
            if (gpu->valid_chunks[i] == 1) /* gpu->valid_chunks[i] == 1 조건에 따라 분기함 */
                gpu->valid_chunks[i] = 2;
        gpu->static_key = key; /* gpu의 static 키(static_key): 키(key) 저장 */
    }
    int x0 = (int)floorf(gpu->frame.origin[0] / GPU_CHUNK),
        y0 = (int)floorf(gpu->frame.origin[1] / GPU_CHUNK); /* y0: 정수 방향으로 내린 값 저장 */
    int x1 = (int)floorf((gpu->frame.origin[0] + gpu->width / gpu->frame.scale) / GPU_CHUNK),
        y1 = (int)floorf((gpu->frame.origin[1] + gpu->height / gpu->frame.scale) / GPU_CHUNK);
    if (x0 < 0) /* x0 < 0 조건에 따라 분기함 */
        x0 = 0;
    if (y0 < 0)
        y0 = 0; /* y0: 0 저장 */
    if (x1 >= gpu->chunks_x)
        x1 = gpu->chunks_x - 1;
    if (y1 >= gpu->chunks_y) /* y1 >= gpu->chunks_y 조건에 따라 분기함 */
        y1 = gpu->chunks_y - 1;
    shadow_uniforms(gpu, gpu->cache);
    rlBindImageTexture(gpu->sun_cache.id, 0, gpu->sun_cache.format, false); /* rlBindImageTexture 함수를 호출함 */
    rlBindImageTexture(gpu->point_cache.id, 1, gpu->point_cache.format, false);
    /* 예산은 최소값이며, 멀리 본 화면에서도 8프레임 안에 모든 오래된 청크를 다시 계산하도록 늘립니다. */
    int visible = (x1 - x0 + 1) * (y1 - y0 + 1), budget = 1 << 30, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
    if (gpu->frame.cache_budget > 0)
        budget = gpu->frame.cache_budget > (visible + 7) / 8 ? gpu->frame.cache_budget : (visible + 7) / 8; /* 예산(budget): gpu->frame.cache_budget > (visible + 7) / 8 ? gpu->frame.cache_budget : (… 저장 */
    for (int pass = 0; pass < 2; pass++)
        for (int ring = 0; ring <= (x1 - x0) + (y1 - y0); ring++)
            for (int y = y0; y <= y1; y++) /* int y = y0부터 y <= y1 동안 반복함 */
                for (int x = x0; x <= x1; x++) {
                    unsigned char *state = &gpu->valid_chunks[y * gpu->chunks_x + x];
                    if (abs(x - cx) + abs(y - cy) != ring || *state == 1 || (pass == 0) != (*state == 0)) /* abs(x - cx) + abs(y - cy) != ring || *state == 1 || (pass == 0) != (*state == 0) 조건에 따라 분기함 */
                        continue;
                    if (*state == 2 && budget-- <= 0)
                        continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
                    glUniform4i(glGetUniformLocation(gpu->cache.id, "uRegion"), x * GPU_CHUNK, y * GPU_CHUNK,
                                GPU_CHUNK, GPU_CHUNK);
                    rlComputeShaderDispatch(GPU_CHUNK / 8, GPU_CHUNK / 8, 1); /* rlComputeShaderDispatch 함수를 호출함 */
                    *state = 1;
                    gpu->stats.static_updates++; /* gpu->stats.static_updates를 1 증가시킴 */
                }
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
}
int castle_gpu_render(CastleGpu *gpu) { /* castle GPU 처리를 그림 */
    if (!gpu || gpu->failed) /* !gpu || gpu->failed 조건에 따라 분기함 */
        return 0;
    rlDrawRenderBatchActive();
    GLint old_fbo = 0, old_viewport[4], old_vao = 0, old_program = 0, old_active = 0, old_texture = 0; /* 이전값 fbo(old_fbo): 초기값으로 0, old_viewport[4], old_vao = 0, old_program = 0, old_active = 0, old_tex… 이용 */
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old_fbo);
    glGetIntegerv(GL_VIEWPORT, old_viewport);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &old_vao); /* 현재 OpenGL 정수 상태를 읽음 */
    glGetIntegerv(GL_CURRENT_PROGRAM, &old_program);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &old_active);
    glActiveTexture(GL_TEXTURE0); /* 사용할 텍스처 슬롯을 선택함 */
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old_texture);
    GLboolean old_blend = glIsEnabled(GL_BLEND), old_depth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean old_cull = glIsEnabled(GL_CULL_FACE), old_dither = glIsEnabled(GL_DITHER); /* 이전값 cull(old_cull): 초기값으로 glIsEnabled 반환값 이용 */
    GLboolean old_scissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint old_src_rgb, old_dst_rgb, old_src_alpha, old_dst_alpha, old_depth_func;
    GLboolean old_depth_mask; /* 이전값 깊이 마스크(old_depth_mask) 저장 공간을 선언함 */
    glGetIntegerv(GL_BLEND_SRC_RGB, &old_src_rgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &old_dst_rgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &old_src_alpha); /* 현재 OpenGL 정수 상태를 읽음 */
    glGetIntegerv(GL_BLEND_DST_ALPHA, &old_dst_alpha);
    glGetIntegerv(GL_DEPTH_FUNC, &old_depth_func);
    glGetBooleanv(GL_DEPTH_WRITEMASK, &old_depth_mask); /* glGetBooleanv 함수를 호출함 */
    glDisable(GL_CULL_FACE);
    glDisable(GL_DITHER);
    glDisable(GL_SCISSOR_TEST); /* glDisable 함수를 호출함 */
    CastleGpuViewport viewport = castle_gpu_viewport(&gpu->frame);
    int okay = targets_resize(gpu, viewport.width, viewport.height) &&
               world_resize(gpu, gpu->frame.map_width * 16, gpu->frame.map_height * 16); /* 크기조정 처리에 world_resize 함수를 이용함 */
    okay =
        okay && buffer_reserve(gpu, &gpu->sprite_buffer,
                               (size_t)(gpu->sprite_capacity ? gpu->sprite_capacity : 1) * sizeof(CastleGpuSprite)); /* okay의 초기값·계산식을 이어 구성함 */
    okay =
        okay && buffer_reserve(gpu, &gpu->caster_buffer,
                               (size_t)(gpu->caster_capacity ? gpu->caster_capacity : 1) * sizeof(CastleGpuCaster)); /* okay의 초기값·계산식을 이어 구성함 */
    okay = okay &&
           buffer_reserve(gpu, &gpu->emitter_buffer,
                          (size_t)(gpu->emitter_capacity ? gpu->emitter_capacity : 1) * sizeof(CastleGpuEmitter)); /* buffer_reserve 호출의 후속 인자를 지정함: (size_t)(gpu->emitter_capacity ? gpu->emitter_capacity : 1) * sizeof(… */
    float right = gpu->frame.origin[0] + gpu->width / gpu->frame.scale,
          bottom = gpu->frame.origin[1] + gpu->height / gpu->frame.scale;
    gpu->tile_origin[0] = floorf(gpu->frame.origin[0] / GPU_CHUNK) * GPU_CHUNK; /* gpu->tile_origin[0]: floorf(gpu->frame.origin[0] / GPU_CHUNK) * GPU_CHUNK 저장 */
    gpu->tile_origin[1] = floorf(gpu->frame.origin[1] / GPU_CHUNK) * GPU_CHUNK;
    gpu->tile_width = ((int)ceilf((right - gpu->tile_origin[0]) / GPU_CHUNK) + 1) * 8;
    gpu->tile_height = ((int)ceilf((bottom - gpu->tile_origin[1]) / GPU_CHUNK) + 1) * 8; /* gpu의 타일 높이(tile_height): ((int)ceilf((bottom - gpu->tile_origin[1]) / GPU_CHUNK) + 1) * 8 저장 */
    okay = okay &&
           buffer_reserve(gpu, &gpu->tile_buffer,
                          (size_t)gpu->tile_width * gpu->tile_height * GPU_TILE_STRIDE * sizeof(uint32_t)); /* buffer_reserve 호출의 후속 인자를 지정함: (size_t)gpu->tile_width * gpu->tile_height * GPU_TILE_STRIDE * sizeof… */
    okay = okay &&
           buffer_reserve(gpu, &gpu->static_tiles,
                          (size_t)gpu->tile_width * gpu->tile_height * GPU_TILE_STRIDE * sizeof(uint32_t)); /* buffer_reserve 호출의 후속 인자를 지정함: (size_t)gpu->tile_width * gpu->tile_height * GPU_TILE_STRIDE * sizeof… */
    okay = okay &&
           buffer_reserve(gpu, &gpu->light_buffer,
                          (size_t)(gpu->light_capacity ? gpu->light_capacity : 1) * sizeof(*gpu->lights)); /* buffer_reserve 호출의 후속 인자를 지정함: (size_t)(gpu->light_capacity ? gpu->light_capacity : 1) * sizeof(*gpu… */
    gpu->light_stride = (gpu->light_count < GPU_LIGHT_TILE_LIMIT ? gpu->light_count : GPU_LIGHT_TILE_LIMIT) + 2;
    okay = okay && buffer_reserve(gpu, &gpu->light_tiles,
                                  (size_t)gpu->tile_width * gpu->tile_height * (size_t)gpu->light_stride * /* okay의 초기값·계산식을 이어 구성함 */
                                      sizeof(uint32_t));
    if (!okay) {
        gpu->failed = 1; /* gpu의 failed: 1 저장 */
        goto restore;
    }
    timer_poll(gpu); /* timer_poll 함수를 호출함 */
    seed_update(gpu);
    timer_start(gpu, 0);
    if (gpu->frame.natural && !contacts_update(gpu)) /* gpu->frame.natural && !contacts_update(gpu) 조건에 따라 분기함 */
        gpu->failed = 1;
    if (!compact_casters(gpu))
        gpu->failed = 1; /* gpu의 failed: 1 저장 */
    if (gpu->sprite_count)
        rlUpdateShaderBuffer(gpu->sprite_buffer.id, gpu->sprites,
                             (unsigned int)((size_t)gpu->sprite_count * sizeof(*gpu->sprites)), 0); /* rlUpdateShaderBuffer 호출의 후속 인자를 지정함: (unsigned int)((size_t)gpu->sprite_count * sizeof(*gpu->sprites)), 0) */
    if (gpu->caster_count)
        rlUpdateShaderBuffer(gpu->caster_buffer.id, gpu->casters,
                             (unsigned int)((size_t)gpu->caster_count * sizeof(*gpu->casters)), 0); /* rlUpdateShaderBuffer 호출의 후속 인자를 지정함: (unsigned int)((size_t)gpu->caster_count * sizeof(*gpu->casters)), 0) */
    for (int k = 0; k < gpu->light_count; k++) {
        gpu->lights[k].tags[1] = 0;
        for (int i = 0; i < gpu->caster_count; i++) /* int i = 0부터 i < gpu->caster_count 동안 반복함 */
            if (inside_box(&gpu->casters[i], gpu->lights[k].position)) {
                gpu->lights[k].tags[1] = gpu->casters[i].tags[0];
                break; /* 현재 반복 또는 선택 분기를 종료함 */
            }
    }
    if (!order_lights(gpu)) /* !order_lights(gpu) 조건에 따라 분기함 */
        gpu->failed = 1;
    if (gpu->light_count)
        rlUpdateShaderBuffer(gpu->light_buffer.id, gpu->lights, /* rlUpdateShaderBuffer 함수를 호출함 */
                             (unsigned int)((size_t)gpu->light_count * sizeof(*gpu->lights)), 0);
    if (gpu->footprint_count && buffer_reserve(gpu, &gpu->footprint_buffer,
                                               (size_t)gpu->footprint_count * sizeof(*gpu->footprints))) /* if의 조건식에 (size_t)gpu->footprint_count * sizeof(*gpu->footprints))) 항목을 결합함 */
        rlUpdateShaderBuffer(gpu->footprint_buffer.id, gpu->footprints,
                             (unsigned int)((size_t)gpu->footprint_count * sizeof(*gpu->footprints)), 0);
    else if (gpu->footprint_count) /* 앞 조건이 아니면 gpu->footprint_count 조건에 따라 분기함 */
        gpu->failed = 1;
    if (gpu->footprint_count && !footprint_cells_update(gpu))
        gpu->failed = 1; /* gpu의 failed: 1 저장 */
    if (gpu->emitter_count)
        rlUpdateShaderBuffer(gpu->emitter_buffer.id, gpu->emitters,
                             (unsigned int)((size_t)gpu->emitter_count * sizeof(*gpu->emitters)), 0); /* rlUpdateShaderBuffer 호출의 후속 인자를 지정함: (unsigned int)((size_t)gpu->emitter_count * sizeof(*gpu->emitters)), … */
    if (gpu->frame.natural && !terrain_update(gpu))
        gpu->failed = 1;
    glUseProgram(gpu->fields.id); /* 후속 GPU 작업에 사용할 셰이더를 선택함 */
    uniform_v2(gpu->fields, "uMap", (float)gpu->world_width, (float)gpu->world_height);
    uniform_f(gpu->fields, "uTime", gpu->frame.time);
    rlBindShaderBuffer(gpu->terrain_buffer.id, 3); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
    glUniform2i(glGetUniformLocation(gpu->fields.id, "uMapCells"), gpu->frame.map_width,
                gpu->frame.map_height);
    uniform_i(gpu->fields, "uTerrainReady", gpu->terrain_buffer.id != 0); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(gpu->fields, "uWaterEnabled", gpu->frame.water);
    uniform_i(gpu->fields, "uWindEnabled", gpu->frame.foliage || gpu->frame.grass || gpu->frame.smoke);
    uniform_i(gpu->fields, "uNatural", gpu->frame.natural); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(gpu->fields, "uWindCasterCount", gpu->wind_count);
    rlBindShaderBuffer(gpu->wind_buffer.id, 0);
    rlBindImageTexture(gpu->wind.id, 0, gpu->wind.format, false); /* rlBindImageTexture 함수를 호출함 */
    rlBindImageTexture(gpu->waves.id, 1, gpu->waves.format, false);
    rlComputeShaderDispatch(32, 32, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
    unsigned int command[4] = {48, 0, 0, 0};
    rlUpdateShaderBuffer(gpu->command_buffer.id, command, sizeof(command), 0);
    if (gpu->frame.grass && gpu->frame.natural && gpu->terrain_buffer.id) { /* gpu->frame.grass && gpu->frame.natural && gpu->terrain_buffer.id 조건에 따라 분기함 */
        unsigned int cells = (unsigned int)(gpu->frame.map_width * gpu->frame.map_height);
        unsigned int groups = (cells + 63) / 64;
        int ready = buffer_reserve(gpu, &gpu->grass_counts, cells * 2 * sizeof(uint32_t)) && /* ready: 초기값으로 buffer_reserve(gpu, &gpu->grass_counts, cells * 2 * sizeof(uint32_t)) && 이용 */
                    buffer_reserve(gpu, &gpu->grass_offsets, cells * 2 * sizeof(uint32_t)) &&
                    buffer_reserve(gpu, &gpu->grass_sums, (groups * 2 + 258) * sizeof(uint32_t)) &&
                    buffer_reserve(gpu, &gpu->grass_group_offsets, groups * 2 * sizeof(uint32_t)); /* 버퍼 처리를 공간을 확보함 (buffer_reserve) */
        if (!ready)
            gpu->failed = 1;
        else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
            GpuProgram p = gpu->meadow;
            terrain_uniforms(gpu, p);
            rlBindShaderBuffer(gpu->grass_counts.id, 0); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
            rlBindShaderBuffer(gpu->grass_offsets.id, 1);
            rlBindShaderBuffer(gpu->command_buffer.id, 2);
            rlBindShaderBuffer(gpu->grass_sums.id, 5); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
            rlBindShaderBuffer(gpu->grass_group_offsets.id, 6);
            rlBindShaderBuffer(gpu->grass_buffer.id, 7);
            uniform_v2(p, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]); /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
            uniform_v2(p, "uViewport", (float)gpu->width, (float)gpu->height);
            uniform_f(p, "uScale", gpu->frame.scale);
            float area = (float)gpu->width * gpu->height / (gpu->frame.scale * gpu->frame.scale * 256); /* area: 초기값으로 (float)gpu->width * gpu->height / (gpu->frame.scale * gpu->frame.scale * … 이용 */
            float density =
                gpu->frame.grass_density > 0 ? gpu->frame.grass_density : 12000 / fmaxf(1, area * 24);
            density = fminf(1, density); /* 밀도(density): 1·density 중 작은 값 저장 */
            if (gpu->grass_density <= 0 || fabsf(gpu->grass_density - density) > .04f)
                gpu->grass_density = density;
            uniform_f(p, "uDensity", gpu->grass_density); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
            uniform_i(
                p, "uLimit",
                gpu->frame.grass_limit > 0 /* uniform_i 호출의 후속 인자를 지정함: gpu->frame.grass_limit > 0 */
                    ? (gpu->frame.grass_limit < GPU_GRASS_LIMIT ? gpu->frame.grass_limit : GPU_GRASS_LIMIT)
                    : GPU_GRASS_LIMIT);
            for (int pass = 0; pass < 7; pass++) { /* int pass = 0부터 pass < 7 동안 반복함 */
                uniform_i(p, "uPass", pass);
                unsigned int dispatch = pass == 0   ? 5
                                        : pass == 2 ? 1 /* uniform_i 호출의 후속 인자를 지정함: : pass == 2 ? 1 */
                                        : pass == 5 ? (groups + 63) / 64
                                                    : groups;
                rlComputeShaderDispatch(dispatch, 1, 1); /* rlComputeShaderDispatch 함수를 호출함 */
                glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_COMMAND_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
            }
        }
    } else if (gpu->frame.grass && gpu->terrain_buffer.id) { /* 앞 조건이 아니면 gpu->frame.grass && gpu->terrain_buffer.id 조건에 따라 분기함 */
        glUseProgram(gpu->grass.id);
        rlBindShaderBuffer(gpu->terrain_buffer.id, 0);
        rlBindShaderBuffer(gpu->grass_buffer.id, 1); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
        rlBindShaderBuffer(gpu->command_buffer.id, 2);
        glUniform2i(glGetUniformLocation(gpu->grass.id, "uMapCells"), gpu->frame.map_width,
                    gpu->frame.map_height); /* glUniform2i 호출의 후속 인자를 지정함: gpu->frame.map_height) */
        uniform_v2(gpu->grass, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]);
        uniform_v2(gpu->grass, "uViewport", (float)gpu->width, (float)gpu->height);
        uniform_f(gpu->grass, "uScale", gpu->frame.scale); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
        float visible_width =
            fmaxf(0, fminf(right, (float)gpu->world_width) - fmaxf(0, gpu->frame.origin[0]));
        float visible_height = /* fmaxf 호출의 후속 인자를 지정함: float visible_height = */
            fmaxf(0, fminf(bottom, (float)gpu->world_height) - fmaxf(0, gpu->frame.origin[1]));
        float area = visible_width * visible_height / 256.0f;
        float density = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
            gpu->frame.grass_density > 0 ? gpu->frame.grass_density : 12000 / (fmaxf(1, area) * 4);
        uniform_f(gpu->grass, "uDensity", fminf(1, density));
        uniform_i(gpu->grass, "uLimit", GPU_GRASS_LIMIT); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        rlComputeShaderDispatch((unsigned int)(gpu->frame.map_width * gpu->frame.map_height + 63) / 64, 1, 1);
    }
    glUseProgram(gpu->particles.id); /* 후속 GPU 작업에 사용할 셰이더를 선택함 */
    rlBindShaderBuffer(gpu->particle_buffer.id, 0);
    rlBindShaderBuffer(gpu->emitter_buffer.id, 1);
    uniform_i(gpu->particles, "uEmitterCount", gpu->frame.smoke ? gpu->emitter_count : 0); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(gpu->particles, "uParticleCount", GPU_PARTICLES);
    uniform_i(gpu->particles, "uNatural", gpu->frame.natural);
    uniform_i(gpu->particles, "uProbe", gpu->frame.smoke_probe); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_f(gpu->particles, "uDelta", fmaxf(0, fminf(.05f, gpu->frame.delta)));
    uniform_f(gpu->particles, "uTime", gpu->frame.time);
    uniform_v2(gpu->particles, "uMap", (float)gpu->world_width, (float)gpu->world_height); /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
    sampler(gpu->particles, "uWind", gpu->wind, 0);
    rlComputeShaderDispatch(GPU_PARTICLES / 64, 1, 1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_COMMAND_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
    timer_end();
    timer_start(gpu, 1);
    glBindFramebuffer(GL_FRAMEBUFFER, gpu->framebuffer); /* 그리기 또는 읽기용 프레임버퍼를 선택함 */
    glViewport(0, 0, gpu->width, gpu->height);
    const GLenum attachments[4] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2,
                                   GL_COLOR_ATTACHMENT3}; /* const GLenum attachments[4]의 초기값·계산식을 이어 구성함 */
    glDrawBuffers(4, attachments);
    glDisable(GL_BLEND);
    /* 색만 합성하고 노멀·높이·소유자 번호는 가장 앞의 픽셀을 그대로 저장합니다. */
    glEnablei(GL_BLEND, 0);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST); /* glEnable 함수를 호출함 */
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glClearColor(0, 0, 0, 0); /* glClearColor 함수를 호출함 */
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (gpu->frame.natural && !gpu->failed) {
        GpuProgram p = gpu->terrain_graphics; /* p: 초기값으로 gpu의 지형 graphics(terrain_graphics) 이용 */
        terrain_uniforms(gpu, p);
        uniform_v2(p, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]);
        uniform_v2(p, "uViewport", (float)gpu->width, (float)gpu->height); /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
        uniform_v2(p, "uMap", (float)gpu->world_width, (float)gpu->world_height);
        uniform_f(p, "uScale", gpu->frame.scale);
        uniform_f(p, "uTime", gpu->frame.time); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
        uniform_i(p, "uWater", gpu->frame.water);
        uniform_i(p, "uGroundCasterCount", gpu->water_count);
        rlBindShaderBuffer(gpu->water_buffer.id, 6); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
        uniform_i(p, "uFootprintCount", gpu->footprint_buffer.id ? gpu->footprint_count : 0);
        uniform_i(p, "uFootprintCells", gpu->footprint_cell_buffer.id != 0 && gpu->footprint_count > 0);
        if (gpu->footprint_cell_buffer.id) /* gpu->footprint_cell_buffer.id 조건에 따라 분기함 */
            rlBindShaderBuffer(gpu->footprint_cell_buffer.id, 5);
        uniform_i(p, "uStaticGrass", gpu->frame.static_grass);
        uniform_i(p,"uBiomeArt",gpu->biome_art.id && gpu->biome_normal.id && gpu->biome_surface.id); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        sampler(p,"uBiomeAlbedo",gpu->biome_art.id?gpu->biome_art:gpu->white,8);
        sampler(p,"uBiomeNormal",gpu->biome_normal.id?gpu->biome_normal:gpu->white,9);
        sampler(p,"uBiomeSurface",gpu->biome_surface.id?gpu->biome_surface:gpu->white,10); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
        if (gpu->footprint_buffer.id)
            rlBindShaderBuffer(gpu->footprint_buffer.id, 7);
        sampler(p, "uContacts", gpu->contact_atlas.id ? gpu->contact_atlas : gpu->white, 7); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
        sampler(p, "uWaves", gpu->waves, 4);
        glBindVertexArray(gpu->vao);
        glDrawArrays(GL_TRIANGLES, 0, 3); /* glDrawArrays 함수를 호출함 */
    }
    geometry_uniforms(gpu);
    rlBindShaderBuffer(gpu->sprite_buffer.id, 0); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
    rlBindShaderBuffer(gpu->grass_buffer.id, 1);
    uniform_i(gpu->geometry, "uGrass", 0);
    for (int i = 0; i < gpu->batch_count; i++) { /* int i = 0부터 i < gpu->batch_count 동안 반복함 */
        GpuBatch *batch = &gpu->batches[i];
        /* 반투명 지면 그림은 색만 합성해 지면 법선·소유자·깊이를 보존합니다. */
        glDepthMask(batch->color_only?GL_FALSE:GL_TRUE);
        for(GLuint attachment=1;attachment<4;attachment++)glColorMaski(attachment,batch->color_only?GL_FALSE:GL_TRUE,batch->color_only?GL_FALSE:GL_TRUE,batch->color_only?GL_FALSE:GL_TRUE,batch->color_only?GL_FALSE:GL_TRUE);
        sampler(gpu->geometry, "uAlbedo", batch->texture, 0); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
        sampler(gpu->geometry, "uNormals", batch->normal.id ? batch->normal : gpu->white, 1);
        sampler(gpu->geometry, "uSurface", batch->surface.id ? batch->surface : gpu->white, 2);
        uniform_i(gpu->geometry, "uBase", batch->first); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        glDrawArraysInstanced(GL_TRIANGLES, 0, 48, batch->count);
    }
    glDepthMask(GL_TRUE); /* glDepthMask 함수를 호출함 */
    for(GLuint attachment=1;attachment<4;attachment++)glColorMaski(attachment,GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    if (gpu->frame.grass && gpu->terrain_buffer.id) {
        uniform_i(gpu->geometry, "uGrass", 1); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        sampler(gpu->geometry, "uAlbedo", gpu->scenery.id ? gpu->scenery : gpu->white, 0);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, gpu->command_buffer.id);
        glDrawArraysIndirect(GL_TRIANGLES, NULL); /* glDrawArraysIndirect 함수를 호출함 */
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
    }
    glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
    timer_end();
    timer_start(gpu, 2);
    /* 그림자를 끄면 차폐체 칸 목록을 만들지 않습니다(조명은 uShadows=0이면 목록을 읽지 않습니다). */
    if (gpu->frame.shadows) {
        shadow_uniforms(gpu, gpu->bins);
        uniform_i(gpu->bins, "uPass", 0); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        rlComputeShaderDispatch((unsigned int)(gpu->tile_width * gpu->tile_height + 63) / 64, 1, 1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
        uniform_i(gpu->bins, "uPass", 1); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        if (gpu->caster_count)
            rlComputeShaderDispatch((unsigned int)(gpu->caster_count + 63) / 64, 1, 1);
        glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
    }
    glUseProgram(gpu->light_bins.id);
    rlBindShaderBuffer(gpu->light_buffer.id, 1); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
    rlBindShaderBuffer(gpu->light_tiles.id, 3);
    uniform_i(gpu->light_bins, "uLightCount", gpu->light_count);
    uniform_i(gpu->light_bins, "uLightTileStride", gpu->light_stride); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_v2(gpu->light_bins, "uTileOrigin", gpu->tile_origin[0], gpu->tile_origin[1]);
    glUniform2i(glGetUniformLocation(gpu->light_bins.id, "uTileSize"), gpu->tile_width, gpu->tile_height);
    rlComputeShaderDispatch((unsigned int)(gpu->tile_width + 7) / 8, (unsigned int)(gpu->tile_height + 7) / 8, /* rlComputeShaderDispatch 함수를 호출함 */
                            1);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
    if (gpu->frame.shadows) /* gpu->frame.shadows 조건에 따라 분기함 */
        cache_update(gpu);
    timer_end();
    timer_start(gpu, 3); /* timer 처리를 시작함 (timer_start) */
    shadow_uniforms(gpu, gpu->lighting);
    rlBindShaderBuffer(gpu->light_tiles.id, 3);
    uniform_i(gpu->lighting, "uLightTileStride", gpu->light_stride); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_f(gpu->lighting, "uTime", gpu->frame.time);
    uniform_f(gpu->lighting, "uOvercast", gpu->frame.overcast);
    uniform_i(gpu->lighting, "uWater", gpu->frame.water); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(gpu->lighting, "uLowDetail", gpu->frame.low_detail || gpu->frame.simple_shadows);
    sampler(gpu->lighting, "uAlbedo", gpu->gbuffer[0], 0);
    sampler(gpu->lighting, "uNormalHeight", gpu->gbuffer[1], 1); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
    sampler(gpu->lighting, "uMaterial", gpu->gbuffer[2], 2);
    sampler(gpu->lighting, "uOwner", gpu->gbuffer[3], 3);
    sampler(gpu->lighting, "uSunCache", gpu->sun_cache, 4); /* 텍스처를 표본 슬롯과 uniform에 연결함 */
    sampler(gpu->lighting, "uPointCache", gpu->point_cache, 5);
    uniform_v2(gpu->lighting, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]);
    uniform_v2(gpu->lighting, "uViewport", (float)gpu->width, (float)gpu->height); /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
    uniform_v2(gpu->lighting, "uMap", (float)gpu->world_width, (float)gpu->world_height);
    uniform_f(gpu->lighting, "uScale", gpu->frame.scale);
    uniform_f(gpu->lighting, "uAmbient", gpu->frame.ambient); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_f(gpu->lighting, "uElevation", gpu->frame.sun[3]);
    {
        float color[3], intensity = sun_light(&gpu->frame, color, NULL); /* float color[3], intensity: sun_light 반환값 저장 */
        glUniform3fv(glGetUniformLocation(gpu->lighting.id, "uSunColor"), 1, color);
        uniform_f(gpu->lighting, "uSunIntensity", intensity); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
    }
    uniform_i(gpu->lighting, "uShadows", gpu->frame.shadows);
    uniform_i(gpu->lighting, "uView", gpu->frame.view); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
    rlBindImageTexture(gpu->output.id, 0, gpu->output.format, false);
    rlComputeShaderDispatch((unsigned int)(gpu->width + 7) / 8, (unsigned int)(gpu->height + 7) / 8, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT | /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
                    GL_FRAMEBUFFER_BARRIER_BIT);
    timer_end();
    timer_start(gpu, 4); /* timer 처리를 시작함 (timer_start) */
    if (gpu->frame.smoke && gpu->emitter_count && gpu->frame.view == 0) {
        glBindFramebuffer(GL_FRAMEBUFFER,
                          gpu->frame.natural ? gpu->smoke_framebuffer : gpu->output_framebuffer); /* glBindFramebuffer 호출의 후속 인자를 지정함: gpu->frame.natural ? gpu->smoke_framebuffer : gpu->output_framebuffer) */
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        if (gpu->frame.natural) {
            glClearColor(0, 0, 0, 0); /* glClearColor 함수를 호출함 */
            glClear(GL_COLOR_BUFFER_BIT);
        }
        glDisable(GL_DEPTH_TEST); /* glDisable 함수를 호출함 */
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(gpu->smoke.id); /* 후속 GPU 작업에 사용할 셰이더를 선택함 */
        rlBindShaderBuffer(gpu->particle_buffer.id, 0);
        rlBindShaderBuffer(gpu->light_buffer.id, 1);
        rlBindShaderBuffer(gpu->light_tiles.id, 3); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
        uniform_i(gpu->smoke, "uLightCount", gpu->light_count);
        uniform_i(gpu->smoke, "uLightTileStride", gpu->light_stride);
        uniform_i(gpu->smoke, "uSunEnabled", gpu->frame.sun_enabled); /* 정수 uniform 값을 GPU 셰이더에 전달함 */
        glUniform3fv(glGetUniformLocation(gpu->smoke.id, "uSunDirection"), 1, gpu->frame.sun);
        uniform_v2(gpu->smoke, "uTileOrigin", gpu->tile_origin[0], gpu->tile_origin[1]);
        glUniform2i(glGetUniformLocation(gpu->smoke.id, "uTileSize"), gpu->tile_width, gpu->tile_height); /* glUniform2i 함수를 호출함 */
        sampler(gpu->smoke, "uNormalHeight", gpu->gbuffer[1], 0);
        sampler(gpu->smoke, "uPuffs", gpu->scenery.id ? gpu->scenery : gpu->white, 1);
        uniform_v2(gpu->smoke, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]); /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
        uniform_v2(gpu->smoke, "uViewport", (float)gpu->width, (float)gpu->height);
        uniform_f(gpu->smoke, "uScale", gpu->frame.scale);
        uniform_f(gpu->smoke, "uAmbient", gpu->frame.ambient); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
        {
            float color[3];
            uniform_f(gpu->smoke, "uSunIntensity", fminf(1, sun_light(&gpu->frame, color, NULL))); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
        }
        uniform_i(gpu->smoke, "uNatural", gpu->frame.natural);
        uniform_f(gpu->smoke, "uPuffScale", /* 실수 uniform 값을 GPU 셰이더에 전달함 */
                  gpu->frame.smoke_scale > 0 ? gpu->frame.smoke_scale
                  : gpu->frame.natural       ? 4.0f
                                             : 1.0f); /* uniform_f 호출의 후속 인자를 지정함: : 1.0f) */
        glDrawArraysInstanced(GL_TRIANGLES, 0, 6,
                              gpu->emitter_count * 32 < GPU_PARTICLES ? gpu->emitter_count * 32
                                                                      : GPU_PARTICLES); /* glDrawArraysInstanced 호출의 후속 인자를 지정함: : GPU_PARTICLES) */
        if (gpu->frame.natural) {
            glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
            glUseProgram(gpu->smoke_composite.id); /* 후속 GPU 작업에 사용할 셰이더를 선택함 */
            sampler(gpu->smoke_composite, "uSmokeLayer", gpu->smoke_layer, 0);
            rlBindImageTexture(gpu->output.id, 0, gpu->output.format, false);
            rlComputeShaderDispatch((unsigned int)(gpu->width + 7) / 8, (unsigned int)(gpu->height + 7) / 8, /* rlComputeShaderDispatch 함수를 호출함 */
                                    1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
        }
    }
    timer_end(); /* timer 처리를 종료함 (timer_end) */
    gpu->stats.frames++;
    gpu->stats.sprites = gpu->sprite_count;
    gpu->stats.casters = gpu->caster_count; /* gpu->stats.casters: gpu의 차폐체 개수(caster_count) 저장 */
    gpu->stats.lights = gpu->light_count;
    gpu->stats.emitters = gpu->emitter_count;
    gpu->stats.smoke_particles = /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
        gpu->frame.smoke ? (gpu->emitter_count * 32 < GPU_PARTICLES ? gpu->emitter_count * 32 : GPU_PARTICLES)
                         : 0;
    gpu->stats.live_objects = objects; /* gpu->stats.live_objects: objects 저장 */
    gpu->stats.logical_width = gpu->width;
    gpu->stats.logical_height = gpu->height;
    gpu->stats.pixel_scale = gpu->frame.pixel_scale; /* gpu->stats.pixel_scale: gpu->frame.pixel_scale 저장 */
restore:
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)old_fbo);
    glViewport(old_viewport[0], old_viewport[1], old_viewport[2], old_viewport[3]); /* glViewport 함수를 호출함 */
    glUseProgram((GLuint)old_program);
    glBindVertexArray((GLuint)old_vao);
    if (old_blend) /* old_blend 조건에 따라 분기함 */
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND); /* glDisable 함수를 호출함 */
    if (old_depth)
        glEnable(GL_DEPTH_TEST);
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        glDisable(GL_DEPTH_TEST);
    if (old_cull)
        glEnable(GL_CULL_FACE); /* glEnable 함수를 호출함 */
    else
        glDisable(GL_CULL_FACE);
    if (old_dither) /* old_dither 조건에 따라 분기함 */
        glEnable(GL_DITHER);
    else
        glDisable(GL_DITHER); /* glDisable 함수를 호출함 */
    if (old_scissor)
        glEnable(GL_SCISSOR_TEST);
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        glDisable(GL_SCISSOR_TEST);
    glBlendFuncSeparate((GLenum)old_src_rgb, (GLenum)old_dst_rgb, (GLenum)old_src_alpha,
                        (GLenum)old_dst_alpha); /* glBlendFuncSeparate 호출의 후속 인자를 지정함: (GLenum)old_dst_alpha) */
    glDepthFunc((GLenum)old_depth_func);
    glDepthMask(old_depth_mask);
    glActiveTexture(GL_TEXTURE0); /* 사용할 텍스처 슬롯을 선택함 */
    glBindTexture(GL_TEXTURE_2D, (GLuint)old_texture);
    glActiveTexture((GLenum)old_active);
    /* 일반 플레이에서도 오류를 감지해야 마지막 출력 텍스처가 계속 남지 않습니다. */
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, u8"GPU 프레임 오류: %u; 클래식 표시로 복구합니다.\n", error); /* 지정 스트림에 서식 문자열을 기록함 */
        gpu->failed = 1;
    }
    return !gpu->failed; /* !gpu->failed 반환 */
}
void castle_gpu_present(CastleGpu *gpu, Rectangle destination) { /* castle_gpu_present 함수의 처리 범위를 정의함 */
    if (gpu && gpu->output.id) { /* gpu && gpu->output.id 조건에 따라 분기함 */
        if (gpu->frame.pixel_scale > 0) {
            CastleGpuViewport v = castle_gpu_viewport(&gpu->frame);
            destination.x += v.destination.x; /* destination의 가로좌표(x): v.destination.x 더함 */
            destination.y += v.destination.y;
            destination.width = v.destination.width;
            destination.height = v.destination.height; /* destination의 높이(height): v.destination.height 저장 */
        }
        DrawTexturePro(gpu->output, (Rectangle){0, 0, (float)gpu->width, -(float)gpu->height}, destination,
                       (Vector2){0, 0}, 0, WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
    }
}
CastleGpuStats castle_gpu_stats(const CastleGpu *gpu) { return gpu ? gpu->stats : (CastleGpuStats){0}; } /* castle_gpu_stats: gpu ? gpu->stats : (CastleGpuStats){0} 반환 */
Texture2D castle_gpu_output(const CastleGpu *gpu) { return gpu ? gpu->output : (Texture2D){0}; } /* castle_gpu_output: gpu ? gpu->output : (Texture2D){0} 반환 */
/* 세계 표시 여유와 실제 탐험 상태는 서로 다른 입력으로 유지합니다. */
Texture2D castle_gpu_clouds(CastleGpu *gpu, const unsigned char *visibility, int width, int height) { /* castle_gpu_clouds 함수의 처리 범위를 정의함 */
    if (!gpu || !visibility || width < 1 || height < 1)
        return (Texture2D){0}; /* (Texture2D){0} 반환 */
    rlDrawRenderBatchActive();
    GLint old_program = 0, old_active = 0, old_texture = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &old_program); /* 현재 OpenGL 정수 상태를 읽음 */
    glGetIntegerv(GL_ACTIVE_TEXTURE, &old_active);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &old_texture);
    CastleGpuViewport view = castle_gpu_viewport(&gpu->frame); /* 조회정보(view): 초기값으로 castle_gpu_viewport 반환값 이용 */
    if (gpu->fog_layer.width != view.width || gpu->fog_layer.height != view.height) {
        texture_free(gpu, &gpu->fog_layer);
        gpu->fog_layer = texture_new(gpu, view.width, view.height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8); /* gpu의 텍스처(fog_layer): texture_new 반환값 저장 */
    }
    size_t count = (size_t)width * height;
    if (count > gpu->fog_capacity) { /* count > gpu->fog_capacity 조건에 따라 분기함 */
        unsigned int *replacement = realloc(gpu->fog_words, count * sizeof(*replacement));
        if (!replacement) {
            gpu->failed = 1; /* gpu의 failed: 1 저장 */
            goto restore_fog;
        }
        gpu->fog_words = replacement; /* gpu의 안개 words(fog_words): replacement 저장 */
        gpu->fog_capacity = count;
    }
    if (!gpu->fog_layer.id || !buffer_reserve(gpu, &gpu->fog_buffer, count * sizeof(unsigned int))) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        gpu->failed = 1;
        goto restore_fog; /* restore_fog 지정된 분기 지점으로 이동함 */
    }
    for (size_t i = 0; i < count; i++)
        gpu->fog_words[i] = visibility[i]; /* gpu->fog_words[i]: visibility[i] 저장 */
    rlUpdateShaderBuffer(gpu->fog_buffer.id, gpu->fog_words, (unsigned int)(count * sizeof(unsigned int)), 0);
    glUseProgram(gpu->fog.id);
    rlBindShaderBuffer(gpu->fog_buffer.id, 3); /* GPU 저장 버퍼를 셰이더 바인딩 위치에 연결함 */
    rlBindImageTexture(gpu->fog_layer.id, 0, gpu->fog_layer.format, false);
    glUniform2i(glGetUniformLocation(gpu->fog.id, "uMapCells"), width, height);
    glUniform1ui(glGetUniformLocation(gpu->fog.id, "uWorldSeed"), gpu->frame.world_seed); /* glUniform1ui 함수를 호출함 */
    uniform_v2(gpu->fog, "uViewport", (float)view.width, (float)view.height);
    uniform_v2(gpu->fog, "uOrigin", gpu->frame.origin[0], gpu->frame.origin[1]);
    uniform_f(gpu->fog, "uScale", gpu->frame.scale); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_f(gpu->fog, "uTime", gpu->frame.time);
    uniform_f(gpu->fog, "uAmbient", gpu->frame.ambient);
    { /* attachments의 순서에 맞춰 { 초기 데이터를 배치함 */
        float color[3], warm = 0;
        (void)sun_light(&gpu->frame, color, &warm);
        uniform_f(gpu->fog, "uWarm", warm); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
    }
    sampler(gpu->fog, "uCloudNoise", gpu->cloud_noise, 0);
    uniform_v2(gpu->fog, "uSeedOffset", (float)(noise_hash(gpu->frame.world_seed) & 1023u) / 1024.0f, /* 2차원 벡터 uniform을 GPU 셰이더에 전달함 */
               (float)(noise_hash(gpu->frame.world_seed ^ 0x5bd1e995u) & 1023u) / 1024.0f);
    uniform_f(gpu->fog, "uRain", gpu->frame.rain);
    uniform_f(gpu->fog, "uSnow", gpu->frame.snow); /* 실수 uniform 값을 GPU 셰이더에 전달함 */
    uniform_i(gpu->fog, "uSunEnabled", gpu->frame.sun_enabled);
    /* 가장 멀리 본 1배율에서는 2×2 화소를 한 번에 계산합니다. */
    int block = gpu->frame.low_detail || gpu->frame.simple_clouds ? 2 : 1;
    uniform_i(gpu->fog, "uBlock", block);
    rlComputeShaderDispatch((unsigned int)((view.width + block - 1) / block + 7) / 8, /* rlComputeShaderDispatch 함수를 호출함 */
                            (unsigned int)((view.height + block - 1) / block + 7) / 8, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_FETCH_BARRIER_BIT);
restore_fog: /* restore_fog 분기 진입 지점을 정의함 */
    glUseProgram((unsigned int)old_program);
    glActiveTexture((GLenum)old_active);
    glBindTexture(GL_TEXTURE_2D, (unsigned int)old_texture); /* 후속 텍스처 작업의 대상을 선택함 */
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) {
        fprintf(stderr, u8"GPU 시야 합성 오류: %u; 클래식 표시로 복구합니다.\n", error); /* 지정 스트림에 서식 문자열을 기록함 */
        gpu->failed = 1;
    }
    return gpu->failed ? (Texture2D){0} : gpu->fog_layer; /* gpu->failed ? (Texture2D){0} : gpu->fog_layer 반환 */
}
Texture2D castle_gpu_data_texture(const CastleGpu *gpu, int index) { /* castle GPU 데이터 텍스처 관련 처리를 수행함 */
    if (!gpu) /* gpu 중 0 또는 널인 값이 있는지 확인함 */
        return (Texture2D){0};
    if (index >= 0 && index < 4)
        return gpu->gbuffer[index]; /* gpu->gbuffer[index] 반환 */
    return index == 4   ? gpu->contact_atlas
           : index == 5 ? gpu->terrain_fields
           : index == 6 ? gpu->smoke_layer /* if의 조건식에 : index == 6 ? gpu->smoke_layer 항목을 결합함 */
                        : (Texture2D){0};
}
static float half_value(uint16_t bits) { /* half 값 관련 처리를 수행함 */
    int exponent = (bits >> 10) & 31, fraction = bits & 1023;
    float value =
        exponent ? ldexpf(1.0f + fraction / 1024.0f, exponent - 15) : ldexpf(fraction / 1024.0f, -14); /* float value의 초기값·계산식을 이어 구성함 */
    return bits & 0x8000 ? -value : value;
}
size_t castle_gpu_grass_snapshot(CastleGpu *gpu, uint32_t *seeds, size_t capacity) { /* castle_gpu_grass_snapshot 함수의 처리 범위를 정의함 */
    if (!gpu || !gpu->command_buffer.id)
        return 0;
    uint32_t command[4]; /* command[4] 저장 공간을 선언함 */
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
    rlReadShaderBuffer(gpu->command_buffer.id, command, sizeof(command), 0);
    if (command[1] > GPU_GRASS_LIMIT || command[1] > capacity || !seeds) /* command[1] > GPU_GRASS_LIMIT || command[1] > capacity || !seeds 조건에 따라 분기함 */
        return 0;
    CastleGpuSprite *plants = calloc(command[1] ? command[1] : 1, sizeof(*plants));
    if (!plants) /* plants 중 0 또는 널인 값이 있는지 확인함 */
        return 0;
    if (command[1])
        rlReadShaderBuffer(gpu->grass_buffer.id, plants, command[1] * sizeof(*plants), 0); /* rlReadShaderBuffer 함수를 호출함 */
    for (uint32_t i = 0; i < command[1]; i++)
        seeds[i] = plants[i].tags[3];
    free(plants); /* plants의 동적 메모리를 해제함 */
    return command[1];
}
int castle_gpu_validate_scenery(CastleGpu *gpu) { /* castle GPU 검증 scenery 관련 처리를 수행함 */
    if (!gpu || !gpu->frame.natural || castle_gpu_validate(gpu))
        return 1;
    int errors = 0, contact_columns = 0, species_mask = 0, root_errors = 0, seam_errors = 0; /* 오류수(errors): 초기값으로 0, contact_columns = 0, species_mask = 0, root_errors = 0, seam_errors = 0 이용 */
    float contact_error = 0, meadow_min = 100, meadow_max = 0;
    Image contacts = LoadImageFromTexture(gpu->contact_atlas);
    Image fields = LoadImageFromTexture(gpu->terrain_fields); /* 이미지(fields): 초기값으로 LoadImageFromTexture 반환값 이용 */
    if (!contacts.data || !fields.data) {
        if (contacts.data)
            UnloadImage(contacts); /* CPU 이미지 메모리를 해제함 */
        if (fields.data)
            UnloadImage(fields);
        return 1; /* 1 반환 */
    }
    ImageFormat(&contacts, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    for (int b = 0; b < gpu->batch_count; b++) { /* int b = 0부터 b < gpu->batch_count 동안 반복함 */
        GpuBatch *batch = &gpu->batches[b];
        if(batch->color_only)continue;
        Image source = LoadImageFromTexture(batch->texture); /* 이미지(source): 초기값으로 LoadImageFromTexture 반환값 이용 */
        if (!source.data) {
            errors++;
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        }
        ImageFormat(&source, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        for (int i = batch->first; i < batch->first + batch->count; i++) { /* int i = batch->first부터 i < batch->first + batch->count 동안 반복함 */
            CastleGpuSprite *s = &gpu->sprites[i];
            int page = (int)s->contact_profile[0] - 1;
            if (page < 0) /* page < 0 조건에 따라 분기함 */
                continue;
            int height = (int)(s->source[3] * source.height + .5f);
            int width = (int)(fabsf(s->source[2]) * source.width + .5f); /* 너비(width): 초기값으로 (int)(fabsf(s->source[2]) * source.width + .5f) 이용 */
            int left = (int)((s->source[0] + (s->source[2] < 0 ? s->source[2] : 0)) * source.width + .5f);
            int top = (int)(s->source[1] * source.height + .5f);
            float strip = s->tags[1] == 2 ? 31 / 255.0f : s->tags[1] == 6 ? 102 / 255.0f : 51 / 255.0f; /* strip: 초기값으로 s->tags[1] == 2 ? 31 / 255.0f : s->tags[1] == 6 ? 102 / 255.0f : 51 / 255… 이용 */
            int source_fronts[128];
            float lowest = -1024;
            for (int x = 64; x < 192; x++) { /* int x = 64부터 x < 192 동안 반복함 */
                float local = (x + .5f) * .5f - 64;
                int sx = left + (int)floorf((local / 64 + .5f) * width), front = -1;
                for (int y = height - 1; y >= (int)(height * (1 - strip)); y--) /* int y = height - 1부터 y >= (int)(height * (1 - strip)) 동안 반복함 */
                    if (((Color *)source.data)[(top + y) * source.width + sx].a >= 128) {
                        front = y + 1;
                        break; /* 현재 반복 또는 선택 분기를 종료함 */
                    }
                source_fronts[x - 64] = front;
                if (front >= 0) /* front >= 0 조건에 따라 분기함 */
                    lowest = fmaxf(lowest, (front - height) * 64.0f / width);
            }
            for (int x = 64; x < 192; x++) { /* int x = 64부터 x < 192 동안 반복함 */
                int front = source_fronts[x - 64];
                if (s->tags[1] == 3 && front >= 0 && (front - height) * 64.0f / width < lowest - 2.0f)
                    front = -1; /* front: -1 저장 */
                int actual = -1;
                for (int y = 0; y < 128; y++)
                    if (((Color *)contacts.data)[(page / 16 * 128 + y) * contacts.width + page % 16 * 256 + x] /* ((Color *)contacts.data)[(page / 16 * 128 + y) * contacts.width + page % 16 * 256 + x] 조건에 따라 분기함 */
                            .r < 128)
                        actual = y;
                if ((front < 0) != (actual < 0)) { /* (front < 0) != (actual < 0) 조건에 따라 분기함 */
                    fprintf(stderr, "GPU CONTACT MISMATCH: kind=%u column=%d source=%d actual=%d\n",
                            s->tags[1], x, front, actual);
                    errors++; /* 오류수(errors)를 1 증가시킴 */
                }
                if (front >= 0 && actual >= 0) {
                    float expected = (front - height) * 64.0f / width; /* 기대값(expected): 초기값으로 (front - height) * 64.0f / width 이용 */
                    float found = (actual + .5f) * .5f - 48;
                    float error = fabsf(expected - found) * s->destination[2] / 64.0f;
                    contact_error = fmaxf(contact_error, error); /* 접점 오류(contact_error): contact_error·error 중 큰 값 저장 */
                    errors += error > 1.001f;
                    contact_columns++; /* 접점 열수(contact_columns)를 1 증가시킴 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
        UnloadImage(source);
    }
    unsigned int command[4]; /* command[4] 저장 공간을 선언함 */
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
    rlReadShaderBuffer(gpu->command_buffer.id, command, sizeof(command), 0);
    CastleGpuSprite *plants = calloc(command[1] ? command[1] : 1, sizeof(*plants)); /* plants: 초기값으로 0으로 채워 할당한 메모리 포인터 이용 */
    if (!plants || command[1] > GPU_GRASS_LIMIT)
        errors++;
    else if (command[1]) { /* 앞 조건이 아니면 command[1] 조건에 따라 분기함 */
        rlReadShaderBuffer(gpu->grass_buffer.id, plants, command[1] * sizeof(*plants), 0);
        for (unsigned int i = 0; i < command[1]; i++) {
            CastleGpuSprite *s = &plants[i]; /* s: 초기값으로 &plants[i] 이용 */
            float x = s->destination[0] + floorf(s->destination[2] * .5f), y = s->shape[0];
            int cx = (int)floorf(x / 16), cy = (int)floorf(y / 16), species = (int)s->shape[2];
            if (cx < 0 || cy < 0 || cx >= gpu->frame.map_width || cy >= gpu->frame.map_height || /* cx < 0 || cy < 0 || cx >= gpu->frame.map_width || cy >= gpu->frame.map_height || 조건에 따라 분기함 */
                (gpu->terrain[cy * gpu->frame.map_width + cx] & 1) == 0 ||
                fabsf(x - floorf(x + .5f)) > .001f || fabsf(y - floorf(y + .5f)) > .001f)
                root_errors++; /* 루트폴더 오류수(root_errors)를 1 증가시킴 */
            if (species < 0 || species > 4)
                errors++;
            else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
                species_mask |= 1 << species;
            if (species == 1) {
                meadow_min = fminf(meadow_min, s->destination[3]); /* meadow 최솟값(meadow_min): meadow_min·s->destination[3] 중 작은 값 저장 */
                meadow_max = fmaxf(meadow_max, s->destination[3]);
            }
            int chunk_x = (int)x / 128, chunk_y = (int)y / 128; /* chunk 가로좌표(chunk_x): 초기값으로 (int)x / 128, chunk_y = (int)y / 128 이용 */
            int page = (int)gpu->page_table[chunk_y * gpu->page_columns + chunk_x] - 1;
            if (page >= 0) {
                int px = page % gpu->page_side * GPU_CHUNK + (int)x - chunk_x * GPU_CHUNK; /* px: 초기값으로 page % gpu->page_side * GPU_CHUNK + (int)x - chunk_x * GPU_CHUNK 이용 */
                int py = page / gpu->page_side * GPU_CHUNK + (int)y - chunk_y * GPU_CHUNK;
                const uint16_t *sample = (const uint16_t *)fields.data + ((size_t)py * fields.width + px) * 4;
                root_errors += half_value(sample[0]) < 1.499f || half_value(sample[1]) < 2.499f; /* 루트폴더 오류수(root_errors): half_value(sample[0]) < 1.499f || half_value(sample[1]) < 2.499f 더함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    free(plants);
    /* 이웃 장의 맞닿은 열·행은 같은 연속 거리장의 이웃 화소이므로 값이 크게 다르면 장이 아틀라스의
       엉뚱한 자리에 놓인 것입니다(장 사이 이음매 검사). */
    for (int page = 0; page < gpu->page_side * gpu->page_side; page++) {
        int key = gpu->page_keys[page] - 1;
        if (key < 0 || gpu->page_dirty[page]) /* key < 0 || gpu->page_dirty[page] 조건에 따라 분기함 */
            continue;
        for (int direction = 0; direction < 2; direction++) {
            int next_x = key % gpu->page_columns + (direction == 0); /* 다음값 가로좌표(next_x): 초기값으로 key % gpu->page_columns + (direction == 0) 이용 */
            int next_y = key / gpu->page_columns + (direction == 1);
            if (next_x >= gpu->page_columns || next_y >= gpu->page_rows)
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            int next = (int)gpu->page_table[next_y * gpu->page_columns + next_x] - 1;
            if (next < 0 || gpu->page_dirty[next])
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            for (int i = 0; i < GPU_CHUNK; i++) {
                int ax = page % gpu->page_side * GPU_CHUNK + (direction ? i : GPU_CHUNK - 1),
                    ay = page / gpu->page_side * GPU_CHUNK + (direction ? GPU_CHUNK - 1 : i); /* ay: page / gpu->page_side * GPU_CHUNK + (direction ? GPU_CHUNK - 1 : i) 저장 */
                int bx = next % gpu->page_side * GPU_CHUNK + (direction ? i : 0),
                    by = next / gpu->page_side * GPU_CHUNK + (direction ? 0 : i);
                const uint16_t *a = (const uint16_t *)fields.data + ((size_t)ay * fields.width + ax) * 4; /* a: 초기값으로 (const uint16_t *)fields.data + ((size_t)ay * fields.width + ax) * 4 이용 */
                const uint16_t *b = (const uint16_t *)fields.data + ((size_t)by * fields.width + bx) * 4;
                for (int channel = 0; channel < 3; channel++) {
                    float va = fminf(24, half_value(a[channel])), vb = fminf(24, half_value(b[channel])); /* va: 초기값으로 두 값의 최솟값 이용 */
                    seam_errors += fabsf(va - vb) > 6.0f; /* seam 오류수(seam_errors): fabsf(va - vb) > 6.0f 더함 */
                }
            }
        } /* 현재 조건·반복 블록의 처리를 마침 */
    }
    errors += root_errors + seam_errors;
    int ao_proxy_errors = 0; /* ao proxy 오류수(ao_proxy_errors): 초기값으로 0 이용 */
    for (int i = 0; i < gpu->caster_count; i++)
        if ((gpu->casters[i].tags[3] & 1u) && gpu->casters[i].contact_profile[0] < .5f)
            for (int j = 0; j < gpu->caster_count; j++) /* int j = 0부터 j < gpu->caster_count 동안 반복함 */
                if (gpu->casters[j].tags[0] == gpu->casters[i].tags[0] &&
                    gpu->casters[j].contact_profile[0] > .5f) {
                    ao_proxy_errors++; /* ao proxy 오류수(ao_proxy_errors)를 1 증가시킴 */
                    break;
                }
    errors += ao_proxy_errors; /* 오류수(errors): ao proxy 오류수(ao_proxy_errors) 더함 */
    printf("GPU CONTACT AO: approximate_base_overrides=%d\n", ao_proxy_errors);
    errors += contact_columns == 0;
    if (gpu->frame.grass) /* gpu->frame.grass 조건에 따라 분기함 */
        errors += command[1] == 0 || (species_mask & 2) == 0 || (species_mask & (species_mask - 1)) == 0 ||
                  meadow_min < 5.6f || meadow_max > 13.2f;
    printf("GPU NATURAL: contact_columns=%d contact_error=%.4f roots=%u root_errors=%d species_mask=%d " /* 콘솔에 서식 문자열을 출력함 */
           "meadow=%.1f..%.1f seam_errors=%d errors=%d\n",
           contact_columns, contact_error, command[1], root_errors, species_mask, meadow_min, meadow_max,
           seam_errors, errors); /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    UnloadImage(contacts);
    UnloadImage(fields);
    return errors != 0; /* errors != 0 반환 */
}
int castle_gpu_validate(CastleGpu *gpu) { /* castle GPU 처리를 검증함 */
    if (!gpu || gpu->failed) /* !gpu || gpu->failed 조건에 따라 분기함 */
        return 1;
    size_t words = (size_t)gpu->tile_width * gpu->tile_height * GPU_TILE_STRIDE;
    uint32_t *data = malloc(words * sizeof(*data)); /* 데이터(data): 초기값으로 할당한 메모리 포인터 이용 */
    if (!data)
        return 1;
    glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT); /* GPU 쓰기 결과를 다음 접근 단계와 동기화함 */
    uint32_t command[4];
    rlReadShaderBuffer(gpu->command_buffer.id, command, sizeof(command), 0);
    gpu->stats.grass_instances = (int)command[1]; /* gpu->stats.grass_instances: (int)command[1] 저장 */
    rlReadShaderBuffer(gpu->tile_buffer.id, data, (unsigned int)(words * sizeof(*data)), 0);
    int overflow = 0;
    for (size_t i = 0; i < words; i += GPU_TILE_STRIDE) /* size_t i = 0부터 i < words 동안 반복함 */
        overflow += data[i + 1] != 0;
    free(data);
    gpu->stats.tile_overflows = overflow; /* gpu->stats.tile_overflows: overflow 저장 */
    size_t light_words = (size_t)gpu->tile_width * gpu->tile_height * (size_t)gpu->light_stride;
    uint32_t *lights = gpu->light_tiles.id && light_words ? malloc(light_words * sizeof(*lights)) : NULL;
    gpu->stats.light_overflows = 0; /* gpu->stats.light_overflows: 0 저장 */
    if (lights) {
        rlReadShaderBuffer(gpu->light_tiles.id, lights, (unsigned int)(light_words * sizeof(*lights)), 0);
        for (size_t i = 0; i < light_words; i += (size_t)gpu->light_stride) /* size_t i = 0부터 i < light_words 동안 반복함 */
            gpu->stats.light_overflows += lights[i + 1] != 0;
        free(lights); /* 광원목록(lights)의 동적 메모리를 해제함 */
    }
    GLenum error = glGetError();
    if (error != GL_NO_ERROR) { /* error != GL_NO_ERROR 조건에 따라 분기함 */
        fprintf(stderr, "GPU OpenGL error: %u\n", error);
        return 1; /* 1 반환 */
    }
    printf("GPU VALIDATE: tile_overflows=%d fallback=exact objects=%u\n", overflow, objects);
    return 0; /* 0 반환 */
}
