/*
 * castle_core.h — 마법성채 키우기 C 코어의 공개 API
 *
 * C 그래픽 게임과 CLI는 이 헤더에 있는 함수와 구조체만 씁니다.
 * - 월드는 불투명 포인터(CoreWorld *)로만 다룹니다. 안을 들여다보지 않습니다.
 * - 데이터는 "뷰 구조체"(int32_t 필드와 고정 크기 UTF-8 char 배열)로
 *   호출한 쪽이 준비한 버퍼에 복사해서 건넵니다. C 메모리를 가리키는 포인터는 밖으로 나가지 않습니다.
 * - 모든 함수는 인자를 검사하고, 문제가 있으면 죽지 않고 음수 오류 코드(CoreResult)를 돌려줍니다.
 * - 구조체나 함수 모양을 바꾸면 CORE_ABI_VERSION 을 올리고 외부 호출자도 같이 고칩니다.
 */
#ifndef CASTLE_CORE_H
#define CASTLE_CORE_H

#include <stdint.h> /* stdint.h의 선언을 이용함 */

#ifdef __cplusplus
extern "C" {
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

/* ---- DLL 내보내기 표시 ------------------------------------------------- */
#if defined(CASTLE_CORE_STATIC)
#define CORE_API
#elif defined(_WIN32) /* #elif defined(_WIN32) 전처리 조건으로 구현을 선택함 */
#if defined(CASTLE_CORE_BUILD)
#define CORE_API __declspec(dllexport)
#else /* 전처리 조건이 거짓인 환경의 구현을 선택함 */
#define CORE_API __declspec(dllimport)
#endif
#else /* 전처리 조건이 거짓인 환경의 구현을 선택함 */
#if defined(CASTLE_CORE_BUILD)
#define CORE_API __attribute__((visibility("default")))
#else /* 전처리 조건이 거짓인 환경의 구현을 선택함 */
#define CORE_API
#endif
#endif /* 전처리 조건·헤더 보호 범위를 마침 */

/* 외부 호출자가 확인하는 API 계약 번호입니다. */
#define CORE_ABI_VERSION 19
/* 지금 세이브 파일 형식의 버전 (첫 줄 "MAGICCASTLE_SAVE <버전>") */
#define CORE_SAVE_VERSION 18
#define CORE_ACHIEVEMENT_COUNT 100

/* 성채·주민 이름 버퍼 크기 (UTF-8 바이트, 끝의 '\0' 포함) */
#define CORE_NAME_BYTES 48
/* 정의 키(영어 식별자, 예: "farm") 버퍼 크기 */
#define CORE_KEY_BYTES 24

/* ---- 결과 코드 -------------------------------------------------------- */
typedef enum CoreResult {
    CORE_IGNORED = 1, /* 오류는 아니지만 무시됨 (예: 오래된 intentRev 보고) */
    CORE_OK = 0,
    CORE_ERR_NULL_ARG = -1,         /* 꼭 필요한 포인터가 NULL */
    CORE_ERR_INVALID_ARG = -2,      /* 값의 범위가 잘못됨 */
    CORE_ERR_OUT_OF_MEMORY = -3,    /* malloc/calloc/realloc 실패 */
    CORE_ERR_BUFFER_TOO_SMALL = -4, /* 호출한 쪽 버퍼가 작음 */
    CORE_ERR_FILE_OPEN = -5,        /* 파일을 열 수 없음 */
    CORE_ERR_FILE_IO = -6,          /* 읽기/쓰기/이름 바꾸기 실패 */
    CORE_ERR_FORMAT = -7,           /* 세이브·정의 파일 내용이 잘못됨 */
    CORE_ERR_VERSION = -8,          /* 세이브 파일 버전이 다름 */
    CORE_ERR_STRUCT_SIZE = -9,      /* ABI 검사: 구조체 크기가 다름 */
    CORE_ERR_REJECTED = -10,        /* 게임 규칙상 할 수 없음 (이유는 out_reason) */
    CORE_ERR_NOT_FOUND = -11        /* 그런 id 의 주민·건물이 없음 */
} CoreResult;

/* ---- 열거형 (값은 저장 파일과 외부 호출자에서 그대로 쓰므로 바꾸지 않습니다) ------ */
typedef enum CoreTerrain {
    CORE_TERRAIN_GRASS = 0,  /* 풀밭 */
    CORE_TERRAIN_FOREST = 1, /* 숲 */
    CORE_TERRAIN_ROCK = 2,   /* 바위 지대 */
    CORE_TERRAIN_WATER = 3,  /* 물 (지나갈 수 없음) */
    CORE_TERRAIN_MANA = 4,   /* 마정석 광맥 */
    CORE_TERRAIN_COUNT = 5
} CoreTerrain;

typedef enum CoreResource { /* CoreResource 열거형의 멤버 구성을 정의함 */
    CORE_RES_GOLD = 0,  /* 금화 */
    CORE_RES_MANA = 1,  /* 마정석 */
    CORE_RES_FOOD = 2,  /* 식량 */
    CORE_RES_WOOD = 3,  /* 목재 */
    CORE_RES_STONE = 4, /* 석재 */
    CORE_RES_HERBS = 5, /* 약초 */
    CORE_RES_LOGS = 6,
    CORE_RES_CLAY = 7,
    CORE_RES_BRICKS = 8, /* 코어 res bricks(CORE_RES_BRICKS): 8 저장 */
    CORE_RES_IRON_ORE = 9,
    CORE_RES_COAL = 10,
    CORE_RES_IRON = 11, /* 코어 res 철(CORE_RES_IRON): 11 저장 */
    CORE_RES_GOLD_ORE = 12,
    CORE_RES_GOLD_BAR = 13,
    CORE_RES_LEATHER = 14, /* 코어 res 가죽(CORE_RES_LEATHER): 14 저장 */
    CORE_RES_COUNT = 15
} CoreResource;

typedef enum CoreSeason { /* CoreSeason 열거형의 멤버 구성을 정의함 */
    CORE_SEASON_SPRING = 0,
    CORE_SEASON_SUMMER = 1,
    CORE_SEASON_AUTUMN = 2, /* 코어 계절 autumn(CORE_SEASON_AUTUMN): 2 저장 */
    CORE_SEASON_WINTER = 3,
    CORE_SEASON_COUNT = 4
} CoreSeason; /* CORE_SEASON_COUNT의 초기값·계산식을 이어 구성함 */

typedef enum CoreDifficulty {
    CORE_DIFF_PEACEFUL = 0, /* 평화 */
    CORE_DIFF_NORMAL = 1,   /* 보통 */
    CORE_DIFF_HARSH = 2,    /* 혹독 */
    CORE_DIFF_COUNT = 3
} CoreDifficulty;

/* 건물 종류. 도로(ROAD)는 건물이 아니라 지도의 한 층이지만, 짓는 방법이 같아서 같은 번호 체계를 씁니다. */
typedef enum CoreBuildingType {
    CORE_BLD_KEEP = 0,        /* 성채 (처음부터 있음, 저장소, 무너지면 패배) */
    CORE_BLD_HOUSE = 1,       /* 주택 */
    CORE_BLD_FARM = 2,        /* 농장 */
    CORE_BLD_GATHERER = 3,    /* 채집장 */
    CORE_BLD_LUMBER = 4,      /* 벌목장 */
    CORE_BLD_QUARRY = 5,      /* 채석장 */
    CORE_BLD_MANA_MINE = 6,   /* 마정석 광산 */
    CORE_BLD_WAREHOUSE = 7,   /* 창고 */
    CORE_BLD_MARKET = 8,      /* 시장 */
    CORE_BLD_BARRACKS = 9,    /* 병영 */
    CORE_BLD_TOWER = 10,      /* 감시탑 */
    CORE_BLD_WALL = 11,       /* 성벽 */
    CORE_BLD_GATE = 12,       /* 성문 */
    CORE_BLD_HEALER = 13,     /* 치료소 */
    CORE_BLD_MAGE_TOWER = 14, /* 마탑 */
    CORE_BLD_ROAD = 15,       /* 도로 */
    CORE_BLD_SHACK = 16,
    CORE_BLD_COTTAGE = 17,
    CORE_BLD_MANSION = 18, /* 코어 bld 저택(CORE_BLD_MANSION): 18 저장 */
    CORE_BLD_GARDEN = 19,
    CORE_BLD_CROPLAND = 20,
    CORE_BLD_ORCHARD = 21, /* 코어 bld 과수원(CORE_BLD_ORCHARD): 21 저장 */
    CORE_BLD_GREENHOUSE = 22,
    CORE_BLD_IRRIGATED_FARM = 23,
    CORE_BLD_WINDMILL = 24, /* 코어 bld 풍차(CORE_BLD_WINDMILL): 24 저장 */
    CORE_BLD_RANCH = 25,
    CORE_BLD_PASTURE = 26,
    CORE_BLD_LOGGING_SITE = 27, /* 코어 bld logging site(CORE_BLD_LOGGING_SITE): 27 저장 */
    CORE_BLD_FORESTRY = 28,
    CORE_BLD_MINE = 29,
    CORE_BLD_FISHING_SPOT = 30, /* 코어 bld 어업 spot(CORE_BLD_FISHING_SPOT): 30 저장 */
    CORE_BLD_PORT = 31,
    CORE_BLD_PALISADE = 32,
    CORE_BLD_BARRIER = 33, /* 코어 bld barrier(CORE_BLD_BARRIER): 33 저장 */
    CORE_BLD_IRON_WALL = 34,
    CORE_BLD_PALISADE_GATE = 35,
    CORE_BLD_STONE_GATE = 36, /* 코어 bld 돌 성문(CORE_BLD_STONE_GATE): 36 저장 */
    CORE_BLD_IRON_GATE = 37,
    CORE_BLD_OUTPOST = 38,
    CORE_BLD_WATCHTOWER = 39, /* 코어 bld watchtower(CORE_BLD_WATCHTOWER): 39 저장 */
    CORE_BLD_CROSSBOW_TOWER = 40,
    CORE_BLD_CANNON_TOWER = 41,
    CORE_BLD_ARCANE_TOWER = 42, /* 코어 bld arcane 탑(CORE_BLD_ARCANE_TOWER): 42 저장 */
    CORE_BLD_STALL = 43,
    CORE_BLD_TRADING_POST = 44,
    CORE_BLD_GRANARY = 45, /* 코어 bld 곡물창고(CORE_BLD_GRANARY): 45 저장 */
    CORE_BLD_LOGISTICS = 46,
    CORE_BLD_SAWMILL = 47,
    CORE_BLD_KILN = 48, /* 코어 bld kiln(CORE_BLD_KILN): 48 저장 */
    CORE_BLD_SMELTER = 49,
    CORE_BLD_WELL = 50,
    CORE_BLD_BATHHOUSE = 51, /* 코어 bld bathhouse(CORE_BLD_BATHHOUSE): 51 저장 */
    CORE_BLD_HOSPITAL = 52,
    CORE_BLD_TAVERN = 53,
    CORE_BLD_SCHOOL = 54, /* 코어 bld school(CORE_BLD_SCHOOL): 54 저장 */
    CORE_BLD_LIBRARY = 55,
    CORE_BLD_THEATRE = 56,
    CORE_BLD_CHURCH = 57, /* 코어 bld church(CORE_BLD_CHURCH): 57 저장 */
    CORE_BLD_ACADEMY = 58,
    CORE_BLD_MAGIC_WORKSHOP = 59,
    CORE_BLD_GRAND_MAGE_TOWER = 60, /* 코어 bld grand mage 탑(CORE_BLD_GRAND_MAGE_TOWER): 60 저장 */
    CORE_BLD_HUNTER_CAMP = 61,
    CORE_BLD_HUNTING_LODGE = 62,
    CORE_BLD_STONE_ROAD = 63, /* 코어 bld 돌 도로(CORE_BLD_STONE_ROAD): 63 저장 */
    CORE_BLD_BRIDGE = 64,
    CORE_BLD_GARRISON = 65, /* 군영: 기존 저장 번호 뒤에 추가 */
    CORE_BLD_CLAY_PIT = 66,
    CORE_BLD_WATER_TOWER = 67,
    CORE_BLD_OBSERVATORY = 68, /* 코어 bld observatory(CORE_BLD_OBSERVATORY): 68 저장 */
    CORE_BLD_ART_MUSEUM = 69,
    CORE_BLD_LIGHTHOUSE = 70,
    CORE_BLD_CLINIC = 71, /* 코어 bld clinic(CORE_BLD_CLINIC): 71 저장 */
    CORE_BLD_PAVED_ROAD = 72,
    CORE_BLD_GREAT_MANOR = 73,
    CORE_BLD_LOGGING_BASE = 74, /* 코어 bld logging 기준값(CORE_BLD_LOGGING_BASE): 74 저장 */
    CORE_BLD_PEST_CONTROL = 75,
    CORE_BLD_HERB_GARDEN = 76,
    CORE_BLD_BLAST_FURNACE = 77, /* 코어 bld blast furnace(CORE_BLD_BLAST_FURNACE): 77 저장 */
    CORE_BLD_BREEDING_CENTER = 78,
    CORE_BLD_ULTRADEEP_MINE = 79,
    CORE_BLD_COUNT = 80 /* 코어 bld 개수(CORE_BLD_COUNT): 80 저장 */
} CoreBuildingType;

typedef enum CoreBuildingState {
    CORE_BSTATE_CONSTRUCTING = 0, /* 짓는 중 */
    CORE_BSTATE_ACTIVE = 1,       /* 다 지음 */
    CORE_BSTATE_RUINED = 2        /* 무너짐: 일도 잠도 못 함. core_repair 로 고침 */
} CoreBuildingState;

/* 건물 상태 플래그 (CoreBuildingView.flags) */
#define CORE_BF_COLD 1 /* 지난밤 난방을 못 한 집 (나무 부족) */

/* 건설 막대의 분류 */
typedef enum CoreBuildCategory {
    CORE_CAT_SPECIAL = 0,  /* 성채 (짓지 않음) */
    CORE_CAT_HOUSING = 1,  /* 주거 */
    CORE_CAT_RESOURCE = 2, /* 자원 */
    CORE_CAT_STORAGE = 3,  /* 저장·거래 */
    CORE_CAT_DEFENSE = 4,  /* 방어 */
    CORE_CAT_SERVICE = 5,  /* 치료·마법 */
    CORE_CAT_ROAD = 6,     /* 도로 */
    CORE_CAT_AGRICULTURE = 7,
    CORE_CAT_LIVESTOCK = 8,
    CORE_CAT_FORESTRY = 9, /* 코어 cat forestry(CORE_CAT_FORESTRY): 9 저장 */
    CORE_CAT_MINING = 10,
    CORE_CAT_FISHING = 11,
    CORE_CAT_PROCESSING = 12, /* 코어 cat processing(CORE_CAT_PROCESSING): 12 저장 */
    CORE_CAT_CULTURE = 13,
    CORE_CAT_MAGIC = 14,
    CORE_CAT_HUNTING = 15, /* 코어 cat 수렵(CORE_CAT_HUNTING): 15 저장 */
    CORE_CAT_TOWERS = 16,
    CORE_CAT_MILITARY = 17,
    CORE_CAT_COUNT = 18 /* 코어 cat 개수(CORE_CAT_COUNT): 18 저장 */
} CoreBuildCategory;

/* 배치 규칙 (정의 파일의 placement 값) */
typedef enum CorePlacementRule {
    CORE_PLACE_ANY = 0,
    CORE_PLACE_NEAR_FOREST = 1, /* 작업 반경 안에 숲이 min_terrain 칸 이상 */
    CORE_PLACE_ADJ_ROCK = 2,    /* 바로 옆에 바위 지대가 있어야 함 */
    CORE_PLACE_ON_MANA = 3      /* 마정석 광맥 위에 지어야 함 */
} CorePlacementRule;

/* 배치 검사 결과 (core_can_place, core_place_* 의 out_reason) */
typedef enum CorePlaceResult {
    CORE_PLACE_OK = 0,
    CORE_PLACE_BAD_TYPE = 1,         /* 지을 수 없는 종류 (성채 등) */
    CORE_PLACE_OUT_OF_BOUNDS = 2,    /* 지도 밖 */
    CORE_PLACE_TOO_CLOSE_EDGE = 3,   /* 지도 가장자리에 너무 가까움 */
    CORE_PLACE_BAD_TERRAIN = 4,      /* 물이나 바위 위 */
    CORE_PLACE_OCCUPIED = 5,         /* 다른 건물이 있음 */
    CORE_PLACE_ROAD_IN_WAY = 6,      /* 도로 위 (도로를 먼저 철거) */
    CORE_PLACE_BLOCKS_DOOR = 7,      /* 다른 건물의 문 앞을 막음 */
    CORE_PLACE_NO_DOOR = 8,          /* 이 건물의 문 앞이 막혀 있음 */
    CORE_PLACE_NEEDS_FOREST = 9,     /* 근처에 숲이 부족함 */
    CORE_PLACE_NEEDS_ROCK = 10,      /* 옆에 바위 지대가 없음 */
    CORE_PLACE_NEEDS_MANA = 11,      /* 마정석 광맥 위가 아님 */
    CORE_PLACE_LOCKED = 12,          /* 등급이 모자람 */
    CORE_PLACE_CANNOT_AFFORD = 13,   /* 자원이 모자람 */
    CORE_PLACE_ALREADY_THERE = 14,   /* 이미 같은 도로/성벽이 있음 */
    CORE_PLACE_BLOCKS_PATH = 15,     /* 지으면 다른 건물이나 지도 밖으로 가는 길이 끊김 */
    CORE_PLACE_UNREACHABLE = 16,     /* 성채에서 그 자리까지 걸어갈 길이 없음 */
    CORE_PLACE_NEEDS_WATER = 17,     /* 수변 시설에 필요한 물이 없음 */
    CORE_PLACE_NOT_VISIBLE = 18,     /* 현재 시야 밖 */
    CORE_PLACE_TRADE_EXISTS = 19,    /* 기존 거래 시설을 먼저 철거 */
    CORE_PLACE_RAID_BUILD_LOCK = 20, /* 습격·철수 중 신규 건설 금지 */
    CORE_PLACE_COUNT = 21
} CorePlaceResult;

/* 주민 상태 (상태마다 C 의 처리 함수가 하나씩 있음) */
typedef enum CoreVillagerState {
    CORE_VS_IDLE = 0,         /* 광장에서 쉼 */
    CORE_VS_SLEEP = 1,        /* 집(없으면 광장)에서 잠 */
    CORE_VS_GO_WORK = 2,      /* 일터로 가는 중 */
    CORE_VS_WORKING = 3,      /* 일하는 중 (이때만 생산) */
    CORE_VS_EAT = 4,          /* 저장소로 가서 먹음 */
    CORE_VS_SEEK_HEALING = 5, /* 아픈 주민이 치료소로 감 */
    CORE_VS_FLEE = 6,         /* 습격 중 성채로 피신 (도착하면 성채 안에 숨음) */
    CORE_VS_GUARD_POST = 7, /* 습격 중 병영 일꾼이 경비병으로 나섬 (싸움은 C 그래픽 프런트엔드 이 함) */
    CORE_VS_LEAVING = 8, /* 마을을 떠나 지도 가장자리로 감 */
    CORE_VS_COUNT = 9
} CoreVillagerState;

/* 의도 플래그 (CoreVillagerView.intent_flags) */
#define CORE_INTENT_HOLD 1       /* 움직이지 말고 지금 자리에 있기 (길이 막혔을 때) */
#define CORE_INTENT_SPAWN_EDGE 2 /* 지도 가장자리에 처음 나타남 (이주민) */

/* 주민 상태 플래그 (CoreVillagerView.flags) */
#define CORE_VF_MANUAL 1   /* 플레이어가 직접 배치함 (자동 배치가 건드리지 않음) */
#define CORE_VF_UNPAID 2   /* 오늘 임금을 못 받음 */
#define CORE_VF_STARVING 4 /* 배고픔이 0 */
#define CORE_VF_HOMELESS 8 /* 집이 없음 */
#define CORE_VF_UNHAPPY 16 /* 기분이 낮아 떠날 위기 */
#define CORE_VF_SICK 32 /* 병 (일하지 못하고, 치료소에서 약초로 낫거나 며칠 뒤 저절로 나음) */

/* 기분 항목 (기분 툴팁의 줄) */
typedef enum CoreMoodTerm {
    CORE_MOOD_BASE = 0,
    CORE_MOOD_HUNGER = 1, /* 코어 기분 배고픔(CORE_MOOD_HUNGER): 1 저장 */
    CORE_MOOD_REST = 2,
    CORE_MOOD_SAFETY = 3,
    CORE_MOOD_HOUSING = 4, /* 코어 기분 housing(CORE_MOOD_HOUSING): 4 저장 */
    CORE_MOOD_TRAITS = 5,
    CORE_MOOD_WAGES = 6,
    CORE_MOOD_MOURNING = 7, /* 코어 기분 mourning(CORE_MOOD_MOURNING): 7 저장 */
    CORE_MOOD_COLD = 8,     /* 난방 못 한 집, 겨울에 집 없음 */
    CORE_MOOD_SICKNESS = 9, /* 병 */
    CORE_MOOD_TERM_COUNT = 10
} CoreMoodTerm;

/* 죽음의 원인 */
typedef enum CoreDeathCause {
    CORE_DEATH_STARVATION = 1,
    CORE_DEATH_ILLNESS = 2, /* 코어 사망 illness(CORE_DEATH_ILLNESS): 2 저장 */
    CORE_DEATH_RAID = 3,    /* 습격에 쓰러짐 */
    CORE_DEATH_WILDLIFE = 4 /* 야생동물 공격 */
} CoreDeathCause;

/* 주민 이야기 (알림 문장) */
typedef enum CoreStory {
    CORE_STORY_FIRST_PRODUCE = 1, /* c = 자원: "OO이 첫 수확을 거뒀습니다" */
    CORE_STORY_MOVED_IN = 2,      /* 집이 생김 */
    CORE_STORY_NEW_JOB = 3        /* c = 건물 종류 */
} CoreStory;

/* 정의 파일 번호 (core_defs_load_* 의 file_id) */
typedef enum CoreDataFile {
    CORE_DATA_BUILDINGS = 0, /* data/buildings.def : [building 키] */
    CORE_DATA_TRAITS = 1,    /* data/traits.def    : [trait 키] */
    CORE_DATA_NAMES = 2,     /* data/names.txt     : 한 줄에 이름 하나 */
    CORE_DATA_ENEMIES = 3,   /* data/enemies.def   : [enemy 키] */
    CORE_DATA_RESEARCH = 4,  /* data/research.def  : [research 키] (파일이 목록 전체를 정함) */
    CORE_DATA_RANKS = 5,     /* data/ranks.def     : [rank 키] (등급 5개의 조건) */
    CORE_DATA_COUNT = 6
} CoreDataFile;

/* 피드백 이벤트 종류. 문장은 C 그래픽 프런트엔드/CLI가 이 코드로 만듭니다. (코어는 언어를 모릅니다) */
typedef enum CoreEventType {
    CORE_EVT_NONE = 0,
    CORE_EVT_DAY_STARTED = 1,        /* a = 새 날짜(1부터) */
    CORE_EVT_SEASON_CHANGED = 2,     /* a = 계절(CoreSeason), b = 연도 */
    CORE_EVT_NIGHT_FELL = 3,         /* a = 날짜 */
    CORE_EVT_DAWN = 4,               /* a = 날짜 */
    CORE_EVT_WARNING = 5,            /* a = 경고 코드(CoreWarning), b = 추가 정보 */
    CORE_EVT_BUILDING_PLACED = 6,    /* a = 건물 id, b = 종류, c = x, d = y */
    CORE_EVT_BUILDING_COMPLETED = 7, /* a = 건물 id, b = 종류, c = x, d = y */
    CORE_EVT_BUILDING_REMOVED = 8,   /* a = 건물 id, b = 종류, c = x, d = y */
    CORE_EVT_PRODUCED = 9,           /* a = 건물 id, b = 자원, c = 양 */
    CORE_EVT_IMMIGRANT = 10,         /* a = 주민 id, text = 이름 */
    CORE_EVT_VILLAGER_LEAVING = 11,  /* a = 주민 id, text = 이름 */
    CORE_EVT_VILLAGER_LEFT = 12,     /* a = 주민 id, text = 이름 */
    CORE_EVT_VILLAGER_DIED = 13,     /* a = 주민 id, b = CoreDeathCause, text = 이름 */
    CORE_EVT_PATH_BLOCKED = 14,      /* a = 주민 id, text = 이름 */
    CORE_EVT_STORAGE_FULL = 15,      /* a = 자원 */
    CORE_EVT_WAGES_UNPAID = 16,      /* a = 임금을 못 받은 사람 수 */
    CORE_EVT_STORY = 17,             /* a = 주민 id, b = CoreStory, c = 값, text = 이름 */
    CORE_EVT_STARVING = 18,          /* a = 배고픔이 0 인 주민 수 */
    CORE_EVT_DEF_WARNING = 19, /* a = 정의 파일 번호(CoreDataFile), b = 줄 번호 (기본값을 씀) */
    CORE_EVT_WEATHER_CHANGED = 20,   /* a = 날씨(CoreWeather) */
    CORE_EVT_NATURE_FORECAST = 21,   /* a = 내일 시작할 자연 사건(CoreNatureEvent) */
    CORE_EVT_NATURE_STARTED = 22,    /* a = 사건, b = 이어지는 날 수 */
    CORE_EVT_NATURE_ENDED = 23,      /* a = 사건 */
    CORE_EVT_BUILDING_DAMAGED = 24,  /* a = 건물 id, b = 종류, c = x, d = y */
    CORE_EVT_BUILDING_RUINED = 25,   /* a = 건물 id, b = 종류, c = x, d = y */
    CORE_EVT_BUILDING_REPAIRED = 26, /* a = 건물 id, b = 종류, c = x, d = y */
    CORE_EVT_VILLAGER_SICK = 27,     /* a = 주민 id, text = 이름 */
    CORE_EVT_VILLAGER_CURED = 28, /* a = 주민 id, b = 1 이면 치료소에서, 0 이면 저절로, text = 이름 */
    CORE_EVT_MERCHANT_ARRIVED = 29, /* a = 머무는 날 수, b = 거래 제안 수 */
    CORE_EVT_MERCHANT_LEFT = 30,
    CORE_EVT_WINTER_WARNING = 31, /* a = 겨울에 필요한 식량, b = 필요한 목재 (가을에, 모자랄 때) */
    CORE_EVT_HOUSES_COLD = 32, /* a = 지난밤 난방을 못 한 집 수 */
    CORE_EVT_THREAT_SCHEDULED =
        33, /* a = 위협 종류(CoreThreatType), b = 방향(CoreDirection), c = 도착까지 틱, d = 세기(적 수) */
    CORE_EVT_RAID_STARTED = 34, /* a = 습격 id, b = 위협 종류, c = 적 수, d = 방향 */
    CORE_EVT_RAID_ENDED = 35, /* a = 쓰러뜨린 적, b = 전체 적, c = 빼앗긴 금화, d = 쓰러진 주민 */
    CORE_EVT_ENEMY_KILLED = 36,     /* a = 적 id, b = 적 종류, c = 떨어뜨린 마정석 */
    CORE_EVT_LOOT_STOLEN = 37,      /* a = 자원, b = 양, c = 건물 id */
    CORE_EVT_THREAT_NEAR = 38,      /* a = 위협 종류, b = 방향 (도착 반나절 전, 경보) */
    CORE_EVT_RESEARCH_STARTED = 39, /* a = 연구 번호 */
    CORE_EVT_RESEARCH_DONE = 40,    /* a = 연구 번호, b = 끝낸 연구 수 */
    CORE_EVT_RANK_READY = 41, /* a = 오를 수 있게 된 등급 (조건을 처음 채웠을 때 한 번) */
    CORE_EVT_RANK_UP = 42,    /* a = 새 등급 (CoreRank) */
    CORE_EVT_VICTORY = 43,    /* a = 날짜 (왕성이 됨. 계속할 수 있음) */
    CORE_EVT_DEFEAT = 44,     /* a = 원인 (CoreLoseReason), b = 날짜 */
    CORE_EVT_TUTORIAL_STEP = 45,        /* a = 목표 (CoreTutorialStep), b = 끝낸 목표 수, c = 전체 */
    CORE_EVT_EXPANSION_NOTICE = 47,     /* a=알림 종류, b/c=관련 번호, text=설명 */
    CORE_EVT_TUTORIAL_DONE = 46,        /* 초기 목표 완료: 추가 보상 없음 */
    CORE_EVT_ACHIEVEMENT_COMPLETED = 48, /* a = 안정적 업적 ID */
    CORE_EVT_DRAGON_WARNING = 49,
    CORE_EVT_DRAGON_SPAWNED = 50,
    CORE_EVT_DRAGON_PHASE = 51, /* 코어 evt 드래곤 단계(CORE_EVT_DRAGON_PHASE): 51 저장 */
    CORE_EVT_WYVERN_SPAWNED = 52,
    CORE_EVT_DRAGON_DEFEATED = 53,
    CORE_EVT_LOOT_GRANTED = 54, /* 코어 evt 전리품 granted(CORE_EVT_LOOT_GRANTED): 54 저장 */
    CORE_EVT_RAID_RESULT_READY = 55,
    CORE_EVT_ACHIEVEMENT_ACTIVE = 56,
    CORE_EVT_BATTLE_SHOT = 57 /* 코어 evt 전투 발사체(CORE_EVT_BATTLE_SHOT): 57 저장 */
} CoreEventType;

typedef enum CoreWarning {
    CORE_WARN_NONE = 0, /* 코어 warn none(CORE_WARN_NONE): 0 저장 */
    CORE_WARN_EVENTS_DROPPED = 1 /* 이벤트 큐가 가득 차서 오래된 이벤트를 버림. b = 버린 개수 */
} CoreWarning;

/* 날씨 (하루 단위, C 가 정하고 저장함) */
typedef enum CoreWeather {
    CORE_WEATHER_CLEAR = 0, /* 맑음 */
    CORE_WEATHER_RAIN = 1,  /* 비: 농장 +10% */
    CORE_WEATHER_SNOW = 2,  /* 눈: 걷기 느려짐 */
    CORE_WEATHER_STORM = 3, /* 폭풍 (폭풍 사건 날) */
    CORE_WEATHER_COUNT = 4
} CoreWeather;

/* 자연 사건 (처리 함수는 nature.c 의 NATURE_EVENTS 표) */
typedef enum CoreNatureEvent {
    CORE_NATURE_NONE = 0,
    CORE_NATURE_DROUGHT = 1,   /* 가뭄 (여름): 농장 −50% */
    CORE_NATURE_PLAGUE = 2,    /* 역병: 주민이 앓고 옮음 */
    CORE_NATURE_STORM = 3,     /* 폭풍: 건물 피해 */
    CORE_NATURE_COLD_SNAP = 4, /* 혹한 (겨울): 난방 나무가 더 듦 */
    CORE_NATURE_BUMPER = 5,    /* 풍년: 농장 +50% */
    CORE_NATURE_MINE_COLLAPSE = 6,
    CORE_NATURE_TRADE_BOOM = 7,
    CORE_NATURE_COUNT = 8 /* 코어 자연 개수(CORE_NATURE_COUNT): 8 저장 */
} CoreNatureEvent;

/* 장부 항목: 자원이 어디서 들어오고 어디로 나갔는지 (core_get_ledger) */
typedef enum CoreLedgerCategory {
    CORE_LEDGER_PRODUCTION = 0,   /* 생산 */
    CORE_LEDGER_CONSUMPTION = 1,  /* 식사 */
    CORE_LEDGER_WAGES = 2,        /* 임금 */
    CORE_LEDGER_TAXES = 3,        /* 세금 */
    CORE_LEDGER_CONSTRUCTION = 4, /* 건설 */
    CORE_LEDGER_REFUND = 5,       /* 철거 환불 */
    CORE_LEDGER_TRADE = 6,        /* 시장·상인 거래 */
    CORE_LEDGER_HEATING = 7,      /* 난방 */
    CORE_LEDGER_RAID = 8,         /* 약탈·전리품 (마일스톤 4) */
    CORE_LEDGER_OTHER = 9,        /* 저장 한도 초과로 버림 등 */
    CORE_LEDGER_HEALING = 10,     /* 치료에 쓴 약초 */
    CORE_LEDGER_REPAIR = 11,      /* 수리 */
    CORE_LEDGER_TRIBUTE = 12,     /* 승급 공물 */
    CORE_LEDGER_RESEARCH = 13,    /* 연구 비용 */
    CORE_LEDGER_ACHIEVEMENT = 14, /* 한 번만 수령하는 업적 보상 */
    CORE_LEDGER_COUNT = 15
} CoreLedgerCategory;

/* 거래·수리 명령을 거절한 이유 (out_reason) */
typedef enum CoreDenyReason {
    CORE_DENY_NONE = 0,
    CORE_DENY_NO_MARKET = 1,           /* 다 지은 시장이 없음 */
    CORE_DENY_NO_TRADER = 2,           /* 시장에 일꾼이 없음 */
    CORE_DENY_NOT_TRADABLE = 3,        /* 시장에서 다루지 않는 자원 (금화, 마정석) */
    CORE_DENY_NO_GOLD = 4,             /* 금화가 모자람 */
    CORE_DENY_NO_GOODS = 5,            /* 팔 물건이 모자람 */
    CORE_DENY_STORAGE_FULL = 6,        /* 저장 한도에 자리가 없음 */
    CORE_DENY_NO_MERCHANT = 7,         /* 상인이 없음 */
    CORE_DENY_DEAL_TAKEN = 8,          /* 이미 한 거래 */
    CORE_DENY_NOT_DAMAGED = 9,         /* 고칠 곳이 없음 */
    CORE_DENY_UNDER_CONSTRUCTION = 10, /* 아직 짓는 중 */
    CORE_DENY_BAD_AMOUNT = 11,         /* 수량이 범위 밖 */
    CORE_DENY_NO_RESOURCES = 12,       /* 수리 비용이 모자람 */
    CORE_DENY_RAID = 13,               /* 습격 중 (싸우는 동안에는 고칠 수 없음) */
    CORE_DENY_MAX_RANK = 14,           /* 이미 가장 높은 등급 */
    CORE_DENY_REQUIREMENTS = 15, /* 승급 조건(인구·기분·방어·연구)이 모자람 (core_get_rank 로 무엇이) */
    CORE_DENY_NO_MANA = 16,         /* 마정석이 모자람 */
    CORE_DENY_RESEARCH_BUSY = 17,   /* 이미 다른 연구를 하는 중 */
    CORE_DENY_RESEARCH_DONE = 18,   /* 이미 끝낸 연구 */
    CORE_DENY_RESEARCH_LOCKED = 19, /* 앞선 연구나 등급이 모자람 */
    CORE_DENY_GAME_OVER = 20,       /* 게임이 끝남 (패배) */
    CORE_DENY_ACHIEVEMENT_LOCKED = 21,
    CORE_DENY_ACHIEVEMENT_INCOMPLETE = 22,
    CORE_DENY_ACHIEVEMENT_CLAIMED = 23, /* 코어 deny 업적 claimed(CORE_DENY_ACHIEVEMENT_CLAIMED): 23 저장 */
    CORE_DENY_COUNT = 24
} CoreDenyReason;

/* 공개 위협 분류. 현재 세력별 구성은 전용 습격 카탈로그에서 정합니다. */
typedef enum CoreThreatType {
    CORE_THREAT_NONE = 0,
    CORE_THREAT_BANDITS = 1,  /* 도적: 작고, 저장소에서 금화를 훔쳐 달아남 */
    CORE_THREAT_MONSTERS = 2, /* 마물: 밤에 옴, 쓰러뜨리면 마정석 */
    CORE_THREAT_ARMY = 3,     /* 적대 영주 군대: 크고, 오래 전에 예고, 건물을 부숨 */
    CORE_THREAT_COUNT = 4
} CoreThreatType;

typedef enum CoreDirection { /* CoreDirection 열거형의 멤버 구성을 정의함 */
    CORE_DIR_NORTH = 0,
    CORE_DIR_EAST = 1,
    CORE_DIR_SOUTH = 2, /* 코어 폴더 south(CORE_DIR_SOUTH): 2 저장 */
    CORE_DIR_WEST = 3,
    CORE_DIR_COUNT = 4
} CoreDirection; /* CORE_DIR_COUNT의 초기값·계산식을 이어 구성함 */

/* 적의 행동 (C 그래픽 프런트엔드 의 CombatDirector 가 이 값으로 목표를 고름) */
typedef enum CoreEnemyBehavior {
    CORE_BEHAVIOR_THIEF = 0,   /* 가장 가까운 저장소(성채·창고)로 가서 훔치고 달아남 */
    CORE_BEHAVIOR_RAIDER = 1,  /* 가까운 건물을 부숨 (성채 쪽으로) */
    CORE_BEHAVIOR_MONSTER = 2, /* 밖에 있는 주민과 경비병, 그다음 집을 노림 */
    CORE_BEHAVIOR_COUNT = 3
} CoreEnemyBehavior;

/* 적 상태 (CoreEnemyView.state) */
typedef enum CoreEnemyState {
    CORE_ENEMY_ALIVE = 0,
    CORE_ENEMY_KILLED = 1, /* 코어 적 killed(CORE_ENEMY_KILLED): 1 저장 */
    CORE_ENEMY_ESCAPED = 2 /* 훔치고 지도 밖으로 달아났거나 습격이 끝나 물러남 */
} CoreEnemyState;

#define CORE_MAX_THREATS 4 /* 예고된 위협은 최대 4개 */

/* 등급: 촌락 → 마을 → 요새 → 성 → 왕성. 왕성이 되면 승리 (계속할 수 있음) */
typedef enum CoreRank {
    CORE_RANK_HAMLET = 0,   /* 촌락 (시작) */
    CORE_RANK_VILLAGE = 1,  /* 마을 */
    CORE_RANK_FORTRESS = 2, /* 요새 */
    CORE_RANK_CASTLE = 3,   /* 성 */
    CORE_RANK_ROYAL = 4,    /* 왕성 (승리) */
    CORE_RANK_COUNT = 6
} CoreRank;

/* 연구 갈래 */
typedef enum CoreResearchBranch {
    CORE_BRANCH_ECONOMY = 0, /* 경제 */
    CORE_BRANCH_DEFENSE = 1, /* 방어 */
    CORE_BRANCH_MAGIC = 2,   /* 마법 */
    CORE_BRANCH_COUNT = 3
} CoreResearchBranch;

/* 연구 효과 (research.c 의 효과 함수 표 RESEARCH_EFFECTS 의 번호, 정의 파일의 effect 키) */
typedef enum CoreResearchEffect {
    CORE_EFFECT_FARM_YIELD = 0,    /* 농장 생산 +value% */
    CORE_EFFECT_EXTRACT_YIELD = 1, /* 벌목장·채석장 생산 +value% */
    CORE_EFFECT_STORAGE = 2,       /* 성채·창고 저장 한도 +value% */
    CORE_EFFECT_MARKET = 3,        /* 시장의 사고팔 때 차이 −value%p */
    CORE_EFFECT_TOWER_DAMAGE = 4,  /* 감시탑 화살 피해 +value */
    CORE_EFFECT_WALL_HP = 5,       /* 성벽·성문 최대 체력 +value% */
    CORE_EFFECT_GUARD_DAMAGE = 6,  /* 경비병 피해 +value */
    CORE_EFFECT_KEEP_DAMAGE = 7,   /* 성채 망루 피해 +value */
    CORE_EFFECT_MANA_YIELD = 8,    /* 마정석 광산 생산 +value% */
    CORE_EFFECT_HEALING = 9,       /* 병을 앓는 시간 −value% */
    CORE_EFFECT_HEATING = 10,      /* 집 한 채의 하룻밤 난방 목재 −value */
    CORE_EFFECT_WARD = 11,         /* 습격 때 건물이 받는 피해 −value% */
    CORE_EFFECT_COUNT = 12
} CoreResearchEffect;

/* 연구 하나의 상태 */
typedef enum CoreResearchState {
    CORE_RSTATE_LOCKED = 0,    /* 앞선 연구나 등급이 모자람 */
    CORE_RSTATE_AVAILABLE = 1, /* 시작할 수 있음 (비용을 내면) */
    CORE_RSTATE_ACTIVE = 2,    /* 마탑에서 연구 중 */
    CORE_RSTATE_DONE = 3       /* 끝남 (효과가 적용됨) */
} CoreResearchState;

/* 게임 결과 */
typedef enum CoreOutcome {
    CORE_OUTCOME_NONE = 0, /* 진행 중 */
    CORE_OUTCOME_WON = 1,  /* 왕성이 됨 (계속할 수 있음) */
    CORE_OUTCOME_LOST = 2  /* 패배 (시간이 더는 흐르지 않음) */
} CoreOutcome;

typedef enum CoreLoseReason {
    CORE_LOSE_NONE = 0, /* 코어 lose none(CORE_LOSE_NONE): 0 저장 */
    CORE_LOSE_KEEP = 1,      /* 성채가 무너짐 */
    CORE_LOSE_POPULATION = 2 /* 주민이 한 명도 남지 않음 */
} CoreLoseReason;

/* 처음 목표 (모든 게임의 오른쪽 체크리스트, 이름은 core_expansion_goal_name). 이름은 예전 그대로이고
 * 뜻은 주석을 따릅니다. 단계별 안내 튜토리얼은 아래 CoreGuideView 입니다. */
typedef enum CoreTutorialStep {
    CORE_TUTORIAL_FARM = 0,   /* 텃밭을 짓기 */
    CORE_TUTORIAL_HOUSE = 1,  /* 주거(막사 등)를 짓기 */
    CORE_TUTORIAL_ASSIGN = 2, /* 주민을 일터에 직접 배치하기 */
    CORE_TUTORIAL_WALL = 3,   /* 연결 도로 10칸 */
    CORE_TUTORIAL_RAID = 4,   /* 영구 주민 8명으로 촌락 승급 */
    CORE_TUTORIAL_COUNT = 5
} CoreTutorialStep;

/* ---- 튜토리얼 안내 (메인 화면의 "튜토리얼"로 시작하는 게임) ----------------------------------
 * 단계마다 할 일을 알려 주고, 해내면 다음 단계로 넘어갑니다. 진행은 세이브에 남습니다. */
#define CORE_GUIDE_TITLE_BYTES 96
#define CORE_GUIDE_BODY_BYTES 768

typedef enum CoreGuideKind { /* CoreGuideKind 열거형의 멤버 구성을 정의함 */
    CORE_GUIDE_INFO = 0,  /* 읽고 "다음"을 누르는 단계 (core_guide_next) */
    CORE_GUIDE_ACTION = 1 /* 해내면 저절로 넘어가는 단계 */
} CoreGuideKind;

/* 화면이 강조할 대상 */
typedef enum CoreGuideTarget {
    CORE_GUIDE_TARGET_NONE = 0,
    CORE_GUIDE_TARGET_UI = 1, /* target_id = CoreGuideUi */ /* 코어 안내 목표 화면UI(CORE_GUIDE_TARGET_UI): 1 저장 */
    CORE_GUIDE_TARGET_BUILD = 2, /* target_id = 지을 건물 종류, hint = 권하는 왼쪽 위 칸 (-1 이면 없음) */
    CORE_GUIDE_TARGET_BUILDING = 3, /* target_id = 지도 위의 건물 id (눌러 볼 건물), hint = 그 건물의 칸 */
    CORE_GUIDE_TARGET_LINE =
        4 /* target_id = 도로 종류, hint = 시작 칸 (영주관 문 앞), goal = 이을 건물의 문 앞 */
} CoreGuideTarget;

typedef enum CoreGuideUi {
    CORE_GUIDE_UI_NONE = 0, /* 코어 안내 화면UI none(CORE_GUIDE_UI_NONE): 0 저장 */
    CORE_GUIDE_UI_MAP = 1,       /* 지도 (화면 이동·확대) */
    CORE_GUIDE_UI_SPEED = 2,     /* 일시정지·배속 단추 */
    CORE_GUIDE_UI_RESOURCES = 3, /* 위쪽 자원 숫자 */
    CORE_GUIDE_UI_LEDGER = 4,    /* "장부" 단추 */
    CORE_GUIDE_UI_RANK = 5,      /* "영지" 단추 (승급 창) */
    CORE_GUIDE_UI_COUNT = 6
} CoreGuideUi;

typedef struct CoreGuideView { /* CoreGuideView 구조체의 멤버 구성을 정의함 */
    int32_t active;   /* 1: 튜토리얼 게임 (끝났어도 1), 0: 일반 게임이거나 건너뜀 */
    int32_t finished; /* 1: 모든 단계를 마침 */
    int32_t step;     /* 0 부터. finished 이면 count */
    int32_t count;    /* 단계 수 */
    int32_t kind;     /* CoreGuideKind */
    int32_t pause;    /* 1: 이 단계를 읽는 동안 시간을 멈추기를 권함 */
    int32_t target;   /* CoreGuideTarget */
    int32_t target_id;
    int32_t hint_x, hint_y;             /* 칸 좌표 (-1 = 없음) */
    int32_t hint_w, hint_h;             /* 강조할 칸 크기 */
    int32_t goal_x, goal_y;             /* LINE: 도로를 이을 건물의 문 앞 칸 (-1 = 없음) */
    int32_t progress, progress_need;    /* 예: 연결 도로 6 / 10 (need 0 = 표시 안 함) */
    char progress_label[48];            /* 진행 표시의 이름 (UTF-8, 예: "연결 도로") */
    char title[CORE_GUIDE_TITLE_BYTES]; /* UTF-8 */
    char body[CORE_GUIDE_BODY_BYTES];   /* UTF-8, 줄바꿈은 화면이 함 */
} CoreGuideView;

#define CORE_MAX_RESEARCH 32 /* 연구 정의는 최대 32개 */

#define CORE_MARKET_LOT 10      /* 시장에서 한 번에 사고파는 양 */
#define CORE_MARKET_MAX_LOTS 10 /* core_trade 한 번에 최대 묶음 수 */
#define CORE_MERCHANT_MAX_DEALS 4

/* 이동 비용 격자의 특별한 값 (core_copy_cost_grid) */
#define CORE_COST_BLOCKED 0 /* 지나갈 수 없음 (물, 건물) */
#define CORE_COST_NORMAL 10 /* 보통 풀밭 */
#define CORE_COST_GATE 253  /* 성문: 주민은 지나가고 적은 막힘 */
#define CORE_COST_WALL 254  /* 성벽: 주민은 못 지나감, 적은 부수고 지나감 */

/* ---- 뷰 구조체 (외부 호출자 와 필드 순서·크기가 같아야 함) ------------ */

/* 새 게임 설정 */
/* 실제 입출금의 일일 기록. 금액은 1/1000 단위이며 미관측 전일은 valid 비트가 0입니다. */
typedef struct CoreBuildingProductionView {
    int32_t building_id, day_serial, previous_day, valid_today, valid_yesterday;
    int32_t output_today[CORE_RES_COUNT], output_yesterday[CORE_RES_COUNT]; /* output_today[CORE_RES_COUNT]·output_yesterday[CORE_RES_COUNT] 저장 공간을 선언함 */
    int32_t input_today[CORE_RES_COUNT], input_yesterday[CORE_RES_COUNT];
    int32_t fuel_today, fuel_yesterday, worked_minutes_today, worked_minutes_yesterday;
    int32_t operate_minutes_today, operate_minutes_yesterday, blocked_reason, last_output_day; /* operate 게임분 today(operate_minutes_today)·operate 게임분 yesterday(operate_minutes_yesterday)·막힘 사유(blocked_reaso… 저장 공간을 선언함 */
    int32_t settled_day, last_work_tick;
} CoreBuildingProductionView;
typedef struct CoreNewGameParams { /* CoreNewGameParams 구조체의 멤버 구성을 정의함 */
    char castle_name[CORE_NAME_BYTES]; /* UTF-8, '\0'으로 끝남. 1바이트 이상, 제어 문자 없음 */
    int32_t seed;                      /* 0 이상. 같은 시드 → 같은 지도 */
    int32_t difficulty;                /* CoreDifficulty */
    int32_t ruleset;                   /* ABI 예약 필드. 0/1 모두 현재 규칙으로 생성 */
} CoreNewGameParams;

/* 게임 전체에 고정된 설정값 (월드가 없어도 읽을 수 있음) */
typedef struct CoreConfigView {
    int32_t abi_version;
    int32_t minutes_per_tick;   /* 한 틱 = 게임 속 10분 */
    int32_t ticks_per_day;      /* 144 */
    int32_t days_per_season;    /* 12 */
    int32_t seasons_per_year;   /* 4 */ /* seasons per 연도(seasons_per_year) 저장 공간을 선언함 */
    int32_t real_ms_per_tick;   /* 근삿값833ms. 정확한 시간은 아래 분자/분모 사용 */
    int32_t max_speed;          /* 최고 배속 */
    int32_t max_ticks_per_call; /* core_tick 한 번에 진행할 수 있는 최대 틱 */
    int32_t night_start_minute; /* 밤이 시작되는 시각(0시부터 분) */
    int32_t night_end_minute;   /* 밤이 끝나는 시각 */
    int32_t resource_count;
    int32_t terrain_count;
    int32_t building_type_count; /* 건물 종류 개수(building_type_count) 저장 공간을 선언함 */
    int32_t villager_state_count;
    int32_t walk_milli_tiles_per_tick; /* 보통 풀밭(비용 10)에서 주민이 한 틱에 걷는 거리 × 1000 */
    int32_t work_start_minute;         /* 일 시작 시각 */
    int32_t work_end_minute;           /* 일 끝 시각 */
    int32_t real_tick_ms_numerator, real_tick_ms_denominator;
    int32_t real_ms_per_day, minutes_per_real_second; /* real ms per 일(real_ms_per_day)·게임분 per real second(minutes_per_real_second) 저장 공간을 선언함 */
} CoreConfigView;

/* 호출 버퍼의 크기는 조회 함수에서 검사합니다. */
typedef struct CoreKeepStatsView {
    int32_t struct_size, rank, max_hp, attack, range, cooldown_minutes, can_hit_air; /* struct 크기(struct_size)·등급(rank)·최대체력(max_hp)·공격력(attack)·사거리(range)·재사용대기 게임분(cooldown_minutes)·can hit 공중(ca… 저장 공간을 선언함 */
} CoreKeepStatsView;

/* 월드 요약: HUD가 매 틱 읽는 값 */
typedef struct CoreSummaryView {
    int32_t tick;          /* 1일 0시부터 센 총 틱 수 */
    int32_t day;           /* 1일부터 */
    int32_t minute_of_day; /* 0..1439 */
    int32_t season;        /* CoreSeason */
    int32_t day_of_season; /* 1..days_per_season */ /* 일 of 계절(day_of_season) 저장 공간을 선언함 */
    int32_t year;          /* 1년부터 */
    int32_t is_night;      /* 1이면 밤 */
    int32_t difficulty;    /* CoreDifficulty */
    int32_t seed;
    int32_t map_width; /* 지도 너비(map_width) 저장 공간을 선언함 */
    int32_t map_height;
    int32_t keep_x; /* 성채 중심 타일 */
    int32_t keep_y;
    int32_t keep_size; /* 성채가 차지하는 정사각형 한 변(타일, 홀수). 중심이 keep_x, keep_y */
    int32_t cost_grid_rev; /* 이동 비용 격자(도로, 건물 포함)가 바뀔 때마다 1씩 증가 */
    int32_t population;    /* 주민 수 */
    int32_t housing_capacity; /* 다 지은 주택의 자리 수 */
    int32_t homeless;         /* 집 없는 주민 수 */
    int32_t employed;         /* 일터가 있는 주민 수 */
    int32_t job_slots;        /* 다 지은 건물의 일자리 수 */
    int32_t average_mood; /* 기본 규칙 0..100, 확장 사건 기분 −200..200. 행복도는 average_happiness */
    int32_t building_count;
    int32_t villager_count_hint; /* core_copy_villagers 에 필요한 버퍼 크기 */
    int32_t building_count_hint; /* core_copy_buildings 에 필요한 버퍼 크기 */
    int32_t rank;                /* 등급 (마일스톤 5) */
    int32_t weather;             /* CoreWeather */
    int32_t nature_event;        /* 진행 중인 자연 사건 (CoreNatureEvent, 0 = 없음) */
    int32_t nature_days_left;    /* 그 사건이 남은 날 (오늘 포함) */
    int32_t forecast_event;      /* 내일 시작할 사건 (0 = 없음) */
    int32_t merchant_days_left;  /* 떠돌이 상인이 머무는 남은 날 (0 = 없음) */
    int32_t market_open;         /* 1 = 시장에서 거래할 수 있음 */
    int32_t sick_count;          /* 아픈 주민 수 */
    int32_t cold_houses;         /* 지난밤 난방을 못 한 집 수 */
    int32_t heating_per_house;   /* 지금 집 한 채가 하룻밤에 쓰는 목재 */
    int32_t farm_percent;        /* 지금 농장 생산 % (계절 × 날씨 × 사건) */
    int32_t winter_food_need; /* 가을·겨울: 봄까지 버티는 데 필요한 식량 (다른 계절은 0) */
    int32_t winter_wood_need;  /* 가을·겨울: 봄까지 필요한 난방 목재 */
    int32_t threat_type;       /* 다음 위협 (CoreThreatType, 0 = 없음) */
    int32_t threat_direction;  /* CoreDirection */
    int32_t threat_ticks_left; /* 도착까지 남은 틱 */
    int32_t threat_strength;   /* 예상 적 수 */
    int32_t raid_id;           /* 진행 중인 습격 (0 = 없음). 습격 중에는 저장할 수 없음 */
    int32_t raid_type;
    int32_t raid_enemies_left; /* 아직 남은 적 */
    int32_t guards;            /* 지금 경비병(병영 일꾼) 수 */
    int32_t defense;    /* 방어 점수 (승급 조건: 다 지은 감시탑·병영·성문 + 경비병) */
    int32_t rank_ready; /* 1 = 지금 승급할 수 있음 (조건과 공물 모두) */
    int32_t research_active;   /* 연구 중인 번호 (-1 = 없음) */
    int32_t research_progress; /* 모은 연구 점수 */
    int32_t research_points;   /* 그 연구에 필요한 점수 */
    int32_t research_mages;    /* 지금 마탑에서 일하는 마법사 수 */
    int32_t research_done;     /* 끝낸 연구 수 */
    int32_t outcome;           /* CoreOutcome */
    int32_t lose_reason;       /* CoreLoseReason */
    int32_t tutorial_done;     /* 끝낸 튜토리얼 목표 비트 (1 << CoreTutorialStep) */
    int32_t resources[CORE_RES_COUNT];
    int32_t resource_capacity[CORE_RES_COUNT]; /* 자원별 저장 한도. 0 이면 한도 없음 (금화, 마정석) */
    int32_t resource_delta[CORE_RES_COUNT]; /* 어제 하루 동안의 순변화 */
    char castle_name[CORE_NAME_BYTES]; /* castle_name[CORE_NAME_BYTES] 저장 공간을 선언함 */
    int32_t ruleset, permanent_population, contractors, tax, valid_roads, protected_area,
        protected_population;
    int32_t water_served, market_limit, market_used, candidate_count, animal_count; /* 물 served(water_served)·거래소 한도(market_limit)·거래소 사용량(market_used)·이주후보 개수(candidate_count)·동물수(animal_count) 저장 공간을 선언함 */
    int32_t average_happiness, promotion_state, promotion_target, promotion_remaining;
    int32_t wild_count, wild_biomass, habitat_regions, habitat_overcapacity;
    int32_t warehouse_hub_visits, manor_hub_visits, saved_travel_ticks; /* 창고 hub visits(warehouse_hub_visits)·저택 hub visits(manor_hub_visits)·저장됨 travel 틱수(saved_travel_ticks) 저장 공간을 선언함 */
} CoreSummaryView;

/* 피드백 이벤트 하나 (소리, 알림 문구용). 놓쳐도 상태가 어긋나지 않습니다. */
typedef struct CoreEventView {
    int32_t type; /* CoreEventType */
    int32_t a; /* a 저장 공간을 선언함 */
    int32_t b;
    int32_t c;
    int32_t d; /* d 저장 공간을 선언함 */
    int32_t cause_kind, source_id, event_tick, type_serial, source_type;
    char text[CORE_NAME_BYTES]; /* 관련 주민의 이름 (없으면 빈 문자열) */
} CoreEventView;

/* 주민 하나 */
typedef struct CoreVillagerView {
    int32_t id;
    int32_t state;           /* CoreVillagerState */ /* 상태(state) 저장 공간을 선언함 */
    int32_t intent_rev;      /* 의도가 바뀔 때마다 1 증가. 도착 보고에 그대로 돌려줌 */
    int32_t intent_flags;    /* CORE_INTENT_* */
    int32_t target_building; /* 목표 건물 id (0 = 없음) */
    int32_t target_x;        /* 목표 칸 (건물이면 그 건물의 문 앞) */
    int32_t target_y;
    int32_t at_target; /* 1 이면 목표에 도착해 있음 */
    int32_t loc_x;     /* 마지막으로 도착한 칸 (불러온 뒤 여기서 나타남) */
    int32_t loc_y;
    int32_t home_id;      /* 0 = 없음 */
    int32_t workplace_id; /* 0 = 없음 */
    int32_t job;          /* 일터 건물 종류, 없으면 -1 */
    int32_t mood;         /* 기본 규칙 0..100, 확장 사건 기분 −200..200 */
    int32_t mood_target;  /* 기본 규칙 목표 기분, 확장 규칙 계산 행복도 */
    int32_t health;       /* 0..100 */
    int32_t hunger;       /* 0..100 (100 = 배부름) */
    int32_t rest;         /* 0..100 */
    int32_t safety;       /* 0..100 */
    int32_t housing;      /* 0..100 */ /* housing 저장 공간을 선언함 */
    int32_t strength;     /* 힘 1..10 */
    int32_t intellect;    /* 지능 */
    int32_t dexterity;    /* 손재주 */
    int32_t vitality;     /* 체력 */
    int32_t trait_a;      /* 특성 번호 (core_get_trait_def), -1 = 없음 */
    int32_t trait_b;
    int32_t age;
    int32_t flags;      /* CORE_VF_* */ /* 표식(flags) 저장 공간을 선언함 */
    int32_t walk_speed; /* 이 주민이 보통 풀밭에서 한 틱에 걷는 거리 × 1000 */
    int32_t agility, initial_stats[5], stat_xp[5], skill_minutes[12];
    int32_t contract_end_tick, personal_id, water, hygiene, inside_building;
    int32_t happiness, long_hunger, long_rest, long_safety, mood_cause, incoming; /* 행복도(happiness)·long 배고픔(long_hunger)·long_rest·long 안전(long_safety)·기분 cause(mood_cause)·합류대기(incoming) 저장 공간을 선언함 */
    int32_t current_x_milli, current_y_milli;
    int32_t sex, appearance, work_efficiency, combat_max_hp; /* sex·appearance·근무능률(work_efficiency)·교전 최댓값 체력(combat_max_hp) 저장 공간을 선언함 */
    int32_t mission, mission_target, shift_kind, duty_minutes, mood_event_tick, mood_event_amount,
        leisure_elapsed, leisure_duration;
    int32_t mood_event_source, mood_source_kind, mood_source_type; /* 기분 사건 원본(mood_event_source)·기분 원본 종류(mood_source_kind)·기분 원본 종류(mood_source_type) 저장 공간을 선언함 */
    char name[CORE_NAME_BYTES];
} CoreVillagerView;

/* 건물 하나 */
typedef struct CoreBuildingView {
    int32_t id;
    int32_t type; /* CoreBuildingType */ /* 종류(type) 저장 공간을 선언함 */
    int32_t x;    /* 왼쪽 위 칸 */
    int32_t y;
    int32_t w;
    int32_t h; /* 높이(h) 저장 공간을 선언함 */
    int32_t state; /* CoreBuildingState */
    int32_t hp;
    int32_t max_hp; /* 최대체력(max_hp) 저장 공간을 선언함 */
    int32_t build_progress; /* 지은 틱 수 */
    int32_t build_total;    /* 다 짓는 데 필요한 틱 수 */
    int32_t workers;        /* 배치된 일꾼 수 */
    int32_t worker_slots;
    int32_t residents; /* 사는 주민 수 */
    int32_t resident_slots;
    int32_t working_now; /* 지금 일하는 중인 일꾼 수 (연기 효과용) */
    int32_t auto_assign; /* 1 = 자동 배치 켜짐 */
    int32_t door_x;      /* 문 앞 칸 (주민이 오가는 곳) */
    int32_t door_y;
    int32_t productivity; /* 지형에 따른 생산성 % */
    int32_t flags;        /* 예약 */
    int32_t rotation, kind_flags, job_field, completed_day, mode, upkeep, operating, blocked_reason;
    int32_t crop_labor_milli, pending_harvest_milli;
    int32_t labor_milli, service_credit_milli, breeding_progress[7], feed_milli, actual_work_milli; /* labor 천분단위(labor_milli)·service credit 천분단위(service_credit_milli)·breeding_progress[7]·사료 천분단위(feed_milli)·실제… 저장 공간을 선언함 */
    int32_t type_serial, combat_guard_id;
} CoreBuildingView;

/* 건물 정의 (정의 파일에서 읽은 값 + 이 월드에서 지을 수 있는지) */
typedef struct CoreBuildingDefView {
    int32_t type;
    int32_t w; /* 너비(w) 저장 공간을 선언함 */
    int32_t h;
    int32_t cost[CORE_RES_COUNT];
    int32_t build_ticks; /* 건설틱수(build_ticks) 저장 공간을 선언함 */
    int32_t max_hp;
    int32_t worker_slots;
    int32_t resident_slots; /* 거주정원(resident_slots) 저장 공간을 선언함 */
    int32_t storage;  /* 늘려 주는 저장 한도 */
    int32_t produces; /* 생산 자원, -1 = 없음 */
    int32_t rate; /* 일꾼 한 명이 일하는 한 틱에 만드는 양 × 1000 (생산성 100%, 기분 50) */
    int32_t secondary; /* 두 번째 생산 자원, -1 = 없음 */
    int32_t secondary_rate;
    int32_t work_radius;   /* 지형을 세는 반경 */
    int32_t placement;     /* CorePlacementRule */
    int32_t min_terrain;   /* 배치에 필요한 지형 칸 수 */
    int32_t ideal_terrain; /* 생산성 100% 가 되는 지형 칸 수 */
    int32_t wage;          /* 일꾼 한 명의 하루 임금 (금화) */
    int32_t required_rank;
    int32_t category;  /* CoreBuildCategory */
    int32_t line;      /* 1 = 끌어서 줄로 놓음 (도로, 성벽) */
    int32_t available; /* 1 = 이 월드에서 지금 지을 수 있음 (등급) */
    int32_t attack; /* 감시탑: 화살 한 발의 피해, 병영: 경비병 한 명의 피해 (0 = 싸우지 않음) */
    int32_t attack_range;    /* 공격 거리 (칸) */
    int32_t attack_cooldown; /* 공격 사이 시간 (게임 속 분) */
    int32_t defense;         /* 방어 점수 (승급 조건) */
    int32_t count_terrain; /* 생산성을 셀 때 작업 반경 안에서 세는 지형 (CoreTerrain, 없으면 -1). 건설
                              미리보기 겹쳐 그리기 */
    int32_t kind_flags, job_field, upkeep;
    char name[CORE_NAME_BYTES];
    char key[CORE_KEY_BYTES]; /* key[CORE_KEY_BYTES] 저장 공간을 선언함 */
} CoreBuildingDefView;

/* 적 정의 (data/enemies.def) */
typedef struct CoreEnemyDefView {
    int32_t type; /* 적 종류 번호 (0 부터) */
    int32_t hp;
    int32_t damage;        /* 한 번 공격의 피해 */
    int32_t cooldown;      /* 공격 사이 시간 (게임 속 분) */
    int32_t speed;         /* 보통 풀밭에서 한 틱에 걷는 거리 × 1000 */
    int32_t range;         /* 공격 거리 (칸, 1 = 붙어서) */
    int32_t behavior;      /* CoreEnemyBehavior */
    int32_t loot_resource; /* 훔치는 자원 (-1 = 없음) */
    int32_t loot_amount;   /* 한 명이 훔치는 양 */
    int32_t mana_reward;   /* 쓰러뜨리면 떨어뜨리는 마정석 */
    char key[CORE_KEY_BYTES];
} CoreEnemyDefView;

/* 예고된 위협 하나 */
typedef struct CoreThreatView {
    int32_t type;      /* CoreThreatType */
    int32_t direction; /* CoreDirection */ /* 방향(direction) 저장 공간을 선언함 */
    int32_t eta_tick;  /* 도착하는 틱 */
    int32_t ticks_left;
    int32_t strength; /* 예상 적 수 */
} CoreThreatView;

/* 진행 중인 습격 */
typedef struct CoreRaidView {
    int32_t id;   /* 0 = 습격 없음 */
    int32_t type; /* CoreThreatType */
    int32_t direction;
    int32_t spawn_x; /* 적이 나타나는 칸 (지도 가장자리) */
    int32_t spawn_y;
    int32_t enemy_count;
    int32_t alive; /* 생존여부(alive) 저장 공간을 선언함 */
    int32_t started_tick;
    int32_t stolen; /* 지금까지 빼앗긴 양 (금화 등 합계) */
    int32_t phase, assault_end_tick, initial_count, first_discovered;
    int32_t initial_types[28]; /* initial_types[28] 저장 공간을 선언함 */
} CoreRaidView;

/* 습격의 적 한 명 (위치와 체력은 C 그래픽 프런트엔드 이 가짐) */
typedef struct CoreEnemyRuntime {
    int32_t valid, hp, x_milli, y_milli, entry_x, entry_y, cooldown_milli, special_milli;
    int32_t attack_elapsed_milli, attack_serial, attack_applied, attack_kind, attack_target; /* 공격력 경과량 천분단위(attack_elapsed_milli)·공격력 일련번호(attack_serial)·공격력 applied(attack_applied)·공격력 종류(attack_kind)·공격… 저장 공간을 선언함 */
    int32_t attack_x_milli, attack_y_milli, fleeing, retreat_index, inbound_count, inbound[128];
    int32_t retarget_milli; /* retarget 천분단위(retarget_milli) 저장 공간을 선언함 */
} CoreEnemyRuntime;
typedef struct CoreEnemyView {
    int32_t id; /* 식별자(id) 저장 공간을 선언함 */
    int32_t type;  /* 적 종류 (core_get_enemy_def) */
    int32_t state; /* CoreEnemyState */
    int32_t summoner_id;
    CoreEnemyRuntime runtime; /* 실행정보(runtime) 저장 공간을 선언함 */
} CoreEnemyView;

/* 특성 정의 */
typedef struct CoreTraitDefView {
    int32_t index;
    int32_t work_pct;  /* 일 속도 +% */
    int32_t food_pct;  /* 배고파지는 속도 +% */
    int32_t mood;      /* 기분 +값 */
    int32_t bravery;   /* 용기 (마일스톤 4) */
    int32_t magic_pct; /* 연구 속도 +% (마일스톤 5) */
    char key[CORE_KEY_BYTES];
} CoreTraitDefView;

/* 배치 미리보기 */
typedef struct CorePlacementView {
    int32_t w, h;   /* 회전한 점유 크기 */
    int32_t result; /* CorePlaceResult */
    int32_t door_x; /* 이 자리에 지으면 생길 문 앞 칸 (-1 = 없음) */
    int32_t door_y;
    int32_t terrain_count; /* 작업 반경 안의 관련 지형 칸 수 */
    int32_t productivity;  /* 지형에 따른 생산성 % */
    int32_t cost[CORE_RES_COUNT];
} CorePlacementView;

/* 기분 한 줄 */
typedef struct CoreMoodTermView {
    int32_t term;  /* CoreMoodTerm */
    int32_t value; /* 기분에 더해지는 값 */
} CoreMoodTermView;

/* 장부: 자원 × 항목 (오늘 쌓는 중인 것과 어제 하루) */
typedef struct CoreLedgerView { /* CoreLedgerView 구조체의 멤버 구성을 정의함 */
    int32_t today[CORE_RES_COUNT][CORE_LEDGER_COUNT];
    int32_t yesterday[CORE_RES_COUNT][CORE_LEDGER_COUNT];
} CoreLedgerView; /* CoreLedgerView 식의 인자·연산을 이어 구성함 */

/* 시장 가격 (한 묶음 = CORE_MARKET_LOT 개의 값, 금화) */
typedef struct CoreMarketView {
    int32_t open;                       /* 1 = 거래할 수 있음 */
    int32_t closed_reason;              /* open 이 0 이면 CoreDenyReason */
    int32_t buy_price[CORE_RES_COUNT];  /* 한 묶음 살 때 (0 = 다루지 않음) */
    int32_t sell_price[CORE_RES_COUNT]; /* 한 묶음 팔 때 */
    int32_t base_price[CORE_RES_COUNT]; /* 기준 가격 */
    int32_t trend[CORE_RES_COUNT];      /* 지금 가격 ÷ 기준 가격 × 100 */
} CoreMarketView;

/* 떠돌이 상인의 거래 제안 하나: give 를 내고 get 을 받음 */
typedef struct CoreDealView {
    int32_t give_resource;
    int32_t give_amount; /* give 수량(give_amount) 저장 공간을 선언함 */
    int32_t get_resource;
    int32_t get_amount;
    int32_t taken; /* 1 = 이미 함 */
} CoreDealView;

typedef struct CoreMerchantView {
    int32_t days_left; /* 0 = 상인 없음 */
    int32_t deal_count;
    CoreDealView deals[CORE_MERCHANT_MAX_DEALS]; /* deals[CORE_MERCHANT_MAX_DEALS] 저장 공간을 선언함 */
} CoreMerchantView;

/* 연구 하나 (core_get_research). 효과는 연구가 끝나는 순간 적용되고, 건물 정의(공격·체력·생산률·저장)에
 * 반영됩니다 */
typedef struct CoreResearchView {
    int32_t index;
    int32_t branch;        /* CoreResearchBranch */ /* branch 저장 공간을 선언함 */
    int32_t requires;      /* 먼저 끝내야 하는 연구 번호 (-1 = 없음) */
    int32_t required_rank; /* 시작하려면 필요한 등급 */
    int32_t cost_gold;     /* 시작할 때 내는 금화 */
    int32_t cost_mana;     /* 시작할 때 내는 마정석 */
    int32_t points;        /* 마탑에서 모아야 하는 연구 점수 */
    int32_t effect;        /* CoreResearchEffect */
    int32_t value;         /* 효과의 크기 */
    int32_t state;         /* CoreResearchState */
    int32_t progress;      /* 모은 점수 (연구 중일 때) */
    char key[CORE_KEY_BYTES];
} CoreResearchView;

/* 승급: 지금 등급과 다음 등급의 조건 (core_get_rank) */
typedef struct CoreRankView {
    int32_t rank;      /* 지금 등급 (CoreRank) */
    int32_t next_rank; /* 다음 등급 (-1 = 이미 왕성) */
    int32_t need_population;
    int32_t have_population;
    int32_t need_mood; /* 평균 기분 */
    int32_t have_mood;
    int32_t need_defense; /* 방어 점수 */
    int32_t have_defense;
    int32_t need_research; /* 끝낸 연구 수 */
    int32_t have_research;
    int32_t tribute_gold;     /* 오를 때 바치는 금화 */
    int32_t tribute_mana;     /* 오를 때 바치는 마정석 */
    int32_t ready;            /* 1 = 조건을 모두 채웠고 공물을 낼 수 있음 */
    uint64_t unlocks[2];      /* 성채 포함 65종의 해금 비트 */
    int32_t storage_bonus;    /* 다음 등급에서 늘어나는 저장 한도 */
    int32_t research_unlocks; /* 다음 등급에서 시작할 수 있게 되는 연구 수 */
} CoreRankView;

/* 한 판의 기록 (승리·패배 화면) */
typedef struct CoreRunStatsView {
    int32_t days;            /* 지난 날 수 */
    int32_t peak_population; /* 가장 많았던 주민 수 */
    int32_t raids_survived;  /* 끝난 습격 수 */
    int32_t enemies_killed;  /* 쓰러뜨린 적 */
    int32_t villagers_died;  /* 죽은 주민 */
    int32_t villagers_left;  /* 떠난 주민 */
    int32_t buildings_built; /* 다 지은 건물 (도로·성벽 칸 제외) */
    int32_t research_done;
    int32_t rank;
    int32_t outcome;     /* CoreOutcome */ /* outcome 저장 공간을 선언함 */
    int32_t lose_reason; /* CoreLoseReason */
    int32_t victory_day; /* 왕성이 된 날 (0 = 아직) */
} CoreRunStatsView;

/* 난이도 하나의 설정 (새 게임 화면의 설명용, core_get_difficulty) */
typedef struct CoreDifficultyView {
    int32_t difficulty; /* CoreDifficulty */
    int32_t start_villagers; /* 시작 주민목록(start_villagers) 저장 공간을 선언함 */
    int32_t start_resources[CORE_RES_COUNT];
    int32_t base_mood;         /* 기분의 기본값 */
    int32_t raid_strength_pct; /* 습격 세기 % */
    int32_t raid_interval_pct; /* 습격 사이 간격 % (클수록 드묾) */
    int32_t nature_pct;        /* 자연 사건의 확률·피해 % */
    int32_t tribute_pct;       /* 승급 공물 % */
} CoreDifficultyView;

/* 세이브 파일 하나의 요약 (슬롯 목록·이어하기용, core_peek_save).
 * 파일 전체를 실제로 불러와 검사한 뒤 요약하므로, result 가 CORE_OK 이면 그 파일은 불러올 수 있습니다. */
typedef struct CoreSaveInfoView {
    int32_t result; /* 불러오기 결과 (CORE_OK, CORE_ERR_FORMAT, CORE_ERR_VERSION, CORE_ERR_FILE_OPEN …) */
    int32_t error_line; /* 문제가 있는 줄 (없으면 0) */
    int32_t version; /* 첫 줄의 세이브 버전 (읽지 못하면 0). 지금 버전은 CORE_SAVE_VERSION */
    int32_t seed;    /* 아래는 result 가 CORE_OK 일 때만 채워짐 */
    int32_t difficulty; /* CoreDifficulty */
    int32_t tick;       /* 저장한 틱 (저장하지 않은 진행이 있는지 비교용) */
    int32_t day;
    int32_t year;
    int32_t season; /* CoreSeason */ /* 계절(season) 저장 공간을 선언함 */
    int32_t minute_of_day;
    int32_t rank; /* CoreRank */
    int32_t population; /* 개체수(population) 저장 공간을 선언함 */
    int32_t outcome; /* CoreOutcome */
    char castle_name[CORE_NAME_BYTES]; /* castle_name[CORE_NAME_BYTES] 저장 공간을 선언함 */
} CoreSaveInfoView;

/* ABI 검사용: C가 아는 구조체 크기. 외부 호출자이 Marshal.SizeOf 와 비교합니다. */
typedef struct CoreStructSizes {
    int32_t new_game_params;
    int32_t config_view; /* config 조회정보(config_view) 저장 공간을 선언함 */
    int32_t summary_view;
    int32_t event_view;
    int32_t villager_view; /* 주민 조회정보(villager_view) 저장 공간을 선언함 */
    int32_t building_view;
    int32_t building_def_view;
    int32_t trait_def_view; /* trait def 조회정보(trait_def_view) 저장 공간을 선언함 */
    int32_t placement_view;
    int32_t mood_term_view;
    int32_t ledger_view; /* 장부 조회정보(ledger_view) 저장 공간을 선언함 */
    int32_t market_view;
    int32_t merchant_view;
    int32_t enemy_def_view; /* 적 def 조회정보(enemy_def_view) 저장 공간을 선언함 */
    int32_t threat_view;
    int32_t raid_view;
    int32_t enemy_view; /* 적 조회정보(enemy_view) 저장 공간을 선언함 */
    int32_t research_view;
    int32_t rank_view;
    int32_t run_stats_view; /* run 능력치목록 조회정보(run_stats_view) 저장 공간을 선언함 */
    int32_t difficulty_view;
    int32_t save_info_view; /* 저장 정보 조회정보(save_info_view) 저장 공간을 선언함 */
} CoreStructSizes;

/* 불투명 핸들 */
typedef struct CoreWorld CoreWorld;
CORE_API int32_t core_get_effective_keep_stats(const CoreWorld *world, CoreKeepStatsView *out, /* 유효값 영주관 능력치목록 처리를 조회함 */
                                               int32_t out_size); /* core_get_effective_keep_stats 함수의 후속 인자·출력 버퍼 형식을 지정함 */
typedef struct CoreDefs CoreDefs;

/* ---- 버전, ABI ------------------------------------------------------- */
CORE_API int32_t core_abi_version(void); /* core_abi_version 함수의 인자·반환형을 선언함 */
/* out_size 는 호출한 쪽이 아는 sizeof(CoreStructSizes). 다르면 CORE_ERR_STRUCT_SIZE */
CORE_API int32_t core_get_struct_sizes(CoreStructSizes *out, int32_t out_size); /* core_get_struct_sizes 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_config(CoreConfigView *out); /* core_get_config 함수의 인자·반환형을 선언함 */
/* 결과 코드의 영어 이름 (로그용). 정적 문자열이므로 해제하지 않습니다. */
CORE_API const char *core_result_name(int32_t code); /* core_result_name 함수의 인자·반환형을 선언함 */

/* ---- 정의 (건물, 특성, 이름) ------------------------------------------ */
/* 내장 기본값으로 채운 정의 묶음을 만듭니다 */
CORE_API int32_t core_defs_create(CoreDefs **out_defs); /* core_defs_create 함수의 인자·반환형을 선언함 */
CORE_API void core_defs_destroy(CoreDefs *defs); /* core_defs_destroy 함수의 인자·반환형을 선언함 */
/* 정의 파일 내용(UTF-8)을 읽어 덮어씁니다. 잘못된 곳이 있으면 그 파일 전체를 버리고(기본값 유지)
 * CORE_ERR_FORMAT 과 줄 번호를 돌려줍니다. 경고는 새 월드를 만들 때 이벤트로 나옵니다. */
CORE_API int32_t core_defs_load_text(CoreDefs *defs, int32_t file_id, const char *text, int32_t length, /* 정의묶음 불러오기 문자열 관련 처리를 수행함 */
                                     int32_t *out_line);
/* 위와 같지만 파일에서 읽습니다 (CLI 용). 파일이 없으면 CORE_ERR_FILE_OPEN (기본값 유지) */
CORE_API int32_t core_defs_load_file(CoreDefs *defs, int32_t file_id, const char *path_utf8, /* 정의묶음 불러오기 파일 관련 처리를 수행함 */
                                     int32_t *out_line);

/* 정의를 정의 파일 형식으로 저장합니다 (기본값으로 data 파일을 다시 만들 때) */
CORE_API int32_t core_defs_save_file(const CoreDefs *defs, int32_t file_id, const char *path_utf8); /* core_defs_save_file 함수의 인자·반환형을 선언함 */

/* ---- 생성, 해제 ------------------------------------------------------- */
/* defs 가 NULL 이면 내장 기본값. 월드는 defs 를 복사해 두므로 바로 해제해도 됩니다. */
CORE_API int32_t core_create(const CoreNewGameParams *params, const CoreDefs *defs, CoreWorld **out_world); /* core_create: 새 월드를 생성함 */
CORE_API void core_destroy(CoreWorld *world); /* core_destroy: 월드와 소유 메모리를 해제함 */

/* ---- 시간 ------------------------------------------------------------ */
/* ticks: 1..max_ticks_per_call. 패배한 뒤에는 CORE_ERR_REJECTED (시간이 더는 흐르지 않음) */
CORE_API int32_t core_tick(CoreWorld *world, int32_t ticks); /* core_tick: 고정 틱의 게임 규칙을 진행함 */

/* ---- 읽기 ------------------------------------------------------------ */
CORE_API int32_t core_get_summary(const CoreWorld *world, CoreSummaryView *out); /* core_get_summary: 월드 요약을 출력 구조체로 읽음 */
CORE_API int32_t core_get_map_size(const CoreWorld *world, int32_t *out_width, int32_t *out_height); /* core_get_map_size 함수의 인자·반환형을 선언함 */
/* 지형 격자를 행 우선(y*width + x)으로 복사. capacity >= width*height 여야 함 */
CORE_API int32_t core_copy_terrain(const CoreWorld *world, uint8_t *out, int32_t capacity); /* core_copy_terrain 함수의 인자·반환형을 선언함 */
/* 이동 비용 격자 복사. CORE_COST_* 참고. out_rev 는 NULL 가능 */
CORE_API int32_t core_copy_cost_grid(const CoreWorld *world, uint8_t *out, int32_t capacity, /* 비용 격자 처리를 복사함 */
                                     int32_t *out_rev);
/* 도로 격자 복사 (1 = 도로) */
CORE_API int32_t core_copy_roads(const CoreWorld *world, uint8_t *out, int32_t capacity); /* core_copy_roads 함수의 인자·반환형을 선언함 */
/* 모든 주민/건물 뷰 복사. capacity 가 모자라면 CORE_ERR_BUFFER_TOO_SMALL 과 함께 *out_count 에 필요한 개수 */
CORE_API int32_t core_get_villager(const CoreWorld *world, int32_t villager_id, CoreVillagerView *out); /* core_get_villager 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_copy_villagers(const CoreWorld *world, CoreVillagerView *out, int32_t capacity, /* 주민목록 처리를 복사함 */
                                     int32_t *out_count); /* core_copy_villagers 함수의 후속 인자·출력 버퍼 형식을 지정함 */
