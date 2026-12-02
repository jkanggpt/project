/* 자연 광상 경로와 준비된 성채의 전투를 분리합니다. 출근/기초 물자는 통제한 시험 장면입니다. */
#include "expansion.h"
#include "population.h"
#include "placement.h" /* placement.h의 선언을 이용함 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h> /* string.h의 선언을 이용함 */
static World *create(int seed,int difficulty) { /* 생성 관련 처리를 수행함 */
    CoreNewGameParams p={0};World *w=NULL;p.seed=seed;p.difficulty=difficulty;
    strcpy(p.castle_name,"Production scenario");return core_create(&p,NULL,&w)==CORE_OK?w:NULL; /* 널 문자를 포함해 문자열을 복사함 */
}
static Building *facility(World *w,int type,int x,int y,int staff) { /* facility 함수의 처리 범위를 정의함 */
    Building *b=entity_add_building(w,type);if(!b)return NULL; /* 건물(b): 초기값으로 entity_add_building(w,type);if(!b)return NULL 이용 */
    const ExpansionBuildingSpec *s=expansion_spec(type);
    b->x=x;b->y=y;b->w=s->w;b->h=s->h;b->door_x=x+s->w/2;b->door_y=y+s->h;
    b->state=CORE_BSTATE_ACTIVE;b->hp=s->hp;b->operating=1;b->auto_assign=0;b->completed_day=1; /* b의 상태(state): CORE_BSTATE_ACTIVE;b->hp=s->hp;b->operating=1;b->auto_assign=0;b->complet… 저장 */
    if(staff)for(int shift=0;shift<2;shift++)for(int i=0;i<s->workers;i++) {
        Villager *v=population_create(w,b->door_x,b->door_y);if(!v)return NULL;
        v->flags|=CORE_VF_MANUAL;v->shift_kind=shift;v->needs.hunger=100;v->incoming=0; /* v의 표식(flags): CORE_VF_MANUAL;v->shift_kind=shift;v->needs.hunger=100;v->incoming=0 비트 표식을 합침 */
        if(entity_link_worker(b,v,s->workers*2)!=CORE_OK)return NULL;
        v->state=CORE_VS_WORKING;v->target=b;v->at_target=1;v->inside_building=b->id;
        v->current_x_milli=b->door_x*1000+500;v->current_y_milli=b->door_y*1000+500; /* v의 현재 가로좌표 천분단위(current_x_milli): b->door_x*1000+500;v->current_y_milli=b->door_y*1000+500 저장 */
    }
    return b; /* 건물(b) 반환 */
}
static int fight(World *w,int seed,int difficulty,int prepared,int additional) { /* fight 함수의 처리 범위를 정의함 */
    w->rank=4;world_refresh_keep_definitions(w);world_keep(w)->hp=4600; /* w의 등급(rank): 4;world_refresh_keep_definitions(w);world_keep(w)->hp=4600 저장 */
    if(prepared)for(int r=0;r<CORE_RES_COUNT;r++)if(r!=CORE_RES_GOLD_BAR && r!=CORE_RES_GOLD_ORE)w->bank.amount[r]=r==CORE_RES_GOLD?2000:200;
    if(prepared) {
        for(int y=w->keep_y-16;y<w->keep_y+17;y++)for(int x=w->keep_x-16;x<w->keep_x+17;x++) { /* int y=w->keep_y-16부터 y<w->keep_y+17 동안 반복함 */
            int p=grid_index(&w->grid,x,y);w->grid.terrain[p]=CORE_TERRAIN_GRASS;
            w->expansion->tiles[p].tree_kind=0; /* w->expansion->tiles[p].tree_kind: 0 저장 */
        }
        static const int dx[8]={-4,1,6,-4,6,-4,1,6},dy[8]={-4,-4,-4,1,1,6,6,6};
        for(int i=0;i<8;i++)if(!facility(w,i<6?CORE_BLD_CROSSBOW_TOWER:CORE_BLD_CANNON_TOWER,w->keep_x+dx[i],w->keep_y+dy[i],1))return -1; /* int i=0부터 i<8 동안 반복함 */
        static const int ex[12]={-10,-5,0,5,10,10,10,5,0,-5,-10,-10};
        static const int ey[12]={-10,-10,-10,-10,-5,0,5,10,10,10,5,0};
        for(int i=0;i<additional;i++)if(!facility(w,CORE_BLD_CROSSBOW_TOWER,w->keep_x+ex[i],w->keep_y+ey[i],1))return -1; /* int i=0부터 i<additional 동안 반복함 */
        int cx=w->keep_x+2,cy=w->keep_y+2;
        for(int y=cy-14;y<=cy+14;y++)for(int x=cx-14;x<=cx+14;x++)if(x==cx-14 || x==cx+14 || y==cy-14 || y==cy+14)
            if(!facility(w,(x==cx || y==cy)?CORE_BLD_GATE:CORE_BLD_WALL,x,y,0))return -1; /* !facility(w,(x==cx || y==cy)?CORE_BLD_GATE:CORE_BLD_WALL,x,y,0) 조건에 따라 분기함 */
        /* 승급에 필요한 여섯 연구와 같은 수의 방어 분야 연구를 갖춘 준비된 성채입니다. */
        for(int i=8;i<=13;i++)w->research.done|=UINT32_C(1)<<i;
        w->research.done_count=6;expansion_apply_research(w);
        expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    }
    w->clock.tick=228*144+72;battle_tick(w);
    if(prepared==2) { /* prepared==2 조건에 따라 분기함 */
        /* 전면 배치의 거리 조건을 분리 계측합니다. 편성·수치·사수·자원은 같습니다. */
        const CoreDragonRaidView *d=&w->battle.saved.dragon;
        int vx=d->x_milli-(w->keep_x+2)*1000,vy=d->y_milli-(w->keep_y+2)*1000;
        static const int depth[8]={-5,-5,-8,-8,-8,-11,-11,-11},side[8]={-4,4,-5,0,5,-5,0,5}; /* depth[8]: 배열·구조체 초기 항목을 지정함 */
        int n=0;for(int i=0;i<w->building_count && n<8;i++) {
            Building *b=w->buildings[i];if(b->type!=CORE_BLD_CROSSBOW_TOWER && b->type!=CORE_BLD_CANNON_TOWER)continue;
            int dx=abs(vx)>abs(vy)?(vx<0?depth[n]:-depth[n]):side[n]; /* 가로차이(dx): 초기값으로 abs(vx)>abs(vy)?(vx<0?depth[n]:-depth[n]):side[n] 이용 */
            int dy=abs(vx)>abs(vy)?side[n]:(vy<0?depth[n]:-depth[n]);
            b->x=w->keep_x+2+dx-b->w/2;b->y=w->keep_y+2+dy-b->h/2;
            b->door_x=b->x+b->w/2;b->door_y=b->y+b->h; /* b의 door 가로좌표(door_x): b->x+b->w/2;b->door_y=b->y+b->h 저장 */
            for(int j=0;j<b->worker_count;j++){b->workers[j]->current_x_milli=b->door_x*1000+500;b->workers[j]->current_y_milli=b->door_y*1000+500;}
            n++; /* n를 1 증가시킴 */
        }
        expansion_rebuild(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
    }
    int start=w->clock.tick,elapsed=0;
    while(w->battle.saved.dragon.state==CORE_DRAGON_ACTIVE && elapsed<10000) { /* w->battle.saved.dragon.state==CORE_DRAGON_ACTIVE && elapsed<10000인 동안 반복함 */
        if(prepared && world_keep(w)->hp<1840) {int reason=0;(void)core_repair(w,world_keep(w)->id,&reason);}
        for(int i=0;i<w->building_count;i++) {
            Building *b=w->buildings[i];if(b->type!=CORE_BLD_KEEP && !core_building_can_hit_air(b->type))continue; /* 건물(b): 초기값으로 w->buildings[i];if(b->type!=CORE_BLD_KEEP && !core_building_can_hit_air(b… 이용 */
            int rc=core_battle_attack(w,CORE_BATTLE_BUILDING,b->id,CORE_BATTLE_DRAGON,CORE_DRAGON_ENTITY_ID);
            if(rc!=CORE_OK)for(int j=0;j<CORE_MAX_WYVERNS;j++)if(w->battle.saved.wyverns[j].alive)
                (void)core_battle_attack(w,CORE_BATTLE_BUILDING,b->id,CORE_BATTLE_WYVERN,w->battle.saved.wyverns[j].id); /* 공격력 처리에 core_battle_attack 함수를 이용함 */
        }
        (void)core_battle_advance(w,1000);elapsed++;
        if(elapsed%10==0){w->clock.tick=start+elapsed/10;battle_tick(w);} /* elapsed%10==0 조건에 따라 분기함 */
    }
    CoreDragonRaidView *d=&w->battle.saved.dragon;int won=d->state==CORE_DRAGON_DEFEATED;
    printf("raid,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",difficulty,seed,prepared,won,world_keep(w)->hp*100/4600,d->hp,d->phase,elapsed,d->landings_total); /* 콘솔에 서식 문자열을 출력함 */
    for(int i=0;i<w->building_count;i++) {
        Building *b=w->buildings[i];if(b->type!=CORE_BLD_KEEP && !core_building_can_hit_air(b->type))continue;
        fprintf(stderr,"defense,difficulty=%d,seed=%d,additional=%d,id=%d,type=%d,hp=%d,shots=%d,staff=%d,present=%d\n",difficulty,seed,additional,b->id,b->type,b->hp,b->shots,b->worker_count,expansion_working_count(w,b)); /* 지정 스트림에 서식 문자열을 기록함 */
    }
    return won; /* won 반환 */
}
static int raid(int seed,int difficulty,int prepared) { /* 습격 관련 처리를 수행함 */
    World *w=create(seed,difficulty);if(!w)return -1; /* 월드(w): 초기값으로 create(seed,difficulty);if(!w)return -1 이용 */
    int won=fight(w,seed,difficulty,prepared,0);core_destroy(w);return won;
}
static int64_t gold_stock(const World *w){int64_t n=0;for(int i=0;i<w->expansion->cells;i++)if(w->expansion->tiles[i].ore_kind==CORE_RES_GOLD_ORE)n+=w->expansion->tiles[i].ore_milli;return n;} /* 금화 재고 관련 처리를 수행함 */
static int natural_gold(int seed) { /* natural 금화 관련 처리를 수행함 */
    World *w=create(seed,CORE_DIFF_NORMAL);if(!w)return 0;
    int at=-1;int64_t best=0;for(int i=0;i<w->expansion->cells;i++) { /* at: 초기값으로 -1;int64_t best=0;for(int i=0;i<w->expansion->cells;i++) { 이용 */
        int x=i%w->grid.width,y=i/w->grid.width;
        if(w->expansion->tiles[i].ore_kind!=CORE_RES_GOLD_ORE || x<=10 || y<=10 || x>=w->grid.width-12 || y>=w->grid.height-12 || exp_dist(x,y,w->keep_x,w->keep_y)<=10)continue;
        Building candidate={0};candidate.x=x;candidate.y=y;candidate.w=candidate.h=2;int64_t stock=0; /* 건물(candidate): 배열·구조체 초기 항목을 지정함 */
        for(int yy=y-7;yy<y+9;yy++)for(int xx=x-7;xx<x+9;xx++)if(expansion_center_distance(&candidate,xx,yy)<=7) {
            const CoreExpansionTileView *t=&w->expansion->tiles[grid_index(&w->grid,xx,yy)];
            if(t->ore_kind==CORE_RES_GOLD_ORE)stock+=t->ore_milli; /* t->ore_kind==CORE_RES_GOLD_ORE 조건에 따라 분기함 */
        }
        if(stock>best){best=stock;at=i;} /* stock>best 조건에 따라 분기함 */
    }
    if(at<0){printf("gold,1,%d,no_deposit\n",seed);core_destroy(w);return 0;}
    w->rank=3;world_refresh_keep_definitions(w);world_keep(w)->hp=3400; /* w의 등급(rank): 3;world_refresh_keep_definitions(w);world_keep(w)->hp=3400 저장 */
    Building *mine=facility(w,CORE_BLD_MANA_MINE,at%w->grid.width,at/w->grid.width,0);
    Building *smelter=facility(w,CORE_BLD_SMELTER,w->keep_x+20,w->keep_y+20,0);if(!mine || !smelter){core_destroy(w);return 0;}
    smelter->mode=1;w->bank.amount[CORE_RES_GOLD_ORE]=w->bank.amount[CORE_RES_GOLD_BAR]=0; /* smelter의 모드(mode): 1;w->bank.amount[CORE_RES_GOLD_ORE]=w->bank.amount[CORE_RES_GOLD_BAR]=0 저장 */
    w->bank.amount[CORE_RES_COAL]=200;w->bank.amount[CORE_RES_GOLD]=10000;
    int64_t before=gold_stock(w);int day=0;
    while(day<80 && expansion_bank_have(w,CORE_RES_GOLD_BAR)<10000) { /* day<80 && expansion_bank_have(w,CORE_RES_GOLD_BAR)<10000인 동안 반복함 */
        w->clock.tick=(100+day++)*144;expansion_production_roll(w);
        Building *b[2]={mine,smelter};
        for(int i=0;i<2;i++){int n=expansion_spec(b[i]->type)->workers;b[i]->daily_work_milli=b[i]->actual_work_milli=n*540000;w->expansion->distance[grid_index(&w->grid,b[i]->door_x,b[i]->door_y)]=0;} /* int i=0부터 i<2 동안 반복함 */
        expansion_daily(w);
    }
    int64_t mined=before-gold_stock(w);int bars=expansion_bank_have(w,CORE_RES_GOLD_BAR); /* mined: 초기값으로 before-gold_stock(w);int bars=expansion_bank_have(w,CORE_RES_GOLD_BAR) 이용 */
    printf("gold,1,%d,%d,%lld,%d,%d,%d,%d\n",seed,day,(long long)mined,bars,at%w->grid.width,at/w->grid.width,w->ledger.today[CORE_RES_GOLD_BAR][CORE_LEDGER_PRODUCTION]);
    int ok=mined>=20000 && bars>=10000;
    if(ok && seed==1) { /* ok && seed==1 조건에 따라 분기함 */
        /* 성장 봇과 구별한 통제 영지: 금괴/심장은 주입하지 않고 실제 채굴·전투로 획득합니다. */
        int won=fight(w,seed,CORE_DIFF_NORMAL,1,12),reason=0;
        if(won==1) {
            (void)facility(w,CORE_BLD_GARRISON,w->keep_x-9,w->keep_y+3,0); /* facility 함수를 호출함 */
            while(w->villager_count<100)if(!population_create(w,w->keep_x+1,w->keep_y+1))break;
            for(int i=0;i<w->villager_count;i++) {
                Villager *v=w->villagers[i];v->happiness=100;v->incoming=0;v->contract_end_tick=0; /* 주민(v): 초기값으로 w->villagers[i];v->happiness=100;v->incoming=0;v->contract_end_tick=0 이용 */
                v->current_x_milli=(w->keep_x+1)*1000+500;v->current_y_milli=(w->keep_y+1)*1000+500;
            }
            int housed=0,hx=w->keep_x-35,hy=w->keep_y; /* housed: 초기값으로 0,hx=w->keep_x-35,hy=w->keep_y 이용 */
            for(int y=hy-13;y<=hy+13;y++)for(int x=hx-13;x<=hx+13;x++) {
                int p=grid_index(&w->grid,x,y);w->grid.terrain[p]=CORE_TERRAIN_GRASS;w->expansion->tiles[p].tree_kind=0;
                if(x==hx-13 || x==hx+13 || y==hy-13 || y==hy+13) /* x==hx-13 || x==hx+13 || y==hy-13 || y==hy+13 조건에 따라 분기함 */
                    (void)facility(w,x==hx+13 && y==hy?CORE_BLD_GATE:CORE_BLD_WALL,x,y,0);
            }
            for(int n=0;n<7;n++) { /* int n=0부터 n<7 동안 반복함 */
                Building *home=facility(w,CORE_BLD_GREAT_MANOR,hx-10+n%3*7,hy-10+n/3*6,0);if(!home)continue;
                for(int i=0;i<15 && housed<w->villager_count;i++,housed++)(void)entity_link_resident(home,w->villagers[housed],15); /* int i=0부터 i<15 && housed<w->villager_count 동안 반복함 */
            }
            expansion_rebuild(w);
            for(int y=w->keep_y-11;y<w->keep_y+16;y++)for(int x=w->keep_x-11;x<w->keep_x+16;x++) { /* int y=w->keep_y-11부터 y<w->keep_y+16 동안 반복함 */
                int p=grid_index(&w->grid,x,y);if(!w->grid.occupant[p] || w->grid.door_count[p])w->grid.road[p]=1;
            }
            Building *well=facility(w,CORE_BLD_WELL,5,5,0); /* 건물(well): 초기값으로 facility 반환값 이용 */
            Building *services[2]={mine,well};
            for(int n=0;n<2;n++)if(services[n]) {
                int cx=w->keep_x+2,cy=w->keep_y+2; /* cx: 초기값으로 w->keep_x+2,cy=w->keep_y+2 이용 */
                int x=n?cx:cx+14,y=n?cy-14:cy;
                int tx=services[n]->door_x,ty=services[n]->door_y;
                for(int pass=0;pass<2;pass++) { /* int pass=0부터 pass<2 동안 반복함 */
                    int horizontal=n?pass:!pass;
                    while((horizontal?x:y)!=(horizontal?tx:ty)) {
                        int p=grid_index(&w->grid,x,y);w->grid.road[p]=w->grid.terrain[p]==CORE_TERRAIN_WATER?3:1; /* 새 게임 설정(p): 초기값으로 grid_index(&w->grid,x,y);w->grid.road[p]=w->grid.terrain[p]==CORE_TERRAIN… 이용 */
                        if(horizontal)x+=tx>x?1:-1;else y+=ty>y?1:-1; /* horizontal 조건에 따라 분기함 */
                    }
                }
                w->grid.road[grid_index(&w->grid,x,y)]=1; /* w->grid.road[grid_index(&w->grid,x,y)]: 1 저장 */
            }
            expansion_rebuild(w);
            int rc=core_rank_up(w,&reason); /* rc: 초기값으로 core_rank_up 반환값 이용 */
            if(rc==CORE_OK)for(int i=0;i<144;i++)expansion_promotion_tick(w);
            int continued=rc==CORE_OK && w->rank==5 && w->outcome==CORE_OUTCOME_WON && core_tick(w,1)==CORE_OK;
            printf("route,seed=%d,heart=%d,bars=%d,rank=%d,outcome=%d,promotion=%d,reason=%d,continued=%d,roads=%d,area=%d,protected=%d\n",seed,w->battle.saved.dragon.heart_owned,w->bank.amount[CORE_RES_GOLD_BAR],w->rank,w->outcome,rc,reason,continued,w->expansion->effective_roads,w->expansion->protected_area,w->expansion->protected_population); /* 콘솔에 서식 문자열을 출력함 */
            if(!continued)ok=0;
        } else {printf("route,seed=%d,combat_failed=%d\n",seed,won);ok=0;} /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    }
    core_destroy(w);return ok; /* 월드와 소유 메모리를 해제함 */
}
int main(int argc,char **argv) { /* main 함수의 처리 범위를 정의함 */
    if(argc==2 && !strcmp(argv[1],"--route-only"))return natural_gold(1)?0:1; /* argc==2 && !strcmp(argv[1],"--route-only") 조건에 따라 분기함 */
    if(argc==2 && !strcmp(argv[1],"--front-only")) {
        int wins=0,errors=0;for(int seed=1;seed<=20;seed++){int rc=raid(seed,CORE_DIFF_NORMAL,2);wins+=rc>0;errors+=rc<0;}
        printf("SUMMARY normal_front_wins=%d/20 errors=%d\n",wins,errors);return errors?1:0; /* 콘솔에 서식 문자열을 출력함 */
    }
    if(argc!=1)return 2;
    puts("case,difficulty,seed,prepared_or_days,won_or_gold_milli,keep_pct_or_bars_milli,dragon_hp_or_x,phase_or_y,minutes_or_production,landings"); /* 문자열과 줄바꿈을 콘솔에 출력함 */
    int errors=0,wins=0;for(int d=0;d<3;d++)for(int seed=1;seed<=(d==1?20:10);seed++){int rc=raid(seed,d,1);errors+=rc<0;if(d==1)wins+=rc>0;}
    for(int seed=1;seed<=10;seed++)errors+=raid(seed,1,0)<0;
    int routes=0;for(int seed=1;seed<=5;seed++)routes+=natural_gold(seed); /* routes: 초기값으로 0;for(int seed=1;seed<=5;seed++)routes+=natural_gold(seed) 이용 */
    printf("SUMMARY normal_prepared_wins=%d/20 natural_gold_routes=%d/5 errors=%d\n",wins,routes,errors);
    return errors || routes!=5; /* errors || routes!=5 반환 */
}
