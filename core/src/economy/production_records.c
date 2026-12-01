/* 건물·가축의 실제 일일 거래를 자원은행과 함께 확정합니다. */
#include "expansion.h"
#include <string.h>
static int plus(int a,int b){return b>INT32_MAX-a?INT32_MAX:a+b;}
void expansion_record_roll(CoreBuildingProductionView *r,int day) {
    if(r->day_serial==day)return;
    if(r->day_serial==day-1) {
        memcpy(r->output_yesterday,r->output_today,sizeof(r->output_today));
        memcpy(r->input_yesterday,r->input_today,sizeof(r->input_today));
        r->fuel_yesterday=r->fuel_today;r->worked_minutes_yesterday=r->worked_minutes_today;
        r->operate_minutes_yesterday=r->operate_minutes_today;r->valid_yesterday=r->valid_today;
    } else {
        memset(r->output_yesterday,0,sizeof(r->output_yesterday));memset(r->input_yesterday,0,sizeof(r->input_yesterday));
        r->fuel_yesterday=r->worked_minutes_yesterday=r->operate_minutes_yesterday=r->valid_yesterday=0;
    }
    r->day_serial=day;r->previous_day=day-1;r->valid_today=1;
    memset(r->output_today,0,sizeof(r->output_today));memset(r->input_today,0,sizeof(r->input_today));
    r->fuel_today=r->worked_minutes_today=r->operate_minutes_today=0;
}
void expansion_record_add(CoreBuildingProductionView *r,int day,int resource,int amount) {
    if(!amount)return;
    if(r->day_serial<day)expansion_record_roll(r,day);
    int previous=day==r->previous_day;
    if(day!=r->day_serial && !previous)return;
    int32_t *v=amount>0?(previous?r->output_yesterday:r->output_today):(previous?r->input_yesterday:r->input_today);
    v[resource]=plus(v[resource],amount>0?amount:-amount);
    if(amount>0 && day>r->last_output_day)r->last_output_day=day;
}
void expansion_production_roll(World *w) {
    for(int i=0;i<w->building_count;i++)expansion_record_roll(&w->buildings[i]->production,exp_day(w));
    for(int i=0;i<w->expansion->animal_count;i++)if(w->expansion->animals[i].owner)expansion_record_roll(&w->expansion->animals[i].production,exp_day(w));
}
void expansion_production_work(World *w,Building *b,int minutes) {
    expansion_record_roll(&b->production,exp_day(w));
    b->production.worked_minutes_today=plus(b->production.worked_minutes_today,minutes);
    if(b->production.last_work_tick!=w->clock.tick) {
        b->production.operate_minutes_today=exp_clamp(b->production.operate_minutes_today+minutes,0,1440);
        b->production.last_work_tick=w->clock.tick;
    }
}
int expansion_bank_add_from_building(World *w,Building *b,int resource,int amount,int category) {
    Building *old=w->expansion->production_owner;w->expansion->production_owner=b;
    int result=expansion_bank_add(w,resource,amount,category);w->expansion->production_owner=old;return result;
}
CORE_API int32_t core_expansion_building_production(const CoreWorld *w,int32_t id,CoreBuildingProductionView *out,int32_t size) {
    if(!w || !out)return CORE_ERR_NULL_ARG;
    if(size<(int32_t)sizeof(*out))return CORE_ERR_BUFFER_TOO_SMALL;
    const Building *b=entity_find_building(w,id);if(!b)return CORE_ERR_NOT_FOUND;
    *out=b->production;out->building_id=id;out->blocked_reason=b->blocked_reason;
    /* 읽기 전용 질의도 자정 뒤 미거래 시설의 날짜를 정확히 표시합니다. */
    if(out->day_serial && out->day_serial<exp_day(w))expansion_record_roll(out,exp_day(w));
    return CORE_OK;
}