CORE_API int32_t core_copy_buildings(const CoreWorld *world, CoreBuildingView *out, int32_t capacity, /* 건물목록 처리를 복사함 */
                                     int32_t *out_count);
CORE_API int32_t core_get_building_def(const CoreWorld *world, int32_t type, CoreBuildingDefView *out); /* core_get_building_def 함수의 인자·반환형을 선언함 */
/* 특성 정의. index 가 범위 밖이면 CORE_ERR_NOT_FOUND (0 부터 차례로 읽으면 개수를 알 수 있음) */
CORE_API int32_t core_get_trait_def(const CoreWorld *world, int32_t index, CoreTraitDefView *out); /* core_get_trait_def 함수의 인자·반환형을 선언함 */
/* 주민 기분의 항목별 값 (툴팁). 항목 수는 CORE_MOOD_TERM_COUNT 이하 */
CORE_API int32_t core_get_mood_terms(const CoreWorld *world, int32_t villager_id, CoreMoodTermView *out, /* 기분 terms 처리를 조회함 */
                                     int32_t capacity, int32_t *out_count);
CORE_API int32_t core_get_ledger(const CoreWorld *world, CoreLedgerView *out); /* core_get_ledger 함수의 인자·반환형을 선언함 */
/* 적 정의. type 이 범위 밖이면 CORE_ERR_NOT_FOUND (0 부터 차례로 읽으면 개수를 알 수 있음) */
CORE_API int32_t core_get_enemy_def(const CoreWorld *world, int32_t type, CoreEnemyDefView *out); /* core_get_enemy_def 함수의 인자·반환형을 선언함 */
/* 예고된 위협들 (도착이 빠른 순) */
CORE_API int32_t core_copy_threats(const CoreWorld *world, CoreThreatView *out, int32_t capacity, /* threats 처리를 복사함 */
                                   int32_t *out_count);
