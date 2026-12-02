/* 1.3.2의 거래 귀속·이관·기하 경계를 실제 월드 상태로 검증합니다. */
#include "fixtures/town.h"
#include "fixtures/labor.h"
#include "platform.h" /* platform.h의 선언을 이용함 */
#include "save.h"
#include <math.h>
#include <stdlib.h> /* stdlib.h의 선언을 이용함 */
static void full_day(World *w,Building *b,int factor) { /* 전체 일 관련 처리를 수행함 */
    int n=expansion_spec(b->type)->workers;
    b->actual_work_milli=n*540000;b->daily_work_milli=n*540*factor; /* b의 실제값 작업 천분단위(actual_work_milli): n*540000;b->daily_work_milli=n*540*factor 저장 */
    w->expansion->distance[grid_index(&w->grid,b->door_x,b->door_y)]=0;
}
void test_update_catalog(void) { /* test_update_catalog의 회귀 검증 절차를 정의함 */
    CHECK_EQ(CORE_BLD_COUNT,80);CHECK_EQ(CORE_ABI_VERSION,19);CHECK_EQ(CORE_SAVE_VERSION,18);
    CHECK_EQ(expansion_spec(CORE_BLD_MANSION)->w,4);CHECK_EQ(expansion_spec(CORE_BLD_MANSION)->h,3);CHECK_EQ(expansion_spec(CORE_BLD_MANSION)->residents,8);
    CHECK_EQ(expansion_spec(CORE_BLD_GREAT_MANOR)->w,6);CHECK_EQ(expansion_spec(CORE_BLD_GREAT_MANOR)->h,3);CHECK_EQ(expansion_spec(CORE_BLD_GREAT_MANOR)->residents,15); /* expansion_spec(CORE_BLD_GREAT_MANOR)->w의 기대값 6);CHECK_EQ(expansion_spec(CORE_BLD_GREAT_MANO… 일치 여부를 검사함 */
    CHECK_EQ(expansion_spec(CORE_BLD_LOGGING_BASE)->radius,12);
    CHECK_EQ(expansion_spec(CORE_BLD_PEST_CONTROL)->rank,2);
    CHECK_EQ(expansion_spec(CORE_BLD_HUNTING_LODGE)->rank,3); /* expansion_spec(CORE_BLD_HUNTING_LODGE)->rank의 기대값 3 일치 여부를 검사함 */
    CHECK_EQ(expansion_spec(CORE_BLD_HUNTING_LODGE)->radius,15);
    CHECK_EQ(expansion_spec(CORE_BLD_SMELTER)->cost[CORE_RES_COAL],4);
    CHECK_EQ(expansion_spec(CORE_BLD_KILN)->cost[CORE_RES_COAL],0); /* expansion_spec(CORE_BLD_KILN)->cost[CORE_RES_COAL]의 기대값 0 일치 여부를 검사함 */
    int seen[80]={0};for(int i=0;i<79;i++){int t=core_expansion_display_building(i);CHECK(t>0 && t<80);CHECK_EQ(seen[t]++,0);}
    for(int t=76;t<80;t++){CoreExpansionBuildingInfo info;CHECK_EQ(core_expansion_building_info(t,&info),CORE_OK);CHECK(info.workers>0);CHECK(seen[t]);}
    CHECK_EQ(core_expansion_livestock_capacity(CORE_BLD_RANCH),6);CHECK_EQ(core_expansion_livestock_capacity(CORE_BLD_PASTURE),16);CHECK_EQ(core_expansion_livestock_capacity(CORE_BLD_BREEDING_CENTER),14); /* core_expansion_livestock_capacity(CORE_BLD_RANCH)의 기대값 6);CHECK_EQ(core_expansion_livestock_capacity(… 일치 여부를 검사함 */
}
void test_update_herbs(void) { /* test_update_herbs의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_HERB_GARDEN,0);CHECK(b); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    w->clock.tick=12*144;w->bank.amount[CORE_RES_HERBS]=0;
    w->expansion->tiles[grid_index(&w->grid,b->x+b->w/2,b->y+b->h/2)].biome=CORE_BIOME_WETLAND;
    expansion_production_roll(w);full_day(w,b,1000);expansion_daily(w); /* 일자가 바뀐 생산 기록을 이월함 */
    CHECK_EQ(expansion_bank_have(w,CORE_RES_HERBS),10080);
    CoreBuildingProductionView p;CHECK_EQ(core_expansion_building_production(w,b->id,&p,sizeof(p)),CORE_OK);
    CHECK_EQ(p.output_yesterday[CORE_RES_HERBS],10080);CHECK_EQ(p.input_yesterday[CORE_RES_FOOD],0); /* p.output_yesterday[CORE_RES_HERBS]의 기대값 10080);CHECK_EQ(p.input_yesterday[CORE_RES_FOO… 일치 여부를 검사함 */
    w->clock.tick=36*144;w->expansion->tiles[grid_index(&w->grid,b->x+b->w/2,b->y+b->h/2)].biome=CORE_BIOME_DESERT;
    full_day(w,b,1000);int before=expansion_bank_have(w,CORE_RES_HERBS);expansion_daily(w);
    CHECK_EQ(expansion_bank_have(w,CORE_RES_HERBS)-before,3060);core_destroy(w); /* expansion_bank_have(w,CORE_RES_HERBS)-before의 기대값 3060);core_destroy(w 일치 여부를 검사함 */
}
void test_update_furnace_fuel(void) { /* test_update_furnace_fuel의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_BLAST_FURNACE,0);CHECK(b); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    w->clock.tick=144;expansion_production_roll(w);b->mode=1;
    w->bank.amount[CORE_RES_IRON_ORE]=12;w->bank.amount[CORE_RES_IRON]=0;w->bank.amount[CORE_RES_COAL]=3;
    full_day(w,b,1000);expansion_daily(w); /* 전체 일 처리에 full_day 함수를 이용함 */
    CHECK_EQ(expansion_bank_have(w,CORE_RES_IRON_ORE),0);CHECK_EQ(expansion_bank_have(w,CORE_RES_IRON),10000);
    CHECK_EQ(w->bank.amount[CORE_RES_COAL],0);CHECK_EQ(w->expansion->fuel_milli,1500);
    CHECK_EQ(b->production.input_yesterday[CORE_RES_COAL],3000);CHECK_EQ(b->production.fuel_yesterday,6000); /* b->production.input_yesterday[CORE_RES_COAL]의 기대값 3000);CHECK_EQ(b->production.fuel_yesterday 일치 여부를 검사함 */
    CHECK_EQ(b->production.output_yesterday[CORE_RES_GOLD_BAR],0);
    w->expansion->fuel_milli=0;w->bank.amount[CORE_RES_COAL]=2;
    CHECK_EQ(expansion_fuel(w,4000,1),4000);CHECK_EQ(w->expansion->fuel_milli,1000);core_destroy(w); /* expansion_fuel(w,4000,1)의 기대값 4000);CHECK_EQ(w->expansion->fuel_milli 일치 여부를 검사함 */
}
void test_update_mine_cap(void) { /* test_update_mine_cap의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_MANA_MINE,0);CHECK(b); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    int p=grid_index(&w->grid,b->x,b->y);CoreExpansionTileView *t=&w->expansion->tiles[p];
    for(int y=b->y-7;y<b->y+b->h+7;y++)for(int x=b->x-7;x<b->x+b->w+7;x++){
        CoreExpansionTileView *a=&w->expansion->tiles[grid_index(&w->grid,x,y)];a->stone_milli=0;a->ore_milli=0; /* 타일 정보(a): 초기값으로 &w->expansion->tiles[grid_index(&w->grid,x,y)];a->stone_milli=0;a->ore_mi… 이용 */
    }
    t->ore_kind=CORE_RES_GOLD_ORE;t->ore_milli=1000000;t->stone_milli=1000000;
    w->bank.amount[CORE_RES_GOLD_ORE]=0;w->bank.amount[CORE_RES_STONE]=0;w->clock.tick=144; /* w->bank.amount[CORE_RES_GOLD_ORE]: 0;w->bank.amount[CORE_RES_STONE]=0;w->clock.tick=144 저장 */
    full_day(w,b,1000);expansion_daily(w);CHECK_EQ(expansion_bank_have(w,CORE_RES_GOLD_ORE),1000);
    CHECK_EQ(expansion_bank_have(w,CORE_RES_STONE),42000);int stock=t->ore_milli;
    full_day(w,b,1000);expansion_daily(w);CHECK_EQ(t->ore_milli,stock); /* 전체 일 처리에 full_day 함수를 이용함 */
    w->clock.tick+=144;full_day(w,b,500);expansion_daily(w);CHECK_EQ(stock-t->ore_milli,500);
    core_destroy(w); /* 월드와 소유 메모리를 해제함 */
}
void test_update_ledger_transactions(void) { /* test_update_ledger_transactions의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_HERB_GARDEN,0);CHECK(b); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    w->bank.amount[CORE_RES_HERBS]=eco_bank_limit(&w->bank,CORE_RES_HERBS)-1;
    CHECK_EQ(expansion_bank_add_from_building(w,b,CORE_RES_HERBS,3000,CORE_LEDGER_PRODUCTION),1000);
    CHECK_EQ(b->production.output_today[CORE_RES_HERBS],1000); /* b->production.output_today[CORE_RES_HERBS]의 기대값 1000 일치 여부를 검사함 */
    CHECK_EQ(expansion_bank_add_from_building(w,b,CORE_RES_HERBS,-750,CORE_LEDGER_PRODUCTION),-750);
    CHECK_EQ(b->production.input_today[CORE_RES_HERBS],750);
    (void)expansion_bank_add(w,CORE_RES_HERBS,-1000,CORE_LEDGER_TRADE); /* 분수 잔량과 장부를 함께 반영해 자원을 증감함 */
    CHECK_EQ(b->production.input_today[CORE_RES_HERBS],750);
    w->clock.tick=144;expansion_production_roll(w);CHECK_EQ(b->production.output_yesterday[CORE_RES_HERBS],1000);
    CHECK_EQ(b->production.output_today[CORE_RES_HERBS],0);CHECK(b->production.valid_yesterday); /* b->production.output_today[CORE_RES_HERBS]의 기대값 0);CHECK(b->production.valid_yesterday 일치 여부를 검사함 */
    CHECK_EQ(core_save(w,"production_ledger.sav"),CORE_OK);World *copy=NULL;int line=0;
    CHECK_EQ(core_load("production_ledger.sav",NULL,&copy,&line),CORE_OK);CHECK_EQ(world_state_hash(w),world_state_hash(copy));
    core_destroy(copy);core_destroy(w);remove("production_ledger.sav");remove("production_ledger.sav.bak"); /* 월드와 소유 메모리를 해제함 */
}
void test_update_bridge_refresh(void) { /* test_update_bridge_refresh의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(132);CHECK(w);int x=w->keep_x+12,y=w->keep_y+12,p=grid_index(&w->grid,x,y); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};w->grid.road[p]=3;
    for(int mask=0;mask<16;mask++) {
        for(int d=0;d<4;d++){int q=grid_index(&w->grid,x+dx[d],y+dy[d]);w->grid.terrain[q]=CORE_TERRAIN_WATER;w->grid.road[q]=(mask&(1<<d))?3:0;} /* int d=0부터 d<4 동안 반복함 */
        CHECK_EQ(core_expansion_bridge_mask(w,x,y),(~mask)&15);
    }
    for(int d=0;d<4;d++){int q=grid_index(&w->grid,x+dx[d],y+dy[d]);w->grid.terrain[q]=CORE_TERRAIN_GRASS;w->grid.road[q]=0;w->grid.cost[q]=0;} /* int d=0부터 d<4 동안 반복함 */
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),0);
    w->grid.road[p]=0;
    w->grid.terrain[grid_index(&w->grid,x+1,y)]=CORE_TERRAIN_WATER; /* w->grid.terrain[grid_index(&w->grid,x+1,y)]: 코어 지형 물(CORE_TERRAIN_WATER) 저장 */
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),0);CHECK_EQ(core_expansion_bridge_preview_mask(w,x,y),2);
    w->grid.road[p]=3;
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),2);w->grid.road[grid_index(&w->grid,x+1,y)]=3; /* core_expansion_bridge_mask(w,x,y)의 기대값 2);w->grid.road[grid_index(&w->grid,x+1,y 일치 여부를 검사함 */
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),0);core_destroy(w);
}
void test_update_dragon_geometry(void) { /* test_update_dragon_geometry의 회귀 검증 절차를 정의함 */
    for(int direction=0;direction<4;direction++) {
        World *w=fx_town_world(132+direction);CHECK(w);CHECK_EQ(battle_debug_dragon(w,direction,1),CORE_OK);
        CoreDragonRaidView *d=&w->battle.saved.dragon;CHECK_EQ(d->raid_balance_revision,2);CHECK_EQ(d->max_hp,7200); /* 드래곤 상태(d): 초기값으로 &w->battle.saved.dragon;CHECK_EQ(d->raid_balance_revision,2);CHECK_EQ(d->… 이용 */
        for(int i=0;i<3000 && !d->arrived;i++)battle_dragon_motion(w,1000);
        CHECK(d->arrived);CoreDragonAttackGeometry g;CHECK_EQ(core_dragon_attack_geometry(w,&g,sizeof(g)),CORE_OK);
        CHECK_EQ(g.hover_radius_milli,6250); /* g의 hover 반경 천분단위(hover_radius_milli)의 기대값 6250 일치 여부를 검사함 */
        CHECK(fabs(hypot((double)d->x_milli-g.keep_x_milli,(double)d->y_milli-g.keep_y_milli)-6250)<100);
        CHECK_EQ(g.half_width_milli,1750);CHECK_EQ(g.fireball_radius_milli,3000);
        CHECK(fabs(hypot((double)g.start_x_milli-d->x_milli,(double)g.start_y_milli-d->y_milli)-2000)<2); /* fabs(hypot((double)g.start_x_milli-d->x_milli,(double)g.start_y_milli-d->y_milli)-2000)<2 조건이 참인지 검사함 */
        CHECK(fabs(hypot((double)g.end_x_milli-g.keep_x_milli,(double)g.end_y_milli-g.keep_y_milli)-1000)<2);
        d->x_milli=g.keep_x_milli+9000;d->y_milli=g.keep_y_milli;d->air_state=CORE_DRAGON_FLY_SLOW;d->action_stage=1;
        battle_dragon_motion(w,1000);CHECK_EQ(d->x_milli,g.keep_x_milli+8955); /* 드래곤 motion 처리에 battle_dragon_motion 함수를 이용함 */
        for(int i=0;i<70;i++)battle_dragon_motion(w,1000);
        CHECK(abs(d->x_milli-g.keep_x_milli-6250)<3);
        battle_damage_dragon(w,5000);CHECK_EQ(d->phase_mask,3);core_destroy(w); /* 드래곤 피해와 페이즈·토벌 상태를 갱신함 */
    }
}
/* 구 점유/만실 저장도 입구·도로와 주민을 보존한 채 새 규격으로 계속할 수 있습니다. */
void test_housing_resize_load(void) { /* test_housing_resize_load의 회귀 검증 절차를 정의함 */
    for(int rotation=0;rotation<4;rotation++) {
        World *w=fx_town_world(620+rotation);CHECK(w); /* 월드(w): 초기값으로 fx_town_world 반환값 이용 */
        Building *m=fx_town_building(w,CORE_BLD_MANSION,0),*g=fx_town_building(w,CORE_BLD_GREAT_MANOR,1);CHECK(m && g);
        w->defs.buildings[CORE_BLD_MANSION].w=5;w->defs.buildings[CORE_BLD_MANSION].resident_slots=10;
        w->defs.buildings[CORE_BLD_GREAT_MANOR].h=4; /* w->defs.buildings[CORE_BLD_GREAT_MANOR].h: 4 저장 */
        Building *houses[2]={m,g};
        for(int k=0;k<2;k++) {
            Building *b=houses[k];int ow=k?6:5,oh=k?4:3;b->rotation=rotation;b->w=rotation&1?oh:ow;b->h=rotation&1?ow:oh; /* 건물(b): 초기값으로 houses[k];int ow=k?6:5,oh=k?4:3;b->rotation=rotation;b->w=rotation&1?oh:o… 이용 */
            b->door_x=rotation==1?b->x+b->w:rotation==3?b->x-1:b->x+b->w/2;
            b->door_y=rotation==0?b->y+b->h:rotation==2?b->y-1:b->y+b->h/2;
            for(int y=b->y;y<b->y+b->h;y++)for(int x=b->x;x<b->x+b->w;x++){fx_town_ground(w,x,y);w->grid.road[grid_index(&w->grid,x,y)]=0;} /* int y=b->y부터 y<b->y+b->h 동안 반복함 */
            fx_town_connect(w,b->door_x,b->door_y);
            w->grid.road[grid_index(&w->grid,b->door_x,b->door_y)]=1; /* w->grid.road[grid_index(&w->grid,b->door_x,b->door_y)]: 1 저장 */
        }
        while(w->villager_count<10)CHECK(population_create(w,w->keep_x,w->keep_y+4));
        for(int i=0;i<10;i++) { /* int i=0부터 i<10 동안 반복함 */
            Villager *v=w->villagers[i];CHECK_EQ(entity_link_resident(m,v,10),CORE_OK);v->incoming=0;
            if(i>=8){v->inside_building=m->id;v->target=m;v->at_target=1;v->state=CORE_VS_SLEEP;} /* i>=8 조건에 따라 분기함 */
        }
        expansion_rebuild(w);expansion_capacity(w);
        int mx=m->door_x,my=m->door_y,gx=g->door_x,gy=g->door_y,pop=w->villager_count,mid=m->id,gid=g->id; /* mx: 초기값으로 m->door_x,my=m->door_y,gx=g->door_x,gy=g->door_y,pop=w->villager_count,mi… 이용 */
        CHECK_EQ(core_save(w,"housing_previous.sav"),CORE_OK);World *copy=NULL;int line=0;
        if(!rotation) {
            World *custom=NULL;CHECK_EQ(save_read("housing_previous.sav",&w->defs,&custom,&line),CORE_OK);CHECK(custom); /* 월드(custom): 초기값으로 NULL;CHECK_EQ(save_read("housing_previous.sav",&w->defs,&custom,&line),CO… 이용 */
            CHECK_EQ(entity_find_building(custom,mid)->resident_count,10);
            CHECK_EQ(world_state_hash(w),world_state_hash(custom));core_destroy(custom); /* world_state_hash(w)의 기대값 world_state_hash(custom));core_destroy(custom 일치 여부를 검사함 */
        }
        CHECK_EQ(core_load("housing_previous.sav",NULL,&copy,&line),CORE_OK);CHECK(copy);
        Building *cm=entity_find_building(copy,mid),*cg=entity_find_building(copy,gid); /* 건물(cm): 초기값으로 식별자로 찾은 건물 이용 */
        CHECK_EQ(cm->w,rotation&1?3:4);CHECK_EQ(cm->h,rotation&1?4:3);
        CHECK_EQ(cg->w,rotation&1?3:6);CHECK_EQ(cg->h,rotation&1?6:3);
        CHECK_EQ(cm->door_x,mx);CHECK_EQ(cm->door_y,my);CHECK_EQ(cg->door_x,gx);CHECK_EQ(cg->door_y,gy); /* cm의 door 가로좌표(door_x)의 기대값 mx);CHECK_EQ(cm->door_y 일치 여부를 검사함 */
        CHECK_EQ(copy->villager_count,pop);CHECK_EQ(cm->resident_count,8);CHECK_EQ(cg->resident_count,2);
        CHECK_EQ(copy->grid.road[grid_index(&copy->grid,mx,my)],1);CHECK_EQ(copy->grid.road[grid_index(&copy->grid,gx,gy)],1);
        CHECK_EQ(core_validate(copy),0); /* core_validate(copy)의 기대값 0 일치 여부를 검사함 */
        CHECK_EQ(core_save(copy,"housing_current.sav"),CORE_OK);World *again=NULL;
        CHECK_EQ(core_load("housing_current.sav",NULL,&again,&line),CORE_OK);CHECK(again);
        CHECK_EQ(world_state_hash(copy),world_state_hash(again)); /* world_state_hash(copy)의 기대값 월드 의미 상태 해시 일치 여부를 검사함 */
        if(!rotation) {
            w->defs.buildings[CORE_BLD_MANSION].w=4;m->w=4;
            expansion_rebuild(w);expansion_capacity(w); /* 도로 연결·보호구역과 관련 파생 정보를 재구축함 */
            CHECK_EQ(core_save(w,"housing_invalid_capacity.sav"),CORE_OK);World *bad=NULL;
            CHECK_EQ(core_load("housing_invalid_capacity.sav",NULL,&bad,&line),CORE_ERR_FORMAT);CHECK(!bad);
            remove("housing_invalid_capacity.sav");remove("housing_invalid_capacity.sav.bak"); /* 지정 경로의 파일을 제거함 */
        }
        core_destroy(again);core_destroy(copy);core_destroy(w);
        remove("housing_previous.sav");remove("housing_previous.sav.bak");remove("housing_current.sav");remove("housing_current.sav.bak"); /* 지정 경로의 파일을 제거함 */
    }
}
void test_update_v17_migration(void) { /* test_update_v17_migration의 회귀 검증 절차를 정의함 */
    const char *source=CASTLE_SOURCE_DIR "/tests/fixtures/v17_active_dragon.sav",*path="production_v17.sav";
    CHECK_EQ(platform_copy_file(source,path),0);World *w=NULL;int line=0;
    CHECK_EQ(core_load(path,NULL,&w,&line),CORE_OK);CHECK(w); /* core_load(path,NULL,&w,&line)의 기대값 CORE_OK);CHECK(w 일치 여부를 검사함 */
    CHECK_EQ(w->battle.saved.dragon.max_hp,3600);CHECK_EQ(w->battle.saved.dragon.hp,3600);CHECK_EQ(w->battle.saved.dragon.raid_balance_revision,1);
    CHECK_EQ(save_peek_version(path),18);CHECK_EQ(save_peek_version("production_v17.sav.v17.bak"),17);
    CHECK_EQ(world_keep(w)->production.valid_yesterday,0);CHECK_EQ(core_validate(w),0); /* world_keep(w)->production.valid_yesterday의 기대값 0);CHECK_EQ(core_validate(w) 일치 여부를 검사함 */
    core_destroy(w);remove(path);remove("production_v17.sav.bak");remove("production_v17.sav.v17.bak");
}
void test_update_breeding(void) { /* test_update_breeding의 회귀 검증 절차를 정의함 */
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_BREEDING_CENTER,0);CHECK(b);
    w->expansion->animal_count=13;w->expansion->next_animal_id=14;
    for(int i=0;i<13;i++) { /* int i=0부터 i<13 동안 반복함 */
        CoreAnimalView *a=&w->expansion->animals[i];memset(a,0,sizeof(*a));
        a->id=i+1;a->kind=i<2?9:7;a->owner=b->id;a->alive=1;a->age=i<2?12:24;
        a->hp=EXP_ANIMALS[a->kind].hp;a->x_milli=b->x*1000;a->y_milli=b->y*1000; /* a의 체력(hp): EXP_ANIMALS[a->kind].hp;a->x_milli=b->x*1000;a->y_milli=b->y*1000 저장 */
    }
    w->bank.amount[CORE_RES_FOOD]=100;full_day(w,b,1000);
    CHECK_EQ(expansion_animal_feed(w,&w->expansion->animals[2],b),720); /* expansion_animal_feed(w,&w->expansion->animals[2],b)의 기대값 720 일치 여부를 검사함 */
    CoreAnimalView baby=w->expansion->animals[2];baby.age=0;
    CHECK_EQ(expansion_animal_feed(w,&baby,b),360);
    b->breeding_progress[1]=11900;expansion_animal_daily(w); /* b->breeding_progress[1]: 11900;expansion_animal_daily(w) 저장 */
    CHECK_EQ(b->breeding_progress[0],1900);CHECK_EQ(b->breeding_progress[1],12000);
    CHECK_EQ(w->expansion->animal_count,13); /* 빈 자리1개로 두 새끼 중 하나만 낳지 않습니다. */
    CHECK_EQ(w->expansion->animals[2].production.output_today[CORE_RES_FOOD],2131);
    CHECK_EQ(w->expansion->animals[2].production.input_today[CORE_RES_FOOD],720);
    w->expansion->animals[12].alive=0;w->bank.amount[CORE_RES_FOOD]=100;expansion_animal_daily(w); /* w->expansion->animals[12].alive: 0;w->bank.amount[CORE_RES_FOOD]=100;expansion_animal_daily(w) 저장 */
    int count=0,young=0;for(int i=0;i<w->expansion->animal_count;i++)if(w->expansion->animals[i].alive){count++;young+=w->expansion->animals[i].age==0;}
    CHECK_EQ(count,14);CHECK_EQ(young,2);CHECK_EQ(b->breeding_progress[1],0);
    for(int k=0;k<7;k++){CoreLivestockInfo info;CHECK_EQ(core_expansion_livestock_info((int[]){7,9,8,10,32,33,34}[k],b->type,&info),CORE_OK);CHECK(info.allowed);} /* int k=0부터 k<7 동안 반복함 */
    core_destroy(w);
}
