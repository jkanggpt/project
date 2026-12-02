/*
 * events.c — 피드백 이벤트 큐 (설명은 events.h)
 */
#include "events.h"

#include <string.h>

#include "mem.h" /* mem.h의 선언을 이용함 */

int events_init(EventQueue *queue, int32_t initial_capacity) { /* 사건목록 처리를 초기화함 */
    memset(queue, 0, sizeof(*queue));
    if (initial_capacity < 1) { /* initial_capacity < 1 조건에 따라 분기함 */
        initial_capacity = 1;
    }
    queue->items = (Event *)mem_calloc((size_t)initial_capacity, sizeof(Event)); /* queue의 items: 추적 가능한 0 초기화 메모리 저장 */
    if (queue->items == NULL) {
        return CORE_ERR_OUT_OF_MEMORY; /* CORE_ERR_OUT_OF_MEMORY 오류를 호출자에게 반환함 */
    }
    queue->capacity = initial_capacity;
    return CORE_OK; /* 성공 코드를 반환함 */
}

void events_free(EventQueue *queue) { /* 사건목록 처리를 해제함 */
    mem_free(queue->items); /* 추적 할당한 메모리를 해제함 */
    memset(queue, 0, sizeof(*queue));
}

/* 큐를 두 배로 키웁니다. 실패하면 0 을 돌려주고 큐는 그대로입니다. */
static int grow(EventQueue *queue) { /* grow 함수의 처리 범위를 정의함 */
    int32_t old_capacity = queue->capacity;
    int32_t new_capacity = old_capacity * 2; /* 새값 용량(new_capacity): 초기값으로 old_capacity * 2 이용 */
    Event *grown;
    int32_t wrapped;

    if (new_capacity > EVENTS_MAX_CAPACITY) { /* new_capacity > EVENTS_MAX_CAPACITY 조건에 따라 분기함 */
        return 0;
    }
    /* 임시 포인터에 받아서, 실패해도 원래 배열을 잃지 않게 합니다 */
    grown = (Event *)mem_realloc(queue->items, (size_t)new_capacity * sizeof(Event));
    if (grown == NULL) {
        return 0; /* 0 반환 */
    }
    queue->items = grown;
    queue->capacity = new_capacity; /* queue의 용량(capacity): 새값 용량(new_capacity) 저장 */

    /* 원형 버퍼가 끝에서 앞으로 감겨 있었다면, 감긴 부분을 새로 생긴 뒤쪽 공간으로 옮겨 순서를 이어 줍니다.
     * 새 크기가 두 배라서 감긴 부분(최대 old_capacity 개)은 항상 들어갑니다. */
    wrapped = queue->head + queue->count - old_capacity;
    if (wrapped > 0) {
        memcpy(&queue->items[old_capacity], &queue->items[0], (size_t)wrapped * sizeof(Event)); /* &queue->items[0] 내용을 &queue->items[old_capacity]로 복사함 */
    }
    return 1; /* 1 반환 */
}

