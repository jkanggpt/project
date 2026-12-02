/* save.c — 현재 스키마 한 종류의 원자 저장·CRC32 검증·엄격한 필드 판독.
 * 포인터는 ID로 저장하고 모든 필수 레코드와 불변 조건을 검증한 뒤 연결합니다.
 * 저장 형식의 상세 계약은 docs/SAVE_FORMAT.md에 있습니다. */
#include "save.h"
#include "expansion.h"

#include <errno.h> /* errno.h의 선언을 이용함 */
#include <stdlib.h>
#include <string.h>

#include "mem.h" /* mem.h의 선언을 이용함 */
#include "placement.h"
#include "platform.h"
#include "research.h" /* research.h의 선언을 이용함 */
#include "text.h"
#include "validate.h"

#define SAVE_LINE_INITIAL 128 /* 저장 줄 initial(SAVE_LINE_INITIAL) 상수를 128로 정의함 */
#define SAVE_LINE_MAX 65536 /* 이보다 긴 줄은 망가진 파일로 봅니다 (메모리를 무한히 쓰지 않게) */
#define SAVE_MAX_BUILDINGS 20000
#define SAVE_MAX_VILLAGERS 5000

#define BUILDING_FIELDS 15 /* 건물 fields(BUILDING_FIELDS) 상수를 15로 정의함 */
#define VILLAGER_INT_FIELDS 35

/* 자원 키 이름 (순서는 CoreResource) */
static const char *const RESOURCE_KEYS[CORE_RES_COUNT] = {"gold",  "mana", "food",     "wood",     "stone",
                                                          "herbs", "logs", "clay",     "bricks",   "iron_ore",
                                                          "coal",  "iron", "gold_ore", "gold_bar", "leather"}; /* 자원 keys(RESOURCE_KEYS)의 순서에 맞춰 "coal", "iron", "gold_ore", "gold_bar", "leather"} 초기 데이터를 배치함 */

/* ====================================================================== */
/* 쓰기                                                                    */
/* ====================================================================== */

static void write_hex64(FILE *file, uint64_t value) { /* 64비트 값을 고정된 16진수 문자로 기록함 */
    static const char DIGITS[] = "0123456789abcdef";
    char text[17]; /* text[17] 저장 공간을 선언함 */
    int i;
    for (i = 0; i < 16; i++) {
        text[15 - i] = DIGITS[(value >> (i * 4)) & 0xFu]; /* text[15 - i]: DIGITS[(value >> (i * 4)) & 0xFu] 저장 */
    }
    text[16] = '\0';
    fputs(text, file); /* 문자열을 지정 스트림에 기록함 */
}

static void write_int_list(FILE *file, const int32_t *values, int32_t count) { /* 정수 배열을 구분자가 있는 목록으로 기록함 */
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < count; i++) {
        fprintf(file, i == 0 ? "%d" : ",%d", (int)values[i]); /* 지정 스트림에 서식 문자열을 기록함 */
    }
    fputc('\n', file); /* 문자 하나를 파일 스트림에 기록함 */
}

static void write_meta(FILE *file, const World *world) { /* 시드·난이도·영지 이름 등 저장 기본 정보를 기록함 */
    fputs("[meta]\n", file); /* 문자열을 지정 스트림에 기록함 */
    fprintf(file, "name=%s\n", world->castle_name);
    fprintf(file, "difficulty=%d\n", (int)world->difficulty);
    fprintf(file, "seed=%d\n", (int)world->seed); /* 지정 스트림에 서식 문자열을 기록함 */
    fprintf(file, "keep=%d,%d\n", (int)world->keep_x, (int)world->keep_y);
    fprintf(file, "keep_id=%d\n", (int)world->keep_id);
    fprintf(file, "rank=%d\n", (int)world->rank); /* 지정 스트림에 서식 문자열을 기록함 */
    fprintf(file, "next_ids=%d,%d\n", (int)world->next_villager_id, (int)world->next_building_id);
    fprintf(file, "mourning=%d\n", (int)world->mourning);
    fprintf(file, "ruleset=%d\n", world->ruleset); /* 지정 스트림에 서식 문자열을 기록함 */
    fputs("[clock]\n", file);
    fprintf(file, "tick=%d\n", (int)world->clock.tick);
    fprintf(file, "cost_revision=%d\n", (int)world->grid.cost_rev); /* 지정 스트림에 서식 문자열을 기록함 */
    fputs("[rng]\nstate=", file);
    write_hex64(file, world->rng.state);
    fputs("\ninc=", file); /* 문자열을 지정 스트림에 기록함 */
    write_hex64(file, world->rng.inc);
    fputs("\n", file); /* 문자열을 지정 스트림에 기록함 */
}

static void write_economy(FILE *file, const World *world) { /* 현재 자원 수량·저장 한도와 오늘·어제 장부를 기록함 */
    int32_t i; /* i 저장 공간을 선언함 */
    fputs("[resources]\n", file);
    fprintf(file, "capacity=%d\n", (int)world->bank.capacity);
    for (i = 0; i < CORE_RES_COUNT; i++) { /* i = 0부터 i < CORE_RES_COUNT 동안 반복함 */
        fprintf(file, "%s=%d\n", RESOURCE_KEYS[i], (int)world->bank.amount[i]);
    }
    fputs("[ledger]\n", file); /* 문자열을 지정 스트림에 기록함 */
    for (i = 0; i < CORE_RES_COUNT; i++) {
        fprintf(file, "today_%s=", RESOURCE_KEYS[i]);
        write_int_list(file, world->ledger.today[i], CORE_LEDGER_COUNT); /* int 목록 처리를 기록함 (write_int_list) */
        fprintf(file, "yesterday_%s=", RESOURCE_KEYS[i]);
        write_int_list(file, world->ledger.yesterday[i], CORE_LEDGER_COUNT); /* int 목록 처리를 기록함 (write_int_list) */
    }
}

static void write_map(FILE *file, const World *world) { /* 지도 크기·지형과 도로 배열을 기록함 */
    const Grid *grid = &world->grid;
    int32_t x;
    int32_t y; /* 세로좌표(y) 저장 공간을 선언함 */
    fputs("[map]\n", file);
    fprintf(file, "size=%d,%d\n", (int)grid->width, (int)grid->height);
    for (y = 0; y < grid->height; y++) { /* y = 0부터 y < grid->height 동안 반복함 */
        fputs("row=", file);
        for (x = 0; x < grid->width; x++) {
            fputc(grid_terrain_symbol(grid->terrain[grid_index(grid, x, y)]), file); /* 문자 하나를 파일 스트림에 기록함 */
        }
        fputc('\n', file); /* 문자 하나를 파일 스트림에 기록함 */
    }
    for (y = 0; y < grid->height; y++) {
        fputs("road=", file); /* 문자열을 지정 스트림에 기록함 */
        for (x = 0; x < grid->width; x++) {
            fputc('0' + grid->road[grid_index(grid, x, y)], file); /* 문자 하나를 파일 스트림에 기록함 */
        }
        fputc('\n', file); /* 문자 하나를 파일 스트림에 기록함 */
    }
}

static void write_buildings(FILE *file, const World *world) { /* 건물별 위치·상태·운영 필드를 기록함 */
    int32_t i;
    fputs("[buildings]\n", file);
    for (i = 0; i < world->building_count; i++) { /* i = 0부터 i < world->building_count 동안 반복함 */
        const Building *b = world->buildings[i];
        int32_t values[BUILDING_FIELDS];
        values[0] = b->id; /* values[0]: b의 식별자(id) 저장 */
        values[1] = b->type;
        values[2] = b->x;
        values[3] = b->y; /* values[3]: b의 세로좌표(y) 저장 */
        values[4] = b->w;
        values[5] = b->h;
        values[6] = b->state; /* values[6]: b의 상태(state) 저장 */
        values[7] = b->hp;
        values[8] = b->build_progress;
        values[9] = b->door_x; /* values[9]: b의 door 가로좌표(door_x) 저장 */
        values[10] = b->door_y;
        values[11] = b->auto_assign;
        values[12] = b->work_milli[0]; /* values[12]: b->work_milli[0] 저장 */
        values[13] = b->work_milli[1];
        values[14] = b->flags;
        fputs("building=", file); /* 문자열을 지정 스트림에 기록함 */
        write_int_list(file, values, BUILDING_FIELDS); /* int 목록 처리를 기록함 (write_int_list) */
    }
}

static const char *trait_key(const World *world, int32_t trait) { /* 주민 특성 번호에 대응하는 정의 키를 구함 */
    return (trait >= 0 && trait < world->defs.trait_count) ? world->defs.traits[trait].key : "-";
}

static void write_villagers(FILE *file, const World *world) { /* 주민의 신원·욕구·배치·숙련 상태를 기록함 */
    int32_t i;
    int32_t k;
    fputs("[villagers]\n", file); /* 문자열을 지정 스트림에 기록함 */
    for (i = 0; i < world->villager_count; i++) {
        const Villager *v = world->villagers[i];
        int32_t values[VILLAGER_INT_FIELDS]; /* values[VILLAGER_INT_FIELDS] 저장 공간을 선언함 */
        values[0] = v->id;
        values[1] = v->age;
        values[2] = v->stats.strength; /* values[2]: v->stats.strength 저장 */
        values[3] = v->stats.intellect;
        values[4] = v->stats.dexterity;
        values[5] = v->stats.vitality; /* values[5]: v->stats.vitality 저장 */
        values[6] = v->needs.hunger;
        values[7] = v->needs.rest;
        values[8] = v->needs.safety; /* values[8]: v->needs.safety 저장 */
        values[9] = v->needs.housing;
        values[10] = v->mood;
        values[11] = v->health; /* values[11]: v의 건강도(health) 저장 */
        values[12] = v->flags;
        values[13] = v->home != NULL ? v->home->id : 0;
        values[14] = v->workplace != NULL ? v->workplace->id : 0; /* values[14]: v->workplace != NULL ? v->workplace->id : 0 저장 */
        values[15] = v->state;
        values[16] = v->intent_rev;
        values[17] = v->intent_flags; /* values[17]: v의 행동의도 표식(intent_flags) 저장 */
        values[18] = v->target != NULL ? v->target->id : 0;
        values[19] = v->target_x;
        values[20] = v->target_y; /* values[20]: v의 목표세로좌표(target_y) 저장 */
        values[21] = v->at_target;
        values[22] = v->loc_x;
        values[23] = v->loc_y; /* values[23]: v의 loc 세로좌표(loc_y) 저장 */
        values[24] = v->state_ticks;
        values[25] = v->hold_ticks;
        values[26] = v->low_mood_ticks; /* values[26]: v의 하한 기분 틱수(low_mood_ticks) 저장 */
        values[27] = v->hunger_acc;
        values[28] = v->rest_acc;
        values[29] = v->story_flags; /* values[29]: v의 story 표식(story_flags) 저장 */
        values[30] = v->blocked_day;
        values[31] = v->sick_ticks;
        values[32] = v->heal_ticks; /* values[32]: v의 heal 틱수(heal_ticks) 저장 */
        values[33] = v->sex;
        values[34] = v->appearance;
        fputs("villager=", file); /* 문자열을 지정 스트림에 기록함 */
        for (k = 0; k < VILLAGER_INT_FIELDS; k++) {
            fprintf(file, "%d,", (int)values[k]); /* 지정 스트림에 서식 문자열을 기록함 */
        }
        fprintf(file, "%s,%s,%s\n", trait_key(world, v->traits[0]), trait_key(world, v->traits[1]), v->name); /* 지정 스트림에 서식 문자열을 기록함 */
    }
}

