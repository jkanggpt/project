/* 1.3.2의 거래 귀속·이관·기하 경계를 실제 월드 상태로 검증합니다. */
#include "fixtures/town.h"
#include "fixtures/labor.h"
#include "platform.h"
#include "save.h"
#include <math.h>
static void full_day(World *w,Building *b,int factor) {
    int n=expansion_spec(b->type)->workers;
    b->actual_work_milli=n*540000;b->daily_work_milli=n*540*factor;
    w->expansion->distance[grid_index(&w->grid,b->door_x,b->door_y)]=0;
}
void test_update_catalog(void) {
    CHECK_EQ(CORE_BLD_COUNT,80);CHECK_EQ(CORE_ABI_VERSION,19);CHECK_EQ(CORE_SAVE_VERSION,18);
    CHECK_EQ(expansion_spec(CORE_BLD_LOGGING_BASE)->radius,12);
    CHECK_EQ(expansion_spec(CORE_BLD_PEST_CONTROL)->rank,2);
    CHECK_EQ(expansion_spec(CORE_BLD_HUNTING_LODGE)->rank,3);
    CHECK_EQ(expansion_spec(CORE_BLD_HUNTING_LODGE)->radius,15);
    CHECK_EQ(expansion_spec(CORE_BLD_SMELTER)->cost[CORE_RES_COAL],4);
    CHECK_EQ(expansion_spec(CORE_BLD_KILN)->cost[CORE_RES_COAL],0);
    int seen[80]={0};for(int i=0;i<79;i++){int t=core_expansion_display_building(i);CHECK(t>0 && t<80);CHECK_EQ(seen[t]++,0);}
    for(int t=76;t<80;t++){CoreExpansionBuildingInfo info;CHECK_EQ(core_expansion_building_info(t,&info),CORE_OK);CHECK(info.workers>0);CHECK(seen[t]);}
    CHECK_EQ(core_expansion_livestock_capacity(CORE_BLD_RANCH),6);CHECK_EQ(core_expansion_livestock_capacity(CORE_BLD_PASTURE),16);CHECK_EQ(core_expansion_livestock_capacity(CORE_BLD_BREEDING_CENTER),14);
}
void test_update_herbs(void) {
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_HERB_GARDEN,0);CHECK(b);
    w->clock.tick=12*144;w->bank.amount[CORE_RES_HERBS]=0;
    w->expansion->tiles[grid_index(&w->grid,b->x+b->w/2,b->y+b->h/2)].biome=CORE_BIOME_WETLAND;
    expansion_production_roll(w);full_day(w,b,1000);expansion_daily(w);
    CHECK_EQ(expansion_bank_have(w,CORE_RES_HERBS),10080);
    CoreBuildingProductionView p;CHECK_EQ(core_expansion_building_production(w,b->id,&p,sizeof(p)),CORE_OK);
    CHECK_EQ(p.output_yesterday[CORE_RES_HERBS],10080);CHECK_EQ(p.input_yesterday[CORE_RES_FOOD],0);
    w->clock.tick=36*144;w->expansion->tiles[grid_index(&w->grid,b->x+b->w/2,b->y+b->h/2)].biome=CORE_BIOME_DESERT;
    full_day(w,b,1000);int before=expansion_bank_have(w,CORE_RES_HERBS);expansion_daily(w);
    CHECK_EQ(expansion_bank_have(w,CORE_RES_HERBS)-before,3060);core_destroy(w);
}
void test_update_furnace_fuel(void) {
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_BLAST_FURNACE,0);CHECK(b);
    w->clock.tick=144;expansion_production_roll(w);b->mode=1;
    w->bank.amount[CORE_RES_IRON_ORE]=12;w->bank.amount[CORE_RES_IRON]=0;w->bank.amount[CORE_RES_COAL]=3;
    full_day(w,b,1000);expansion_daily(w);
    CHECK_EQ(expansion_bank_have(w,CORE_RES_IRON_ORE),0);CHECK_EQ(expansion_bank_have(w,CORE_RES_IRON),10000);
    CHECK_EQ(w->bank.amount[CORE_RES_COAL],0);CHECK_EQ(w->expansion->fuel_milli,1500);
    CHECK_EQ(b->production.input_yesterday[CORE_RES_COAL],3000);CHECK_EQ(b->production.fuel_yesterday,6000);
    CHECK_EQ(b->production.output_yesterday[CORE_RES_GOLD_BAR],0);
    w->expansion->fuel_milli=0;w->bank.amount[CORE_RES_COAL]=2;
    CHECK_EQ(expansion_fuel(w,4000,1),4000);CHECK_EQ(w->expansion->fuel_milli,1000);core_destroy(w);
}
void test_update_mine_cap(void) {
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_MANA_MINE,0);CHECK(b);
    int p=grid_index(&w->grid,b->x,b->y);CoreExpansionTileView *t=&w->expansion->tiles[p];
    for(int y=b->y-7;y<b->y+b->h+7;y++)for(int x=b->x-7;x<b->x+b->w+7;x++){
        CoreExpansionTileView *a=&w->expansion->tiles[grid_index(&w->grid,x,y)];a->stone_milli=0;a->ore_milli=0;
    }
    t->ore_kind=CORE_RES_GOLD_ORE;t->ore_milli=1000000;t->stone_milli=1000000;
    w->bank.amount[CORE_RES_GOLD_ORE]=0;w->bank.amount[CORE_RES_STONE]=0;w->clock.tick=144;
    full_day(w,b,1000);expansion_daily(w);CHECK_EQ(expansion_bank_have(w,CORE_RES_GOLD_ORE),1000);
    CHECK_EQ(expansion_bank_have(w,CORE_RES_STONE),42000);int stock=t->ore_milli;
    full_day(w,b,1000);expansion_daily(w);CHECK_EQ(t->ore_milli,stock);
    w->clock.tick+=144;full_day(w,b,500);expansion_daily(w);CHECK_EQ(stock-t->ore_milli,500);
    core_destroy(w);
}
void test_update_ledger_transactions(void) {
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_HERB_GARDEN,0);CHECK(b);
    w->bank.amount[CORE_RES_HERBS]=eco_bank_limit(&w->bank,CORE_RES_HERBS)-1;
    CHECK_EQ(expansion_bank_add_from_building(w,b,CORE_RES_HERBS,3000,CORE_LEDGER_PRODUCTION),1000);
    CHECK_EQ(b->production.output_today[CORE_RES_HERBS],1000);
    CHECK_EQ(expansion_bank_add_from_building(w,b,CORE_RES_HERBS,-750,CORE_LEDGER_PRODUCTION),-750);
    CHECK_EQ(b->production.input_today[CORE_RES_HERBS],750);
    (void)expansion_bank_add(w,CORE_RES_HERBS,-1000,CORE_LEDGER_TRADE);
    CHECK_EQ(b->production.input_today[CORE_RES_HERBS],750);
    w->clock.tick=144;expansion_production_roll(w);CHECK_EQ(b->production.output_yesterday[CORE_RES_HERBS],1000);
    CHECK_EQ(b->production.output_today[CORE_RES_HERBS],0);CHECK(b->production.valid_yesterday);
    CHECK_EQ(core_save(w,"production_ledger.sav"),CORE_OK);World *copy=NULL;int line=0;
    CHECK_EQ(core_load("production_ledger.sav",NULL,&copy,&line),CORE_OK);CHECK_EQ(world_state_hash(w),world_state_hash(copy));
    core_destroy(copy);core_destroy(w);remove("production_ledger.sav");remove("production_ledger.sav.bak");
}
void test_update_bridge_refresh(void) {
    World *w=fx_town_world(132);CHECK(w);int x=w->keep_x+12,y=w->keep_y+12,p=grid_index(&w->grid,x,y);
    static const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};w->grid.road[p]=3;
    for(int mask=0;mask<16;mask++) {
        for(int d=0;d<4;d++){int q=grid_index(&w->grid,x+dx[d],y+dy[d]);w->grid.terrain[q]=CORE_TERRAIN_WATER;w->grid.road[q]=(mask&(1<<d))?3:0;}
        CHECK_EQ(core_expansion_bridge_mask(w,x,y),(~mask)&15);
    }
    for(int d=0;d<4;d++){int q=grid_index(&w->grid,x+dx[d],y+dy[d]);w->grid.terrain[q]=CORE_TERRAIN_GRASS;w->grid.road[q]=0;w->grid.cost[q]=0;}
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),0);
    w->grid.terrain[grid_index(&w->grid,x+1,y)]=CORE_TERRAIN_WATER;
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),2);w->grid.road[grid_index(&w->grid,x+1,y)]=3;
    CHECK_EQ(core_expansion_bridge_mask(w,x,y),0);core_destroy(w);
}
void test_update_dragon_geometry(void) {
    for(int direction=0;direction<4;direction++) {
        World *w=fx_town_world(132+direction);CHECK(w);CHECK_EQ(battle_debug_dragon(w,direction,1),CORE_OK);
        CoreDragonRaidView *d=&w->battle.saved.dragon;CHECK_EQ(d->raid_balance_revision,2);CHECK_EQ(d->max_hp,7200);
        for(int i=0;i<3000 && !d->arrived;i++)battle_dragon_motion(w,1000);
        CHECK(d->arrived);CoreDragonAttackGeometry g;CHECK_EQ(core_dragon_attack_geometry(w,&g,sizeof(g)),CORE_OK);
        CHECK(fabs(hypot((double)d->x_milli-g.keep_x_milli,(double)d->y_milli-g.keep_y_milli)-9000)<100);
        CHECK_EQ(g.half_width_milli,1750);CHECK_EQ(g.fireball_radius_milli,3000);
        CHECK(fabs(hypot((double)g.start_x_milli-d->x_milli,(double)g.start_y_milli-d->y_milli)-2000)<2);
        battle_damage_dragon(w,5000);CHECK_EQ(d->phase_mask,3);core_destroy(w);
    }
}
void test_update_v17_migration(void) {
    const char *source=CASTLE_SOURCE_DIR "/tests/fixtures/v17_active_dragon.sav",*path="production_v17.sav";
    CHECK_EQ(platform_copy_file(source,path),0);World *w=NULL;int line=0;
    CHECK_EQ(core_load(path,NULL,&w,&line),CORE_OK);CHECK(w);
    CHECK_EQ(w->battle.saved.dragon.max_hp,3600);CHECK_EQ(w->battle.saved.dragon.hp,3600);CHECK_EQ(w->battle.saved.dragon.raid_balance_revision,1);
    CHECK_EQ(save_peek_version(path),18);CHECK_EQ(save_peek_version("production_v17.sav.v17.bak"),17);
    CHECK_EQ(world_keep(w)->production.valid_yesterday,0);CHECK_EQ(core_validate(w),0);
    core_destroy(w);remove(path);remove("production_v17.sav.bak");remove("production_v17.sav.v17.bak");
}
void test_update_breeding(void) {
    World *w=fx_town_world(132);CHECK(w);Building *b=fx_town_building(w,CORE_BLD_BREEDING_CENTER,0);CHECK(b);
    w->expansion->animal_count=13;w->expansion->next_animal_id=14;
    for(int i=0;i<13;i++) {
        CoreAnimalView *a=&w->expansion->animals[i];memset(a,0,sizeof(*a));
        a->id=i+1;a->kind=i<2?9:7;a->owner=b->id;a->alive=1;a->age=i<2?12:24;
        a->hp=EXP_ANIMALS[a->kind].hp;a->x_milli=b->x*1000;a->y_milli=b->y*1000;
    }
    w->bank.amount[CORE_RES_FOOD]=100;full_day(w,b,1000);
    CHECK_EQ(expansion_animal_feed(w,&w->expansion->animals[2],b),720);
    CoreAnimalView baby=w->expansion->animals[2];baby.age=0;
    CHECK_EQ(expansion_animal_feed(w,&baby,b),360);
    b->breeding_progress[1]=11900;expansion_animal_daily(w);
    CHECK_EQ(b->breeding_progress[0],1900);CHECK_EQ(b->breeding_progress[1],12000);
    CHECK_EQ(w->expansion->animal_count,13); /* 빈 자리1개로 두 새끼 중 하나만 낳지 않습니다. */
    CHECK_EQ(w->expansion->animals[2].production.output_today[CORE_RES_FOOD],2131);
    CHECK_EQ(w->expansion->animals[2].production.input_today[CORE_RES_FOOD],720);
    w->expansion->animals[12].alive=0;w->bank.amount[CORE_RES_FOOD]=100;expansion_animal_daily(w);
    int count=0,young=0;for(int i=0;i<w->expansion->animal_count;i++)if(w->expansion->animals[i].alive){count++;young+=w->expansion->animals[i].age==0;}
    CHECK_EQ(count,14);CHECK_EQ(young,2);CHECK_EQ(b->breeding_progress[1],0);
    for(int k=0;k<7;k++){CoreLivestockInfo info;CHECK_EQ(core_expansion_livestock_info((int[]){7,9,8,10,32,33,34}[k],b->type,&info),CORE_OK);CHECK(info.allowed);}
    core_destroy(w);
}
