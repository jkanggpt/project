/* 1.3.1의 수치 계약보다 상태 전이·물리 도달·저장 재개를 중심으로 검증합니다. */
#include "fixtures/town.h"
#include "platform.h"
#include "save.h" /* save.h의 선언을 이용함 */
#include <math.h>
#include <string.h>

/* 변경된 건설 규격과 미술관 직원 연결 정원을 함께 확인함 */
void test_building_size_staff_update(void) { /* test_building_size_staff_update의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(814);CHECK(w);
    while(w->villager_count<5)CHECK(population_create(w,w->keep_x,w->keep_y+5)); /* 검사 직원 수를 확보함 */
    CHECK_EQ(w->defs.buildings[CORE_BLD_MINE].w,2);
    CHECK_EQ(w->defs.buildings[CORE_BLD_MINE].h,3); /* 일반 광산은 기본 2×3 이용 */
    CHECK_EQ(w->defs.buildings[CORE_BLD_MANA_MINE].w,3);
    CHECK_EQ(w->defs.buildings[CORE_BLD_MANA_MINE].h,3);
    Building *b=fx_content_content_facility(w,CORE_BLD_ART_MUSEUM,20,20);CHECK(b); /* 건물(b): 초기값으로 fx_content_content_facility 반환값 이용 */
    CHECK_EQ(w->defs.buildings[b->type].worker_slots,4); /* 미술관은 4명까지 직원 연결을 허용함 */
    for(int i=0;i<4;i++) { /* 이전 자동 일터를 해제한 뒤 네 명을 연결함 */
        entity_unlink_worker(w->villagers[i]);
        CHECK_EQ(entity_link_worker(b,w->villagers[i],4),CORE_OK); /* entity_link_worker(b,w->villagers[i],4)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
    }
    CHECK_EQ(b->worker_count,4);
    CHECK(entity_link_worker(b,w->villagers[4],4)!=CORE_OK); /* 다섯 번째 직원은 거부함 */
    core_destroy(w);
}

/* 이전 광산은 네 방향 모두 입구·도로·직원을 보존하며 이관함 */
void test_mine_footprint_load(void) { /* test_mine_footprint_load의 회귀 검증 절차를 정의함 */
    for(int type=CORE_BLD_MINE,kind=0;kind<2;kind++,type=CORE_BLD_MANA_MINE)
        for(int rot=0;rot<4;rot++)for(int blocked=0;blocked<2;blocked++) { /* int rot=0부터 rot<4 동안 반복함 */
            World *w=fx_town_world(815),*loaded=NULL,*again=NULL;CHECK(w);
            for(int y=14;y<28;y++)for(int x=14;x<28;x++)fx_town_ground(w,x,y);
            Building *b=fx_content_content_facility(w,type,20,20);CHECK(b); /* 건물(b): 초기값으로 fx_content_content_facility 반환값 이용 */
            b->w=b->h=2;b->rotation=rot; /* 저장 당시의 2×2 점유를 재현함 */
            b->door_x=rot==1?22:rot==3?19:21;
            b->door_y=rot==0?22:rot==2?19:21;
            fx_town_road(w,b->door_x,b->door_y); /* town 도로 처리에 fx_town_road 함수를 이용함 */
            int nw=rot&1?w->defs.buildings[type].h:w->defs.buildings[type].w;
            int nh=rot&1?w->defs.buildings[type].w:w->defs.buildings[type].h;
            int nx=b->door_x-nw/2,ny=b->door_y-nh; /* 같은 입구의 새 좌상단을 계산함 */
            if(rot==1){nx=b->door_x-nw;ny=b->door_y-nh/2;}
            if(rot==2)ny=b->door_y+1;
            if(rot==3){nx=b->door_x+1;ny=b->door_y-nh/2;} /* rot==3 조건에 따라 분기함 */
            int block_x=nx,block_y=ny; /* 확장에 추가되는 한 칸을 찾음 */
            for(int y=ny;y<ny+nh;y++)for(int x=nx;x<nx+nw;x++)
                if(x<20 || x>=22 || y<20 || y>=22){block_x=x;block_y=y;}
            if(blocked)fx_town_road(w,block_x,block_y); /* blocked 조건에 따라 분기함 */
            expansion_rebuild(w);int id=b->id,dx=b->door_x,dy=b->door_y;
            char path[128];snprintf(path,sizeof(path),"mine_resize_%d_%d_%d.sav",kind,rot,blocked);
            CHECK_EQ(core_save(w,path),CORE_OK); /* 정상적인 이전 규격 저장을 생성함 */
            CHECK_EQ(core_load(path,NULL,&loaded,NULL),CORE_OK);
            Building *after=entity_find_building(loaded,id);CHECK(after);
            CHECK_EQ(after->door_x,dx);CHECK_EQ(after->door_y,dy); /* after의 door 가로좌표(door_x)의 기대값 dx);CHECK_EQ(after->door_y 일치 여부를 검사함 */
            CHECK_EQ(after->w,blocked?2:nw);CHECK_EQ(after->h,blocked?2:nh);
            CHECK_EQ(loaded->grid.road[grid_index(&loaded->grid,dx,dy)],1); /* 입구 도로 보존 */
            if(blocked)CHECK_EQ(loaded->grid.road[grid_index(&loaded->grid,block_x,block_y)],1);
            CHECK_EQ(core_validate(loaded),0);
            CHECK_EQ(core_save(loaded,path),CORE_OK); /* 재저장·재로딩의 멱등성을 확인함 */
            CHECK_EQ(core_load(path,NULL,&again,NULL),CORE_OK);
            CHECK_EQ(world_state_hash(loaded),world_state_hash(again));
            core_destroy(again);core_destroy(loaded);core_destroy(w);remove(path); /* 월드와 소유 메모리를 해제함 */
        }
}
static World *boss(void) { /* boss 함수의 처리 범위를 정의함 */
    World *w=fx_town_world(13131);if(!w)return NULL;
    w->rank=4;world_keep(w)->hp=4600;w->clock.tick=228*144+72;
    battle_tick(w);return w; /* 고룡·와이번·전투 효과의 실제 시간을 진행함 */
}
static void minutes(World *w,int n) { /* 게임분 관련 처리를 수행함 */
    for(int i=0;i<n;i++){ /* int i=0부터 i<n 동안 반복함 */
        (void)core_battle_advance(w,1000);
        if(w->battle.saved.advance_credit_milli>=10000){w->clock.tick++;battle_tick(w);} /* w->battle.saved.advance_credit_milli>=10000 조건에 따라 분기함 */
    }
}
static void rat(World *w,int i,int x,int y) { /* rat 함수의 처리 범위를 정의함 */
    PestRat *r=&w->pests.saved.rats[i];memset(r,0,sizeof(*r));
    r->view=(CorePestView){sizeof(CorePestView),i+1,39,1,x*1000+500,y*1000+500,1,30,0,0,0,1,0};
    r->target_x=x;r->target_y=y;w->pests.saved.next_id=i+2; /* r의 목표가로좌표(target_x): x;r->target_y=y;w->pests.saved.next_id=i+2 저장 */
}
static void setup_ground(World *w) { /* setup 지상 관련 처리를 수행함 */
    CoreDragonRaidView *d=&w->battle.saved.dragon; /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon 이용 */
    d->arrived=d->has_been_spotted=1;d->air_state=CORE_DRAGON_GROUNDED;d->speed_milli=450;
    d->deceleration_elapsed_milli=20000;d->landing_until_milli=80000;d->next_landing_milli=260000;
    d->x_milli=(w->keep_x+7)*1000;d->y_milli=(w->keep_y+7)*1000; /* d의 가로좌표천분값(x_milli): (w->keep_x+7)*1000;d->y_milli=(w->keep_y+7)*1000 저장 */
    d->ground_next_x=d->x_milli/1000-1;d->ground_next_y=d->y_milli/1000-1;
}
static void settlement_case(int test) { /* settlement_case 함수의 처리 범위를 정의함 */
    if(test<6) {
        World *w=fx_town_world(13131);CHECK(w);int kind=73+test/2;
        CoreExpansionBuildingInfo info;CHECK_EQ(core_expansion_building_info(kind,&info),CORE_OK); /* 정보(info) 저장 공간을 선언함 */
        CHECK_EQ(info.hp,((int[]){720,560,340}[kind-73]));
        CHECK_EQ(info.rank,((int[]){4,4,2}[kind-73]));
        CHECK_EQ(info.workers,((int[]){0,4,2}[kind-73])); /* info의 직원정원(workers)의 기대값 ((int[]){0,4,2}[kind-73]) 일치 여부를 검사함 */
        CHECK_EQ(info.residents,kind==73?15:0);
        CHECK_EQ(info.cost[CORE_RES_GOLD],((int[]){210,170,75}[kind-73]));
        Building *b=fx_town_building(w,kind,0);CHECK(b); /* 건물(b): 초기값으로 fx_town_building 반환값 이용 */
        b->rotation=test%2;b->w=test%2?info.h:info.w;b->h=test%2?info.w:info.h;
        placement_rebuild_layers(w);expansion_water_bodies(w);CHECK_EQ(core_validate(w),0);
        CoreBuildingView view[8];int n=0;CHECK_EQ(core_copy_buildings(w,view,8,&n),CORE_OK); /* CoreBuildingView view[8];int n: 0;CHECK_EQ(core_copy_buildings(w,view,8,&n),CORE_OK) 저장 */
        CHECK_EQ(b->w,kind==73?(test%2?3:6):kind==74?3:2);
        char save[64],bak[80];snprintf(save,sizeof(save),"settlement_build_%d.sav",test);snprintf(bak,sizeof(bak),"%s.bak",save);
        CHECK_EQ(core_save(w,save),CORE_OK);World *copy=NULL;int line=0; /* core_save(w,save)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        CHECK_EQ(core_load(save,NULL,&copy,&line),CORE_OK);
CHECK_EQ(world_state_hash(w),world_state_hash(copy));core_destroy(copy);core_destroy(w);
        remove(save);remove(bak);return; /* 지정 경로의 파일을 제거함 */
    }
    if(test<14) {
        const int kinds[8]={32,35,33,36,11,12,34,37},ranks[8]={1,1,2,2,3,3,4,4},hps[8]={90,110,180,250,360,430,700,800}; /* kinds[8]: 배열·구조체 초기 항목을 지정함 */
        const int costs[8][15]={{0,0,0,0,0,0,1},{2,0,0,0,0,0,3},{1,0,0,0,1,0,1},{4,0,0,0,4,0,2},{1,0,0,1,3},{8,0,0,3,7,0,0,0,0,0,0,1},{3,0,0,0,4,0,0,0,0,0,0,2},{16,0,0,3,10,0,0,0,0,0,0,6}};
        int i=test-6;CoreExpansionBuildingInfo v;core_expansion_building_info(kinds[i],&v);
        CHECK_EQ(v.rank,ranks[i]);CHECK_EQ(v.hp,hps[i]);CHECK_EQ(v.w,1);CHECK_EQ(v.h,1); /* v의 등급(rank)의 기대값 ranks[i]);CHECK_EQ(v.hp 일치 여부를 검사함 */
        CHECK(!memcmp(v.cost,costs[i],sizeof(v.cost)));return;
    }
    if(test>=14 && test<=23) { /* test>=14 && test<=23 조건에 따라 분기함 */
        World *w=boss();CHECK(w);CoreDragonRaidView *d=&w->battle.saved.dragon;
        if(test==14){CHECK_EQ(d->speed_milli,2400);int x=d->x_milli,y=d->y_milli;minutes(w,10);CHECK_EQ(abs(d->x_milli-x)+abs(d->y_milli-y),2400);}
        if(test==15){int p=grid_index(&w->grid,d->x_milli/1000,d->y_milli/1000);w->expansion->visible[p]=1;minutes(w,1);CHECK(d->has_been_spotted);minutes(w,19);CHECK_EQ(d->speed_milli,450);memset(w->expansion->visible,0,(size_t)w->expansion->cells);minutes(w,1);CHECK_EQ(d->speed_milli,450);} /* test==15 조건에 따라 분기함 */
        if(test==16){int p=grid_index(&w->grid,d->x_milli/1000,d->y_milli/1000);w->expansion->visible[p]=0;w->expansion->tiles[p].explored=1;minutes(w,1);CHECK(!d->has_been_spotted);}
        if(test==17){int p=grid_index(&w->grid,d->x_milli/1000,d->y_milli/1000);w->expansion->visible[p]=1;minutes(w,10);CHECK_EQ(d->speed_milli,1425);}
        if(test==18){d->x_milli=w->keep_x*1000+4000;d->y_milli=w->keep_y*1000+500;CHECK_EQ(core_battle_dragon_targetable(w,1,world_keep(w)->id),1);int hp=d->hp;CHECK_EQ(core_battle_attack(w,1,world_keep(w)->id,1,CORE_DRAGON_ENTITY_ID),CORE_OK);minutes(w,5);CHECK(d->hp<hp);} /* test==18 조건에 따라 분기함 */
        if(test==19 || test==20){Building *b=fx_town_building(w,CORE_BLD_BARRACKS,0);CHECK(b);Villager *v=w->villagers[0];fx_town_worker(w,b,v);v->inside_building=0;v->mission_target=b->id;v->mission=CORE_MISSION_NONE;d->x_milli=v->current_x_milli;d->y_milli=v->current_y_milli;
            CHECK_EQ(core_battle_attack(w,2,v->id,1,CORE_DRAGON_ENTITY_ID),CORE_ERR_REJECTED);
            if(test==20){setup_ground(w);d->x_milli=v->current_x_milli;d->y_milli=v->current_y_milli;CHECK_EQ(core_battle_attack(w,2,v->id,1,CORE_DRAGON_ENTITY_ID),CORE_OK);d->air_state=CORE_DRAGON_ASCENDING;d->landing_until_milli=20000;int hp=d->hp;minutes(w,3);CHECK_EQ(d->hp,hp);}} /* test==20 조건에 따라 분기함 */
        if(test==21){d->arrived=d->has_been_spotted=1;d->air_state=CORE_DRAGON_FLY_SLOW;d->next_landing_milli=0;for(int i=0;i<w->expansion->cells;i++)w->grid.cost[i]=0;minutes(w,1);CHECK_EQ(d->air_state,CORE_DRAGON_FLY_SLOW);CHECK_EQ(d->next_landing_milli,30000);}
        if(test==22){setup_ground(w);minutes(w,79);CHECK_EQ(d->air_state,CORE_DRAGON_GROUNDED);minutes(w,1);CHECK_EQ(d->air_state,CORE_DRAGON_ASCENDING);minutes(w,20);CHECK_EQ(d->air_state,CORE_DRAGON_FLY_SLOW);}
        if(test==23){setup_ground(w);d->landing_elapsed_milli=30000;d->landings_total=1;d->landing_started_milli=d->elapsed_milli;int until=d->landing_until_milli;battle_damage_dragon(w,2200);CHECK_EQ(d->landing_until_milli,until);CHECK_EQ(d->next_landing_milli,460000);} /* test==23 조건에 따라 분기함 */
        core_destroy(w);return;
    }
    if(test>=24 && test<=28) { /* test>=24 && test<=28 조건에 따라 분기함 */
        World *w=fx_town_world(13131);CHECK(w);Villager *v=w->villagers[0];int n=(test-24)*4;
        for(int i=0;i<n;i++)rat(w,i,w->keep_x+4,w->keep_y);
        pests_tick(w);CHECK_EQ(pests_hygiene(w,v),-(test-24));core_destroy(w);return; /* pests 처리를 틱 처리를 수행함 (pests_tick) */
    }
    if(test==29){World *w=fx_town_world(13131);CHECK(w);for(int i=0;i<16;i++)rat(w,i,w->keep_x+4,w->keep_y);pests_tick(w);pests_daily(w);CorePestSummaryView s;CHECK_EQ(core_get_pest_summary(w,&s,sizeof(s)),CORE_OK);CHECK_EQ(s.density_percent,100);CHECK_EQ(s.plague_spread_permille,650);CHECK_EQ(s.total_rats,16);core_destroy(w);return;}
    if(test==30 || test==31) { /* test==30 || test==31 조건에 따라 분기함 */
        World *w=fx_town_world(13131);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_GRANARY,0);CHECK(b);b->operating=1;
        if(test==30){int spawned=0;for(int i=0;i<1000;i++){memset(w->pests.saved.rats,0,sizeof(w->pests.saved.rats));w->pests.saved.next_id=1;w->clock.tick=i*36;pests_tick(w);for(int j=0;j<192;j++)spawned+=w->pests.saved.rats[j].view.alive;}CHECK(spawned>=600 && spawned<=700);}
        else {for(int i=0;i<192;i++)rat(w,i,b->x-1,b->y);w->clock.tick=144*5;pests_tick(w);CorePestView rats[192];int n=0;CHECK_EQ(core_copy_pests(w,rats,192,&n),CORE_OK);CHECK_EQ(n,192);} /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        CHECK_EQ(core_expansion_animal_class(39),3);for(int b0=0;b0<10;b0++)for(int cold=0;cold<2;cold++)CHECK_EQ(core_expansion_animal_weight(39,b0,cold),0);core_destroy(w);return;
    }
    if(test==32 || test==33) { /* test==32 || test==33 조건에 따라 분기함 */
        World *w=fx_town_world(13131);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_PEST_CONTROL,0);CHECK(b);b->operating=1;
        for(int j=0;j<2;j++){Villager *v=w->villagers[j];fx_town_worker(w,b,v);v->inside_building=0;v->mission_target=b->id;v->mission=CORE_MISSION_NONE;}
        for(int i=0;i<2;i++){fx_town_ground(w,b->door_x+i,b->door_y+1);rat(w,i,b->door_x+i,b->door_y+1);}pests_tick(w); /* int i=0부터 i<2 동안 반복함 */
        w->pests.saved.rats[0].view.x_milli=b->door_x*1000+500;
        w->pests.saved.rats[0].view.y_milli=(b->door_y+1)*1000+500;
        if(test==32){CHECK(pests_duty(w,w->villagers[0],b));CHECK(pests_duty(w,w->villagers[1],b));CHECK(w->pests.saved.workers[0].target_id!=w->pests.saved.workers[1].target_id);} /* test==32 조건에 따라 분기함 */
        else {w->bank.amount[CORE_RES_HERBS]=0;CHECK(pests_duty(w,w->villagers[0],b));w->clock.tick++;CHECK(pests_duty(w,w->villagers[0],b));CHECK_EQ(w->pests.saved.workers[0].cooldown,60);CHECK_EQ(w->pests.saved.workers[0].kills_today,1);CHECK_EQ(w->pests.saved.removed_today,1);CHECK_EQ(w->stats.enemies_killed,0);}
        core_destroy(w);return; /* 월드와 소유 메모리를 해제함 */
    }
    if(test==34){World *w=boss();CHECK(w);setup_ground(w);w->battle.saved.dragon.landing_elapsed_milli=35000;for(int i=0;i<192;i++)rat(w,i,w->keep_x+4+i%3,w->keep_y);CHECK_EQ(core_save(w,"settlement_pests.sav"),CORE_OK);World *copy=NULL;int line=0;CHECK_EQ(core_load("settlement_pests.sav",NULL,&copy,&line),CORE_OK);CHECK_EQ(world_state_hash(w),world_state_hash(copy));minutes(w,10);minutes(copy,10);CHECK_EQ(world_state_hash(w),world_state_hash(copy));core_destroy(copy);core_destroy(w);remove("settlement_pests.sav");remove("settlement_pests.sav.bak");return;}
    if(test==35){const char *source=CASTLE_SOURCE_DIR "/tests/fixtures/v16/settlement.sav";const char *path="migration_v16.sav";CHECK_EQ(platform_copy_file(source,path),0);World *copy=NULL;int line=0;CHECK_EQ(core_load(path,NULL,&copy,&line),CORE_OK);CHECK(copy);CHECK_EQ(save_peek_version(path),18);CHECK_EQ(save_peek_version("migration_v16.sav.v16.bak"),16);CHECK_EQ(copy->pests.saved.next_id,1);CHECK_EQ(copy->pests.saved.version,1);CHECK(!copy->battle.saved.dragon.has_been_spotted);CHECK_EQ(core_validate(copy),0);core_destroy(copy);remove(path);remove("migration_v16.sav.bak");remove("migration_v16.sav.v16.bak");return;} /* test==35 조건에 따라 분기함 */
}