static void write_pressure(FILE *file, const World *world) { /* 적·습격 등 외부 압력 상태를 기록함 */
    const Nature *nature = &world->nature;
    int32_t i;
    fputs("[nature]\n", file); /* 문자열을 지정 스트림에 기록함 */
    fprintf(file, "weather=%d\nevent=%d\nevent_days=%d\n", (int)nature->weather, (int)nature->event,
            (int)nature->event_days);
    fprintf(file, "forecast=%d\nforecast_days=%d\ncalm_days=%d\ncold_houses=%d\n", (int)nature->forecast, /* 지정 스트림에 서식 문자열을 기록함 */
            (int)nature->forecast_days, (int)nature->calm_days, (int)nature->cold_houses);
    fputs("[market]\nprices=", file);
    write_int_list(file, world->market.price, CORE_RES_COUNT); /* int 목록 처리를 기록함 (write_int_list) */
    fputs("[merchant]\n", file);
    fprintf(file, "days_left=%d\nnext_visit=%d\n", (int)world->merchant.days_left,
            (int)world->merchant.next_visit_day); /* fprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    for (i = 0; i < world->merchant.deal_count; i++) {
        const MerchantDeal *deal = &world->merchant.deals[i];
        int32_t values[5]; /* values[5] 저장 공간을 선언함 */
        values[0] = deal->give_resource;
        values[1] = deal->give_amount;
        values[2] = deal->get_resource; /* values[2]: deal의 조회 자원(get_resource) 저장 */
        values[3] = deal->get_amount;
        values[4] = deal->taken;
        fputs("deal=", file); /* 문자열을 지정 스트림에 기록함 */
        write_int_list(file, values, 5);
    }
    fputs("[threat]\n", file); /* 문자열을 지정 스트림에 기록함 */
    fprintf(file, "next_raid=%d\nraids_done=%d\n", (int)world->threat.next_raid_id,
            (int)world->threat.raids_done);
    for (i = 0; i < world->threat.threat_count; i++) { /* i = 0부터 i < world->threat.threat_count 동안 반복함 */
        const Threat *threat = &world->threat.threats[i];
        int32_t values[5];
        values[0] = threat->type; /* values[0]: threat의 종류(type) 저장 */
        values[1] = threat->direction;
        values[2] = threat->eta_tick;
        values[3] = threat->strength; /* values[3]: threat의 힘(strength) 저장 */
        values[4] = threat->near_warned;
        fputs("threat=", file);
        write_int_list(file, values, 5); /* int 목록 처리를 기록함 (write_int_list) */
    }
}

static void write_research(FILE *file, const World *world) { /* 현재 연구와 완료 연구 목록을 기록함 */
    const ResearchState *research = &world->research;
    int32_t written = 0;
    int32_t i; /* i 저장 공간을 선언함 */
    fputs("[research]\ndone=", file);
    for (i = 0; i < world->defs.research_count && i < 32; i++) {
        if (research->done & (1u << i)) { /* research->done & (1u << i) 조건에 따라 분기함 */
            fprintf(file, written == 0 ? "%s" : ",%s", world->defs.research[i].key);
            written++; /* 작성개수(written)를 1 증가시킴 */
        }
    }
    fputs(written == 0 ? "none\n" : "\n", file); /* 문자열을 지정 스트림에 기록함 */
    fprintf(file, "active=%s\n", research->active >= 0 ? world->defs.research[research->active].key : "none");
    fprintf(file, "progress=%d\n", (int)research->progress_milli); /* 지정 스트림에 서식 문자열을 기록함 */
}

static void write_progress(FILE *file, const World *world) { /* 승급·안내·승패 등 진행 상태를 기록함 */
    int32_t stats[6]; /* stats[6] 저장 공간을 선언함 */
    int32_t tutorial[2];
    fputs("[progress]\n", file);
    fprintf(file, "rank_ready=%d\noutcome=%d\nlose_reason=%d\n", (int)world->rank_ready_announced, /* 지정 스트림에 서식 문자열을 기록함 */
            (int)world->outcome, (int)world->lose_reason);
    tutorial[0] = world->tutorial_done;
    tutorial[1] = world->tutorial_flags; /* tutorial[1]: world의 튜토리얼 표식(tutorial_flags) 저장 */
    fputs("tutorial=", file);
    write_int_list(file, tutorial, 2);
    { /* 자원 keys(RESOURCE_KEYS)의 순서에 맞춰 { 초기 데이터를 배치함 */
        int32_t guide[3] = {world->guide.active, world->guide.step, world->guide.flags};
        fputs("guide=", file); /* 튜토리얼 안내: 켜짐, 단계, 예약 (스키마 14) */
        write_int_list(file, guide, 3);
    }
    fputs("achievement_completed=", file); /* 문자열을 지정 스트림에 기록함 */
    write_int_list(file, world->achievements.completed, CORE_ACHIEVEMENT_COUNT);
    fputs("achievement_claimed=", file);
    write_int_list(file, world->achievements.claimed, CORE_ACHIEVEMENT_COUNT); /* int 목록 처리를 기록함 (write_int_list) */
    {
        int32_t totals[ACH_TOTAL_COUNT + 1];
        totals[0] = world->achievements.unlocked_rank; /* totals[0]: world->achievements.unlocked_rank 저장 */
        memcpy(totals + 1, world->achievements.totals, sizeof(world->achievements.totals));
        fputs("achievement_totals=", file);
        write_int_list(file, totals, ACH_TOTAL_COUNT + 1); /* int 목록 처리를 기록함 (write_int_list) */
    }
    stats[0] = world->stats.peak_population;
    stats[1] = world->stats.enemies_killed; /* stats[1]: world->stats.enemies_killed 저장 */
    stats[2] = world->stats.villagers_died;
    stats[3] = world->stats.villagers_left;
    stats[4] = world->stats.buildings_built; /* stats[4]: world->stats.buildings_built 저장 */
    stats[5] = world->stats.victory_day;
    fputs("stats=", file);
    write_int_list(file, stats, 6); /* int 목록 처리를 기록함 (write_int_list) */
}