void events_push(EventQueue *queue, const Event *event) { /* 사건목록 처리를 추가함 */
    int32_t slot; /* 슬롯(slot) 저장 공간을 선언함 */

    if (queue->items == NULL) {
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (queue->count == queue->capacity && !grow(queue)) {
        /* 더 키울 수 없으면 가장 오래된 이벤트를 버립니다 (이벤트는 보여 주기용이라 괜찮습니다) */
        queue->head = (queue->head + 1) % queue->capacity;
        queue->count--;
        queue->dropped++; /* queue의 dropped를 1 증가시킴 */
    }
    slot = (queue->head + queue->count) % queue->capacity;
    queue->items[slot] = *event; /* queue->items[slot]: 사건(event) 저장 */
    queue->count++;
}

int events_pop(EventQueue *queue, Event *out) { /* 사건목록 처리를 꺼냄 */
    if (queue->dropped > 0) {
        /* 버린 이벤트가 있었다는 사실을 먼저 알립니다 */
        memset(out, 0, sizeof(*out));
        out->type = CORE_EVT_WARNING;
        out->as.warning.code = CORE_WARN_EVENTS_DROPPED; /* out->as.warning.code: 코어 warn 사건목록 dropped(CORE_WARN_EVENTS_DROPPED) 저장 */
        out->as.warning.detail = queue->dropped;
        queue->dropped = 0;
        return 1; /* 1 반환 */
    }
    if (queue->count == 0) {
        return 0; /* 0 반환 */
    }
    *out = queue->items[queue->head];
    queue->head = (queue->head + 1) % queue->capacity; /* queue의 앞위치(head): (queue->head + 1) % queue->capacity 저장 */
    queue->count--;
    return 1; /* 1 반환 */
}

void events_push_day(EventQueue *queue, CoreEventType type, int32_t day) { /* 사건목록 push 일 관련 처리를 수행함 */
    Event event; /* 사건(event) 저장 공간을 선언함 */
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.as.day.day = day; /* event.as.day.day: 일자(day) 저장 */
    events_push(queue, &event);
}

void events_push_season(EventQueue *queue, int32_t season, int32_t year) { /* 사건목록 push 계절 관련 처리를 수행함 */
    Event event;
    memset(&event, 0, sizeof(event));
    event.type = CORE_EVT_SEASON_CHANGED; /* event의 종류(type): 코어 evt 계절 변경여부(CORE_EVT_SEASON_CHANGED) 저장 */
    event.as.season.season = season;
    event.as.season.year = year;
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_building(EventQueue *queue, CoreEventType type, int32_t id, int32_t building_type, int32_t x, /* 사건목록 push 건물 관련 처리를 수행함 */
                          int32_t y) { /* events_push_building 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Event event;
    memset(&event, 0, sizeof(event));
    event.type = type; /* event의 종류(type): 종류(type) 저장 */
    event.as.building.id = id;
    event.as.building.type = building_type;
    event.as.building.x = x; /* event.as.building.x: 가로좌표(x) 저장 */
    event.as.building.y = y;
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_produced(EventQueue *queue, int32_t building_id, int32_t resource, int32_t amount) { /* 사건목록 push produced 관련 처리를 수행함 */
    Event event; /* 사건(event) 저장 공간을 선언함 */
    memset(&event, 0, sizeof(event));
    event.type = CORE_EVT_PRODUCED;
    event.as.produced.building_id = building_id; /* event.as.produced.building_id: 건물 식별자(building_id) 저장 */
    event.as.produced.resource = resource;
    event.as.produced.amount = amount;
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_villager(EventQueue *queue, CoreEventType type, int32_t id, int32_t detail, int32_t value, /* 사건목록 push 주민 관련 처리를 수행함 */
                          const char *name) { /* events_push_villager 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Event event;
    memset(&event, 0, sizeof(event));
    event.type = type; /* event의 종류(type): 종류(type) 저장 */
    event.as.villager.id = id;
    event.as.villager.detail = detail;
    event.as.villager.value = value; /* event.as.villager.value: 값(value) 저장 */
    if (name != NULL) {
        size_t length = strlen(name);
        if (length >= sizeof(event.text)) { /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
            length = sizeof(event.text) - 1;
        }
        memcpy(event.text, name, length); /* 이름(name) 내용을 event의 문자열(text)로 복사함 */
    }
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_pair(EventQueue *queue, CoreEventType type, int32_t first, int32_t second) { /* 사건목록 push pair 관련 처리를 수행함 */
    Event event; /* 사건(event) 저장 공간을 선언함 */
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.as.pair.first = first; /* event.as.pair.first: 첫값(first) 저장 */
    event.as.pair.second = second;
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_threat(EventQueue *queue, int32_t threat_type, int32_t direction, int32_t ticks_left, /* 사건목록 push 위협 관련 처리를 수행함 */
                        int32_t strength) { /* events_push_threat 함수의 후속 인자·출력 버퍼 형식을 지정함 */
    Event event;
    memset(&event, 0, sizeof(event));
    event.type = CORE_EVT_THREAT_SCHEDULED; /* event의 종류(type): 코어 evt 위협 scheduled(CORE_EVT_THREAT_SCHEDULED) 저장 */
    event.as.threat.type = threat_type;
    event.as.threat.direction = direction;
    event.as.threat.ticks_left = ticks_left; /* event.as.threat.ticks_left: 틱수 왼쪽(ticks_left) 저장 */
    event.as.threat.strength = strength;
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_raid(EventQueue *queue, CoreEventType type, int32_t a, int32_t b, int32_t c, int32_t d) { /* 사건목록 push 습격 관련 처리를 수행함 */
    Event event; /* 사건(event) 저장 공간을 선언함 */
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.as.raid.a = a; /* event.as.raid.a: a 저장 */
    event.as.raid.b = b;
    event.as.raid.c = c;
    event.as.raid.d = d; /* event.as.raid.d: d 저장 */
    events_push(queue, &event);
}

void events_push_progress(EventQueue *queue, CoreEventType type, int32_t a, int32_t b, int32_t c, /* 사건목록 push 진행 관련 처리를 수행함 */
                          const char *text) {
    Event event;
    memset(&event, 0, sizeof(event)); /* 사건(event) 메모리를 0으로 채움 */
    event.type = type;
    event.as.progress.a = a;
    event.as.progress.b = b; /* event.as.progress.b: b 저장 */
    event.as.progress.c = c;
    if (text != NULL) {
        strncpy(event.text, text, sizeof(event.text) - 1); /* 한도 바이트까지 문자열을 복사함 */
    }
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_push_count(EventQueue *queue, CoreEventType type, int32_t value) { /* 사건목록 push 개수 관련 처리를 수행함 */
    Event event; /* 사건(event) 저장 공간을 선언함 */
    memset(&event, 0, sizeof(event));
    event.type = type;
    event.as.count.value = value; /* event.as.count.value: 값(value) 저장 */
    events_push(queue, &event);
}

void events_push_warning(EventQueue *queue, CoreEventType type, int32_t code, int32_t detail) { /* 사건목록 push warning 관련 처리를 수행함 */
    Event event;
    memset(&event, 0, sizeof(event));
    event.type = type; /* event의 종류(type): 종류(type) 저장 */
    event.as.warning.code = code;
    event.as.warning.detail = detail;
    events_push(queue, &event); /* 사건목록 처리를 추가함 (events_push) */
}

void events_to_view(const Event *event, CoreEventView *out) { /* 사건목록 to 조회정보 관련 처리를 수행함 */
    memset(out, 0, sizeof(*out)); /* 출력값(out) 메모리를 0으로 채움 */
    out->type = (int32_t)event->type;
    out->cause_kind = event->cause_kind;
    out->source_id = event->source_id; /* out의 원본 식별자(source_id): event의 원본 식별자(source_id) 저장 */
    out->source_type = event->source_type;
    out->event_tick = event->event_tick;
    out->type_serial = event->type_serial; /* out의 종류 일련번호(type_serial): event의 종류 일련번호(type_serial) 저장 */
    /* 종류(태그)를 보고 공용체의 어느 칸이 유효한지 정합니다 */
    switch (event->type) {
    case CORE_EVT_DAY_STARTED:
    case CORE_EVT_NIGHT_FELL: /* CORE_EVT_NIGHT_FELL인 경우를 처리함 */
    case CORE_EVT_DAWN:
        out->a = event->as.day.day;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case CORE_EVT_SEASON_CHANGED:
        out->a = event->as.season.season;
        out->b = event->as.season.year; /* out의 b: event->as.season.year 저장 */
        break;
    case CORE_EVT_WARNING:
    case CORE_EVT_DEF_WARNING: /* CORE_EVT_DEF_WARNING인 경우를 처리함 */
        out->a = event->as.warning.code;
        out->b = event->as.warning.detail;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case CORE_EVT_BUILDING_PLACED:
    case CORE_EVT_BUILDING_COMPLETED:
    case CORE_EVT_BUILDING_REMOVED: /* CORE_EVT_BUILDING_REMOVED인 경우를 처리함 */
    case CORE_EVT_BUILDING_DAMAGED:
    case CORE_EVT_BUILDING_RUINED:
    case CORE_EVT_BUILDING_REPAIRED: /* CORE_EVT_BUILDING_REPAIRED인 경우를 처리함 */
        out->a = event->as.building.id;
        out->b = event->as.building.type;
        out->c = event->as.building.x; /* out의 c: event->as.building.x 저장 */
        out->d = event->as.building.y;
        break;
    case CORE_EVT_PRODUCED: /* CORE_EVT_PRODUCED인 경우를 처리함 */
        out->a = event->as.produced.building_id;
        out->b = event->as.produced.resource;
        out->c = event->as.produced.amount; /* out의 c: event->as.produced.amount 저장 */
        break;
    case CORE_EVT_IMMIGRANT:
    case CORE_EVT_VILLAGER_LEAVING: /* CORE_EVT_VILLAGER_LEAVING인 경우를 처리함 */
    case CORE_EVT_VILLAGER_LEFT:
    case CORE_EVT_VILLAGER_DIED:
    case CORE_EVT_PATH_BLOCKED: /* CORE_EVT_PATH_BLOCKED인 경우를 처리함 */
    case CORE_EVT_STORY:
    case CORE_EVT_VILLAGER_SICK:
    case CORE_EVT_VILLAGER_CURED: /* CORE_EVT_VILLAGER_CURED인 경우를 처리함 */
        out->a = event->as.villager.id;
        out->b = event->as.villager.detail;
        out->c = event->as.villager.value; /* out의 c: event->as.villager.value 저장 */
        break;
    case CORE_EVT_STORAGE_FULL:
    case CORE_EVT_WAGES_UNPAID: /* CORE_EVT_WAGES_UNPAID인 경우를 처리함 */
    case CORE_EVT_STARVING:
    case CORE_EVT_WEATHER_CHANGED:
    case CORE_EVT_NATURE_FORECAST: /* CORE_EVT_NATURE_FORECAST인 경우를 처리함 */
    case CORE_EVT_NATURE_ENDED:
    case CORE_EVT_MERCHANT_LEFT:
    case CORE_EVT_HOUSES_COLD: /* CORE_EVT_HOUSES_COLD인 경우를 처리함 */
        out->a = event->as.count.value;
        break;
    case CORE_EVT_NATURE_STARTED: /* CORE_EVT_NATURE_STARTED인 경우를 처리함 */
    case CORE_EVT_MERCHANT_ARRIVED:
    case CORE_EVT_WINTER_WARNING:
    case CORE_EVT_THREAT_NEAR: /* CORE_EVT_THREAT_NEAR인 경우를 처리함 */
        out->a = event->as.pair.first;
        out->b = event->as.pair.second;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case CORE_EVT_THREAT_SCHEDULED:
        out->a = event->as.threat.type;
        out->b = event->as.threat.direction; /* out의 b: event->as.threat.direction 저장 */
        out->c = event->as.threat.ticks_left;
        out->d = event->as.threat.strength;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case CORE_EVT_RAID_STARTED:
    case CORE_EVT_RAID_ENDED:
    case CORE_EVT_ENEMY_KILLED: /* CORE_EVT_ENEMY_KILLED인 경우를 처리함 */
    case CORE_EVT_LOOT_STOLEN:
    case CORE_EVT_DRAGON_WARNING:
    case CORE_EVT_DRAGON_SPAWNED: /* CORE_EVT_DRAGON_SPAWNED인 경우를 처리함 */
    case CORE_EVT_DRAGON_PHASE:
    case CORE_EVT_WYVERN_SPAWNED:
    case CORE_EVT_DRAGON_DEFEATED: /* CORE_EVT_DRAGON_DEFEATED인 경우를 처리함 */
    case CORE_EVT_LOOT_GRANTED:
    case CORE_EVT_RAID_RESULT_READY:
    case CORE_EVT_ACHIEVEMENT_ACTIVE: /* CORE_EVT_ACHIEVEMENT_ACTIVE인 경우를 처리함 */
    case CORE_EVT_BATTLE_SHOT:
        out->a = event->as.raid.a;
        out->b = event->as.raid.b; /* out의 b: event->as.raid.b 저장 */
        out->c = event->as.raid.c;
        out->d = event->as.raid.d;
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    case CORE_EVT_EXPANSION_NOTICE:
    case CORE_EVT_RESEARCH_STARTED:
    case CORE_EVT_RESEARCH_DONE: /* CORE_EVT_RESEARCH_DONE인 경우를 처리함 */
    case CORE_EVT_RANK_READY:
    case CORE_EVT_RANK_UP:
    case CORE_EVT_VICTORY: /* CORE_EVT_VICTORY인 경우를 처리함 */
    case CORE_EVT_DEFEAT:
    case CORE_EVT_TUTORIAL_STEP:
    case CORE_EVT_TUTORIAL_DONE: /* CORE_EVT_TUTORIAL_DONE인 경우를 처리함 */
    case CORE_EVT_ACHIEVEMENT_COMPLETED:
        out->a = event->as.progress.a;
        out->b = event->as.progress.b; /* out의 b: event->as.progress.b 저장 */
        out->c = event->as.progress.c;
        break;
    case CORE_EVT_NONE: /* CORE_EVT_NONE인 경우를 처리함 */
    default:
        break; /* 현재 반복 또는 선택 분기를 종료함 */
    }
    memcpy(out->text, event->text, sizeof(out->text));
    out->text[sizeof(out->text) - 1] = '\0'; /* out->text[sizeof(out->text) - 1]: '\0' 저장 */
}