/* 진행 중인 습격 (없으면 out->id = 0) */
CORE_API int32_t core_get_raid(const CoreWorld *world, CoreRaidView *out); /* core_get_raid 함수의 인자·반환형을 선언함 */
/* 진행 중인 습격의 적 전체. 버퍼가 작으면 CORE_ERR_BUFFER_TOO_SMALL 과 필요한 개수 */
CORE_API int32_t core_copy_enemies(const CoreWorld *world, CoreEnemyView *out, int32_t capacity, /* 적목록 처리를 복사함 */
                                   int32_t *out_count);
CORE_API int32_t core_get_market(const CoreWorld *world, CoreMarketView *out); /* core_get_market 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_merchant(const CoreWorld *world, CoreMerchantView *out); /* core_get_merchant 함수의 인자·반환형을 선언함 */
/* 건물 수리 비용 (자원 6개). 고칠 곳이 없으면 모두 0 */
/* 연구 하나. index 가 범위 밖이면 CORE_ERR_NOT_FOUND (0 부터 차례로 읽으면 개수를 알 수 있음) */
CORE_API int32_t core_get_research(const CoreWorld *world, int32_t index, CoreResearchView *out); /* core_get_research 함수의 인자·반환형을 선언함 */
/* 지금 등급과 다음 등급의 조건 */
CORE_API int32_t core_get_rank(const CoreWorld *world, CoreRankView *out); /* core_get_rank 함수의 인자·반환형을 선언함 */
/* 한 판의 기록 (승리·패배 화면) */
CORE_API int32_t core_get_run_stats(const CoreWorld *world, CoreRunStatsView *out); /* core_get_run_stats 함수의 인자·반환형을 선언함 */
/* 난이도 설정 (월드가 없어도 읽을 수 있음). 범위 밖이면 CORE_ERR_INVALID_ARG */
CORE_API int32_t core_get_difficulty(int32_t difficulty, CoreDifficultyView *out); /* core_get_difficulty 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_get_repair_cost(const CoreWorld *world, int32_t building_id, int32_t *out_cost, /* repair 비용 처리를 조회함 */
                                      int32_t count); /* core_get_repair_cost 함수의 후속 인자·출력 버퍼 형식을 지정함 */