#define SAVE_CHECKSUM_MAGIC "MAGICCASTLE_CHECKSUM"
#define SAVE_CHECKSUM_BYTES ((long)(sizeof(SAVE_CHECKSUM_MAGIC) - 1 + 1 + 20 + 1 + 8 + 1)) /* 저장 검사합 바이트(SAVE_CHECKSUM_BYTES) 상수를 ((long)(sizeof(SAVE_CHECKSUM_MAGIC) - 1 + 1 + 2…로 정의함 */
static int payload_crc(FILE *file, long length, uint32_t *out) { /* 검사합 항목 앞의 저장 본문 CRC32를 계산함 */
    unsigned char buffer[4096];
    uint32_t crc = UINT32_MAX; /* 검사합(crc): 초기값으로 uint32 최댓값(UINT32_MAX) 이용 */
    while (length > 0) {
        size_t want = length > (long)sizeof(buffer) ? sizeof(buffer) : (size_t)length;
        if (fread(buffer, 1, want, file) != want) /* fread(buffer, 1, want, file) != want 조건에 따라 분기함 */
            return 0;
        for (size_t i = 0; i < want; i++) {
            crc ^= buffer[i]; /* 검사합(crc): buffer[i] 비트를 반전함 */
            for (int bit = 0; bit < 8; bit++)
                crc = (crc >> 1) ^ ((0u - (crc & 1u)) & UINT32_C(0xedb88320)); /* 검사합(crc): (crc >> 1) ^ ((0u - (crc & 1u)) & UINT32_C(0xedb88320)) 저장 */
        }
        length -= (long)want; /* 길이(length): (long)want 뺌 */
    }
    *out = ~crc;
    return 1; /* 1 반환 */
}
static int append_checksum(FILE *file) { /* 완성된 저장 본문의 검사합을 파일 끝에 덧붙임 */
    uint32_t crc; /* 검사합(crc) 저장 공간을 선언함 */
    long size;
    if (fflush(file) != 0 || (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0 ||
        !payload_crc(file, size, &crc) || fseek(file, 0, SEEK_END) != 0) /* if의 조건식에 !payload_crc(file, size, &crc) || fseek(file, 0, SEEK_END) != 0) 항목을 결합함 */
        return CORE_ERR_FILE_IO;
    if (fprintf(file, "%s %020llu %08x\n", SAVE_CHECKSUM_MAGIC, (unsigned long long)size, (unsigned)crc) <
            0 || /* if의 조건식에 0 || 항목을 결합함 */
        fflush(file) != 0)
        return CORE_ERR_FILE_IO;
    return CORE_OK; /* 성공 코드를 반환함 */
}
static int verify_checksum(FILE *file) { /* 저장 본문의 CRC32와 기록된 검사합을 대조함 */
    long cursor = ftell(file), end; /* 커서(cursor): 초기값으로 ftell(file), end 이용 */
    char footer[80], *last;
    uint32_t actual;
    unsigned long long declared; /* 현재 연산식에 필요한 후속 값·조건을 이어 결합함 */
    unsigned long expected;
    if (cursor < 0 || fseek(file, 0, SEEK_END) != 0 || (end = ftell(file)) < SAVE_CHECKSUM_BYTES ||
        fseek(file, end - SAVE_CHECKSUM_BYTES, SEEK_SET) != 0) /* 파일 읽기·쓰기 위치를 이동함 */
        return 0;
    if (fread(footer, 1, (size_t)SAVE_CHECKSUM_BYTES, file) != (size_t)SAVE_CHECKSUM_BYTES)
        return 0; /* 0 반환 */
    footer[SAVE_CHECKSUM_BYTES] = 0;
    size_t prefix = sizeof(SAVE_CHECKSUM_MAGIC) - 1;
    if (memcmp(footer, SAVE_CHECKSUM_MAGIC, prefix) != 0 || footer[prefix] != ' ' || /* memcmp(footer, SAVE_CHECKSUM_MAGIC, prefix) != 0 || footer[prefix] != ' ' || 조건에 따라 분기함 */
        footer[prefix + 21] != ' ' || footer[SAVE_CHECKSUM_BYTES - 1] != '\n')
        return 0;
    for (size_t i = prefix + 1; i < prefix + 21; i++) /* size_t i = prefix + 1부터 i < prefix + 21 동안 반복함 */
        if (footer[i] < '0' || footer[i] > '9')
            return 0;
    errno = 0; /* errno: 0 저장 */
    declared = strtoull(footer + prefix + 1, &last, 10);
    if (errno || last != footer + prefix + 21 || declared != (unsigned long long)(end - SAVE_CHECKSUM_BYTES))
        return 0; /* 0 반환 */
    errno = 0;
    expected = strtoul(last + 1, &last, 16);
    if (errno || expected > UINT32_MAX || last != footer + SAVE_CHECKSUM_BYTES - 1) /* errno || expected > UINT32_MAX || last != footer + SAVE_CHECKSUM_BYTES - 1 조건에 따라 분기함 */
        return 0;
    if (fseek(file, 0, SEEK_SET) != 0 || !payload_crc(file, end - SAVE_CHECKSUM_BYTES, &actual) ||
        actual != (uint32_t)expected || fseek(file, cursor, SEEK_SET) != 0) /* if의 조건식에 actual != (uint32_t)expected || fseek(file, cursor, SEEK_SET) != 0) 항목을 결합함 */
        return 0;
    return 1; /* 1 반환 */
}

static int write_world(FILE *file, const World *world) { /* 저장 구역들을 순서대로 기록하고 검사합을 완성함 */
    fprintf(file, "%s %d\n", SAVE_MAGIC, SAVE_VERSION); /* 지정 스트림에 서식 문자열을 기록함 */
    fputs(u8"# 마법성채 키우기 저장 파일입니다. 직접 고치면 불러오지 못할 수 있습니다.\n", file);
    write_meta(file, world);
    write_economy(file, world); /* economy 처리를 기록함 (write_economy) */
    write_map(file, world);
    write_research(file, world);
    write_buildings(file, world); /* 건물목록 처리를 기록함 (write_buildings) */
    write_villagers(file, world);
    write_pressure(file, world);
    write_progress(file, world); /* 진행 처리를 기록함 (write_progress) */
    (void)expansion_save(file, world);
    battle_save(file, world);
    pests_save(file, world); /* pests 처리를 저장함 (pests_save) */
    fputs("[end]\n", file);
    return ferror(file) ? CORE_ERR_FILE_IO : CORE_OK; /* ferror(file) ? CORE_ERR_FILE_IO : CORE_OK 반환 */
}

/* base 뒤에 suffix 를 붙인 새 문자열 (호출한 쪽이 mem_free) */
static char *path_with_suffix(const char *base, const char *suffix) { /* 원본 경로에 임시·백업용 접미사를 붙임 */
    size_t base_length = strlen(base);
    size_t suffix_length = strlen(suffix); /* suffix 길이(suffix_length): 초기값으로 문자열 바이트 길이 이용 */
    char *joined = (char *)mem_malloc(base_length + suffix_length + 1);
    if (joined == NULL) {
        return NULL; /* 널 포인터 반환 */
    }
    memcpy(joined, base, base_length);
    memcpy(joined + base_length, suffix, suffix_length + 1); /* suffix 내용을 joined + base_length로 복사함 */
    return joined;
}

int save_write(const World *world, const char *path) { /* 임시 저장 검증 후 원본 파일을 원자적으로 교체함 */
    char *tmp_path;
    char *bak_path;
    FILE *file; /* 파일 스트림(file) 저장 공간을 선언함 */
    int rc = CORE_OK;

    /* 망가진 상태를 저장하면 멀쩡한 예전 세이브까지 덮어쓰게 되므로 거부합니다 */
    if (validate_world(world, NULL, NULL) != 0) {
        return CORE_ERR_INVALID_ARG; /* CORE_ERR_INVALID_ARG 오류를 호출자에게 반환함 */
    }
    tmp_path = path_with_suffix(path, ".tmp");
    bak_path = path_with_suffix(path, ".bak"); /* bak 이동경로(bak_path): path_with_suffix 반환값 저장 */
    if (tmp_path == NULL || bak_path == NULL) {
        mem_free(tmp_path);
        mem_free(bak_path); /* 추적 할당한 메모리를 해제함 */
        return CORE_ERR_OUT_OF_MEMORY;
    }

    /* 1) 임시 파일에 씁니다. 줄바꿈을 OS 마다 바꾸지 않도록 바이너리 모드("wb")를 씁니다 */
    file = platform_fopen_utf8(tmp_path, "w+b");
    if (file == NULL) {
        rc = CORE_ERR_FILE_OPEN; /* rc: 코어 err 파일 열기(CORE_ERR_FILE_OPEN) 저장 */
    } else {
        rc = write_world(file, world);
        if (rc == CORE_OK) /* rc == CORE_OK 조건에 따라 분기함 */
            rc = append_checksum(file);
        if (fclose(file) != 0 && rc == CORE_OK) {
            rc = CORE_ERR_FILE_IO; /* rc: 코어 err 파일 io(CORE_ERR_FILE_IO) 저장 */
        }
    }
    /* 2) 기존 세이브를 .bak 으로 복사해 둡니다 */
    if (rc == CORE_OK && platform_file_exists(path) && platform_copy_file(path, bak_path) != 0) {
        rc = CORE_ERR_FILE_IO; /* rc: 코어 err 파일 io(CORE_ERR_FILE_IO) 저장 */
    }
    /* 3) 임시 파일로 한 번에 바꿔치기합니다. 중간에 꺼져도 예전 세이브나 새 세이브 중 하나는 온전합니다 */
    if (rc == CORE_OK && platform_replace_file(tmp_path, path) != 0) {
        rc = CORE_ERR_FILE_IO; /* rc: 코어 err 파일 io(CORE_ERR_FILE_IO) 저장 */
    }
    if (rc != CORE_OK && rc != CORE_ERR_FILE_OPEN) {
        (void)platform_remove_file(tmp_path); /* 한글 경로의 파일을 제거함 */
    }
    mem_free(tmp_path);
    mem_free(bak_path); /* 추적 할당한 메모리를 해제함 */
    return rc;
}

/* ====================================================================== */
/* 읽기                                                                    */
/* ====================================================================== */

int save_migrate_v16(const World *world, const char *path) { /* 이관 v16 관련 처리를 수행함 */
    char *backup = path_with_suffix(path, world->load_version==16?".v16.bak":".v17.bak");
    if (!backup) return CORE_ERR_OUT_OF_MEMORY; /* !backup이면 CORE_ERR_OUT_OF_MEMORY 오류를 반환함 */
    int rc = CORE_OK;
    if (!platform_file_exists(backup) && platform_copy_file(path, backup) != 0)
        rc = CORE_ERR_FILE_IO; /* rc: 코어 err 파일 io(CORE_ERR_FILE_IO) 저장 */
    if (rc == CORE_OK) rc = save_write(world, path);
    mem_free(backup);
    return rc; /* rc 반환 */
}

/* 길이를 모르는 줄을 읽기 위해 버퍼를 realloc 으로 키워 가며 씁니다 */
typedef struct LineReader {
    FILE *file;
    char *buffer; /* 버퍼(buffer) 저장 공간을 선언함 */
    size_t capacity;
    int32_t line_number; /* 줄 번호(line_number) 저장 공간을 선언함 */
} LineReader;

/* 한 줄을 읽어 buffer 에 넣습니다 ('\n', '\r' 제거). 1 = 읽음, 0 = 파일 끝, 음수 = 오류 */
static int read_line(LineReader *reader) { /* 파일에서 길이를 확인하며 다음 줄을 읽음 */
    size_t length = 0;
    int c = EOF; /* c: 초기값으로 EOF 이용 */

    while ((c = fgetc(reader->file)) != EOF) {
        if (c == '\n') {
            break; /* 현재 반복 또는 선택 분기를 종료함 */
        }
        if (c == '\0') {
            reader->line_number++; /* reader의 줄 번호(line_number)를 1 증가시킴 */
            return CORE_ERR_FORMAT; /* 텍스트 파일에 '\0' 이 있으면 망가진 것 */
        }
        if (length + 1 >= reader->capacity) {
            size_t new_capacity = reader->capacity * 2; /* 새값 용량(new_capacity): 초기값으로 reader->capacity * 2 이용 */
            char *grown;
            if (new_capacity > SAVE_LINE_MAX) {
                reader->line_number++; /* reader의 줄 번호(line_number)를 1 증가시킴 */
                return CORE_ERR_FORMAT;
            }
            grown = (char *)mem_realloc(reader->buffer, new_capacity); /* grown: mem_realloc 반환값 저장 */
            if (grown == NULL) {
                return CORE_ERR_OUT_OF_MEMORY; /* 원래 buffer 는 그대로라 나중에 해제됩니다 */
            }
            reader->buffer = grown;
            reader->capacity = new_capacity; /* reader의 용량(capacity): 새값 용량(new_capacity) 저장 */
        }
        reader->buffer[length++] = (char)c; /* reader->buffer[length++]: (char)c 저장 */
    }
    if (ferror(reader->file)) {
        return CORE_ERR_FILE_IO; /* CORE_ERR_FILE_IO 오류를 호출자에게 반환함 */
    }
    if (c == EOF && length == 0) {
        return 0; /* 0 반환 */
    }
    if (length > 0 && reader->buffer[length - 1] == '\r') {
        length--; /* Windows 메모장 등이 넣는 CRLF */
    }
    reader->buffer[length] = '\0';
    reader->line_number++; /* reader의 줄 번호(line_number)를 1 증가시킴 */
    return 1;
}

/* 주민의 연결은 모든 건물을 읽은 뒤에 이어야 하므로 id 를 잠시 적어 둡니다 */
typedef struct PendingLinks {
    int32_t home;
    int32_t workplace; /* 일터(workplace) 저장 공간을 선언함 */
    int32_t target;
} PendingLinks;

/* 불러오는 중인 상태 */
typedef struct LoadState {
    World *world;
    int32_t section;        /* 지금 섹션 (SECTIONS 의 번호), -1 = 아직 없음 */
    uint32_t sections_seen; /* 섹션별 비트 */
    uint32_t keys_seen[17]; /* 섹션마다 읽은 키 비트 */
    int32_t rows_read;
    int32_t road_rows_read;
    int32_t cost_revision; /* 비용 개정번호(cost_revision) 저장 공간을 선언함 */
    int ended;           /* [end] 를 읽었으면 1 */
    PendingLinks *links; /* 주민마다 하나 (주민 목록과 같은 순서), 동적 배열 */
    int32_t link_capacity;
} LoadState;

typedef int (*SectionParser)(LoadState *state, const char *key, char *value); /* 콜백 함수 포인터의 인자·반환형을 정의함 */

typedef struct SectionDef {
    const char *name;
    SectionParser parse; /* 분석(parse) 저장 공간을 선언함 */
    uint32_t required_keys; /* 반드시 있어야 하는 키 비트 */
    uint32_t requires;      /* 먼저 읽혀 있어야 하는 섹션 비트 */
} SectionDef;

/* 이 키를 처음 읽었으면 1, 같은 키가 두 번 나왔으면 0 */
static int mark_key(LoadState *state, int bit) { /* 필수 저장 키의 출현 여부를 비트로 기록함 */
    uint32_t mask = 1u << bit;
    if (state->keys_seen[state->section] & mask) { /* state->keys_seen[state->section] & mask 조건에 따라 분기함 */
        return 0;
    }
    state->keys_seen[state->section] |= mask; /* state->keys_seen[state->section]: 마스크(mask) 비트 표식을 합침 */
    return 1;
}

/* 10진 정수 하나. 앞뒤 공백, 범위 밖, 숫자 아닌 글자를 모두 거부합니다 */
static int parse_i32(const char *text, int32_t min, int32_t max, int32_t *out) { /* parse_i32: 정수 범위와 남는 문자를 확인하며 필드를 읽음 */
    char *end = NULL;
    long value; /* 값(value) 저장 공간을 선언함 */

    if (!((text[0] >= '0' && text[0] <= '9') || (text[0] == '-' && text[1] >= '0' && text[1] <= '9'))) {
        return 0; /* 0 반환 */
    }
    errno = 0;
    value = strtol(text, &end, 10); /* 값(value): strtol 반환값 저장 */
    if (errno != 0 || end == NULL || *end != '\0' || value < min || value > max) {
        return 0; /* 0 반환 */
    }
    *out = (int32_t)value;
    return 1; /* 1 반환 */
}

/* "a,b" 형식의 정수 두 개 */
static int parse_pair(const char *text, int32_t min, int32_t max, int32_t *out_a, int32_t *out_b) { /* 구분자로 이어진 두 정수 필드를 읽음 */
    char first[16];
    const char *comma = strchr(text, ','); /* comma: 초기값으로 문자의 첫 위치 이용 */
    size_t length;

    if (comma == NULL) {
        return 0; /* 0 반환 */
    }
    length = (size_t)(comma - text);
    if (length == 0 || length >= sizeof(first)) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
        return 0;
    }
    memcpy(first, text, length); /* 문자열(text) 내용을 첫값(first)로 복사함 */
    first[length] = '\0';
    return parse_i32(first, min, max, out_a) && parse_i32(comma + 1, min, max, out_b); /* parse_i32 반환값 반환 */
}