void test_settlement_00(void) { settlement_case(0); } /* test_settlement_00의 회귀 검증 절차를 정의함 */
void test_settlement_01(void) { settlement_case(1); } /* test_settlement_01의 회귀 검증 절차를 정의함 */
void test_settlement_02(void) { settlement_case(2); } /* test_settlement_02의 회귀 검증 절차를 정의함 */
void test_settlement_03(void) { settlement_case(3); } /* test_settlement_03의 회귀 검증 절차를 정의함 */
void test_settlement_04(void) { settlement_case(4); } /* test_settlement_04의 회귀 검증 절차를 정의함 */
void test_settlement_05(void) { settlement_case(5); } /* test_settlement_05의 회귀 검증 절차를 정의함 */
void test_settlement_06(void) { settlement_case(6); } /* test_settlement_06의 회귀 검증 절차를 정의함 */
void test_settlement_07(void) { settlement_case(7); } /* test_settlement_07의 회귀 검증 절차를 정의함 */
void test_settlement_08(void) { settlement_case(8); } /* test_settlement_08의 회귀 검증 절차를 정의함 */
void test_settlement_09(void) { settlement_case(9); } /* test_settlement_09의 회귀 검증 절차를 정의함 */
void test_settlement_10(void) { settlement_case(10); } /* test_settlement_10의 회귀 검증 절차를 정의함 */
void test_settlement_11(void) { settlement_case(11); } /* test_settlement_11의 회귀 검증 절차를 정의함 */
void test_settlement_12(void) { settlement_case(12); } /* test_settlement_12의 회귀 검증 절차를 정의함 */
void test_settlement_13(void) { settlement_case(13); } /* test_settlement_13의 회귀 검증 절차를 정의함 */
void test_settlement_14(void) { settlement_case(14); } /* test_settlement_14의 회귀 검증 절차를 정의함 */
void test_settlement_15(void) { settlement_case(15); } /* test_settlement_15의 회귀 검증 절차를 정의함 */
void test_settlement_16(void) { settlement_case(16); } /* test_settlement_16의 회귀 검증 절차를 정의함 */
void test_settlement_17(void) { settlement_case(17); } /* test_settlement_17의 회귀 검증 절차를 정의함 */
void test_settlement_18(void) { settlement_case(18); } /* test_settlement_18의 회귀 검증 절차를 정의함 */
void test_settlement_19(void) { settlement_case(19); } /* test_settlement_19의 회귀 검증 절차를 정의함 */
void test_settlement_20(void) { settlement_case(20); } /* test_settlement_20의 회귀 검증 절차를 정의함 */
void test_settlement_21(void) { settlement_case(21); } /* test_settlement_21의 회귀 검증 절차를 정의함 */
void test_settlement_22(void) { settlement_case(22); } /* test_settlement_22의 회귀 검증 절차를 정의함 */
void test_settlement_23(void) { settlement_case(23); } /* test_settlement_23의 회귀 검증 절차를 정의함 */
void test_settlement_24(void) { settlement_case(24); } /* test_settlement_24의 회귀 검증 절차를 정의함 */
void test_settlement_25(void) { settlement_case(25); } /* test_settlement_25의 회귀 검증 절차를 정의함 */
void test_settlement_26(void) { settlement_case(26); } /* test_settlement_26의 회귀 검증 절차를 정의함 */
void test_settlement_27(void) { settlement_case(27); } /* test_settlement_27의 회귀 검증 절차를 정의함 */
void test_settlement_28(void) { settlement_case(28); } /* test_settlement_28의 회귀 검증 절차를 정의함 */
void test_settlement_29(void) { settlement_case(29); } /* test_settlement_29의 회귀 검증 절차를 정의함 */
void test_settlement_30(void) { settlement_case(30); } /* test_settlement_30의 회귀 검증 절차를 정의함 */
void test_settlement_31(void) { settlement_case(31); } /* test_settlement_31의 회귀 검증 절차를 정의함 */
void test_settlement_32(void) { settlement_case(32); } /* test_settlement_32의 회귀 검증 절차를 정의함 */
void test_settlement_33(void) { settlement_case(33); } /* test_settlement_33의 회귀 검증 절차를 정의함 */
void test_settlement_34(void) { settlement_case(34); } /* test_settlement_34의 회귀 검증 절차를 정의함 */
void test_settlement_35(void) { settlement_case(35); } /* test_settlement_35의 회귀 검증 절차를 정의함 */