/* ---- 배치와 명령 ------------------------------------------------------ */
/* (x, y) 는 건물의 왼쪽 위 칸. 함수는 인자가 맞으면 CORE_OK, 결과는 out->result */
CORE_API int32_t core_can_place(const CoreWorld *world, int32_t type, int32_t x, int32_t y, /* place 처리를 가능 여부를 판정함 */
                                CorePlacementView *out);
/* 비용을 내고 짓기 시작합니다. 규칙상 안 되면 CORE_ERR_REJECTED, *out_reason 에 CorePlaceResult */
CORE_API int32_t core_place_building(CoreWorld *world, int32_t type, int32_t x, int32_t y, int32_t *out_id, /* 건물 처리를 배치함 */
                                     int32_t *out_reason);
/* 도로·성벽을 (x0,y0) 에서 (x1,y1) 까지 가로 → 세로 꺾인 줄로 놓습니다. 놓을 수 있는 칸만 놓고,
 * 자원이 떨어지면 멈춥니다. *out_placed = 놓은 칸 수, *out_reason = 처음 실패한 이유 */
CORE_API int32_t core_place_line(CoreWorld *world, int32_t type, int32_t x0, int32_t y0, int32_t x1, /* 줄 처리를 배치함 */
                                 int32_t y1, int32_t *out_placed, int32_t *out_reason);