/* 쉼표로 나뉜 정수 count 개를 읽습니다. 성공하면 마지막 쉼표 뒤(남은 글자)의 위치, 실패하면 NULL.
 * exact 가 1 이면 남은 글자가 없어야 합니다. text 를 직접 고칩니다(쉼표 → '\0') */
static char *parse_int_list(char *text, int32_t *out, int32_t count, int exact) { /* 정수 목록의 원소 수와 값 형식을 검사함 */
    char *cursor = text;
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < count; i++) {
        char *comma = strchr(cursor, ',');
        int last = (i == count - 1); /* 마지막값(last): 초기값으로 (i == count - 1) 이용 */
        if (comma != NULL && !(last && exact)) {
            *comma = '\0';
        } else if (!(last && exact) || comma != NULL) { /* 앞 조건이 아니면 !(last && exact) || comma != NULL 조건에 따라 분기함 */
            return NULL;
        }
        if (!parse_i32(cursor, INT32_MIN + 1, INT32_MAX, &out[i])) { /* !parse_i32(cursor, INT32_MIN + 1, INT32_MAX, &out[i]) 조건에 따라 분기함 */
            return NULL;
        }
        cursor = (last && exact) ? cursor + strlen(cursor) : comma + 1; /* 커서(cursor): (last && exact) ? cursor + strlen(cursor) : comma + 1 저장 */
    }
    return cursor; /* 커서(cursor) 반환 */
}

/* 정확히 16자리 16진수 */
static int parse_hex64(const char *text, uint64_t *out) { /* 16진수 문자열을 64비트 정수로 읽음 */
    uint64_t value = 0;
    int i; /* i 저장 공간을 선언함 */
    for (i = 0; i < 16; i++) {
        char c = text[i];
        uint64_t digit; /* digit 저장 공간을 선언함 */
        if (c >= '0' && c <= '9') {
            digit = (uint64_t)(c - '0');
        } else if (c >= 'a' && c <= 'f') { /* 앞 조건이 아니면 c >= 'a' && c <= 'f' 조건에 따라 분기함 */
            digit = (uint64_t)(c - 'a' + 10);
        } else {
            return 0; /* 0 반환 */
        }
        value = (value << 4) | digit; /* 값(value): (value << 4) | digit 저장 */
    }
    if (text[16] != '\0') {
        return 0; /* 0 반환 */
    }
    *out = value;
    return 1; /* 1 반환 */
}

static int parse_meta(LoadState *state, const char *key, char *value) { /* 저장 기본 정보의 키·값을 읽고 검사함 */
    World *world = state->world; /* 월드(world): 초기값으로 state의 월드(world) 이용 */
    if (strcmp(key, "ruleset") == 0 && mark_key(state, 8)) {
        if (!parse_i32(value, 1, 1, &world->ruleset))
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        return expansion_allocate(world);
    }
    if (strcmp(key, "name") == 0 && mark_key(state, 0)) { /* strcmp(key, "name") == 0 && mark_key(state, 0) 조건에 따라 분기함 */
        return world_set_name(world, value) == CORE_OK ? CORE_OK : CORE_ERR_FORMAT;
    }
    if (strcmp(key, "difficulty") == 0 && mark_key(state, 1)) { /* strcmp(key, "difficulty") == 0 && mark_key(state, 1) 조건에 따라 분기함 */
        return parse_i32(value, 0, CORE_DIFF_COUNT - 1, &world->difficulty) ? CORE_OK : CORE_ERR_FORMAT;
    }
    if (strcmp(key, "seed") == 0 && mark_key(state, 2)) { /* strcmp(key, "seed") == 0 && mark_key(state, 2) 조건에 따라 분기함 */
        return parse_i32(value, 0, INT32_MAX, &world->seed) ? CORE_OK : CORE_ERR_FORMAT;
    }
    if (strcmp(key, "keep") == 0 && mark_key(state, 3)) { /* strcmp(key, "keep") == 0 && mark_key(state, 3) 조건에 따라 분기함 */
        return parse_pair(value, 0, GRID_MAX_SIZE - 1, &world->keep_x, &world->keep_y) ? CORE_OK
                                                                                       : CORE_ERR_FORMAT; /* if의 조건식에 : CORE_ERR_FORMAT 항목을 결합함 */
    }
    if (strcmp(key, "keep_id") == 0 && mark_key(state, 4)) {
        return parse_i32(value, 1, INT32_MAX - 1, &world->keep_id) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 1, INT32_MAX - 1, &world->keep_id) ? CORE_OK : CORE_ERR_… 반환 */
    }
    if (strcmp(key, "rank") == 0 && mark_key(state, 5)) {
        return parse_i32(value, 0, 5, &world->rank) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, 5, &world->rank) ? CORE_OK : CORE_ERR_FORMAT 반환 */
    }
    if (strcmp(key, "next_ids") == 0 && mark_key(state, 6)) {
        return parse_pair(value, 1, INT32_MAX - 1, &world->next_villager_id, &world->next_building_id) /* parse_pair 반환값 반환 */
                   ? CORE_OK
                   : CORE_ERR_FORMAT; /* if의 조건식에 : CORE_ERR_FORMAT 항목을 결합함 */
    }
    if (strcmp(key, "mourning") == 0 && mark_key(state, 7)) {
        return parse_i32(value, 0, 30, &world->mourning) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, 30, &world->mourning) ? CORE_OK : CORE_ERR_FORMAT 반환 */
    }
    return CORE_ERR_FORMAT; /* 모르는 키이거나 같은 키가 두 번 */
}

