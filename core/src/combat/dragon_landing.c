/* 발견·감속·착륙은 코어 시간으로만 진행하며 그림의 날개폭과 충돌 발판을 분리합니다. */
#include "expansion.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
static int remain(int v,int dt){return v>dt?v-dt:0;}
static double dist(int x,int y,int xx,int yy){return hypot((double)x-xx,(double)y-yy);}
static int damage(const World *w,int base){return (base*(int[]){85,100,125}[w->difficulty]+50)/100;}
static void keep_center(const World *w,int *x,int *y) {
    const Building *k=world_keep(w);int modern=w->battle.saved.dragon.raid_balance_revision>=2;
    *x=modern && k?k->x*1000+k->w*500:w->keep_x*1000+500;
    *y=modern && k?k->y*1000+k->h*500:w->keep_y*1000+500;
}
static void return_target(World *w) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;int x,y;keep_center(w,&x,&y);
    double dx=(double)d->x_milli-x,dy=(double)d->y_milli-y,len=hypot(dx,dy);
    if(len<1){dx=1;dy=0;len=1;}
    d->landing_from_x_milli=d->x_milli;d->landing_from_y_milli=d->y_milli;
    d->return_x_milli=x+(int)lround(dx*(DRAGON_HOVER_RADIUS_MILLI-1)/len);d->return_y_milli=y+(int)lround(dy*(DRAGON_HOVER_RADIUS_MILLI-1)/len);
}
static int air_type(int t){return t==CORE_BLD_KEEP || core_building_can_hit_air(t);}
CORE_API int32_t core_battle_dragon_targetable(const CoreWorld *w,int32_t kind,int32_t id) {
    if(!w)return CORE_ERR_NULL_ARG;
    const CoreDragonRaidView *d=&w->battle.saved.dragon;
    if(d->state!=CORE_DRAGON_ACTIVE)return 0;
    if(kind==CORE_BATTLE_BUILDING){const Building *b=entity_find_building(w,id);return b && b->state==CORE_BSTATE_ACTIVE && air_type(b->type);}
    if(kind==CORE_BATTLE_RESIDENT){const Villager *v=entity_find_villager(w,id);return d->air_state==CORE_DRAGON_GROUNDED && v && v->workplace && expansion_military(v->workplace->type) && !v->inside_building && !v->incoming && v->health>0 && core_expansion_outfit(w,id)>0;}
    return CORE_ERR_INVALID_ARG;
}
static int ground_free(const World *w,int x,int y) {
    for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++) {
        int xx=x+dx,yy=y+dy;if(!grid_in_bounds(&w->grid,xx,yy))return 0;
        int p=grid_index(&w->grid,xx,yy);
        if(!w->grid.cost[p] || w->grid.cost[p]==CORE_COST_WALL || w->grid.block[p] || w->grid.terrain[p]==CORE_TERRAIN_WATER)return 0;
    }
    return 1;
}
/* 모든 탐색은 보스 전용 2×2 발판으로 이루어집니다. 주민용 문 통과 비용을 재사용하지 않습니다. */
static void ground_flood(World *w,int sx,int sy,int radius) {
    uint8_t *mark=w->grid.scratch_mark;int32_t *queue=w->grid.scratch_queue;
    memset(mark,0,(size_t)w->expansion->cells);
    if(!ground_free(w,sx,sy))return;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int head=0,tail=0,start=grid_index(&w->grid,sx,sy);queue[tail++]=start;mark[start]=255;
    while(head<tail) {
        int cell=queue[head++],x=cell%w->grid.width,y=cell/w->grid.width;
        for(int k=0;k<4;k++) {
            int xx=x+dx[k],yy=y+dy[k];
            if(abs(xx-sx)+abs(yy-sy)>radius || !ground_free(w,xx,yy))continue;
            int n=grid_index(&w->grid,xx,yy);if(mark[n])continue;
            mark[n]=cell==start?(uint8_t)(k+1):mark[cell];queue[tail++]=n;
        }
    }
}
static int landing_target(World *w,int *tx,int *ty) {
    static const int vx[16]={0,383,707,924,1000,924,707,383,0,-383,-707,-924,-1000,-924,-707,-383};
    static const int vy[16]={-1000,-924,-707,-383,0,383,707,924,1000,924,707,383,0,-383,-707,-924};
    int best=INT32_MAX,bx=0,by=0;
    int outer=w->battle.saved.dragon.raid_balance_revision>=2?18:9;
    for(int radius=4;radius<=outer;radius++)for(int i=0;i<16;i++) {
        int x=w->keep_x+(vx[i]*radius)/1000-1,y=w->keep_y+(vy[i]*radius)/1000-1;
        if(!ground_free(w,x,y))continue;
        if(w->battle.saved.dragon.raid_balance_revision>=2) {
            const Building *k=world_keep(w);
            if(k && x<k->x+k->w+2 && x+2>k->x-2 && y<k->y+k->h+2 && y+2>k->y-2)continue;
        }
        int near=99;
        /* 빈 발판과 방어 시설로의 접근 가능성을 따로 검사합니다. */
        ground_flood(w,x,y,16);
        for(int b=0;b<w->building_count;b++) {
            const Building *a=w->buildings[b];if(a->state!=CORE_BSTATE_ACTIVE || a->type==CORE_BLD_KEEP)continue;
            int flags=expansion_spec(a->type)->flags;
            if(!(flags&CORE_EXP_GATE) && !core_building_can_hit_air(a->type))continue;
            for(int yy=a->y-1;yy<=a->y+a->h;yy++)for(int xx=a->x-1;xx<=a->x+a->w;xx++)
                if(grid_in_bounds(&w->grid,xx,yy) && w->grid.scratch_mark[grid_index(&w->grid,xx,yy)]) {
                    int dd=exp_dist(x,y,xx,yy);if(dd<near)near=dd;
                }
        }
        int overlap=0;
        if(w->battle.saved.dragon.raid_balance_revision>=2)for(int n=0;n<w->building_count;n++) {
            const Building *a=w->buildings[n];
            if(a->state!=CORE_BSTATE_RUINED && x+8>a->x && x-6<a->x+a->w && y+3>a->y && y-7<a->y+a->h)overlap++;
        }
        int score=overlap*200000+(near<99?0:100000)+near*100+radius*16+i;
        if(score<best){best=score;bx=x;by=y;}
    }
    if(best==INT32_MAX)return 0;
    *tx=(bx+1)*1000;*ty=(by+1)*1000;
    return 1;
}
void battle_dragon_record_damage(CoreWorld *w,int id,int amount) {
    for(int i=0;i<128;i++) {
        int32_t *p=w->battle.saved.air_damage[i];
        if(!p[0] || p[0]==id){p[0]=id;p[1]=p[1]>INT32_MAX-amount?INT32_MAX:p[1]+amount;return;}
    }
}
static int dealt(const World *w,int id){for(int i=0;i<128;i++)if(w->battle.saved.air_damage[i][0]==id)return w->battle.saved.air_damage[i][1];return 0;}
static double building_distance(const CoreDragonRaidView *d,const Building *b) {
    int x=exp_clamp(d->x_milli,b->x*1000,(b->x+b->w)*1000),y=exp_clamp(d->y_milli,b->y*1000,(b->y+b->h)*1000);
    return dist(d->x_milli,d->y_milli,x,y);
}
static void ground_select(World *w) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;
    if(d->ground_action_remaining_milli || d->roar_remaining_milli)return;
    Building *gate=NULL,*tower=NULL;Villager *soldier=NULL;int highest=-1;
    for(int i=0;i<w->building_count;i++) {
        Building *b=w->buildings[i];if(b->state!=CORE_BSTATE_ACTIVE || b->hp<=0)continue;
        double range=building_distance(d,b);
        if((expansion_spec(b->type)->flags&CORE_EXP_GATE) && range<=2500 && !d->ground_attack_cooldowns[2] && (!gate || b->id<gate->id))gate=b;
        if(core_building_can_hit_air(b->type) && range<=3500 && !d->ground_attack_cooldowns[1]) {
            int n=dealt(w,b->id);if(n>highest || (n==highest && (!tower || b->id<tower->id))){tower=b;highest=n;}
        }
    }
    if(!d->ground_attack_cooldowns[0])for(int i=0;i<w->villager_count;i++) {
        Villager *v=w->villagers[i];if(!v->workplace || !expansion_military(v->workplace->type) || v->inside_building || v->incoming || v->health<=0)continue;
        if(dist(d->x_milli,d->y_milli,v->current_x_milli,v->current_y_milli)<=2500 && (!soldier || v->id<soldier->id))soldier=v;
    }
    if(gate && (d->landing_gate_preferred || (!tower && !soldier))){d->ground_action=2;d->ground_target_kind=CORE_BATTLE_BUILDING;d->ground_target_id=gate->id;}
    else if(tower){d->ground_action=1;d->ground_target_kind=CORE_BATTLE_BUILDING;d->ground_target_id=tower->id;}
    else if(soldier){d->ground_action=0;d->ground_target_kind=CORE_BATTLE_RESIDENT;d->ground_target_id=soldier->id;}
    else return;
    d->ground_action_remaining_milli=10000;d->landing_action_serial++;
}
static void ground_hit(World *w) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;int p=d->phase-1,a=d->ground_action,modern=d->raid_balance_revision>=2;
    d->ground_impact_serial++;d->animation_progress_milli=500;
    if(a==0) {
        int ids[3],count=0;
        for(int i=0;i<w->villager_count && count<3;i++) {
            Villager *v=w->villagers[i];if(v->workplace && expansion_military(v->workplace->type) && !v->inside_building && !v->incoming && v->health>0 && dist(d->x_milli,d->y_milli,v->current_x_milli,v->current_y_milli)<=2500)ids[count++]=v->id;
        }
        for(int i=0;i<count;i++)battle_damage_person(w,ids[i],damage(w,modern?(int[]){30,40,50}[p]:(int[]){18,24,30}[p]),CORE_DRAGON_ENTITY_ID);
    } else {
        Building *b=entity_find_building(w,d->ground_target_id);
        if(b && building_distance(d,b)<=(a==1?3500:2500))battle_damage_building(w,b->id,damage(w,a==1?(modern?(int[]){95,120,155}[p]:(int[]){55,70,90}[p]):(modern?(int[]){130,165,210}[p]:(int[]){75,95,120}[p])),CORE_DRAGON_ENTITY_ID);
    }
    d->ground_attack_cooldowns[a]=(a==0?(int[]){30,28,25}[p]:a==1?(int[]){40,38,35}[p]:(int[]){45,40,35}[p])*1000;
}
static void ground_move(World *w,int dt) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;
    if(d->ground_action_remaining_milli || d->roar_remaining_milli)return;
    int x=d->x_milli/1000-1,y=d->y_milli/1000-1;
    if(d->x_milli!=(d->ground_next_x+1)*1000 || d->y_milli!=(d->ground_next_y+1)*1000) {
        int tx=(d->ground_next_x+1)*1000,ty=(d->ground_next_y+1)*1000;double length=dist(d->x_milli,d->y_milli,tx,ty);
        uint64_t credit=((uint64_t)(uint32_t)d->movement_credit_hi<<32)|(uint32_t)d->movement_credit_lo;
        credit+=(uint64_t)(unsigned)dt*250*40000;int move=(int)(credit/400000000);credit%=400000000;
        d->movement_credit_lo=(int32_t)(uint32_t)credit;d->movement_credit_hi=(int32_t)(credit>>32);
        if(move>length)move=(int)length;
        if(length>0){d->x_milli+=(int)lround((tx-d->x_milli)*move/length);d->y_milli+=(int)lround((ty-d->y_milli)*move/length);}return;
    }
    ground_flood(w,x,y,16);
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
    int best=INT32_MAX,bx=x,by=y;
    for(int yy=exp_clamp(y-16,0,w->grid.height-1);yy<=y+16 && yy<w->grid.height;yy++)
        for(int xx=exp_clamp(x-16,0,w->grid.width-1);xx<=x+16 && xx<w->grid.width;xx++) {
            int at=grid_index(&w->grid,xx,yy),direction=w->grid.scratch_mark[at];
            if(direction<1 || direction>4)continue;
            for(int i=0;i<w->building_count;i++) {
                const Building *b=w->buildings[i];if(b->state!=CORE_BSTATE_ACTIVE || b->type==CORE_BLD_KEEP)continue;
                int gate=(expansion_spec(b->type)->flags&CORE_EXP_GATE)!=0;
                if(!gate && !core_building_can_hit_air(b->type))continue;
                int bx0=exp_clamp((xx+1)*1000,b->x*1000,(b->x+b->w)*1000);
                int by0=exp_clamp((yy+1)*1000,b->y*1000,(b->y+b->h)*1000);
                if(dist((xx+1)*1000,(yy+1)*1000,bx0,by0)>(gate?2500:3500))continue;
                int score=(gate && d->landing_gate_preferred?0:gate?200000:100000)+exp_dist(x,y,xx,yy)*100+b->id;
                if(!gate)score-=exp_clamp(dealt(w,b->id),0,90000);
                if(score<best){best=score;bx=x+dx[direction-1];by=y+dy[direction-1];}
            }
        }
    d->ground_next_x=bx;d->ground_next_y=by;
}
void battle_dragon_observe(World *w) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;
    if(d->state!=CORE_DRAGON_ACTIVE || d->has_been_spotted)return;
    int x=d->x_milli/1000,y=d->y_milli/1000;
    int visible=grid_in_bounds(&w->grid,x,y) && w->expansion->visible[grid_index(&w->grid,x,y)]!=0;
    if(!visible && dist(d->x_milli,d->y_milli,w->keep_x*1000+500,w->keep_y*1000+500)>12000)return;
    d->has_been_spotted=1;d->air_state=CORE_DRAGON_FLY_SLOW;
    battle_notify(w,CORE_BATTLE_NOTICE_SPOTTED,0);
}
static void flight(World *w,int dt) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;
    battle_dragon_observe(w);
    int t0=d->deceleration_elapsed_milli,t1=t0;
    int64_t numerator;
    if(!d->has_been_spotted){d->speed_milli=2400;numerator=(int64_t)dt*2400*40000;}
    else if(t0<20000) {
        t1=exp_clamp(t0+dt,0,20000);
        numerator=(int64_t)(t1-t0)*4800*20000-(int64_t)1950*((int64_t)t1*t1-(int64_t)t0*t0);
        numerator+=(int64_t)(dt-(t1-t0))*450*40000;
        d->deceleration_elapsed_milli=t1;d->speed_milli=2400-1950*t1/20000;
    } else {d->speed_milli=450;numerator=(int64_t)dt*450*40000;}
    uint64_t carry=((uint64_t)(uint32_t)d->movement_credit_hi<<32)|(uint32_t)d->movement_credit_lo;
    carry+=(uint64_t)numerator;int move=(int)(carry/400000000);carry%=400000000;
    d->movement_credit_lo=(int32_t)(uint32_t)carry;d->movement_credit_hi=(int32_t)(carry>>32);
    int tx,ty;keep_center(w,&tx,&ty);double length=dist(d->x_milli,d->y_milli,tx,ty);
    int radius=d->raid_balance_revision>=2?DRAGON_HOVER_RADIUS_MILLI:3500;
    if(length-move<=radius) {
        move=length>radius?(int)(length-radius):0;d->arrived=1;
        d->next_landing_milli=(int[]){90000,130000,180000}[d->phase-1];
        int *c=w->battle.saved.dragon_cooldowns;c[0]=30000;c[1]=120000;c[2]=230000;c[3]=220000;
    }
    if(length>0){d->x_milli+=(int)lround((tx-d->x_milli)*move/length);d->y_milli+=(int)lround((ty-d->y_milli)*move/length);}
    if(d->arrived && d->raid_balance_revision>=2) {
        double dx=(double)d->x_milli-tx,dy=(double)d->y_milli-ty,n=hypot(dx,dy);
        if(n>0){d->x_milli=tx+(int)lround(dx*(DRAGON_HOVER_RADIUS_MILLI-1)/n);d->y_milli=ty+(int)lround(dy*(DRAGON_HOVER_RADIUS_MILLI-1)/n);}
    }
    battle_dragon_observe(w);
}
void battle_dragon_motion(CoreWorld *w,int dt) {
    CoreDragonRaidView *d=&w->battle.saved.dragon;
    if(!d->arrived){flight(w,dt);return;}
    /* 이미9칸에서 체공하던 저장도 갑자기 이동시키지 않고 정상 접근 속도로 안쪽에 복귀합니다. */
    if(d->raid_balance_revision>=2 && (d->air_state==CORE_DRAGON_FLY_FAST || d->air_state==CORE_DRAGON_FLY_SLOW)) {
        int x,y;keep_center(w,&x,&y);
        double dx=(double)d->x_milli-x,dy=(double)d->y_milli-y,len=hypot(dx,dy);
        double excess=len-(DRAGON_HOVER_RADIUS_MILLI-1);
        if(excess>1) {
            double move=fmin(excess,dt*.045);
            d->x_milli-=(int)lround(dx*move/len);d->y_milli-=(int)lround(dy*move/len);
        }
    }
    for(int i=0;i<3;i++)d->ground_attack_cooldowns[i]=remain(d->ground_attack_cooldowns[i],dt);
    d->next_landing_milli=remain(d->next_landing_milli,dt);
    d->hover_elapsed_milli=d->hover_elapsed_milli>INT32_MAX-dt?INT32_MAX:d->hover_elapsed_milli+dt;
    if(d->air_state==CORE_DRAGON_DESCENDING || d->air_state==CORE_DRAGON_ASCENDING) {
        d->landing_elapsed_milli+=dt;
        if(d->landing_elapsed_milli>d->landing_until_milli)d->landing_elapsed_milli=d->landing_until_milli;
        int t=d->landing_elapsed_milli;
        d->animation_progress_milli=t*1000/20000;
        if(d->air_state==CORE_DRAGON_DESCENDING) {
            d->x_milli=d->landing_from_x_milli+(int)((int64_t)(d->landing_x_milli-d->landing_from_x_milli)*t/20000);
            d->y_milli=d->landing_from_y_milli+(int)((int64_t)(d->landing_y_milli-d->landing_from_y_milli)*t/20000);
        }
        if(d->air_state==CORE_DRAGON_ASCENDING && d->raid_balance_revision>=2) {
            d->x_milli=d->landing_from_x_milli+(int)((int64_t)(d->return_x_milli-d->landing_from_x_milli)*t/20000);
            d->y_milli=d->landing_from_y_milli+(int)((int64_t)(d->return_y_milli-d->landing_from_y_milli)*t/20000);
        }
        if(t>=20000) {
            d->landing_elapsed_milli=0;
            if(d->air_state==CORE_DRAGON_DESCENDING) {d->air_state=CORE_DRAGON_GROUNDED;d->landing_until_milli=(int[]){80000,60000,40000}[d->phase-1];d->ground_next_x=d->x_milli/1000-1;d->ground_next_y=d->y_milli/1000-1;}
            else {d->air_state=CORE_DRAGON_FLY_SLOW;d->landing_until_milli=0;}
        }
        return;
    }
    if(d->air_state==CORE_DRAGON_GROUNDED) {
        d->landing_elapsed_milli+=dt;
        if(d->ground_action_remaining_milli) {
            d->ground_action_remaining_milli=remain(d->ground_action_remaining_milli,dt);
            d->animation_progress_milli=(10000-d->ground_action_remaining_milli)/20;
            if(!d->ground_action_remaining_milli)ground_hit(w);
        } else {ground_select(w);ground_move(w,dt);}
        if(d->landing_elapsed_milli>=d->landing_until_milli) {
            d->air_state=CORE_DRAGON_ASCENDING;d->landing_elapsed_milli=0;d->landing_until_milli=20000;d->ground_action_remaining_milli=0;
            if(d->raid_balance_revision>=2)return_target(w);
            expansion_notice(w,181,0,0,u8"드래곤 이륙 · 일반 군사 공격 불가");
        }
        return;
    }
    if(d->next_landing_milli || d->roar_remaining_milli || d->action_stage)return;
    int x,y;
    if(!landing_target(w,&x,&y)){d->next_landing_milli=30000;return;}
    d->landing_x_milli=x;d->landing_y_milli=y;d->landing_from_x_milli=d->x_milli;d->landing_from_y_milli=d->y_milli;
    d->air_state=CORE_DRAGON_DESCENDING;d->landing_elapsed_milli=0;d->landing_until_milli=20000;d->landings_total++;d->landing_started_milli=d->elapsed_milli;
    d->next_landing_milli=(int[]){260000,460000,760000}[d->phase-1];
    Rng rng;rng_seed(&rng,(uint64_t)(uint32_t)w->seed,(uint64_t)(unsigned)d->landings_total+9001);
    d->landing_gate_preferred=rng_chance_permille(&rng,600);
    expansion_notice(w,180,x/1000,y/1000,u8"드래곤 착륙 중 · 군사 공격 준비");
}