/* 건물을 철거하고 비용의 절반을 돌려받습니다 (성채는 철거 불가) */
CORE_API int32_t core_demolish(CoreWorld *world, int32_t building_id); /* core_demolish 함수의 인자·반환형을 선언함 */
/* (x, y) 의 도로를 없앱니다 */
CORE_API int32_t core_remove_road(CoreWorld *world, int32_t x, int32_t y); /* core_remove_road 함수의 인자·반환형을 선언함 */
/* 주민을 건물의 일꾼으로 직접 배치합니다 (자동 배치가 더는 옮기지 않음) */
CORE_API int32_t core_assign_worker(CoreWorld *world, int32_t villager_id, int32_t building_id); /* core_assign_worker: 주민을 지정 건물의 직원으로 배치함 */
/* 주민을 일터에서 뺍니다 (직접 배치한 것으로 표시되어 자동 배치도 다시 넣지 않음) */
CORE_API int32_t core_unassign_worker(CoreWorld *world, int32_t villager_id); /* core_unassign_worker 함수의 인자·반환형을 선언함 */
/* 직접 배치 표시를 지워 자동 배치에 다시 맡깁니다 */
CORE_API int32_t core_release_worker(CoreWorld *world, int32_t villager_id); /* core_release_worker 함수의 인자·반환형을 선언함 */
CORE_API int32_t core_set_auto_assign(CoreWorld *world, int32_t building_id, int32_t enabled); /* core_set_auto_assign 함수의 인자·반환형을 선언함 */
/* 시장 거래. lots > 0 이면 사고, < 0 이면 팝니다 (한 묶음 = CORE_MARKET_LOT 개, 1..CORE_MARKET_MAX_LOTS
 * 묶음). 전부 할 수 있을 때만 하고, 안 되면 CORE_ERR_REJECTED 와 *out_reason(CoreDenyReason). *out_gold =
 * 금화 변화 (산 경우 음수) */