static int parse_clock(LoadState *state, const char *key, char *value) { /* 달력·시간 상태를 읽고 범위를 검사함 */
    if (strcmp(key, "tick") == 0 && mark_key(state, 0)) { /* strcmp(key, "tick") == 0 && mark_key(state, 0) 조건에 따라 분기함 */
        return parse_i32(value, 0, CLOCK_MAX_TICK, &state->world->clock.tick) ? CORE_OK : CORE_ERR_FORMAT;
    }
    if (strcmp(key, "cost_revision") == 0 && mark_key(state, 1)) /* strcmp(key, "cost_revision") == 0 && mark_key(state, 1) 조건에 따라 분기함 */
        return parse_i32(value, 0, INT32_MAX - 64, &state->cost_revision) ? CORE_OK : CORE_ERR_FORMAT;
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_rng(LoadState *state, const char *key, char *value) { /* 저장된 난수 상태와 스트림을 복원함 */
    if (strcmp(key, "state") == 0 && mark_key(state, 0)) { /* strcmp(key, "state") == 0 && mark_key(state, 0) 조건에 따라 분기함 */
        return parse_hex64(value, &state->world->rng.state) ? CORE_OK : CORE_ERR_FORMAT;
    }
    if (strcmp(key, "inc") == 0 && mark_key(state, 1)) { /* strcmp(key, "inc") == 0 && mark_key(state, 1) 조건에 따라 분기함 */
        return parse_hex64(value, &state->world->rng.inc) ? CORE_OK : CORE_ERR_FORMAT;
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_resources(LoadState *state, const char *key, char *value) { /* 자원 배열의 수량과 개수를 읽음 */
    ResourceBank *bank = &state->world->bank; /* 자원창고(bank): 초기값으로 &state->world->bank 이용 */
    int i;
    if (strcmp(key, "capacity") == 0 && mark_key(state, 0)) {
        return parse_i32(value, 1, ECO_MAX_AMOUNT, &bank->capacity) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 1, ECO_MAX_AMOUNT, &bank->capacity) ? CORE_OK : CORE_ERR… 반환 */
    }
    for (i = 0; i < CORE_RES_COUNT; i++) {
        if (strcmp(key, RESOURCE_KEYS[i]) == 0 && mark_key(state, i + 1)) { /* strcmp(key, RESOURCE_KEYS[i]) == 0 && mark_key(state, i + 1) 조건에 따라 분기함 */
            return parse_i32(value, 0, ECO_MAX_AMOUNT, &bank->amount[i]) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, ECO_MAX_AMOUNT, &bank->amount[i]) ? CORE_OK : CORE_ER… 반환 */
        }
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_ledger(LoadState *state, const char *key, char *value) { /* 생산·소비 장부의 저장 필드를 읽음 */
    Ledger *ledger = &state->world->ledger; /* 장부(ledger): 초기값으로 &state->world->ledger 이용 */
    int i;
    for (i = 0; i < CORE_RES_COUNT; i++) {
        char expected[32]; /* expected[32] 저장 공간을 선언함 */
        int32_t *target = NULL;
        int bit = -1;
        snprintf(expected, sizeof(expected), "today_%s", RESOURCE_KEYS[i]); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        if (strcmp(key, expected) == 0) {
            target = ledger->today[i];
            bit = i * 2; /* 비트(bit): i * 2 저장 */
        }
        snprintf(expected, sizeof(expected), "yesterday_%s", RESOURCE_KEYS[i]);
        if (strcmp(key, expected) == 0) { /* strcmp(key, expected) == 0 조건에 따라 분기함 */
            target = ledger->yesterday[i];
            bit = i * 2 + 1; /* 비트(bit): i * 2 + 1 저장 */
        }
        if (target != NULL) {
            if (!mark_key(state, bit) || parse_int_list(value, target, CORE_LEDGER_COUNT, 1) == NULL) { /* !mark_key(state, bit) || parse_int_list(value, target, CORE_LEDGER_COUNT, 1) == NULL 조건에 따라 분기함 */
                return CORE_ERR_FORMAT;
            }
            return CORE_OK; /* 성공 코드를 반환함 */
        }
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_map(LoadState *state, const char *key, char *value) { /* 지도 배열을 읽고 타일 값 범위를 검사함 */
    Grid *grid = &state->world->grid; /* 격자(grid): 초기값으로 &state->world->grid 이용 */
    int32_t x;

    if (strcmp(key, "size") == 0 && mark_key(state, 0)) {
        int32_t width; /* 너비(width) 저장 공간을 선언함 */
        int32_t height;
        if (!parse_pair(value, GRID_MIN_SIZE, GRID_MAX_SIZE, &width, &height)) {
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
        if (grid_alloc(grid, width, height) != CORE_OK)
            return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
        return state->world->expansion ? expansion_resize(state->world) : CORE_OK;
    }
    if (grid->terrain == NULL || (int32_t)strlen(value) != grid->width) { /* grid->terrain == NULL || (int32_t)strlen(value) != grid->width 조건에 따라 분기함 */
        return CORE_ERR_FORMAT; /* size 보다 먼저 나왔거나 길이가 틀림 */
    }
    if (strcmp(key, "row") == 0) {
        if (state->rows_read >= grid->height) { /* state->rows_read >= grid->height 조건에 따라 분기함 */
            return CORE_ERR_FORMAT;
        }
        for (x = 0; x < grid->width; x++) { /* x = 0부터 x < grid->width 동안 반복함 */
            int terrain = grid_terrain_from_symbol(value[x]);
            if (terrain < 0) {
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
            }
            grid->terrain[grid_index(grid, x, state->rows_read)] = (uint8_t)terrain; /* grid->terrain[grid_index(grid, x, state->rows_read)]: (uint8_t)terrain 저장 */
        }
        state->rows_read++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "road") == 0) {
        if (state->road_rows_read >= grid->height) { /* state->road_rows_read >= grid->height 조건에 따라 분기함 */
            return CORE_ERR_FORMAT;
        }
        for (x = 0; x < grid->width; x++) { /* x = 0부터 x < grid->width 동안 반복함 */
            if (value[x] < '0' || value[x] > (state->world->expansion ? '4' : '1')) {
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
            }
            grid->road[grid_index(grid, x, state->road_rows_read)] = (uint8_t)(value[x] - '0'); /* grid->road[grid_index(grid, x, state->road_rows_read)]: (uint8_t)(value[x] - '0') 저장 */
        }
        state->road_rows_read++;
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int in_bounds_or_none(const Grid *grid, int32_t x, int32_t y) { /* 좌표가 비어 있거나 지도 안인지 판정함 */
    return (x == -1 && y == -1) || grid_in_bounds(grid, x, y); /* (x == -1 && y == -1) || grid_in_bounds(grid, x, y) 반환 */
}

static int parse_building(LoadState *state, const char *key, char *value) { /* 건물 레코드를 읽어 임시 월드에 등록함 */
    World *world = state->world; /* 월드(world): 초기값으로 state의 월드(world) 이용 */
    int32_t v[BUILDING_FIELDS];
    Building *building;
    const BuildingDef *def; /* 건물 정의(def) 저장 공간을 선언함 */

    if (strcmp(key, "building") != 0 || parse_int_list(value, v, BUILDING_FIELDS, 1) == NULL) {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    def = world_building_def(world, v[1]);
    if (def == NULL || v[1] == CORE_BLD_ROAD || v[0] < 1 || v[0] >= world->next_building_id || /* def == NULL || v[1] == CORE_BLD_ROAD || v[0] < 1 || v[0] >= world->next_building_id || 조건에 따라 분기함 */
        entity_find_building(world, v[0]) != NULL || world->building_count >= SAVE_MAX_BUILDINGS) {
        return CORE_ERR_FORMAT; /* 종류 오류, id 범위 밖, id 중복, 너무 많음 */
    }
    if (v[4] < 1 || v[4] > 8 || v[5] < 1 || v[5] > 8 || !grid_in_bounds(&world->grid, v[2], v[3]) ||
        !grid_in_bounds(&world->grid, v[2] + v[4] - 1, v[3] + v[5] - 1) || v[6] < CORE_BSTATE_CONSTRUCTING || /* if의 조건식에 !grid_in_bounds(&world->grid, v[2] + v[4] - 1, v[3] + v[5] - 1) || v[6] < … 항목을 결합함 */
        v[6] > CORE_BSTATE_RUINED || v[7] < 0 || v[7] > def->max_hp || v[8] < 0 ||
        !in_bounds_or_none(&world->grid, v[9], v[10]) || (v[11] != 0 && v[11] != 1) || v[12] < 0 ||
        v[13] < 0 || v[12] > 1000000 || v[13] > 1000000 || v[14] < 0 || v[14] > CORE_BF_COLD) { /* if의 조건식에 v[13] < 0 || v[12] > 1000000 || v[13] > 1000000 || v[14] < 0 || v[14] > CO… 항목을 결합함 */
        return CORE_ERR_FORMAT;
    }
    building = entity_add_building(world, v[1]); /* 건물(building): entity_add_building 반환값 저장 */
    if (building == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    world->next_building_id--; /* entity_add_building 이 올린 카운터를 되돌리고 저장된 id 를 씀 */
    building->id = v[0];
    building->x = v[2];
    building->y = v[3]; /* building의 세로좌표(y): v[3] 저장 */
    building->w = v[4];
    building->h = v[5];
    building->state = v[6]; /* building의 상태(state): v[6] 저장 */
    building->hp = v[7];
    building->build_progress = v[8];
    building->door_x = v[9]; /* building의 door 가로좌표(door_x): v[9] 저장 */
    building->door_y = v[10];
    building->auto_assign = v[11];
    building->work_milli[0] = v[12]; /* building->work_milli[0]: v[12] 저장 */
    building->work_milli[1] = v[13];
    building->flags = v[14];
    return CORE_OK; /* 성공 코드를 반환함 */
}

static int reserve_links(LoadState *state, int32_t needed) { /* 주거·일터 연결을 나중에 복원할 공간을 확보함 */
    PendingLinks *grown; /* grown 저장 공간을 선언함 */
    int32_t new_capacity;
    if (needed <= state->link_capacity) {
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    new_capacity = state->link_capacity > 0 ? state->link_capacity * 2 : 16;
    grown = (PendingLinks *)mem_realloc(state->links, (size_t)new_capacity * sizeof(PendingLinks)); /* grown: mem_realloc 반환값 저장 */
    if (grown == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    state->links = grown;
    state->link_capacity = new_capacity; /* state의 링크 용량(link_capacity): 새값 용량(new_capacity) 저장 */
    return CORE_OK;
}

/* 특성 키 → 번호. "-" 는 없음. 정의 파일이 바뀌어 모르는 특성이 되면 그냥 없음으로 둡니다 */
static int32_t trait_from_key(const World *world, const char *key) { /* 저장된 특성 키를 현재 정의 번호로 찾음 */
    if (strcmp(key, "-") == 0) {
        return -1; /* -1 반환 */
    }
    return defs_find_trait(&world->defs, key); /* defs_find_trait 반환값 반환 */
}

static int parse_villager(LoadState *state, const char *key, char *value) { /* 주민 레코드와 연결 대상 식별자를 읽음 */
    World *world = state->world; /* 월드(world): 초기값으로 state의 월드(world) 이용 */
    const Grid *grid = &world->grid;
    int32_t v[VILLAGER_INT_FIELDS];
    char *rest; /* rest 저장 공간을 선언함 */
    char *comma;
    char *trait_b;
    char *name; /* 이름(name) 저장 공간을 선언함 */
    Villager *villager;
    int rc;

    if (strcmp(key, "villager") != 0) { /* strcmp(key, "villager") != 0 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    }
    rest = parse_int_list(value, v, VILLAGER_INT_FIELDS, 0); /* rest: parse_int_list 반환값 저장 */
    if (rest == NULL) {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    /* 특성1,특성2,이름 */
    comma = strchr(rest, ',');
    if (comma == NULL) {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    *comma = '\0';
    trait_b = comma + 1; /* trait_b: comma + 1 저장 */
    comma = strchr(trait_b, ',');
    if (comma == NULL) {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    *comma = '\0';
    name = comma + 1; /* 이름(name): comma + 1 저장 */

    if (v[0] < 1 || v[0] >= world->next_villager_id || entity_find_villager(world, v[0]) != NULL ||
        world->villager_count >= SAVE_MAX_VILLAGERS || !text_is_valid_name(name, CORE_NAME_BYTES) ||
        v[1] < 0 || v[1] > 200 || v[2] < 1 || v[2] > 10 || v[3] < 1 || v[3] > 10 || v[4] < 1 || v[4] > 10 || /* if의 조건식에 v[1] < 0 || v[1] > 200 || v[2] < 1 || v[2] > 10 || v[3] < 1 || v[3] > 10 |… 항목을 결합함 */
        v[5] < 1 || v[5] > 10 || v[6] < 0 || v[6] > 100 || v[7] < 0 || v[7] > 100 || v[8] < 0 || v[8] > 100 ||
        v[9] < 0 || v[9] > 100 || v[10] < (world->expansion ? -200 : 0) ||
        v[10] > (world->expansion ? 200 : 100) || v[11] < 1 || v[11] > 100 || v[12] < 0 || v[12] > 255 || /* if의 조건식에 v[10] > (world->expansion ? 200 : 100) || v[11] < 1 || v[11] > 100 || v[12… 항목을 결합함 */
        v[13] < 0 || v[14] < 0 || v[15] < 0 || v[15] >= CORE_VS_COUNT || v[16] < 0 || v[17] < 0 ||
        v[17] > 3 || v[18] < 0 || !grid_in_bounds(grid, v[19], v[20]) || (v[21] != 0 && v[21] != 1) ||
        !grid_in_bounds(grid, v[22], v[23]) || v[24] < 0 || v[25] < 0 || v[26] < 0 || v[27] < 0 || /* if의 조건식에 !grid_in_bounds(grid, v[22], v[23]) || v[24] < 0 || v[25] < 0 || v[26] < 0… 항목을 결합함 */
        v[27] >= 1000 || v[28] < 0 || v[28] >= 1000 || v[29] < 0 || v[30] < -1 || v[31] < 0 ||
        v[31] > NATURE_SICK_TICKS * 2 || v[32] < 0 || v[32] > NATURE_HEAL_TICKS) {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    rc = reserve_links(state, world->villager_count + 1);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    }
    villager = entity_add_villager(world); /* 주민(villager): entity_add_villager 반환값 저장 */
    if (villager == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    world->next_villager_id--; /* 저장된 id 를 씀 */
    villager->id = v[0];
    strcpy(villager->name, name); /* 길이는 text_is_valid_name 으로 확인함 */
    villager->age = v[1];
    villager->stats.strength = v[2];
    villager->stats.intellect = v[3]; /* villager->stats.intellect: v[3] 저장 */
    villager->stats.dexterity = v[4];
    villager->stats.vitality = v[5];
    villager->needs.hunger = v[6]; /* villager->needs.hunger: v[6] 저장 */
    villager->needs.rest = v[7];
    villager->needs.safety = v[8];
    villager->needs.housing = v[9]; /* villager->needs.housing: v[9] 저장 */
    villager->mood = v[10];
    villager->health = v[11];
    villager->flags = v[12]; /* villager의 표식(flags): v[12] 저장 */
    villager->state = v[15];
    villager->intent_rev = v[16];
    villager->intent_flags = v[17]; /* villager의 행동의도 표식(intent_flags): v[17] 저장 */
    villager->target_x = v[19];
    villager->target_y = v[20];
    villager->at_target = v[21]; /* villager의 at 목표(at_target): v[21] 저장 */
    villager->loc_x = v[22];
    villager->loc_y = v[23];
    villager->state_ticks = v[24]; /* villager의 상태 틱수(state_ticks): v[24] 저장 */
    villager->hold_ticks = v[25];
    villager->low_mood_ticks = v[26];
    villager->hunger_acc = v[27]; /* villager의 배고픔 acc(hunger_acc): v[27] 저장 */
    villager->rest_acc = v[28];
    villager->story_flags = v[29];
    villager->blocked_day = v[30]; /* villager의 막힘 일(blocked_day): v[30] 저장 */
    villager->sick_ticks = v[31];
    villager->heal_ticks = v[32];
    if (v[33] < 0 || v[33] > 1 || v[34] < 0 || v[34] > 47 || (v[34] % 2) != v[33]) /* v[33] < 0 || v[33] > 1 || v[34] < 0 || v[34] > 47 || (v[34] % 2) != v[33] 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    villager->sex = v[33];
    villager->appearance = v[34]; /* villager의 appearance: v[34] 저장 */
    villager->traits[0] = trait_from_key(world, rest);
    villager->traits[1] = trait_from_key(world, trait_b);
    /* 연결은 모든 건물을 읽은 뒤 [end] 에서 */
    state->links[world->villager_count - 1].home = v[13];
    state->links[world->villager_count - 1].workplace = v[14];
    state->links[world->villager_count - 1].target = v[18]; /* state->links[world->villager_count - 1].target: v[18] 저장 */
    return CORE_OK;
}

/* [nature]: 키 7개 */
static int parse_nature(LoadState *state, const char *key, char *value) { /* 자연 상태의 필수 저장 필드를 읽음 */
    static const char *const KEYS[7] = {"weather",       "event",     "event_days", "forecast",
                                        "forecast_days", "calm_days", "cold_houses"}; /* KEYS의 순서에 맞춰 "forecast_days", "calm_days", "cold_houses"} 초기 데이터를 배치함 */
    static const int32_t MAX[7] = {
        CORE_WEATHER_COUNT - 1, CORE_NATURE_COUNT - 1, 30, CORE_NATURE_COUNT - 1, 30,
        CLOCK_MAX_DAYS,         SAVE_MAX_BUILDINGS}; /* CLOCK_MAX_DAYS, SAVE_MAX_BUILDINGS} 열거 항목을 정의함 */
    Nature *nature = &state->world->nature;
    int32_t *fields[7];
    int i; /* i 저장 공간을 선언함 */
    fields[0] = &nature->weather;
    fields[1] = &nature->event;
    fields[2] = &nature->event_days; /* fields[2]: &nature의 사건 일수(event_days) 저장 */
    fields[3] = &nature->forecast;
    fields[4] = &nature->forecast_days;
    fields[5] = &nature->calm_days; /* fields[5]: &nature의 calm 일수(calm_days) 저장 */
    fields[6] = &nature->cold_houses;
    for (i = 0; i < 7; i++) {
        if (strcmp(key, KEYS[i]) == 0 && mark_key(state, i)) { /* strcmp(key, KEYS[i]) == 0 && mark_key(state, i) 조건에 따라 분기함 */
            return parse_i32(value, 0, MAX[i], fields[i]) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, MAX[i], fields[i]) ? CORE_OK : CORE_ERR_FORMAT 반환 */
        }
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_market(LoadState *state, const char *key, char *value) { /* 거래소의 재고·이용 상태를 읽음 */
    if (strcmp(key, "prices") == 0 && mark_key(state, 0)) { /* strcmp(key, "prices") == 0 && mark_key(state, 0) 조건에 따라 분기함 */
        return parse_int_list(value, state->world->market.price, CORE_RES_COUNT, 1) != NULL ? CORE_OK
                                                                                            : CORE_ERR_FORMAT; /* if의 조건식에 : CORE_ERR_FORMAT 항목을 결합함 */
    }
    return CORE_ERR_FORMAT; /* 가격의 범위는 불변 조건 검사기가 확인 */
}

static int parse_merchant(LoadState *state, const char *key, char *value) { /* 떠돌이 상인의 방문·교환 상태를 읽음 */
    Merchant *merchant = &state->world->merchant; /* 상인(merchant): 초기값으로 &state->world->merchant 이용 */
    if (strcmp(key, "days_left") == 0 && mark_key(state, 0)) {
        return parse_i32(value, 0, MERCHANT_STAY_DAYS, &merchant->days_left) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, MERCHANT_STAY_DAYS, &merchant->days_left) ? CORE_OK :… 반환 */
    }
    if (strcmp(key, "next_visit") == 0 && mark_key(state, 1)) {
        return parse_i32(value, 0, CLOCK_MAX_DAYS, &merchant->next_visit_day) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, CLOCK_MAX_DAYS, &merchant->next_visit_day) ? CORE_OK … 반환 */
    }
    if (strcmp(key, "deal") == 0 && merchant->deal_count < CORE_MERCHANT_MAX_DEALS) {
        int32_t v[5]; /* v[5] 저장 공간을 선언함 */
        MerchantDeal *deal;
        if (parse_int_list(value, v, 5, 1) == NULL || v[0] < 0 || v[0] >= CORE_RES_COUNT || v[1] < 1 ||
            v[1] > 100000 || v[2] < 0 || v[2] >= CORE_RES_COUNT || v[3] < 1 || v[3] > 100000 || v[4] < 0 || /* if의 조건식에 v[1] > 100000 || v[2] < 0 || v[2] >= CORE_RES_COUNT || v[3] < 1 || v[3] > … 항목을 결합함 */
            v[4] > 1) {
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
        deal = &merchant->deals[merchant->deal_count++];
        deal->give_resource = v[0]; /* deal의 give 자원(give_resource): v[0] 저장 */
        deal->give_amount = v[1];
        deal->get_resource = v[2];
        deal->get_amount = v[3]; /* deal의 조회 수량(get_amount): v[3] 저장 */
        deal->taken = v[4];
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_threat(LoadState *state, const char *key, char *value) { /* 습격 상태의 저장 필드를 읽음 */
    ThreatState *threat = &state->world->threat; /* 위협(threat): 초기값으로 &state->world->threat 이용 */
    if (strcmp(key, "next_raid") == 0 && mark_key(state, 0)) {
        return parse_i32(value, 1, INT32_MAX - 1, &threat->next_raid_id) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 1, INT32_MAX - 1, &threat->next_raid_id) ? CORE_OK : COR… 반환 */
    }
    if (strcmp(key, "raids_done") == 0 && mark_key(state, 1)) {
        return parse_i32(value, 0, INT32_MAX - 1, &threat->raids_done) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, INT32_MAX - 1, &threat->raids_done) ? CORE_OK : CORE_… 반환 */
    }
    if (strcmp(key, "threat") == 0 && threat->threat_count < CORE_MAX_THREATS) {
        int32_t v[5]; /* v[5] 저장 공간을 선언함 */
        Threat *entry;
        if (parse_int_list(value, v, 5, 1) == NULL || v[0] <= CORE_THREAT_NONE || v[0] >= CORE_THREAT_COUNT ||
            v[1] < 0 || v[1] >= CORE_DIR_COUNT || v[2] < 0 || v[2] > CLOCK_MAX_TICK || v[3] < 1 || /* if의 조건식에 v[1] < 0 || v[1] >= CORE_DIR_COUNT || v[2] < 0 || v[2] > CLOCK_MAX_TICK ||… 항목을 결합함 */
            v[3] > THREAT_MAX_ENEMIES || v[4] < 0 || v[4] > 1) {
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
        entry = &threat->threats[threat->threat_count++];
        entry->type = v[0]; /* entry의 종류(type): v[0] 저장 */
        entry->direction = v[1];
        entry->eta_tick = v[2];
        entry->strength = v[3]; /* entry의 힘(strength): v[3] 저장 */
        entry->near_warned = v[4];
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

/* done=키,키,… : 아는 키만 끝낸 것으로 표시하고(정의 파일에서 빠진 연구는 건너뜀) 효과를 바로 다시 계산합니다
 */
static int parse_research_done(World *world, char *value) { /* 완료 연구 목록을 현재 정의와 대조함 */
    char *cursor = value;
    if (strcmp(value, "none") != 0) { /* strcmp(value, "none") != 0 조건에 따라 분기함 */
        while (cursor != NULL && *cursor != '\0') {
            char *comma = strchr(cursor, ',');
            int32_t index; /* 인덱스(index) 저장 공간을 선언함 */
            if (comma != NULL) {
                *comma = '\0'; /* comma: '\0' 저장 */
            }
            index = defs_find_research(&world->defs, cursor);
            if (index >= 0 && index < 32) { /* index >= 0 && index < 32 조건에 따라 분기함 */
                world->research.done |= 1u << index;
            }
            cursor = comma != NULL ? comma + 1 : NULL; /* 커서(cursor): comma != NULL ? comma + 1 : NULL 저장 */
        }
    }
    research_reapply(world); /* 연구 reapply 처리에 research_reapply 함수를 이용함 */
    return CORE_OK;
}

static int parse_research(LoadState *state, const char *key, char *value) { /* 현재 연구의 저장 필드를 읽음 */
    World *world = state->world;
    if (strcmp(key, "done") == 0 && mark_key(state, 0)) {
        return parse_research_done(world, value); /* parse_research_done 반환값 반환 */
    }
    if (strcmp(key, "active") == 0 && mark_key(state, 1)) {
        world->research.active = strcmp(value, "none") == 0 ? -1 : defs_find_research(&world->defs, value); /* world->research.active: 문자열 비교 결과 저장 */
        return CORE_OK; /* 정의 파일에서 빠진 연구였다면 연구 중인 것이 없는 것으로 */
    }
    if (strcmp(key, "progress") == 0 && mark_key(state, 2)) {
        return parse_i32(value, 0, INT32_MAX - 1, &world->research.progress_milli) ? CORE_OK /* parse_i32(value, 0, INT32_MAX - 1, &world->research.progress_milli) ? COR… 반환 */
                                                                                   : CORE_ERR_FORMAT;
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

static int parse_progress(LoadState *state, const char *key, char *value) { /* 승급·안내·승패 진행 필드를 읽음 */
    World *world = state->world; /* 월드(world): 초기값으로 state의 월드(world) 이용 */
    if (!strcmp(key, "achievement_completed") || !strcmp(key, "achievement_claimed")) {
        int claimed = !strcmp(key, "achievement_claimed");
        int32_t values[CORE_ACHIEVEMENT_COUNT]; /* values[CORE_ACHIEVEMENT_COUNT] 저장 공간을 선언함 */
        if (!mark_key(state, claimed ? 7 : 6) ||
            parse_int_list(value, values, CORE_ACHIEVEMENT_COUNT, 1) == NULL)
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        for (int i = 0; i < CORE_ACHIEVEMENT_COUNT; i++)
            if (values[i] < 0 || values[i] > 1)
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        memcpy(claimed ? world->achievements.claimed : world->achievements.completed, values, sizeof(values));
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (!strcmp(key, "achievement_totals") && mark_key(state, 8)) {
        int32_t totals[ACH_TOTAL_COUNT + 1]; /* totals[ACH_TOTAL_COUNT + 1] 저장 공간을 선언함 */
        if (parse_int_list(value, totals, ACH_TOTAL_COUNT + 1, 1) == NULL || totals[0] < 0 ||
            totals[0] >= CORE_RANK_COUNT)
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        for (int i = 1; i <= ACH_TOTAL_COUNT; i++)
            if (totals[i] < 0)
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        world->achievements.unlocked_rank = totals[0];
        memcpy(world->achievements.totals, totals + 1, sizeof(world->achievements.totals));
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    if (strcmp(key, "rank_ready") == 0 && mark_key(state, 0)) {
        return parse_i32(value, 0, CORE_RANK_COUNT, &world->rank_ready_announced) ? CORE_OK : CORE_ERR_FORMAT; /* parse_i32(value, 0, CORE_RANK_COUNT, &world->rank_ready_announced) ? CORE… 반환 */
    }
    if (strcmp(key, "outcome") == 0 && mark_key(state, 1)) {
        return parse_i32(value, CORE_OUTCOME_NONE, CORE_OUTCOME_LOST, &world->outcome) ? CORE_OK /* parse_i32(value, CORE_OUTCOME_NONE, CORE_OUTCOME_LOST, &world->outcome) ?… 반환 */
                                                                                       : CORE_ERR_FORMAT;
    }
    if (strcmp(key, "lose_reason") == 0 && mark_key(state, 2)) { /* strcmp(key, "lose_reason") == 0 && mark_key(state, 2) 조건에 따라 분기함 */
        return parse_i32(value, CORE_LOSE_NONE, CORE_LOSE_POPULATION, &world->lose_reason) ? CORE_OK
                                                                                           : CORE_ERR_FORMAT; /* if의 조건식에 : CORE_ERR_FORMAT 항목을 결합함 */
    }
    if (strcmp(key, "tutorial") == 0 && mark_key(state, 3)) {
        int32_t v[2]; /* v[2] 저장 공간을 선언함 */
        if (parse_int_list(value, v, 2, 1) == NULL || v[0] < 0 || v[0] >= (1 << CORE_TUTORIAL_COUNT) ||
            v[1] < 0 || v[1] > 1) {
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
        world->tutorial_done = v[0];
        world->tutorial_flags = v[1]; /* world의 튜토리얼 표식(tutorial_flags): v[1] 저장 */
        return CORE_OK;
    }
    if (strcmp(key, "guide") == 0 && mark_key(state, 5)) { /* strcmp(key, "guide") == 0 && mark_key(state, 5) 조건에 따라 분기함 */
        int32_t v[3];
        if (parse_int_list(value, v, 3, 1) == NULL || v[0] < 0 || v[0] > 1 || v[1] < 0 ||
            v[1] > GUIDE_STEP_COUNT || v[2] != 0 || (!v[0] && v[1])) { /* if의 조건식에 v[1] > GUIDE_STEP_COUNT || v[2] != 0 || (!v[0] && v[1])) { 항목을 결합함 */
            return CORE_ERR_FORMAT;
        }
        memset(&world->guide, 0, sizeof(world->guide)); /* &world의 안내(guide) 메모리를 0으로 채움 */
        world->guide.active = v[0];
        world->guide.step = v[1];
        world->guide.flags = v[2]; /* world->guide.flags: v[2] 저장 */
        return CORE_OK;
    }
    if (strcmp(key, "stats") == 0 && mark_key(state, 4)) { /* strcmp(key, "stats") == 0 && mark_key(state, 4) 조건에 따라 분기함 */
        int32_t v[6];
        int32_t i;
        if (parse_int_list(value, v, 6, 1) == NULL) { /* parse_int_list(value, v, 6, 1) == NULL 조건에 따라 분기함 */
            return CORE_ERR_FORMAT;
        }
        for (i = 0; i < 6; i++) { /* i = 0부터 i < 6 동안 반복함 */
            if (v[i] < 0) {
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
            }
        }
        world->stats.peak_population = v[0]; /* world->stats.peak_population: v[0] 저장 */
        world->stats.enemies_killed = v[1];
        world->stats.villagers_died = v[2];
        world->stats.villagers_left = v[3]; /* world->stats.villagers_left: v[3] 저장 */
        world->stats.buildings_built = v[4];
        world->stats.victory_day = v[5];
        return CORE_OK; /* 성공 코드를 반환함 */
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

#define SEC_META 0
#define SEC_MAP 5 /* sec 지도(SEC_MAP) 상수를 5로 정의함 */
#define SEC_RESEARCH 12

static int parse_expansion(LoadState *state, const char *key, char *value) { /* 확장 규칙의 저장 필드를 전용 파서로 전달함 */
    return expansion_load_line(state->world, key, value); /* expansion_load_line 반환값 반환 */
}
static int parse_battle(LoadState *state, const char *key, char *value) { /* 전투 저장 필드를 전용 파서로 전달함 */
    if (state->world->battle.loaded_words < 0 && !mark_key(state, 0)) /* state->world->battle.loaded_words < 0 && !mark_key(state, 0) 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    return battle_load(state->world, key, value); /* battle_load 반환값 반환 */
}

static int parse_pests(LoadState *state, const char *key, char *value) { /* 위생종 상태를 전용 파서로 전달함 */
    if (!strcmp(key, "schema") && !mark_key(state, 0)) return CORE_ERR_FORMAT; /* !strcmp(key, "schema") && !mark_key(state, 0)이면 CORE_ERR_FORMAT 오류를 반환함 */
    if (!strcmp(key, "chunk") && !mark_key(state, 1) && state->world->pests.loaded_words < 0) return CORE_ERR_FORMAT;
    return pests_load(state->world, key, value); /* pests_load 반환값 반환 */
}

/* 섹션 이름 → 해석 함수 표 */
static const SectionDef SECTIONS[] = {
    {"meta", parse_meta, 0x1FFu, 0},            /* 필수 키 9개 */
    {"clock", parse_clock, 0x3u, 0},            /* tick */
    {"rng", parse_rng, 0x3u, 0},                /* state, inc */
    {"resources", parse_resources, 0xFFFFu, 0}, /* capacity + 자원 15개 */
    {"ledger", parse_ledger, 0x3FFFFFFFu, 0},   /* 오늘·어제 × 자원 15개 */
    {"map", parse_map, 0x1u, 0},                /* size (줄 수는 따로 확인) */
    {"buildings", parse_building, 0u, (1u << SEC_META) | (1u << SEC_MAP) | (1u << SEC_RESEARCH)},
    {"villagers", parse_villager, 0u, (1u << SEC_META) | (1u << SEC_MAP) | (1u << 6)},
    {"nature", parse_nature, 0x7Fu, 0},      /* 키 7개 */
    {"market", parse_market, 0x1u, 0},       /* prices */
    {"merchant", parse_merchant, 0x3u, 0},   /* days_left, next_visit (+ deal 줄) */
    {"threat", parse_threat, 0x3u, 0},       /* next_raid, raids_done (+ threat 줄) */
    {"research", parse_research, 0x7u, 0},   /* done, active, progress (건물보다 먼저) */
    {"progress", parse_progress, 0x1FFu, 0}, /* 안내 게임·업적 기록도 필수입니다. */
    {"expansion", parse_expansion, 0u, (1u << 6) | (1u << 7)},
    {"battle", parse_battle, 1u, (1u << 14)},
    {"pests", parse_pests, 3u, (1u << 15)}, /* SECTIONS의 순서에 맞춰 {"pests", parse_pests, 3u, (1u << 15)} 초기 데이터를 배치함 */
};
#define SECTION_COUNT ((int32_t)(sizeof(SECTIONS) / sizeof(SECTIONS[0])))

/* 균형 수정 전의 주거 점유만 인식합니다. 다른 잘못된 크기는 계속 거절합니다. */
static int previous_housing_shape(const Building *b) { /* 이전 저택·대저택 규격과 회전 조합인지 판정함 */
    int w=b->type==CORE_BLD_MANSION?5:b->type==CORE_BLD_GREAT_MANOR?6:0;
    int h=b->type==CORE_BLD_MANSION?3:4; /* 높이(h): 초기값으로 b->type==CORE_BLD_MANSION?3:4 이용 */
    return w && b->rotation>=0 && b->rotation<4 &&
           b->w==((b->rotation&1)?h:w) && b->h==((b->rotation&1)?w:h); /* previous_housing_shape 함수의 후속 인자·출력 버퍼 형식을 지정함 */
}
static int resize_loaded_housing(LoadState *state) { /* 기존 주거의 입구를 보존해 점유를 줄이고 초과 입주민을 재배치함 */
    World *w=state->world; /* 월드(w): 초기값으로 state의 월드(world) 이용 */
    for(int i=0;i<w->building_count;i++) {
        Building *b=w->buildings[i];if(!previous_housing_shape(b))continue;
        if(b->x<1 || b->y<1 || b->x+b->w>=w->grid.width || b->y+b->h>=w->grid.height) /* b->x<1 || b->y<1 || b->x+b->w>=w->grid.width || b->y+b->h>=w->grid.height 조건에 따라 분기함 */
            return CORE_ERR_FORMAT;
        for(int j=0;j<w->building_count;j++)if(i!=j) {
            const Building *other=w->buildings[j]; /* 건물(other): 초기값으로 w->buildings[j] 이용 */
            if(b->x<other->x+other->w && b->x+b->w>other->x && b->y<other->y+other->h && b->y+b->h>other->y)
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
        const BuildingDef *def=world_building_def(w,b->type);
        int nw=(b->rotation&1)?def->h:def->w,nh=(b->rotation&1)?def->w:def->h; /* nw: 초기값으로 (b->rotation&1)?def->h:def->w,nh=(b->rotation&1)?def->w:def->h 이용 */
        if(nw==b->w && nh==b->h)continue; /* 명시적으로 전달된 동일한 사용자 정의는 그대로 읽습니다. */
        if(nw>b->w || nh>b->h)return CORE_ERR_FORMAT;
        /* 입구를 고정하고 뒤쪽 칸을 줄여 기존 도로 연결을 보존합니다. */
        b->x+=b->rotation==1?b->w-nw:b->rotation==3?0:b->w/2-nw/2;
        b->y+=b->rotation==0?b->h-nh:b->rotation==2?0:b->h/2-nh/2;
        b->w=nw;b->h=nh; /* b의 월드(w): nw;b->h=nh 저장 */
        while(b->resident_count>def->resident_slots) {
            Villager *v=b->residents[b->resident_count-1];entity_unlink_resident(v);
            if(v->inside_building==b->id) { /* v->inside_building==b->id 조건에 따라 분기함 */
                v->inside_building=0;v->current_x_milli=b->door_x*1000+500;v->current_y_milli=b->door_y*1000+500;
            }
            if(v->target==b){v->target=NULL;v->at_target=0;v->state=CORE_VS_IDLE;} /* v->target==b 조건에 따라 분기함 */
            Building *best=NULL;int score=-100;
            for(int j=0;j<w->building_count;j++) {
                Building *home=w->buildings[j];const BuildingDef *hd=world_building_def(w,home->type); /* 건물(home): 초기값으로 w->buildings[j];const BuildingDef *hd=world_building_def(w,home->type) 이용 */
                int mood=expansion_spec(home->type)->housing_mood;
                if(home->state==CORE_BSTATE_ACTIVE && home->resident_count<hd->resident_slots && mood>score){best=home;score=mood;} /* home->state==CORE_BSTATE_ACTIVE && home->resident_count<hd->resident_slots && mood… 조건으로 완공·가동 상태를 구분함 */
            }
            if(best) {
                int rc=entity_link_resident(best,v,world_building_def(w,best->type)->resident_slots); /* rc: 초기값으로 entity_link_resident 반환값 이용 */
                if(rc!=CORE_OK)return rc; /* rc!=CORE_OK 조건에 따라 분기함 */
            }
        }
        if(state->cost_revision<INT32_MAX)state->cost_revision++; /* state->cost_revision<INT32_MAX 조건에 따라 분기함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}
/* 주민의 집·일터·목표 id 를 포인터로 다시 잇습니다 (양쪽 모두) */
/* 기존 입구를 고정하고 빈칸이 있는 광산만 새 점유로 확장함 */
static int resize_loaded_mines(LoadState *state) { /* resize_loaded_mines 함수의 처리 범위를 정의함 */
    World *w=state->world;
    for(int i=0;i<w->building_count;i++) { /* int i=0부터 i<w->building_count 동안 반복함 */
        Building *b=w->buildings[i];const BuildingDef *d=world_building_def(w,b->type);
        if(!d || !expansion_previous_mine_shape(b,d))continue; /* 이전 2×2 광산만 이관함 */
        int nw=(b->rotation&1)?d->h:d->w,nh=(b->rotation&1)?d->w:d->h;
        int x=b->door_x-nw/2,y=b->door_y-nh;
        if(b->rotation==1){x=b->door_x-nw;y=b->door_y-nh/2;} /* 동쪽 입구를 고정함 */
        if(b->rotation==2)y=b->door_y+1;
        if(b->rotation==3){x=b->door_x+1;y=b->door_y-nh/2;}
        int clear=x>=1 && y>=1 && x+nw<w->grid.width && y+nh<w->grid.height; /* 지도 경계 검사 */
        for(int j=0;j<w->building_count && clear;j++)if(i!=j) {
            const Building *other=w->buildings[j];
            if((x<other->x+other->w && x+nw>other->x && y<other->y+other->h && y+nh>other->y) || /* (x<other->x+other->w && x+nw>other->x && y<other->y+other->h && y+nh>other->y) || 조건에 따라 분기함 */
               (other->door_x>=x && other->door_x<x+nw && other->door_y>=y && other->door_y<y+nh))clear=0;
        }
        for(int yy=y;yy<y+nh && clear;yy++)for(int xx=x;xx<x+nw && clear;xx++) { /* int yy=y부터 yy<y+nh && clear 동안 반복함 */
            if(xx>=b->x && xx<b->x+b->w && yy>=b->y && yy<b->y+b->h)continue; /* 기존 점유는 보존함 */
            int cell=grid_index(&w->grid,xx,yy);
            if(w->grid.road[cell] || w->grid.terrain[cell]==CORE_TERRAIN_WATER)clear=0;
            for(int j=0;j<w->villager_count && clear;j++) { /* 확장 칸에 서 있는 주민을 덮지 않음 */
                const Villager *v=w->villagers[j];
                if(!v->inside_building && v->current_x_milli/1000==xx && v->current_y_milli/1000==yy)clear=0; /* !v->inside_building && v->current_x_milli/1000==xx && v->current_y_milli/1000==yy 조건에 따라 분기함 */
            }
        }
        if(!clear)continue; /* 도로·이웃·주민을 침범하면 이전 점유를 그대로 유지함 */
        b->x=x;b->y=y;b->w=nw;b->h=nh;
        if(state->cost_revision<INT32_MAX)state->cost_revision++; /* 불러온 이동 경로를 재검사하게 함 */
    }
    return CORE_OK; /* 성공 코드를 반환함 */
}

static int relink(LoadState *state) { /* 저장 식별자로 주민의 집·일터 연결을 복원함 */
    World *world = state->world;
    int32_t i; /* i 저장 공간을 선언함 */
    for (i = 0; i < world->villager_count; i++) {
        Villager *villager = world->villagers[i];
        const PendingLinks *links = &state->links[i]; /* links: 초기값으로 &state->links[i] 이용 */
        if (links->home != 0) {
            Building *home = entity_find_building(world, links->home);
            int slots=home?world_building_def(world,home->type)->resident_slots:0; /* 슬롯수(slots): 초기값으로 home?world_building_def(world,home->type)->resident_slots:0 이용 */
            if(home && home->type==CORE_BLD_MANSION && previous_housing_shape(home))slots=10;
            if (home == NULL || entity_link_resident(home, villager, slots) != CORE_OK) {
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
            }
        }
        if (links->workplace != 0) { /* links->workplace != 0 조건에 따라 분기함 */
            Building *work = entity_find_building(world, links->workplace);
            if (work == NULL ||
                entity_link_worker(work, villager, world_building_def(world, work->type)->worker_slots) != /* 주민과 건물의 직원 연결을 양쪽에 반영함 */
                    CORE_OK) {
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
            }
        }
        if (links->target != 0) { /* links->target != 0 조건에 따라 분기함 */
            villager->target = entity_find_building(world, links->target);
            if (villager->target == NULL) {
                return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    int rc=resize_loaded_housing(state); /* 주거 이관을 먼저 마침 */
    return rc==CORE_OK?resize_loaded_mines(state):rc;
}

/* [end]: 모든 섹션과 필수 키가 있는지 확인하고 연결을 잇습니다 */
static int finish_sections(LoadState *state) { /* 구역별 필수 저장 항목과 개수를 최종 검사함 */
    int32_t i;
    for (i = 0; i < SECTION_COUNT; i++) { /* i = 0부터 i < SECTION_COUNT 동안 반복함 */
        if (i == 16 && state->world->load_version == 16) continue;
        if (i == 14 && !state->world->expansion)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        if (!(state->sections_seen & (1u << i))) {
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
        if ((state->keys_seen[i] & SECTIONS[i].required_keys) != SECTIONS[i].required_keys) {
            return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
        }
    }
    if (state->rows_read != state->world->grid.height || state->road_rows_read != state->world->grid.height) { /* state->rows_read != state->world->grid.height || state->road_rows_read != state->world->grid.he… 조건에 따라 분기함 */
        return CORE_ERR_FORMAT;
    }
    return relink(state); /* relink 반환값 반환 */
}

/* "[이름]" 줄 처리 */
static int begin_section(LoadState *state, char *line) { /* 저장 구역 이름과 중복 여부를 확인함 */
    size_t length = strlen(line);
    int32_t i; /* i 저장 공간을 선언함 */

    if (length < 3 || line[length - 1] != ']') {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    line[length - 1] = '\0';
    if (strcmp(line + 1, "end") == 0) { /* strcmp(line + 1, "end") == 0 조건에 따라 분기함 */
        int rc = finish_sections(state);
        if (rc == CORE_OK) {
            state->ended = 1; /* state의 ended: 1 저장 */
        }
        return rc; /* rc 반환 */
    }
    for (i = 0; i < SECTION_COUNT; i++) {
        if (strcmp(line + 1, SECTIONS[i].name) == 0) { /* strcmp(line + 1, SECTIONS[i].name) == 0 조건에 따라 분기함 */
            if (state->sections_seen & (1u << i)) {
                return CORE_ERR_FORMAT; /* 같은 섹션이 두 번 */
            }
            if ((state->sections_seen & SECTIONS[i].requires) != SECTIONS[i].requires) {
                return CORE_ERR_FORMAT; /* 순서가 틀림 (건물은 지도 뒤에) */
            }
            state->sections_seen |= 1u << i;
            state->section = i; /* state의 section: i 저장 */
            return CORE_OK; /* 성공 코드를 반환함 */
        }
    }
    return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
}

/* 첫 줄 "MAGICCASTLE_SAVE <버전>" 확인 */
static int check_header(const char *line) { /* 저장 헤더의 형식·버전 지원 여부를 확인함 */
    size_t magic_length = strlen(SAVE_MAGIC);
    int32_t version; /* version 저장 공간을 선언함 */
    if (strncmp(line, SAVE_MAGIC, magic_length) != 0 || line[magic_length] != ' ') {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    if (!parse_i32(line + magic_length + 1, 0, INT32_MAX, &version)) {
        return CORE_ERR_FORMAT; /* CORE_ERR_FORMAT 오류를 호출자에게 반환함 */
    }
    return version == SAVE_VERSION || version == 16 || version == 17 ? CORE_OK : CORE_ERR_VERSION; /* version == SAVE_VERSION || version == 16 || version == 17 ? CORE_OK : COR… 반환 */
}

int32_t save_peek_version(const char *path) { /* 월드 생성 전에 저장 버전만 확인함 */
    char line[64]; /* line[64] 저장 공간을 선언함 */
    size_t magic_length = strlen(SAVE_MAGIC);
    int32_t version = 0;
    char *end; /* 끝점(end) 저장 공간을 선언함 */
    FILE *file = platform_fopen_utf8(path, "rb");
    if (file == NULL) {
        return 0; /* 0 반환 */
    }
    if (fgets(line, (int)sizeof(line), file) != NULL && strncmp(line, SAVE_MAGIC, magic_length) == 0 &&
        line[magic_length] == ' ') { /* if의 조건식에 line[magic_length] == ' ') { 항목을 결합함 */
        end = line + magic_length + 1;
        end[strcspn(end, "\r\n")] = '\0';
        if (!parse_i32(end, 0, INT32_MAX, &version)) { /* !parse_i32(end, 0, INT32_MAX, &version) 조건에 따라 분기함 */
            version = 0; /* version: 0 저장 */
        }
    }
    fclose(file); /* 파일 스트림을 닫음 */
    return version;
}

/* 파일 내용을 state->world 에 읽어 들입니다 */
static int read_world(LineReader *reader, LoadState *state) { /* 구역별 파싱·연결·최종 검증으로 임시 월드를 복원함 */
    int rc = read_line(reader);
    if (rc != 1) { /* rc != 1 조건에 따라 분기함 */
        return rc == 0 ? CORE_ERR_FORMAT : rc; /* 빈 파일 */
    }
    rc = check_header(reader->buffer);
    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        return rc;
    }
    (void)parse_i32(reader->buffer + strlen(SAVE_MAGIC) + 1, 0, INT32_MAX, &state->world->load_version); /* 정수 범위와 남는 문자를 확인하며 필드를 읽음 */
    if (!verify_checksum(reader->file))
        return CORE_ERR_FORMAT;
    int checksum_seen = 0; /* 검사합 seen(checksum_seen): 초기값으로 0 이용 */
    while ((rc = read_line(reader)) == 1) {
        char *line = reader->buffer;
        char *equals; /* equals 저장 공간을 선언함 */
        if (line[0] == '\0' || line[0] == '#') {
            continue; /* 빈 줄, 주석 */
        }
        if (state->ended) {
            if (!checksum_seen && strncmp(line, SAVE_CHECKSUM_MAGIC, sizeof(SAVE_CHECKSUM_MAGIC) - 1) == 0) { /* 버퍼·자료 크기를 sizeof 기준과 비교함 */
                checksum_seen = 1;
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            }
            return CORE_ERR_FORMAT; /* [end] 뒤에 내용이 있음 */
        }
        if (line[0] == '[') {
            rc = begin_section(state, line); /* rc: begin_section 반환값 저장 */
        } else {
            equals = strchr(line, '=');
            if (state->section < 0 || equals == NULL) { /* state->section < 0 || equals == NULL 조건에 따라 분기함 */
                return CORE_ERR_FORMAT;
            }
            *equals = '\0'; /* equals: '\0' 저장 */
            rc = SECTIONS[state->section].parse(state, line, equals + 1);
        }
        if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
            return rc; /* rc 반환 */
        }
    }
    if (rc < 0) { /* rc < 0 조건에 따라 분기함 */
        return rc;
    }
    return state->ended && checksum_seen ? CORE_OK : CORE_ERR_FORMAT; /* [end] 가 없으면 잘린 파일 */
}

int save_read(const char *path, const Defs *defs, World **out_world, int32_t *out_line) { /* 저장 원본·백업의 검증 결과로 월드 불러오기를 마침 */
    LineReader reader; /* reader 저장 공간을 선언함 */
    LoadState state;
    int rc;

    *out_world = NULL; /* 월드(out_world): 널 포인터 저장 */
    *out_line = 0;

    memset(&reader, 0, sizeof(reader));
    reader.file = platform_fopen_utf8(path, "rb"); /* reader의 파일 스트림(file): 한글 경로로 연 파일 스트림 저장 */
    if (reader.file == NULL) {
        return CORE_ERR_FILE_OPEN; /* CORE_ERR_FILE_OPEN 오류를 호출자에게 반환함 */
    }
    reader.capacity = SAVE_LINE_INITIAL;
    reader.buffer = (char *)mem_malloc(reader.capacity); /* reader의 버퍼(buffer): mem_malloc 반환값 저장 */

    memset(&state, 0, sizeof(state));
    state.section = -1;
    state.world = world_alloc(defs); /* state의 월드(world): world_alloc 반환값 저장 */

    if (reader.buffer == NULL || state.world == NULL) {
        rc = CORE_ERR_OUT_OF_MEMORY;
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        rc = read_world(&reader, &state);
    }
    if (rc == CORE_OK) { /* rc == CORE_OK 조건에 따라 분기함 */
        /* 점유·문·막힘 층과 비용 격자는 저장하지 않고 건물 목록에서 다시 만듭니다 */
        int revision = state.cost_revision;
        rc = expansion_finish_load(state.world);
        state.world->grid.cost_rev = revision; /* state.world->grid.cost_rev: 개정번호(revision) 저장 */
        if (validate_world(state.world, NULL, NULL) != 0) {
            rc = CORE_ERR_FORMAT; /* rc: 코어 err 서식(CORE_ERR_FORMAT) 저장 */
        }
    }
    fclose(reader.file); /* 파일 스트림을 닫음 */
    mem_free(reader.buffer);
    mem_free(state.links);

    if (rc != CORE_OK) { /* rc != CORE_OK 조건에 따라 분기함 */
        /* 반쯤 읽은 월드는 모두 해제합니다. 호출한 쪽의 기존 월드는 건드리지 않았습니다 */
        world_destroy(state.world);
        *out_line = reader.line_number;
        return rc; /* rc 반환 */
    }
    *out_world = state.world;
    return CORE_OK; /* 성공 코드를 반환함 */
}
