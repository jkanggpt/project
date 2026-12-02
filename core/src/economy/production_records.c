/* 건물·가축의 실제 일일 거래를 자원은행과 함께 확정합니다. */
#include "expansion.h"
#include <string.h>
static int plus(int a,int b){return b>INT32_MAX-a?INT32_MAX:a+b;} /* plus: b>INT32_MAX-a?INT32_MAX:a+b 반환 */
void expansion_record_roll(CoreBuildingProductionView *r,int day) { /* 기록 roll 관련 처리를 수행함 */
    if(r->day_serial==day)return;
    if(r->day_serial==day-1) { /* r->day_serial==day-1 조건에 따라 분기함 */
        memcpy(r->output_yesterday,r->output_today,sizeof(r->output_today));
        memcpy(r->input_yesterday,r->input_today,sizeof(r->input_today));
        r->fuel_yesterday=r->fuel_today;r->worked_minutes_yesterday=r->worked_minutes_today; /* r의 연료 yesterday(fuel_yesterday): r->fuel_today;r->worked_minutes_yesterday=r->worked_minutes_today 저장 */
        r->operate_minutes_yesterday=r->operate_minutes_today;r->valid_yesterday=r->valid_today;
    } else {
        memset(r->output_yesterday,0,sizeof(r->output_yesterday));memset(r->input_yesterday,0,sizeof(r->input_yesterday)); /* r의 출력 yesterday(output_yesterday) 메모리를 0으로 채움 */
        r->fuel_yesterday=r->worked_minutes_yesterday=r->operate_minutes_yesterday=r->valid_yesterday=0;
    }
    r->day_serial=day;r->previous_day=day-1;r->valid_today=1; /* r의 일 일련번호(day_serial): day;r->previous_day=day-1;r->valid_today=1 저장 */
    memset(r->output_today,0,sizeof(r->output_today));memset(r->input_today,0,sizeof(r->input_today));
    r->fuel_today=r->worked_minutes_today=r->operate_minutes_today=0; /* r의 연료 today(fuel_today): r->worked_minutes_today=r->operate_minutes_today=0 저장 */
}
void expansion_record_add(CoreBuildingProductionView *r,int day,int resource,int amount) { /* 기록 처리를 추가함 */
    if(!amount)return; /* !amount이면 현재 처리를 종료함 */
    if(r->day_serial<day)expansion_record_roll(r,day);
    int previous=day==r->previous_day;
    if(day!=r->day_serial && !previous)return; /* day!=r->day_serial && !previous이면 현재 처리를 종료함 */
    int32_t *v=amount>0?(previous?r->output_yesterday:r->output_today):(previous?r->input_yesterday:r->input_today);
    v[resource]=plus(v[resource],amount>0?amount:-amount);
    if(amount>0 && day>r->last_output_day)r->last_output_day=day; /* amount>0 && day>r->last_output_day 조건에 따라 분기함 */
}
void expansion_production_roll(World *w) { /* expansion_production_roll: 일자가 바뀐 생산 기록을 이월함 */
    for(int i=0;i<w->building_count;i++)expansion_record_roll(&w->buildings[i]->production,exp_day(w)); /* int i=0부터 i<w->building_count 동안 반복함 */
    for(int i=0;i<w->expansion->animal_count;i++)if(w->expansion->animals[i].owner)expansion_record_roll(&w->expansion->animals[i].production,exp_day(w));
}
void expansion_production_work(World *w,Building *b,int minutes) { /* 생산 작업 관련 처리를 수행함 */
    expansion_record_roll(&b->production,exp_day(w));
    b->production.worked_minutes_today=plus(b->production.worked_minutes_today,minutes);
    if(b->production.last_work_tick!=w->clock.tick) { /* b->production.last_work_tick!=w->clock.tick 조건에 따라 분기함 */
        b->production.operate_minutes_today=exp_clamp(b->production.operate_minutes_today+minutes,0,1440);
        b->production.last_work_tick=w->clock.tick; /* b->production.last_work_tick: w->clock.tick 저장 */
    }
}
int expansion_bank_add_from_building(World *w,Building *b,int resource,int amount,int category) { /* expansion_bank_add_from_building: 건물 생산 기록에 귀속해 자원을 증감함 */
    Building *old=w->expansion->production_owner;w->expansion->production_owner=b;
    int result=expansion_bank_add(w,resource,amount,category);w->expansion->production_owner=old;return result; /* 결과(result): 초기값으로 expansion_bank_add(w,resource,amount,category);w->expansion->production_o… 이용 */
}
CORE_API int32_t core_expansion_building_production(const CoreWorld *w,int32_t id,CoreBuildingProductionView *out,int32_t size) { /* 건물 생산 관련 처리를 수행함 */
    if(!w || !out)return CORE_ERR_NULL_ARG; /* !w || !out이면 CORE_ERR_NULL_ARG 오류를 반환함 */
    if(size<(int32_t)sizeof(*out))return CORE_ERR_BUFFER_TOO_SMALL;
    const Building *b=entity_find_building(w,id);if(!b)return CORE_ERR_NOT_FOUND;
    *out=b->production;out->building_id=id;out->blocked_reason=b->blocked_reason; /* 출력값(out): b->production;out->building_id=id;out->blocked_reason=b->blocked_reason 저장 */
    /* 읽기 전용 질의도 자정 뒤 미거래 시설의 날짜를 정확히 표시합니다. */
    if(out->day_serial && out->day_serial<exp_day(w))expansion_record_roll(out,exp_day(w));
    return CORE_OK; /* 성공 코드를 반환함 */
}