CORE_API int32_t core_trade(CoreWorld *world, int32_t resource, int32_t lots, int32_t *out_gold, /* 거래 관련 처리를 수행함 */
                            int32_t *out_reason);
/* 떠돌이 상인의 거래 제안 index 를 받아들입니다 */
CORE_API int32_t core_merchant_accept(CoreWorld *world, int32_t index, int32_t *out_reason); /* core_merchant_accept 함수의 인자·반환형을 선언함 */
/* 부서지거나 무너진 건물을 고칩니다 (비용: core_get_repair_cost) */
CORE_API int32_t core_repair(CoreWorld *world, int32_t building_id, int32_t *out_reason); /* core_repair 함수의 인자·반환형을 선언함 */
/* 연구를 시작합니다: 비용(금화·마정석)을 내고, 마탑의 마법사가 점수를 모읍니다. 한 번에 하나만.
 * 안 되면 CORE_ERR_REJECTED 와 *out_reason (CORE_DENY_RESEARCH_*, NO_GOLD, NO_MANA) */
CORE_API int32_t core_start_research(CoreWorld *world, int32_t index, int32_t *out_reason); /* core_start_research 함수의 인자·반환형을 선언함 */
/* 다음 등급으로 오릅니다: 조건(인구·기분·방어·연구)을 채우고 공물(금화·마정석)을 냅니다.
 * 안 되면 CORE_ERR_REJECTED 와 *out_reason (CORE_DENY_REQUIREMENTS, NO_GOLD, NO_MANA, MAX_RANK, RAID) */
