/* 쥐는 독립 난수·개체·공간 버킷을 사용하며 사냥/전투 보상에 참여하지 않습니다. */
#include "expansion.h"
#include "villager_ai.h"
#include <errno.h> /* errno.h의 선언을 이용함 */
#include <math.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
#define PEST_WORDS ((int)(sizeof(PestSaved) / 4))
_Static_assert(sizeof(PestSaved) % 4 == 0, "pest saved integer words");
static int valid_cell(const World *w, int x, int y) { /* 유효성 칸 관련 처리를 수행함 */
    if (!grid_in_bounds(&w->grid,x,y)) return 0;
    int p=grid_index(&w->grid,x,y);
    return w->grid.cost[p] && w->grid.cost[p] != CORE_COST_WALL && (!w->grid.occupant[p] || w->grid.block[p]==GRID_BLOCK_GATE); /* w->grid.cost[p] && w->grid.cost[p] != CORE_COST_WALL && (!w->grid.occupan… 반환 */
}
static int storage_type(int type) { /* 저장고 종류 관련 처리를 수행함 */
    return type==CORE_BLD_GRANARY || type==CORE_BLD_WAREHOUSE || type==CORE_BLD_LOGISTICS; /* type==CORE_BLD_GRANARY || type==CORE_BLD_WAREHOUSE || type==CORE_BLD_LOGI… 반환 */
}
static int square_distance(int x,int y,int xx,int yy) { int dx=x-xx,dy=y-yy; return dx*dx+dy*dy; } /* square 거리 관련 처리를 수행함 */
static int bucket(const World *w,int x,int y) { /* bucket 함수의 처리 범위를 정의함 */
    int columns=(w->grid.width+15)/16;
    return (y/16)*columns+x/16; /* (y/16)*columns+x/16 반환 */
}
static void buckets(World *w) { /* buckets 함수의 처리 범위를 정의함 */
    PestState *s=&w->pests; /* s: 초기값으로 &w의 pests 이용 */
    for(int i=0;i<PEST_BUCKETS;i++) s->bucket_head[i]=-1;
    for(int i=0;i<CORE_MAX_PESTS;i++) {
        const CorePestView *r=&s->saved.rats[i].view; /* r: 초기값으로 &s->saved.rats[i].view 이용 */
        s->bucket_next[i]=-1;
        if(!r->alive)continue;
        int b=bucket(w,r->x_milli/1000,r->y_milli/1000); /* b: 초기값으로 bucket 반환값 이용 */
        s->bucket_next[i]=s->bucket_head[b]; s->bucket_head[b]=i; /* s->bucket_next[i]: s->bucket_head[b]; s->bucket_head[b]=i 저장 */
    }
}
static int nearby(const World *w,int x,int y,int radius) { /* 주변 관련 처리를 수행함 */
    int count=0,columns=(w->grid.width+15)/16,rows=(w->grid.height+15)/16;
    int lx=exp_clamp((x-radius)/16,0,columns-1),rx=exp_clamp((x+radius)/16,0,columns-1);
    int ty=exp_clamp((y-radius)/16,0,rows-1),by=exp_clamp((y+radius)/16,0,rows-1); /* ty: 초기값으로 하한·상한으로 제한한 값 이용 */
    for(int yy=ty;yy<=by;yy++)for(int xx=lx;xx<=rx;xx++)
        for(int i=w->pests.bucket_head[yy*columns+xx];i>=0;i=w->pests.bucket_next[i]) {
            const CorePestView *r=&w->pests.saved.rats[i].view; /* r: 초기값으로 &w->pests.saved.rats[i].view 이용 */
            count+=r->alive && square_distance(x,y,r->x_milli/1000,r->y_milli/1000)<=radius*radius;
        }
    return count; /* 개수(count) 반환 */
}
static void home(const World *w,const Villager *v,int *x,int *y) { /* 집 관련 처리를 수행함 */
    const Building *b=v->home ? v->home : world_keep(w); /* 건물(b): 초기값으로 v->home ? v->home : world_keep(w) 이용 */
    *x=b?b->x+b->w/2:w->keep_x; *y=b?b->y+b->h/2:w->keep_y;
}
void pests_init(CoreWorld *w) { /* pests 처리를 초기화함 */
    memset(&w->pests,0,sizeof(w->pests));
    w->pests.saved.version=1; w->pests.saved.next_id=1; w->pests.loaded_words=-1;
    buckets(w); /* buckets 함수를 호출함 */
}
static PestCenter *center(World *w,int id) { /* 중심 관련 처리를 수행함 */
    PestCenter *empty=NULL; /* 빈공간(empty): 초기값으로 널 포인터 이용 */
    for(int i=0;i<w->pests.saved.center_count;i++) {
        PestCenter *c=&w->pests.saved.centers[i];
        if(c->id==id)return c; /* c->id==id 조건에 따라 분기함 */
        if(!c->id && !empty)empty=c;
    }
    if(!empty && w->pests.saved.center_count<PEST_CENTERS) /* !empty && w->pests.saved.center_count<PEST_CENTERS 조건에 따라 분기함 */
        empty=&w->pests.saved.centers[w->pests.saved.center_count++];
    if(empty)empty->id=id;
    return empty; /* 빈공간(empty) 반환 */
}
static int total(const World *w) { /* 전체 관련 처리를 수행함 */
    int n=0;for(int i=0;i<CORE_MAX_PESTS;i++)n+=w->pests.saved.rats[i].view.alive;return n; /* n: 초기값으로 0;for(int i=0;i<CORE_MAX_PESTS;i++)n+=w->pests.saved.rats[i].view.alive;r… 이용 */
}
static int cap_ok(const World *w,int x,int y) { /* cap 성공여부 관련 처리를 수행함 */
    if(total(w)>=CORE_MAX_PESTS)return 0; /* total(w)>=CORE_MAX_PESTS 조건에 따라 분기함 */
    for(int i=0;i<w->building_count;i++) {
        const Building *b=w->buildings[i];
        if(b->state!=CORE_BSTATE_ACTIVE || !storage_type(b->type))continue; /* b->state!=CORE_BSTATE_ACTIVE || !storage_type(b->type)이면 이번 항목을 건너뜀 */
        int xx=b->x+b->w/2,yy=b->y+b->h/2;
        if(square_distance(x,y,xx,yy)<=64 && nearby(w,xx,yy,8)>=(b->type==CORE_BLD_GRANARY?30:15))return 0; /* square_distance(x,y,xx,yy)<=64 && nearby(w,xx,yy,8)>=(b->type==CORE_BLD_GRANARY?30:15) 조건에 따라 분기함 */
    }
    return 1; /* 1 반환 */
}
static int enter_cap(const World *w,int x,int y,int xx,int yy) { /* 진입시점 cap 관련 처리를 수행함 */
    for(int i=0;i<w->building_count;i++) { /* int i=0부터 i<w->building_count 동안 반복함 */
        const Building *b=w->buildings[i];if(b->state!=CORE_BSTATE_ACTIVE || !storage_type(b->type))continue;
        int bx=b->x+b->w/2,by=b->y+b->h/2;
        if(square_distance(x,y,bx,by)>64 && square_distance(xx,yy,bx,by)<=64 && /* square_distance(x,y,bx,by)>64 && square_distance(xx,yy,bx,by)<=64 && 조건에 따라 분기함 */
           nearby(w,bx,by,8)>=(b->type==CORE_BLD_GRANARY?30:15))return 0;
    }
    return 1; /* 1 반환 */
}
/* 순찰 반경 바깥의 전 지도를 주민마다 다시 탐색하지 않습니다. */
static void patrol_flood(World *w,const Building *b,int sx,int sy) { /* patrol 영역탐색 관련 처리를 수행함 */
    uint8_t *mark=w->grid.scratch_mark;int32_t *queue=w->grid.scratch_queue;
    memset(mark,0,(size_t)w->expansion->cells); /* 방문표식(mark) 메모리를 0으로 채움 */
    if(!grid_in_bounds(&w->grid,sx,sy))return;
    int head=0,tail=0,start=grid_index(&w->grid,sx,sy),cx=b->x+b->w/2,cy=b->y+b->h/2;
    PestState *state=&w->pests;PestPatrolCache *cache=NULL; /* 상태(state): 초기값으로 &w->pests;PestPatrolCache *cache=NULL 이용 */
    for(int i=0;i<32;i++)if(state->patrol_cache[i].patrol_center==b->id){cache=&state->patrol_cache[i];break;}
    if(!cache){cache=&state->patrol_cache[state->patrol_next];state->patrol_next=(state->patrol_next+1)%32;memset(cache,0,sizeof(*cache));}
    int lx=sx-cx+20,ly=sy-cy+20; /* lx: 초기값으로 sx-cx+20,ly=sy-cy+20 이용 */
    if(cache->patrol_center==b->id && cache->patrol_revision==w->grid.cost_rev &&
       cache->patrol_x==cx && cache->patrol_y==cy && lx>=0 && lx<41 && ly>=0 && ly<41 &&
       cache->patrol_reachable[ly*41+lx]) { /* if의 조건식에 cache->patrol_reachable[ly*41+lx]) { 항목을 결합함 */
        for(int y=0;y<41;y++)for(int x=0;x<41;x++)if(grid_in_bounds(&w->grid,cx+x-20,cy+y-20))
            mark[grid_index(&w->grid,cx+x-20,cy+y-20)]=cache->patrol_reachable[y*41+x];
        return; /* 현재 함수 처리를 끝냄 */
    }
    mark[start]=1;queue[tail++]=start;
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
    while(head<tail) {
        int at=queue[head++],x=at%w->grid.width,y=at/w->grid.width;
        for(int k=0;k<4;k++) { /* int k=0부터 k<4 동안 반복함 */
            int xx=x+dx[k],yy=y+dy[k];
            if(abs(xx-cx)>20 || abs(yy-cy)>20 || !grid_in_bounds(&w->grid,xx,yy))continue;
            int n=grid_index(&w->grid,xx,yy); /* n: 초기값으로 격자 인덱스 이용 */
            if(!mark[n] && w->grid.cost[n] && w->grid.cost[n]!=CORE_COST_WALL){mark[n]=1;queue[tail++]=n;} /* !mark[n] && w->grid.cost[n] && w->grid.cost[n]!=CORE_COST_WALL 조건에 따라 분기함 */
        }
    }
    cache->patrol_center=b->id;cache->patrol_revision=w->grid.cost_rev;cache->patrol_x=cx;cache->patrol_y=cy; /* cache의 patrol 중심(patrol_center): b->id;cache->patrol_revision=w->grid.cost_rev;cache->patrol_x=cx;cache->p… 저장 */
    for(int y=0;y<41;y++)for(int x=0;x<41;x++)
        cache->patrol_reachable[y*41+x]=grid_in_bounds(&w->grid,cx+x-20,cy+y-20)?mark[grid_index(&w->grid,cx+x-20,cy+y-20)]:0; /* cache->patrol_reachable[y*41+x]: grid_in_bounds(&w->grid,cx+x-20,cy+y-20)?mark[grid_index(&w->grid,cx+x-20… 저장 */
}
static int outside_distance(const Building *b,int x,int y) { /* outside 거리 관련 처리를 수행함 */
    int dx=x<b->x?b->x-x:x>=b->x+b->w?x-(b->x+b->w-1):0; /* 가로차이(dx): 초기값으로 x<b->x?b->x-x:x>=b->x+b->w?x-(b->x+b->w-1):0 이용 */
    int dy=y<b->y?b->y-y:y>=b->y+b->h?y-(b->y+b->h-1):0;
    return dx+dy; /* dx+dy 반환 */
}
static void create_rat(World *w,int source,int x,int y,Rng *rng) { /* rat 처리를 생성함 */
    if(!cap_ok(w,x,y) || w->pests.saved.next_id==INT32_MAX)return; /* !cap_ok(w,x,y) || w->pests.saved.next_id==INT32_MAX이면 현재 처리를 종료함 */
    for(int i=0;i<CORE_MAX_PESTS;i++) {
        PestRat *r=&w->pests.saved.rats[i];
        if(r->view.alive)continue; /* r->view.alive이면 이번 항목을 건너뜀 */
        memset(r,0,sizeof(*r));
        r->view=(CorePestView){sizeof(CorePestView),w->pests.saved.next_id++,CORE_PEST_RAT,1,x*1000+500,y*1000+500,
            exp_day(w),exp_day(w)+rng_range(rng,18,30),0,0,0,1,0}; /* 현재 틱에서 1부터 시작하는 일자를 계산함 */
        int color=rng_range(rng,0,99);
        r->view.color_variant=color<70?0:color<95?1:2;
        r->source_id=source;r->target_x=x;r->target_y=y;r->born_tick=w->clock.tick;r->breed_day=exp_day(w); /* r의 원본 식별자(source_id): source;r->target_x=x;r->target_y=y;r->born_tick=w->clock.tick;r->breed_da… 저장 */
        buckets(w);return; /* buckets 함수를 호출함 */
    }
}
static void spawn_storage(World *w,Building *b) { /* spawn 저장고 관련 처리를 수행함 */
    if(total(w)>=CORE_MAX_PESTS || !b->operating || b->state!=CORE_BSTATE_ACTIVE || !storage_type(b->type))return;
    Rng rng; rng_seed(&rng,(uint64_t)(uint32_t)w->seed ^ ((uint64_t)(uint32_t)w->clock.tick<<32),(uint64_t)(unsigned)b->id+5001);
    int chance=b->type==CORE_BLD_GRANARY?650:b->type==CORE_BLD_LOGISTICS?400:300; /* 확률(chance): 초기값으로 b->type==CORE_BLD_GRANARY?650:b->type==CORE_BLD_LOGISTICS?400:300 이용 */
    int food=expansion_bank_have(w,CORE_RES_FOOD);
    chance=food<=80000?chance/2:food>=400000?chance*115/100:chance;
    if(!rng_chance_permille(&rng,chance>900?900:chance))return; /* !rng_chance_permille(&rng,chance>900?900:chance)이면 현재 처리를 종료함 */
    /* 전체 유효 후보를 좌표 순서로 모은 뒤 한 번 추첨합니다. */
    uint8_t *mark=w->grid.scratch_mark;
    if(grid_flood_reachable(&w->grid,b->door_x,b->door_y,mark)<0)return;
    int n=0; /* n: 초기값으로 0 이용 */
    for(int y=exp_clamp(b->y-6,0,w->grid.height-1);y<b->y+b->h+6 && y<w->grid.height;y++)
        for(int x=exp_clamp(b->x-6,0,w->grid.width-1);x<b->x+b->w+6 && x<w->grid.width;x++) {
            int d=outside_distance(b,x,y),p=grid_index(&w->grid,x,y); /* d: 초기값으로 outside_distance 반환값 이용 */
            if(d>=1 && d<=6 && !w->grid.occupant[p] && mark[p] && valid_cell(w,x,y) && cap_ok(w,x,y))w->expansion->queue[n++]=p;
        }
    if(n) {int p=w->expansion->queue[rng_range(&rng,0,n-1)];create_rat(w,b->id,p%w->grid.width,p/w->grid.width,&rng);} /* n 조건에 따라 분기함 */
}
static void release_rat(World *w,PestRat *r,int captured) { /* 해제 rat 관련 처리를 수행함 */
    r->view.alive=0; r->view.moving=0; r->view.animation_event=captured?w->clock.tick:0; /* r->view.alive: 0; r->view.moving=0; r->view.animation_event=captured?w->clock.tick:0 저장 */
    for(int i=0;i<w->pests.saved.worker_count;i++)if(w->pests.saved.workers[i].target_id==r->view.id)w->pests.saved.workers[i].target_id=0;
}
void pests_daily(CoreWorld *w) { /* pests 처리를 하루 처리를 수행함 */
    PestSaved *s=&w->pests.saved; int day=exp_day(w);
    if(s->density_day==day)return;
    buckets(w); s->density_day=day; s->affected=0; /* buckets 함수를 호출함 */
    int people=expansion_permanent(w);
    for(int i=0;i<CORE_MAX_PESTS;i++) {
        const CorePestView *r=&s->rats[i].view;if(!r->alive)continue; /* r: 초기값으로 &s->rats[i].view;if(!r->alive)continue 이용 */
        for(int j=0;j<w->villager_count;j++) {
            const Villager *v=w->villagers[j];if(v->incoming || v->contract_end_tick || v->state==CORE_VS_LEAVING)continue;
            int x,y;home(w,v,&x,&y); /* 가로좌표(x)·y;home(w,v,&x,&y) 저장 공간을 선언함 */
            if(square_distance(x,y,r->x_milli/1000,r->y_milli/1000)<=36){s->affected++;break;} /* square_distance(x,y,r->x_milli/1000,r->y_milli/1000)<=36 조건에 따라 분기함 */
        }
    }
    s->density=people?exp_clamp(100*s->affected/people,0,100):0; /* s의 밀도(density): people?exp_clamp(100*s->affected/people,0,100):0 저장 */
}
void pests_tick(CoreWorld *w) { /* pests 처리를 틱 처리를 수행함 */
    PestSaved *s=&w->pests.saved;int day=exp_day(w); /* s: 초기값으로 &w->pests.saved;int day=exp_day(w) 이용 */
    if(!s->version)pests_init(w);
    buckets(w);
    if(s->day!=day) { /* s->day!=day 조건에 따라 분기함 */
        s->day=day;s->removed_today=0;
        for(int i=0;i<w->pests.saved.center_count;i++) {
            PestCenter *c=&s->centers[i]; /* c: 초기값으로 &s->centers[i] 이용 */
            if(c->id && !entity_find_building(w,c->id)){memset(c,0,sizeof(*c));continue;}
            c->previous_patrol_day=c->patrol_day; /* c의 이전값 patrol 일(previous_patrol_day): c의 patrol 일(patrol_day) 저장 */
        }
    }
    for(int i=0;i<w->pests.saved.worker_count;i++) { /* int i=0부터 i<w->pests.saved.worker_count 동안 반복함 */
        PestWorker *p=&s->workers[i];
        Villager *v=entity_find_villager(w,p->id);
        if(p->id && (!v || !v->workplace || v->workplace->id!=p->center_id)){memset(p,0,sizeof(*p));continue;} /* p->id && (!v || !v->workplace || v->workplace->id!=p->center_id) 조건에 따라 분기함 */
        p->cooldown=exp_clamp(p->cooldown-10,0,60);
        if(p->day!=day){p->day=day;p->kills_today=0;}
        if(!v || v->incoming || v->state==CORE_VS_LEAVING || w->expansion->alarm || exp_minute(w)<420 || exp_minute(w)>=1080 || v->sick_ticks || v->health<85) /* !v || v->incoming || v->state==CORE_VS_LEAVING || w->expansion->alarm || exp_… 조건으로 합류 대기·이탈 여부를 구분함 */
            p->target_id=p->position_seen=0;
    }
    if(w->clock.tick%36==0)for(int i=0;i<w->building_count;i++)spawn_storage(w,w->buildings[i]); /* w->clock.tick%36==0 조건에 따라 분기함 */
    int initial_next_id=s->next_id;
    for(int i=0;i<CORE_MAX_PESTS;i++) {
        PestRat *r=&s->rats[i];CorePestView *v=&r->view;if(!v->alive || v->id>=initial_next_id)continue; /* r: 초기값으로 &s->rats[i];CorePestView *v=&r->view;if(!v->alive || v->id>=initial_next_… 이용 */
        if(day>=v->death_day){release_rat(w,r,0);continue;}
        Rng rng;rng_seed(&rng,(uint64_t)(uint32_t)w->seed ^ ((uint64_t)(uint32_t)w->clock.tick<<32),(uint64_t)(unsigned)v->id+7001);
        if(exp_minute(w)==360 && day-v->birth_day>=3 && day-r->breed_day>=3 && rng_chance_permille(&rng,80)) { /* exp_minute(w)==360 && day-v->birth_day>=3 && day-r->breed_day>=3 && rng_chance_permille(&rng,80) 조건에 따라 분기함 */
            int candidates[25],n=0,x=v->x_milli/1000,y=v->y_milli/1000;
            grid_flood_reachable(&w->grid,x,y,w->grid.scratch_mark);
            for(int yy=y-2;yy<=y+2;yy++)for(int xx=x-2;xx<=x+2;xx++) /* int yy=y-2부터 yy<=y+2 동안 반복함 */
                if(valid_cell(w,xx,yy) && exp_dist(x,y,xx,yy)<=2 && w->grid.scratch_mark[grid_index(&w->grid,xx,yy)] && cap_ok(w,xx,yy))candidates[n++]=grid_index(&w->grid,xx,yy);
            if(n){int p=candidates[rng_range(&rng,0,n-1)];create_rat(w,r->source_id,p%w->grid.width,p/w->grid.width,&rng);r->breed_day=day;} /* n 조건에 따라 분기함 */
        }
        int roll=rng_range(&rng,0,99),x=v->x_milli/1000,y=v->y_milli/1000;
        v->moving=0; /* v의 moving: 0 저장 */
        if(roll>=85)continue;
        Building *source=entity_find_building(w,r->source_id);
        int tx=source?source->door_x:x,ty=source?source->door_y:y; /* tx: 초기값으로 source?source->door_x:x,ty=source?source->door_y:y 이용 */
        if(!source || roll>=55) {tx=x+rng_range(&rng,-3,3);ty=y+rng_range(&rng,-3,3);}
        int best=INT32_MAX,bx=x,by=y;
        static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0}; /* dx[4]: 배열·구조체 초기 항목을 지정함 */
        int start=rng_range(&rng,0,3);
        for(int k=0;k<4;k++) {
            int d=(start+k)%4,xx=x+dx[d],yy=y+dy[d];if(!valid_cell(w,xx,yy) || !enter_cap(w,x,y,xx,yy))continue; /* d: 초기값으로 (start+k)%4,xx=x+dx[d],yy=y+dy[d];if(!valid_cell(w,xx,yy) || !enter_cap(w… 이용 */
            if(source && square_distance(xx,yy,source->x+source->w/2,source->y+source->h/2)>100)continue;
            int score=exp_dist(xx,yy,tx,ty);if(score<best){best=score;bx=xx;by=yy;} /* 점수(score): 초기값으로 exp_dist(xx,yy,tx,ty);if(score<best){best=score;bx=xx;by=yy;} 이용 */
        }
        if(bx!=x || by!=y) {
            int xx=bx*1000+500,yy=by*1000+500;double length=hypot((double)xx-v->x_milli,(double)yy-v->y_milli); /* 비교가로좌표(xx): 초기값으로 bx*1000+500,yy=by*1000+500;double length=hypot((double)xx-v->x_milli,(dou… 이용 */
            int move=800;if(move>length)move=(int)length;
            if(length>0){v->x_milli+=(int)lround((xx-v->x_milli)*move/length);v->y_milli+=(int)lround((yy-v->y_milli)*move/length);}
            v->moving=1;v->facing=bx<x?-1:bx>x?1:v->facing;r->target_x=bx;r->target_y=by; /* v의 moving: 1;v->facing=bx<x?-1:bx>x?1:v->facing;r->target_x=bx;r->target_y=by 저장 */
            buckets(w); /* buckets 함수를 호출함 */
        }
    }
    buckets(w);if(exp_minute(w)==360)pests_daily(w); /* buckets 함수를 호출함 */
}
static PestWorker *worker(World *w,int id,int b) { /* 일꾼 관련 처리를 수행함 */
    PestWorker *empty=NULL; /* 빈공간(empty): 초기값으로 널 포인터 이용 */
    for(int i=0;i<w->pests.saved.worker_count;i++){PestWorker *p=&w->pests.saved.workers[i];if(p->id==id)return p;if(!p->id && !empty)empty=p;}
    if(!empty && w->pests.saved.worker_count<PEST_WORKERS)
        empty=&w->pests.saved.workers[w->pests.saved.worker_count++]; /* 빈공간(empty): &w->pests.saved.workers[w->pests.saved.worker_count++] 저장 */
    if(empty){empty->id=id;empty->center_id=b;}return empty;
}
int pests_duty(CoreWorld *w,void *resident,void *building) { /* pests_duty 함수의 처리 범위를 정의함 */
    Villager *v=resident;Building *b=building;
    if(b->type!=CORE_BLD_PEST_CONTROL)return 0;
    PestWorker *p=worker(w,v->id,b->id);PestCenter *c=center(w,b->id); /* p: 초기값으로 worker 반환값 이용 */
    if(!p || !c || !b->operating)return 0;
    /* 배치만 된 근무자는 순찰 실적으로 세지 않습니다. 환복 뒤 실제 이동 또는 포획이 필요합니다. */
    if(p->position_seen && (abs(v->current_x_milli-p->last_x_milli)>=50 || abs(v->current_y_milli-p->last_y_milli)>=50))
        p->patrol_day=c->patrol_day=exp_day(w);
    p->last_x_milli=v->current_x_milli;p->last_y_milli=v->current_y_milli;p->position_seen=1; /* p의 마지막값 가로좌표 천분단위(last_x_milli): v->current_x_milli;p->last_y_milli=v->current_y_milli;p->position_seen=1 저장 */
    v->inside_building=0;
    (void)expansion_begin_work(w,v,b);
    if(p->cooldown || p->kills_today>=CORE_PEST_DAILY_LIMIT) { /* p->cooldown || p->kills_today>=CORE_PEST_DAILY_LIMIT 조건에 따라 분기함 */
        vil_set_intent(v,CORE_VS_WORKING,b,v->current_x_milli/1000,v->current_y_milli/1000,CORE_INTENT_HOLD);
        return 1; /* 1 반환 */
    }
    uint8_t *reachable=w->grid.scratch_mark;
    patrol_flood(w,b,v->current_x_milli/1000,v->current_y_milli/1000); /* patrol 영역탐색 처리에 patrol_flood 함수를 이용함 */
    PestRat *found=NULL;int best_priority=4,best_distance=INT32_MAX;
    for(int i=0;i<CORE_MAX_PESTS;i++) {
        PestRat *r=&w->pests.saved.rats[i];CorePestView *a=&r->view; /* r: 초기값으로 &w->pests.saved.rats[i];CorePestView *a=&r->view 이용 */
        int x=a->x_milli/1000,y=a->y_milli/1000;
        if(!a->alive || expansion_center_distance(b,x,y)>CORE_PEST_PATROL_RADIUS || !reachable[grid_index(&w->grid,x,y)])continue;
        int reserved=0;for(int j=0;j<w->pests.saved.worker_count;j++)if(w->pests.saved.workers[j].id!=v->id && w->pests.saved.workers[j].target_id==a->id)reserved=1; /* reserved: 초기값으로 0;for(int j=0;j<w->pests.saved.worker_count;j++)if(w->pests.saved.workers… 이용 */
        if(reserved)continue;
        int priority=2;
        for(int j=0;j<w->building_count;j++){ /* int j=0부터 j<w->building_count 동안 반복함 */
            const Building *near=w->buildings[j];if(near->state!=CORE_BSTATE_ACTIVE || expansion_center_distance(near,x,y)>6)continue;
            if(storage_type(near->type))priority=0;
            else if(priority && w->defs.buildings[near->type].resident_slots)priority=1; /* 앞 조건이 아니면 priority && w->defs.buildings[near->type].resident_slots 조건에 따라 분기함 */
        }
        int d=square_distance(v->current_x_milli/1000,v->current_y_milli/1000,x,y);
        if(priority<best_priority || (priority==best_priority && (d<best_distance || (d==best_distance && (!found || a->id<found->view.id))))) {found=r;best_priority=priority;best_distance=d;} /* priority<best_priority || (priority==best_priority && (d<best_distance || (d==best_distance && … 조건에 따라 분기함 */
    }
    if(found) {
        p->target_id=found->view.id; /* p의 목표식별자(target_id): found->view.id 저장 */
        int dx=found->view.x_milli-v->current_x_milli,dy=found->view.y_milli-v->current_y_milli;
        if((int64_t)dx*dx+(int64_t)dy*dy<=(int64_t)CORE_PEST_CAPTURE_RANGE_MILLI*CORE_PEST_CAPTURE_RANGE_MILLI) {
            vil_set_intent(v,CORE_VS_WORKING,b,v->current_x_milli/1000,v->current_y_milli/1000,CORE_INTENT_HOLD); /* 주민의 다음 이동·작업 의도를 설정함 */
            if(!p->action_tick){p->action_tick=w->clock.tick;return 1;}
            if(w->clock.tick<=p->action_tick)return 1;
            /* 코어의 두 번째 작업 프레임에서 한 번만 포획합니다. */
            release_rat(w,found,1);p->kills_today++;w->pests.saved.removed_today++;
            p->patrol_day=c->patrol_day=exp_day(w);p->last_capture_tick=w->clock.tick;
            int herbs=expansion_bank_have(w,CORE_RES_HERBS)>=1000; /* 약초(herbs): 초기값으로 expansion_bank_have(w,CORE_RES_HERBS)>=1000 이용 */
            p->cooldown=herbs?CORE_PEST_COOLDOWN_MINUTES:CORE_PEST_NO_HERB_COOLDOWN_MINUTES;c->kills_since_herb++;
            if(c->kills_since_herb==CORE_PEST_HERB_STEP){c->kills_since_herb=0;if(herbs)(void)expansion_bank_add(w,CORE_RES_HERBS,-1000,CORE_LEDGER_CONSUMPTION);}
            p->action_tick=0;buckets(w); /* p의 action 틱(action_tick): 0;buckets(w) 저장 */
        } else {p->action_tick=0;vil_set_intent(v,CORE_VS_GO_WORK,NULL,found->view.x_milli/1000,found->view.y_milli/1000,0);}
        return 1; /* 1 반환 */
    }
    p->target_id=p->action_tick=0;
    /* 쥐가 없을 때도 실제 도달 가능한 시가지 지점을 순찰합니다. */
    int target=grid_index(&w->grid,b->door_x,b->door_y),n=0;
    for(int y=exp_clamp(b->y-8,0,w->grid.height-1);y<b->y+b->h+8 && y<w->grid.height;y++)
        for(int x=exp_clamp(b->x-8,0,w->grid.width-1);x<b->x+b->w+8 && x<w->grid.width;x++) { /* int x=exp_clamp(b->x-8,0,w->grid.wi…부터 x<b->x+b->w+8 && x<w->grid.width 동안 반복함 */
            int q=grid_index(&w->grid,x,y);if(valid_cell(w,x,y) && reachable[q])w->expansion->queue[n++]=q;
        }
    if(n)target=w->expansion->queue[expansion_map_hash(w->seed,v->id,w->clock.tick/12)%(unsigned)n]; /* n 조건에 따라 분기함 */
    vil_set_intent(v,CORE_VS_GO_WORK,NULL,target%w->grid.width,target/w->grid.width,0);return 1;
}
int pests_hygiene(const CoreWorld *w,const void *resident) { /* pests 위생 관련 처리를 수행함 */
    const Villager *v=resident;int x,y;home(w,v,&x,&y);int rats=nearby(w,x,y,6),support=0;
    for(int i=0;i<w->pests.saved.center_count;i++) {
        const PestCenter *c=&w->pests.saved.centers[i];const Building *b=entity_find_building(w,c->id); /* c: 초기값으로 &w->pests.saved.centers[i];const Building *b=entity_find_building(w,c->id) 이용 */
        if(b && b->state==CORE_BSTATE_ACTIVE && c->previous_patrol_day==exp_day(w)-1 && expansion_center_distance(b,x,y)<=8)support++;
    }
    return -exp_clamp(rats/4,0,4)+exp_clamp(support,0,2); /* -exp_clamp(rats/4,0,4)+exp_clamp(support,0,2) 반환 */
}
CORE_API int32_t core_copy_pests(const CoreWorld *w,CorePestView *out,int32_t capacity,int32_t *written) { /* pests 처리를 복사함 */
    if(!w || !written || (!out && capacity>0))return CORE_ERR_NULL_ARG; /* !w || !written || (!out && capacity>0)이면 CORE_ERR_NULL_ARG 오류를 반환함 */
    if(capacity<0)return CORE_ERR_INVALID_ARG;
    int count=0;for(int i=0;i<CORE_MAX_PESTS;i++){const CorePestView *r=&w->pests.saved.rats[i].view;count+=r->alive || (r->animation_event && w->clock.tick-r->animation_event<2);}
    *written=count;if(capacity<count)return CORE_ERR_BUFFER_TOO_SMALL; /* 작성개수(written): count;if(capacity<count)return CORE_ERR_BUFFER_TOO_SMALL 저장 */
    count=0;for(int i=0;i<CORE_MAX_PESTS;i++){const CorePestView *r=&w->pests.saved.rats[i].view;if(r->alive || (r->animation_event && w->clock.tick-r->animation_event<2))out[count++]=*r;}return CORE_OK;
}
CORE_API int32_t core_get_pest_summary(const CoreWorld *w,CorePestSummaryView *out,int32_t size) { /* pest 요약 처리를 조회함 */
    if(!w || !out)return CORE_ERR_NULL_ARG;
    if(size<(int)sizeof(*out)){if(size>=(int)sizeof(int32_t))out->struct_size=sizeof(*out);return CORE_ERR_BUFFER_TOO_SMALL;}
    *out=(CorePestSummaryView){0};out->struct_size=sizeof(*out);out->total_rats=total(w);out->affected_rats=w->pests.saved.affected;out->density_percent=w->pests.saved.density; /* 출력값(out): (CorePestSummaryView){0};out->struct_size=sizeof(*out);out->total_rats=to… 저장 */
    out->plague_spread_permille=exp_clamp(450+3*out->density_percent,450,650);out->removed_today=w->pests.saved.removed_today;
    for(int i=0;i<w->building_count;i++){const Building *b=w->buildings[i];if(b->type==CORE_BLD_PEST_CONTROL && b->state!=CORE_BSTATE_RUINED){out->installed_pest_centers++;if(b->operating && b->state==CORE_BSTATE_ACTIVE)out->active_pest_centers++;}}
    for(int i=0;i<w->pests.saved.worker_count;i++)out->patrol_workers_today+=w->pests.saved.workers[i].patrol_day==exp_day(w); /* int i=0부터 i<w->pests.saved.worker_count 동안 반복함 */
    for(int i=0;i<CORE_MAX_PESTS;i++){const CorePestView *r=&w->pests.saved.rats[i].view;if(!r->alive)continue;for(int j=0;j<w->building_count;j++){const Building *b=w->buildings[j];if(storage_type(b->type) && expansion_center_distance(b,r->x_milli/1000,r->y_milli/1000)<=8){out->storage_rats++;break;}}}return CORE_OK;
}
CORE_API int32_t core_get_pest_worker(const CoreWorld *w,int32_t id,CorePestWorkerView *out,int32_t size) { /* pest 일꾼 처리를 조회함 */
    if(!w || !out)return CORE_ERR_NULL_ARG;
    if(size<(int)sizeof(*out)){if(size>=(int)sizeof(int32_t))out->struct_size=sizeof(*out);return CORE_ERR_BUFFER_TOO_SMALL;}
    for(int i=0;i<w->pests.saved.worker_count;i++){const PestWorker *p=&w->pests.saved.workers[i];if(p->id==id){*out=(CorePestWorkerView){sizeof(*out),id,p->center_id,p->target_id,p->action_tick!=0,p->cooldown,p->kills_today,p->action_tick,p->last_capture_tick};return CORE_OK;}}return CORE_ERR_NOT_FOUND; /* int i=0부터 i<w->pests.saved.worker_count 동안 반복함 */
}
void pests_save(FILE *f,const CoreWorld *w) { /* pests 처리를 저장함 */
    fputs("[pests]\nschema=1\n",f);const unsigned char *bytes=(const unsigned char*)&w->pests.saved; /* 문자열을 지정 스트림에 기록함 */
    for(int base=0;base<PEST_WORDS;base+=256){fprintf(f,"chunk=%d",base);for(int i=base;i<base+256 && i<PEST_WORDS;i++){int32_t n;memcpy(&n,bytes+(size_t)i*4,4);fprintf(f,",%d",n);}fputc('\n',f);}
}
int pests_load(CoreWorld *w,const char *key,const char *value) { /* pests 처리를 불러옴 */
    if(!strcmp(key,"schema"))return !strcmp(value,"1")?CORE_OK:CORE_ERR_VERSION;
    if(strcmp(key,"chunk"))return CORE_ERR_FORMAT;
    char *end;errno=0;long offset=strtol(value,&end,10);int expected=w->pests.loaded_words<0?0:w->pests.loaded_words; /* char *end;errno: 0;long offset=strtol(value,&end,10);int expected=w->pests.loaded_words<0?… 저장 */
    if(errno || end==value || offset!=expected || offset>=PEST_WORDS)return CORE_ERR_FORMAT;
    unsigned char *bytes=(unsigned char*)&w->pests.saved;
    for(int i=expected;i<expected+256 && i<PEST_WORDS;i++) { /* int i=expected부터 i<expected+256 && i<PEST_WORDS 동안 반복함 */
        if(*end!=',')return CORE_ERR_FORMAT;const char *start=end+1;errno=0;long long n=strtoll(start,&end,10);
        if(errno || start==end || n<INT32_MIN || n>INT32_MAX)return CORE_ERR_FORMAT;int32_t v=(int32_t)n;memcpy(bytes+(size_t)i*4,&v,4);w->pests.loaded_words=i+1; /* errno || start==end || n<INT32_MIN || n>INT32_MAX이면 CORE_ERR_FORMAT;int32_t v=(int32_t)n;memcpy(bytes+(size_t)i*4,&v,4);w->pests.loaded_words=i+1 오류를 반환함 */
    }
    if(*end)return CORE_ERR_FORMAT;return CORE_OK; /* *end이면 CORE_ERR_FORMAT;return CORE_OK 오류를 반환함 */
}
int pests_validate(const CoreWorld *w) { /* pests 처리를 검증함 */
    const PestSaved *s=&w->pests.saved;int bad=s->version!=1 || s->next_id<1 || s->density<0 || s->density>100 || s->affected<0 || s->affected>192; /* s: 초기값으로 &w->pests.saved;int bad=s->version!=1 || s->next_id<1 || s->density<0 || … 이용 */
    if(s->worker_count<0 || s->worker_count>PEST_WORKERS || s->center_count<0 || s->center_count>PEST_CENTERS)return bad+1;
    bad+=w->pests.loaded_words>=0 && w->pests.loaded_words!=PEST_WORDS;
    for(int i=0;i<CORE_MAX_PESTS;i++) { /* int i=0부터 i<CORE_MAX_PESTS 동안 반복함 */
        const PestRat *r=&s->rats[i];const CorePestView *v=&r->view;if(!v->id)continue;
        bad+=v->struct_size!=sizeof(*v) || v->kind!=39 || v->id<1 || v->id>=s->next_id || v->alive<0 || v->alive>1 || v->x_milli<0 || v->y_milli<0 || v->x_milli>=w->grid.width*1000 || v->y_milli>=w->grid.height*1000 || v->death_day-v->birth_day<18 || v->death_day-v->birth_day>30 || v->color_variant<0 || v->color_variant>2;
        for(int j=0;j<i;j++)bad+=s->rats[j].view.id==v->id; /* int j=0부터 j<i 동안 반복함 */
    }
    for(int i=0;i<w->pests.saved.worker_count;i++){const PestWorker *p=&s->workers[i];if(!p->id)continue;bad+=p->cooldown<0 || p->cooldown>60 || p->kills_today<0 || p->kills_today>CORE_PEST_DAILY_LIMIT || p->position_seen<0 || p->position_seen>1 || p->last_capture_tick<0 || p->last_capture_tick>w->clock.tick;
        if(p->position_seen)bad+=p->last_x_milli<0 || p->last_y_milli<0 || p->last_x_milli>=w->grid.width*1000 || p->last_y_milli>=w->grid.height*1000;if(p->target_id){int found=0;for(int j=0;j<CORE_MAX_PESTS;j++)found|=s->rats[j].view.alive && s->rats[j].view.id==p->target_id;bad+=!found;for(int j=0;j<i;j++)bad+=s->workers[j].target_id==p->target_id;}} /* p->position_seen 조건에 따라 분기함 */
    for(int i=0;i<w->pests.saved.center_count;i++)bad+=s->centers[i].kills_since_herb<0 || s->centers[i].kills_since_herb>=CORE_PEST_HERB_STEP;
    return bad; /* bad 반환 */
}
uint64_t pests_hash(const CoreWorld *w,uint64_t hash) { /* pests 해시 관련 처리를 수행함 */
    const unsigned char *bytes=(const unsigned char*)&w->pests.saved; /* 바이트수(bytes): 초기값으로 (const unsigned char*)&w->pests.saved 이용 */
    for(int i=0;i<PEST_WORDS;i++){uint32_t v;memcpy(&v,bytes+(size_t)i*4,4);for(int b=0;b<4;b++){hash^=(unsigned char)(v>>(8*b));hash*=UINT64_C(1099511628211);}}return hash;
}