/* 발견 경계를 통과할 때 작은 GUI 프레임과 큰 콘솔 프레임의 결과를 대조합니다. */
void test_settlement_36(void) { /* test_settlement_36의 회귀 검증 절차를 정의함 */
    World *a=boss(),*b=boss();CHECK(a && b);
    for(int i=0;i<400;i++) { /* int i=0부터 i<400 동안 반복함 */
        CHECK_EQ(core_battle_advance(a,1000),CORE_OK);
        CHECK_EQ(core_battle_advance(b,250),CORE_OK);
        CHECK_EQ(core_battle_advance(b,750),CORE_OK); /* core_battle_advance(b,750)의 기대값 코어 성공여부(CORE_OK) 일치 여부를 검사함 */
        if(i%10==9){a->clock.tick++;b->clock.tick++;battle_tick(a);battle_tick(b);}
        CHECK_EQ(world_state_hash(a),world_state_hash(b)); /* world_state_hash(a)의 기대값 월드 의미 상태 해시 일치 여부를 검사함 */
    }
    core_destroy(a);core_destroy(b); /* 월드와 소유 메모리를 해제함 */
}

void test_settlement_37(void) { /* test_settlement_37의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(13131);CHECK(w); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    Building *b=fx_town_building(w,CORE_BLD_PEST_CONTROL,0);CHECK(b);b->operating=1;
    Villager *v=w->villagers[0];fx_town_worker(w,b,v);v->inside_building=0;v->mission_target=b->id;v->mission=CORE_MISSION_NONE;
    CHECK(pests_duty(w,v,b));CHECK_EQ(w->pests.saved.centers[0].patrol_day,0); /* pests_duty(w,v,b));CHECK_EQ(w->pests.saved.centers[0].patrol_day,0 조건이 참인지 검사함 */
    v->current_x_milli+=1000;CHECK(pests_duty(w,v,b));
    CHECK_EQ(w->pests.saved.centers[0].patrol_day,exp_day(w));
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_settlement_38(void) { /* test_settlement_38의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(13131);CHECK(w); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    Building *b=fx_town_building(w,CORE_BLD_PEST_CONTROL,0);CHECK(b);b->operating=1;
    Villager *v=w->villagers[0];fx_town_worker(w,b,v);v->inside_building=0;v->mission_target=b->id;v->mission=CORE_MISSION_NONE;
    w->expansion->alarm=1;expansion_people_tick(w); /* w->expansion->alarm: 1;expansion_people_tick(w) 저장 */
    CHECK_EQ(core_expansion_outfit(w,v->id),0);CHECK_EQ(v->state,CORE_VS_FLEE);
    CHECK(v->mission!=CORE_MISSION_UNEQUIP);core_destroy(w); /* v->mission!=CORE_MISSION_UNEQUIP);core_destroy(w 조건이 참인지 검사함 */
}

/* 일일 처리 상한·약초 누적과 저장 후 상한 유지가 함께 맞아야 합니다. */
void test_settlement_39(void) { /* test_settlement_39의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(13131);CHECK(w);
    Building *b=fx_town_building(w,CORE_BLD_PEST_CONTROL,0);CHECK(b);b->operating=1;expansion_water_bodies(w); /* 건물(b): 초기값으로 fx_town_building 반환값 이용 */
    Villager *v=w->villagers[0];fx_town_worker(w,b,v);v->inside_building=0;v->mission_target=b->id;v->mission=CORE_MISSION_NONE;
    w->bank.amount[CORE_RES_HERBS]=2;
    for(int i=0;i<12;i++) { /* int i=0부터 i<12 동안 반복함 */
        rat(w,i,v->current_x_milli/1000,v->current_y_milli/1000);
        CHECK(pests_duty(w,v,b));w->clock.tick++;pests_tick(w);CHECK(pests_duty(w,v,b));
        CHECK_EQ(w->pests.saved.workers[0].kills_today,i+1); /* w->pests.saved.workers[0].kills_today의 기대값 i+1 일치 여부를 검사함 */
        CHECK_EQ(w->pests.saved.workers[0].cooldown,30);
        for(int t=0;t<3;t++){w->clock.tick++;pests_tick(w);} /* int t=0부터 t<3 동안 반복함 */
    }
    CHECK_EQ(expansion_bank_have(w,CORE_RES_HERBS),0);
    CHECK_EQ(w->pests.saved.centers[0].kills_since_herb,0); /* w->pests.saved.centers[0].kills_since_herb의 기대값 0 일치 여부를 검사함 */
    CHECK_EQ(w->stats.enemies_killed,0);
    CHECK_EQ(core_save(w,"pest_limit.sav"),CORE_OK);
    World *copy=NULL;int line=0;CHECK_EQ(core_load("pest_limit.sav",NULL,&copy,&line),CORE_OK); /* 월드(copy): 초기값으로 NULL;int line=0;CHECK_EQ(core_load("pest_limit.sav",NULL,&copy,&line),COR… 이용 */
    CHECK_EQ(world_state_hash(w),world_state_hash(copy));
    rat(copy,12,v->current_x_milli/1000,v->current_y_milli/1000);
    Villager *cv=entity_find_villager(copy,v->id);Building *cb=entity_find_building(copy,b->id); /* 주민(cv): 초기값으로 식별자로 찾은 주민 이용 */
    CHECK(pests_duty(copy,cv,cb));CHECK(copy->pests.saved.rats[12].view.alive);
    CHECK_EQ(copy->pests.saved.workers[0].kills_today,12);
    core_destroy(copy);core_destroy(w);remove("pest_limit.sav");remove("pest_limit.sav.bak"); /* 월드와 소유 메모리를 해제함 */
}

/* 저장하지 않는 순찰 캐시가 목표 예약·처리 결과를 바꾸지 않아야 합니다. */
void test_settlement_40(void) { /* test_settlement_40의 회귀 검증 절차를 정의함 */
    World *warm=fx_town_world(13131);CHECK(warm);
    Building *b=fx_town_building(warm,CORE_BLD_PEST_CONTROL,0);CHECK(b);b->operating=1; /* 건물(b): 초기값으로 fx_town_building(warm,CORE_BLD_PEST_CONTROL,0);CHECK(b);b->operating=1 이용 */
    for(int i=0;i<2;i++){Villager *v=warm->villagers[i];fx_town_worker(warm,b,v);v->inside_building=0;v->mission_target=b->id;}
    for(int i=0;i<2;i++)rat(warm,i,b->door_x+i,b->door_y+1);
    expansion_water_bodies(warm);pests_tick(warm); /* 이어진 수역의 구역 번호를 재구축함 */
    CHECK(pests_duty(warm,warm->villagers[0],b));
    CHECK_EQ(core_save(warm,"patrol_cache.sav"),CORE_OK);
    World *cold=NULL;int line=0;CHECK_EQ(core_load("patrol_cache.sav",NULL,&cold,&line),CORE_OK); /* 월드(cold): 초기값으로 NULL;int line=0;CHECK_EQ(core_load("patrol_cache.sav",NULL,&cold,&line),C… 이용 */
    CHECK_EQ(world_state_hash(warm),world_state_hash(cold));
    CHECK(pests_duty(warm,warm->villagers[1],b));
    CHECK(pests_duty(cold,cold->villagers[1],entity_find_building(cold,b->id))); /* pests_duty(cold,cold->villagers[1],entity_find_building(cold,b->id)) 조건이 참인지 검사함 */
    CHECK_EQ(world_state_hash(warm),world_state_hash(cold));
    core_destroy(warm);core_destroy(cold);remove("patrol_cache.sav");remove("patrol_cache.sav.bak"); /* 월드와 소유 메모리를 해제함 */
}