CORE_API int32_t core_rank_up(CoreWorld *world, int32_t *out_reason); /* core_rank_up 함수의 인자·반환형을 선언함 */

/* ---- 보고 (C 그래픽 프런트엔드 → C) ------------------------------------------------ */
/* 주민이 의도의 목표에 도착함. intent_rev 가 지금 것과 다르면 CORE_IGNORED */
CORE_API int32_t core_villager_arrived(CoreWorld *world, int32_t villager_id, int32_t intent_rev); /* core_villager_arrived: 실제 도착한 주민의 이동·실내 상태를 코어에 반영함 */
/* 목표까지 길이 없음. C 가 다른 할 일을 고르고 알림을 냅니다 */
CORE_API int32_t core_villager_unreachable(CoreWorld *world, int32_t villager_id, int32_t intent_rev); /* core_villager_unreachable 함수의 인자·반환형을 선언함 */

/* 습격 보고 (C 그래픽 프런트엔드 의 전투 결과 → C 가 규칙대로 적용). 습격이 이미 끝났으면 CORE_IGNORED */
/* 적이 건물에 준 피해 (성채는 체력 1 아래로 내려가지 않음 — 패배는 마일스톤 5) */
CORE_API int32_t core_report_building_damage(CoreWorld *world, int32_t raid_id, int32_t building_id, /* 보고서 건물 처리를 피해를 적용함 */
                                             int32_t damage);
