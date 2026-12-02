/* content_ui.c — 실제 의료·수확·어업 조회와 건물 툴팁 */
#include "app.h"
#include "format.h"
#include "render/gpu_bridge.h" /* render/gpu_bridge.h의 선언을 이용함 */
#include <math.h>
#include <stdio.h>
#include <string.h> /* string.h의 선언을 이용함 */

/* 실적과 예측은 명확히 나누고, 기록이 없던 이전 저장에 가짜 0을 표시하지 않습니다. */
float game_production_details(GameApp *a,const CoreBuildingView *b,float x,float y,float width) { /* 생산 details 관련 처리를 수행함 */
    if(a->production_building!=b->id) {a->production_building=b->id;a->production_collapsed=(b->kind_flags&(CORE_EXP_ROAD|CORE_EXP_WALL|CORE_EXP_GATE))!=0;a->livestock_scroll=0;}
    if(ui_button(&a->ui,(Rectangle){x,y,width,28},a->production_collapsed?u8"+ 생산·운용":u8"− 생산·운용",1,0,u8"실제 입출금 기록 · 저장공간 제한 반영"))a->production_collapsed=!a->production_collapsed; /* ui_button(&a->ui,(Rectangle){x,y,width,28},a->production_collapsed?u8"+ 생산·운용":u8"− 생산·운용",1,0,… 조건에 따라 분기함 */
    y+=34;if(a->production_collapsed)return y;
    CoreBuildingProductionView p;
    if(core_expansion_building_production(a->session.world,b->id,&p,sizeof(p))!=CORE_OK)return y; /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
    ui_small(&a->ui,x,y,UI_MUTED,u8"실제 오늘 / 전일 · 단위 자원");y+=24;
    if(!p.valid_today && !p.valid_yesterday){ui_small(&a->ui,x,y,UI_MUTED,u8"기록 없음 · 기록 수집 전");y+=24;}
    int entries=0; /* entries: 초기값으로 0 이용 */
    for(int d=0;d<CORE_RES_COUNT;d++){int r=core_expansion_display_resource(d);
        if(!(p.output_today[r]||p.output_yesterday[r]||p.input_today[r]||p.input_yesterday[r]))continue;
        char yesterday[80]; /* yesterday[80] 저장 공간을 선언함 */
        if(p.valid_yesterday)snprintf(yesterday,sizeof(yesterday),u8"+%.2f / −%.2f",p.output_yesterday[r]/1000.0,p.input_yesterday[r]/1000.0);
        else snprintf(yesterday,sizeof(yesterday),u8"기록 없음");
        ui_small(&a->ui,x,y,UI_TEXT,u8"%s +%.2f / −%.2f",fmt_resource_name(r),p.output_today[r]/1000.0,p.input_today[r]/1000.0);y+=21; /* 작은 글씨로 안내 문구를 표시함 */
        ui_small(&a->ui,x+12,y,UI_MUTED,u8"전일 %s",yesterday);y+=22;entries++;
    }
    if(!entries && p.valid_today){ui_small(&a->ui,x,y,UI_MUTED,u8"오늘 실제 입출금 없음");y+=23;} /* !entries && p.valid_today 조건에 따라 분기함 */
    ui_small(&a->ui,x,y,UI_TEXT,u8"소비 연료 %.2f FU · 근무 %d분",p.fuel_today/1000.0,p.worked_minutes_today);y+=24;
    if(p.valid_yesterday)ui_small(&a->ui,x,y,UI_MUTED,u8"전일 연료 %.2f FU · 근무 %d분",p.fuel_yesterday/1000.0,p.worked_minutes_yesterday);
    else ui_small(&a->ui,x,y,UI_MUTED,u8"전일 운용 기록 없음"); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    y+=26;
    if(core_expansion_livestock_capacity(b->type)) {
        int order[CORE_EXP_MAX_ANIMALS],count=0; /* int order[CORE_EXP_MAX_ANIMALS],count: 0 저장 */
        for(int i=0;i<a->session.animal_count;i++)if(a->session.animals[i].alive && a->session.animals[i].owner==b->id) {
            int j=count++;while(j && (a->session.animals[order[j-1]].kind>a->session.animals[i].kind || (a->session.animals[order[j-1]].kind==a->session.animals[i].kind && a->session.animals[order[j-1]].id>a->session.animals[i].id))){order[j]=order[j-1];j--;}order[j]=i; /* j: 초기값으로 count++;while(j && (a->session.animals[order[j-1]].kind>a->session.animal… 이용 */
        }
        Rectangle list={x,y,width,248};
        if(CheckCollisionPointRec(GetMousePosition(),list)){a->livestock_scroll-=(int)(GetMouseWheelMove()*62);a->inspector_scroll+=(int)(GetMouseWheelMove()*50);} /* CheckCollisionPointRec(GetMousePosition(),list) 조건에 따라 분기함 */
        int max=count*62-248;if(max<0)max=0;a->livestock_scroll=a->livestock_scroll<0?0:a->livestock_scroll>max?max:a->livestock_scroll;
        /* 부모 검사창의 클립 안에서 4행만 그려 중첩 scissor 상태를 바꾸지 않습니다. */
        int first=a->livestock_scroll/62;
        for(int row=0;row<4 && first+row<count;row++) {
            CoreAnimalView *v=&a->session.animals[order[first+row]];CoreLivestockInfo info;CoreAnimalInfo species; /* 동물(v): 초기값으로 &a->session.animals[order[first+row]];CoreLivestockInfo info;CoreAnimalIn… 이용 */
            core_expansion_livestock_info(v->kind,b->type,&info);core_expansion_animal_info(v->kind,&species);
            float yy=y+row*62.0f;int young=v->age<info.mature_days;
            int portrait=v->kind==8?1:v->kind==9?2:info.slot; /* portrait: 초기값으로 v->kind==8?1:v->kind==9?2:info.slot 이용 */
            DrawTexturePro(a->assets.livestock_portraits,(Rectangle){portrait*64.0f,young*64.0f,64,64},(Rectangle){x,yy+4,40,40},(Vector2){0,0},0,WHITE);
            ui_small(&a->ui,x+45,yy,UI_TEXT,u8"%s #%d · %d일 · HP%d",species.name,v->id,v->age,v->hp);
            int resource=0,output=0,feed=0;core_expansion_livestock_prediction(a->session.world,v->id,&resource,&output,&feed); /* 자원(resource): 초기값으로 0,output=0,feed=0;core_expansion_livestock_prediction(a->session.world,v-… 이용 */
            ui_small(&a->ui,x+45,yy+20,UI_MUTED,u8"예상 %s %.2f · 사료 %.2f",fmt_resource_name(resource),output/1000.0,feed/1000.0);
            if(v->production.valid_yesterday)ui_small(&a->ui,x+45,yy+40,v->starve_days?UI_BAD:UI_MUTED,u8"전일 %.2f · 굶음%d일",v->production.output_yesterday[resource]/1000.0,v->starve_days);
            else ui_small(&a->ui,x+45,yy+40,UI_MUTED,u8"전일 기록 없음 · 굶음%d일",v->starve_days); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        }
        if(!count)ui_small(&a->ui,x,y,UI_MUTED,u8"소유 가축 없음");
        y+=254; /* 세로좌표(y): 254 더함 */
    }
    return y; /* 세로좌표(y) 반환 */
}
float game_ui_facility_details(GameApp *a, const CoreBuildingView *b, float x, float y, float width) { /* 화면UI facility details 관련 처리를 수행함 */
    CoreMedicalView med; /* med 저장 공간을 선언함 */
    if (core_expansion_medical(a->session.world, b->id, &med) == CORE_OK) {
        ui_small(&a->ui, x, y, med.qualified ? UI_GOOD : UI_BAD, u8"의료진 %d/%d명 · %s", med.workers,
                 b->worker_slots, med.qualified ? u8"자격 충족" : u8"자격 미달"); /* ui_small 호출의 후속 인자를 지정함: b->worker_slots, med.qualified ? u8"자격 충족" : u8"자격 미달") */
        DrawTexturePro(a->assets.clinic_icon, (Rectangle){0, 0, 64, 64},
                       (Rectangle){x + width - 24, y, 22, 22}, (Vector2){0, 0}, 0, WHITE);
        y += 25; /* 세로좌표(y): 25 더함 */
        ui_wrap(&a->ui, (Rectangle){x, y, width, 72}, UI_TEXT,
                TextFormat(u8"지능 최고 %d / 필요%d · 합계 %d / 필요%d\n최소 실제 근무 %d명 · 기본 %d명/일",
                           med.highest, med.required_highest, med.intellect_sum, med.required_sum, /* TextFormat 호출의 후속 인자를 지정함: med.highest, med.required_highest, med.intellect_sum, med.required_sum */
                           med.required_workers, med.base_patients));
        y += 76;
        ui_small(&a->ui, x, y, UI_TEXT, u8"약초 %d/환자 · 중증+1 · 역병환자+1", med.herbs); /* 작은 글씨로 안내 문구를 표시함 */
        y += 25;
        ui_small(&a->ui, x, y, UI_MUTED, u8"오늘 치료 %d명 · 대기 %d명", med.treated, med.waiting);
        y += 28; /* 세로좌표(y): 28 더함 */
    }
    CoreHarvestView harvest;
    if (core_expansion_harvest(a->session.world, b->id, &harvest) == CORE_OK) { /* core_expansion_harvest(a->session.world, b->id, &harvest) == CORE_OK 조건에 따라 분기함 */
        ui_wrap(&a->ui, (Rectangle){x, y, width, 78}, UI_TEXT,
                TextFormat(u8"작기 노동 %.1f인시\n%d년 수확 %.3f / 분배 %.3f\n미수령 %.3f · 창고가 비면 수령",
                           b->crop_labor_milli / 60000.0, harvest.year, harvest.total_milli / 1000.0, /* TextFormat 호출의 후속 인자를 지정함: b->crop_labor_milli / 60000.0, harvest.year, harvest.total_milli / 10… */
                           harvest.released_milli / 1000.0, harvest.pending_milli / 1000.0));
        y += 84; /* 세로좌표(y): 84 더함 */
    }
    if (b->type == CORE_BLD_LIGHTHOUSE) {
        int water = core_expansion_adjacent_water(a->session.world, b->type, b->x, b->y, b->rotation); /* 물(water): 초기값으로 core_expansion_adjacent_water 반환값 이용 */
        ui_wrap(&a->ui, (Rectangle){x, y, width, 94}, b->operating ? UI_GOOD : UI_BAD,
                TextFormat(u8"인접 호수 #%d · 가동 시야12칸\n같은 호수 중심10칸 어업 +15%%\n중첩 없음 · "
                           u8"유지비2금/일\n%s", /* 순서에 맞춰 u8"유지비2금/일\n%s" 초기 데이터를 배치함 */
                           water, b->operating ? u8"정상 가동" : u8"유지비 부족/가동 중지"));
        y += 100; /* 세로좌표(y): 100 더함 */
    }
    if (b->type == CORE_BLD_FISHING_SPOT || b->type == CORE_BLD_PORT) {
        CoreBoatView boats[CORE_EXP_MAX_BOATS]; /* boats[CORE_EXP_MAX_BOATS] 저장 공간을 선언함 */
        int32_t count = 0;
        int owned = 0, crew = 0, working = 0, returning = 0;
        if (core_expansion_copy_boats(a->session.world, boats, CORE_EXP_MAX_BOATS, &count) == CORE_OK) /* core_expansion_copy_boats(a->session.world, boats, CORE_EXP_MAX_BOATS, &count) == CORE_OK 조건에 따라 분기함 */
            for (int i = 0; i < count; i++)
                if (boats[i].port_id == b->id) {
                    owned++; /* owned를 1 증가시킴 */
                    crew += boats[i].crew_count;
                    working += boats[i].fishing_phase > 0;
                    returning += boats[i].returning != 0; /* ing += boats[i].returning != 0 반환 */
                }
        ui_wrap(
            &a->ui, (Rectangle){x, y, width, 86}, UI_TEXT, /* ui_wrap 호출의 후속 인자를 지정함: &a->ui, (Rectangle){x, y, width, 86}, UI_TEXT */
            TextFormat(
                u8"%s %d척 · 승무원%d명\n척당 최대2명 · 그물 조업%d / 귀항%d\n유효한 호숫가에서 출항합니다.",
                b->type == CORE_BLD_PORT ? u8"고급 어선" : u8"소형 어선", owned, crew, working, returning)); /* TextFormat 호출의 후속 인자를 지정함: b->type == CORE_BLD_PORT ? u8"고급 어선" : u8"소형 어선", owned, crew, workin… */
        y += 91;
        if (!owned && b->working_now) {
            ui_small(&a->ui, x, y, UI_MUTED, u8"출항 대기 / 선박 표시 한도 · 생산 유지"); /* 작은 글씨로 안내 문구를 표시함 */
            y += 25; /* 세로좌표(y): 25 더함 */
        }
    }
    return y; /* 세로좌표(y) 반환 */
}
void game_ui_building_hover(GameApp *a) { /* 화면UI 건물 hover 관련 처리를 수행함 */
    if (a->ui.tooltip[0] || a->panel != PANEL_NONE || !a->in_game) /* a->ui.tooltip[0] || a->panel != PANEL_NONE || !a->in_game 조건에 따라 분기함 */
        return;
    Vector2 mouse = GetMousePosition(), world = GetScreenToWorld2D(mouse, game_gpu_screen_camera(a));
    if (mouse.y < 132 || mouse.y >= GetScreenHeight() - 248 || mouse.x >= GetScreenWidth() - 350) /* mouse.y < 132 || mouse.y >= GetScreenHeight() - 248 || mouse.x >= GetScreenWidth() - 350 조건에 따라 분기함 */
        return;
    for (int i = a->session.villager_count - 1; i >= 0; i--) {
        CoreVillagerView *v = &a->session.villagers[i]; /* 주민 조회값(v): 초기값으로 &a->session.villagers[i] 이용 */
        GameActor *actor = game_actor(&a->session, v->id);
        if (!actor || actor->indoor >= .5f || actor->boat_port)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        Rectangle body = {actor->position.x * 16 - 12, actor->position.y * 16 - 24, 24, 24};
        if (CheckCollisionPointRec(world, body)) {
            int p = (int)actor->position.y * a->session.summary.map_width + (int)actor->position.x; /* p: 초기값으로 (int)actor->position.y * a->session.summary.map_width + (int)actor->posit… 이용 */
            if (p < 0 || p >= a->session.cells ||
                (a->session.visibility[p] < 2 && !v->incoming && v->state != CORE_VS_LEAVING))
                continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), u8"%s #%d\n건강 %d / 100 · %s", v->name,
                     v->personal_id, v->health, fmt_villager_state(v->state));
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    for (int i = a->session.enemy_count - 1; i >= 0; i--) { /* int i = a->session.enemy_count - 1부터 i >= 0 동안 반복함 */
        GameEnemy *e = &a->session.enemies[i];
        if (e->hp <= 0 || e->pending_spawn)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        int p = (int)e->actor.position.y * a->session.summary.map_width + (int)e->actor.position.x;
        if (p < 0 || p >= a->session.cells || a->session.visibility[p] < 2)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        float w = e->info.width_milli * .016f, h = e->info.height_milli * .016f;
        if (CheckCollisionPointRec(
                world, (Rectangle){e->actor.position.x * 16 - w / 2, e->actor.position.y * 16 - h, w, h})) { /* if의 조건식에 world, (Rectangle){e->actor.position.x * 16 - w / 2, e->actor.position.y *… 항목을 결합함 */
            snprintf(
                a->ui.tooltip, sizeof(a->ui.tooltip), u8"%s\nHP %d/%d · 공격%d · 사거리%d", e->info.name,
                e->hp, e->def.hp, /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                game_enemy_damage(&a->session, e,
                                  e->attack_kind == 2 ? game_building(&a->session, e->attack_target) : NULL),
                e->def.range); /* game_enemy_damage 호출의 후속 인자를 지정함: e->def.range) */
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    for (int i = a->session.animal_count - 1; i >= 0; i--) { /* int i = a->session.animal_count - 1부터 i >= 0 동안 반복함 */
        CoreAnimalView *animal = &a->session.animals[i];
        if (!animal->alive || animal->hp <= 0 || animal->owner)
            continue; /* 현재 반복 항목의 나머지 처리를 건너뜀 */
        GameAnimalActor *actor = &a->session.animal_actors[i];
        int p = (int)actor->position.y * a->session.summary.map_width + (int)actor->position.x;
        if (p < 0 || p >= a->session.cells || a->session.visibility[p] < 2) /* p < 0 || p >= a->session.cells || a->session.visibility[p] < 2 조건에 따라 분기함 */
            continue;
        CoreAnimalInfo info;
        core_expansion_animal_info(animal->kind, &info); /* 동물종의 이름·생태·전투 기본값을 조회함 */
        float w = info.width_milli * .016f, h = info.height_milli * .016f;
        if (CheckCollisionPointRec(
                world, (Rectangle){actor->position.x * 16 - w / 2, actor->position.y * 16 - h, w, h})) { /* if의 조건식에 world, (Rectangle){actor->position.x * 16 - w / 2, actor->position.y * 16 … 항목을 결합함 */
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), u8"%s\nHP %d/%d · 공격%d\n식량%d · 가죽%d",
                     info.name, animal->hp, info.hp, info.attack, info.food, info.leather);
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    CoreWanderingMerchantView *merchant = &a->session.wandering; /* 상인(merchant): 초기값으로 &a->session.wandering 이용 */
    if (merchant->state != CORE_MERCHANT_DORMANT) {
        int p = merchant->y_milli / 1000 * a->session.summary.map_width + merchant->x_milli / 1000;
        if (p >= 0 && p < a->session.cells && a->session.visibility[p] >= 2 && /* p >= 0 && p < a->session.cells && a->session.visibility[p] >= 2 && 조건에 따라 분기함 */
            CheckCollisionPointRec(
                world, (Rectangle){merchant->x_milli * .016f - 12, merchant->y_milli * .016f - 24, 24, 24})) {
            snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), u8"떠돌이 상인\n%s · 제안%d종", /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                     merchant->state == CORE_MERCHANT_TRADING ? u8"교환 가능" : u8"이동 중",
                     merchant->offer_count);
            return; /* 현재 함수 처리를 끝냄 */
        }
    }
    int id = game_hover_building(a, mouse); /* 식별자(id): 초기값으로 game_hover_building 반환값 이용 */
    CoreBuildingView *b = game_building(&a->session, id);
    if (!b)
        return; /* 현재 함수 처리를 끝냄 */
    CoreExpansionBuildingInfo info;
    core_expansion_building_info(b->type, &info);
    char description[512]; /* description[512] 저장 공간을 선언함 */
    fmt_building_description(a->session.world, b->type, description, sizeof(description));
    const char *state = b->state == CORE_BSTATE_CONSTRUCTING ? u8"공사 중"
                        : b->state == CORE_BSTATE_RUINED     ? u8"파괴됨" /* fmt_building_description 호출의 후속 인자를 지정함: : b->state == CORE_BSTATE_RUINED ? u8"파괴됨" */
                        : b->operating                       ? u8"운영 중"
                                                             : u8"운영 중지";
    CoreMedicalView med; /* med 저장 공간을 선언함 */
    if (core_expansion_medical(a->session.world, id, &med) == CORE_OK)
        snprintf(a->ui.tooltip, sizeof(a->ui.tooltip),
                 u8"%s · %s\n의료진 %d/%d · %s\n오늘 진료%d · 기본%d/일 · 약초%d/인\nHP %d/%d · %s", /* 순서에 맞춰 u8"%s · %s\n의료진 %d/%d · %s\n오늘 진료%d · 기본%d/일 · 약초%d/인\nHP %d/%d · %s" 초기 데이터를 배치함 */
                 info.name, core_expansion_rank_name(info.rank), med.workers, b->worker_slots,
                 med.qualified ? u8"자격 충족" : u8"자격 미달", med.treated, med.base_patients, med.herbs,
                 b->hp, b->max_hp, state); /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
    else
        snprintf(a->ui.tooltip, sizeof(a->ui.tooltip),
                 u8"%s · %s\n직원 %d/%d · %s\nHP %d/%d · 유지비%d금/일\n%s", info.name, /* 순서에 맞춰 u8"%s · %s\n직원 %d/%d · %s\nHP %d/%d · 유지비%d금/일\n%s", info.name 초기 데이터를 배치함 */
                 core_expansion_rank_name(info.rank), b->working_now, b->worker_slots, state, b->hp,
                 b->max_hp, b->upkeep, description); /* core_expansion_rank_name 호출의 후속 인자를 지정함: b->max_hp, b->upkeep, description) */
}