/* 적이 주민(경비병)에게 준 피해. 건강이 0 이 되면 쓰러짐 */
CORE_API int32_t core_report_villager_damage(CoreWorld *world, int32_t raid_id, int32_t villager_id, /* 보고서 주민 처리를 피해를 적용함 */
                                             int32_t damage);
/* 적을 쓰러뜨림 (마물이면 마정석을 얻음) */
CORE_API int32_t core_report_enemy_killed(CoreWorld *world, int32_t raid_id, int32_t enemy_id); /* core_report_enemy_killed 함수의 인자·반환형을 선언함 */
/* 적이 저장소(성채·창고)에 닿아 훔침. *out_amount = 실제로 빼앗긴 양 */
CORE_API int32_t core_report_loot(CoreWorld *world, int32_t raid_id, int32_t enemy_id, int32_t building_id, /* 보고서 전리품 관련 처리를 수행함 */
                                  int32_t *out_amount);
/* 적이 지도 밖으로 달아남 */
CORE_API int32_t core_report_enemy_escaped(CoreWorld *world, int32_t raid_id, int32_t enemy_id); /* core_report_enemy_escaped 함수의 인자·반환형을 선언함 */
/* 습격이 끝남 (남은 적은 물러난 것으로 봄). C 그래픽 프런트엔드 이 알리지 않으면 하루 뒤 C 가 스스로 끝냄 */
CORE_API int32_t core_report_raid_ended(CoreWorld *world, int32_t raid_id); /* core_report_raid_ended 함수의 인자·반환형을 선언함 */

/* ---- 피드백 이벤트 ---------------------------------------------------- */
/* 이벤트가 있으면 out 에 채우고 1, 없으면 0, 오류면 음수 */
CORE_API int32_t core_poll_event(CoreWorld *world, CoreEventView *out); /* core_poll_event: 대기 중인 코어 알림을 하나 꺼냄 */

/* ---- 저장, 불러오기 ---------------------------------------------------- */
/* 임시 파일에 쓰고 바꿔치기합니다. 기존 파일은 <path>.bak 으로 남깁니다. 경로는 UTF-8.
 * 습격 중에는 CORE_ERR_REJECTED (습격이 끝난 뒤 저장) */
CORE_API int32_t core_save(const CoreWorld *world, const char *path_utf8); /* core_save: 현재 월드를 검사합과 함께 원자적으로 저장함 */
/* 성공하면 *out_world 에 새 월드. 실패하면 *out_world 는 NULL, out_error_line 에 문제 줄 번호(없으면 0).
 * defs 가 NULL 이면 내장 기본값 */
CORE_API int32_t core_load(const char *path_utf8, const CoreDefs *defs, CoreWorld **out_world, /* core_load: 임시 월드로 저장을 검증한 뒤 불러옴 */
                           int32_t *out_error_line);
/* 세이브 파일을 불러와 검사하고 요약만 남긴 뒤 바로 해제합니다 (슬롯 목록). 지금 월드는 건드리지 않습니다.
 * 돌려주는 값은 core_load 와 같고, out->result 에도 같은 값이 들어갑니다. 파일이 없으면 CORE_ERR_FILE_OPEN */
CORE_API int32_t core_peek_save(const char *path_utf8, const CoreDefs *defs, CoreSaveInfoView *out); /* core_peek_save: 전체 월드 생성 전에 저장 파일의 기본 정보를 읽음 */
/* 성채 이름으로 쓸 수 있는지 (새 게임 화면). UTF-8, 1 ~ CORE_NAME_BYTES-1 바이트, 제어 문자·잘린 글자 없음.
 * 쓸 수 있으면 CORE_OK, 아니면 CORE_ERR_INVALID_ARG */
CORE_API int32_t core_check_castle_name(const char *name_utf8); /* core_check_castle_name 함수의 인자·반환형을 선언함 */

/* ---- 튜토리얼 안내 ---------------------------------------------------- */
/* 이 세계를 튜토리얼 게임으로 만듭니다 (새 게임 직후, 첫날에만). 이미 켜져 있거나 하루가 지났으면
 * CORE_ERR_REJECTED. 튜토리얼 중에는 방어 단계를 마치기 전까지 습격이 오지 않습니다. */
CORE_API int32_t core_guide_start(CoreWorld *world); /* core_guide_start 함수의 인자·반환형을 선언함 */
/* 지금 단계를 out 에 채웁니다. 이미 해낸 행동 단계는 먼저 넘기므로 월드를 바꿀 수 있습니다.
 * 튜토리얼이 아니면 out->active = 0 */
CORE_API int32_t core_guide_view(CoreWorld *world, CoreGuideView *out); /* core_guide_view 함수의 인자·반환형을 선언함 */
/* 정보 단계를 넘깁니다. 행동 단계이거나 튜토리얼이 아니면 CORE_ERR_REJECTED */
CORE_API int32_t core_guide_next(CoreWorld *world); /* core_guide_next: 현재 안내 단계의 조건을 확인하고 다음 단계로 진행함 */
/* 튜토리얼 안내를 끕니다 (이후 일반 게임과 같음). 튜토리얼이 아니면 CORE_ERR_REJECTED */
CORE_API int32_t core_guide_skip(CoreWorld *world); /* core_guide_skip 함수의 인자·반환형을 선언함 */

/* ---- 단일 업적 ------------------------------------------------------- */
typedef enum CoreAchievementState {
    CORE_ACHIEVEMENT_LOCKED,
    CORE_ACHIEVEMENT_PROGRESS, /* CORE_ACHIEVEMENT_PROGRESS 열거 항목을 정의함 */
    CORE_ACHIEVEMENT_READY,
    CORE_ACHIEVEMENT_CLAIMED
} CoreAchievementState; /* core_guide_skip 함수의 후속 인자·출력 버퍼 형식을 지정함 */
typedef struct CoreAchievementView {
    int32_t id, unlock_rank, current, target, state, reward_gold, reward_mana;
    char name[CORE_NAME_BYTES], guide[256]; /* name[CORE_NAME_BYTES]·guide[256] 저장 공간을 선언함 */
} CoreAchievementView;
/* ID는1~65이며 목록 조회는 월드나 자원을 바꾸지 않습니다. */
CORE_API int32_t core_achievement_list(const CoreWorld *world, CoreAchievementView *out, int32_t capacity, /* 업적 목록 관련 처리를 수행함 */
                                       int32_t *count);
/* 성공할 때만 두 자원과 수령 기록을 함께 바꿉니다. 중복 청구는 CORE_IGNORED입니다. */
CORE_API int32_t core_achievement_claim(CoreWorld *world, int32_t achievement_id, int32_t *reason); /* core_achievement_claim: 공간·중복 여부를 확인하고 업적 보상을 수령함 */

/* ---- 디버그 ---------------------------------------------------------- */
/* 성능 측정용 (디버그 전용, 일반 플레이에서는 부르지 않음): 성채 둘레에 집·농장을 공짜로 바로 짓고
 * 주민을 villagers 명(최대 300)까지 늘리고 식량·목재를 채움. enemies > 0 이면 그만큼(최대 64)의 마물 습격을
 * 바로 시작. CLI --bench, C 그래픽 프런트엔드 --stress 가 씀. 범위 밖이면 CORE_ERR_INVALID_ARG, 이미 습격
 * 중이면 CORE_ERR_REJECTED */
CORE_API int32_t core_debug_stress(CoreWorld *world, int32_t villagers, int32_t enemies); /* core_debug_stress 함수의 인자·반환형을 선언함 */
/* 불변 조건 위반 개수 (0이면 정상), 월드가 NULL 이면 음수 */
CORE_API int32_t core_validate(const CoreWorld *world); /* core_validate: 월드의 불변 조건을 검사하고 위반 개수를 반환함 */
/* 저장되는 상태 전체의 64비트 해시. 저장→불러오기 후 같아야 합니다. */
CORE_API int32_t core_state_hash(const CoreWorld *world, uint64_t *out_hash); /* core_state_hash: 현재 월드의 의미 상태 해시를 계산함 */

#ifdef __cplusplus /* __cplusplus 정의 여부로 중복 포함·환경 분기를 제어함 */
}
#endif

#endif /* CASTLE_CORE_H */ /* 전처리 조건·헤더 보호 범위를 마침 */
