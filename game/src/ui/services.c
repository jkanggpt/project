/* services_ui.c — 방문 상인, 가구 구성원, 급수·연구 예보 검사창 */
#include "app.h"
#include "format.h"
#include <stdio.h> /* stdio.h의 선언을 이용함 */
static Rectangle box(float x, float y, float w, float h) { return (Rectangle){x, y, w, h}; } /* box: (Rectangle){x, y, w, h} 반환 */
int game_ui_merchant_details(GameApp *a, float x, float *yy, float width) { /* 화면UI 상인 details 관련 처리를 수행함 */
    if (a->selection_kind != 5) /* a->selection_kind != 5 조건에 따라 분기함 */
        return 0;
    GameUi *u = &a->ui;
    CoreWanderingMerchantView m; /* m 저장 공간을 선언함 */
    core_expansion_merchant_view(a->session.world, &m);
    float y = *yy;
    ui_text(u, x, y, UI_GOLD, u8"떠돌이 상인"); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    y += 36;
    DrawTexturePro(a->assets.merchant_portrait, (Rectangle){0, 0, 96, 58}, box(x, y, 76, 48), (Vector2){0, 0},
                   0, WHITE); /* DrawTexturePro 호출의 후속 인자를 지정함: 0, WHITE) */
    ui_small(u, x + 85, y + 8, UI_TEXT, "%s",
             m.state == CORE_MERCHANT_TRADING    ? u8"교환 가능"
             : m.state == CORE_MERCHANT_ENTERING ? u8"영주관으로 이동" /* ui_small 호출의 후속 인자를 지정함: : m.state == CORE_MERCHANT_ENTERING ? u8"영주관으로 이동" */
             : m.state == CORE_MERCHANT_LEAVING  ? u8"퇴장 중"
                                                 : u8"다음 방문 대기");
    y += 60; /* 세로좌표(y): 60 더함 */
    if (m.state != CORE_MERCHANT_TRADING) {
        ui_wrap(u, box(x, y, width, 90), UI_MUTED,
                u8"영주관에 도착한 뒤 3일간 거래합니다. 다음 방문까지 24~36일입니다."); /* 순서에 맞춰 u8"영주관에 도착한 뒤 3일간 거래합니다. 다음 방문까지 24~36일입니다.") 초기 데이터를 배치함 */
        *yy = y + 100;
        return 1; /* 1 반환 */
    }
    ui_small(u, x, y, UI_TEXT, u8"남은 시간 %.1f시간 · 방문 #%d",
             (m.expires_tick - a->session.summary.tick) / 6.0, m.visit_id); /* ui_small 호출의 후속 인자를 지정함: (m.expires_tick - a->session.summary.tick) / 6.0, m.visit_id) */
    y += 29;
    for (int i = 0; i < m.offer_count; i++) {
        CoreBarterRecipe r; /* r 저장 공간을 선언함 */
        core_expansion_barter_recipe(m.recipe_ids[i], &r);
        CoreSummaryView *s = &a->session.summary;
        char title[256]; /* title[256] 저장 공간을 선언함 */
        int icon = !m.remaining[i] ? 2 : m.last_offer == r.id ? 1 : 0;
        DrawTexturePro(a->assets.soil_markers, (Rectangle){icon * 128.0f, 128, 128, 128},
                       box(x + width - 25, y, 22, 22), (Vector2){0, 0}, 0, WHITE); /* 영역 처리에 box 함수를 이용함 */
        ui_small(u, x, y, UI_GOLD, u8"%s · 상대혜택 +%.1f%%", r.code, r.benefit_bp / 100.0);
        y += 24;
        int resources[2] = {r.pay_resource, r.get_resource}, amounts[2] = {r.pay_count, r.get_count}; /* resources[2]: 배열·구조체 초기 항목을 지정함 */
        for (int k = 0; k < 2; k++) {
            Texture2D t = a->assets.resources[resources[k]];
            DrawTexturePro(t, box(0, 0, (float)t.width, (float)t.height), box(x, y, 23, 23), (Vector2){0, 0}, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                           0, WHITE);
            ui_small(u, x + 30, y + 2, UI_TEXT, u8"%s %s %d", k ? u8"받기" : u8"내기",
                     fmt_resource_name(resources[k]), amounts[k]); /* 자원 번호의 한글 표시 이름을 구함 */
            y += 28;
        }
        int reason = m.remaining[i] < 1                           ? 1 /* 사유(reason): 초기값으로 m.remaining[i] < 1 ? 1 이용 */
                     : s->resources[r.pay_resource] < r.pay_count ? 2
                     : s->resource_capacity[r.get_resource] > 0 &&
                             s->resources[r.get_resource] + r.get_count > s->resource_capacity[r.get_resource] /* int reason의 초기값·계산식을 이어 구성함 */
                         ? 3
                         : 0;
        snprintf(title, sizeof(title), /* 버퍼 한도 안에서 서식 문자열을 만듦 */
                 reason == 1   ? u8"교환 완료 (0회)"
                 : reason == 2 ? u8"지불 자원 부족 (%d회)"
                 : reason == 3 ? u8"창고 공간 부족 (%d회)" /* snprintf 서식에 대응하는 후속 출력 필드를 전달함 */
                               : u8"교환 (%d회 남음)",
                 m.remaining[i]);
        if (ui_button(u, box(x, y, width, 33), title, !reason, 0, NULL)) { /* ui_button(u, box(x, y, width, 33), title, !reason, 0, NULL) 조건에 따라 분기함 */
            int32_t deny = 0;
            int rc =
                core_expansion_merchant_trade(a->session.world, m.visit_id, r.id, m.last_nonce + 1, &deny); /* 상인 거래 처리에 core_expansion_merchant_trade 함수를 이용함 */
            game_app_result(a, rc, deny, 0);
            game_session_refresh(&a->session);
            core_expansion_merchant_view(a->session.world, &m); /* 상인 조회정보 처리에 core_expansion_merchant_view 함수를 이용함 */
        }
        y += 47; /* 세로좌표(y): 47 더함 */
    }
    *yy = y;
    return 1; /* 1 반환 */
}
float game_ui_services_details(GameApp *a, const CoreBuildingView *b, float x, float y, float width) { /* 화면UI services details 관련 처리를 수행함 */
    GameUi *u = &a->ui; /* UI 상태(u): 초기값으로 &a의 화면UI(ui) 이용 */
    y = game_ui_facility_details(a, b, x, y, width);
    if(b->type==CORE_BLD_PEST_CONTROL){
        ui_small(u,x,y,UI_TEXT,u8"영지 오늘 포획 %d · 오늘 순찰 인원 %d",a->session.pest_summary.removed_today,a->session.pest_summary.patrol_workers_today);y+=28; /* 작은 글씨로 안내 문구를 표시함 */
        if(ui_button(u,box(x,y,width,34),u8"위생·방역 현황",1,0,NULL))game_app_open(a,PANEL_PESTS);y+=44;
    }
    if (b->type == CORE_BLD_WELL || b->type == CORE_BLD_WATER_TOWER) { /* b->type == CORE_BLD_WELL || b->type == CORE_BLD_WATER_TOWER 조건에 따라 분기함 */
        int32_t radius, capacity, served;
        core_expansion_water_provider(a->session.world, b->id, &radius, &capacity, &served);
        ui_small(u, x, y, UI_TEXT, u8"급수 %d/%d명 · 반경 %d", served, capacity, radius); /* 작은 글씨로 안내 문구를 표시함 */
        y += 28;
        if (b->type == CORE_BLD_WATER_TOWER) {
            ui_wrap(u, box(x, y, width, 70), UI_GOOD, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                    u8"급수받는 주민의 위생 +6/일 (자연 감소 포함 +1). 우물과 "
                    u8"중첩되지 않습니다.");
            y += 76; /* 세로좌표(y): 76 더함 */
        }
    }
    if (b->type == CORE_BLD_OBSERVATORY) { /* b->type == CORE_BLD_OBSERVATORY 조건에 따라 분기함 */
        CoreForecastView f;
        core_expansion_forecast(a->session.world, b->id, &f);
        ui_small(u, x, y, UI_GOLD, u8"사건 예보 · 최대 %d일", f.horizon); /* 작은 글씨로 안내 문구를 표시함 */
        y += 28;
        if (f.reason) {
            ui_wrap(u, box(x, y, width, 76), UI_BAD, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                    u8"지능 5 이상 직원이 실제 근무해야 예보합니다. 근무 외 시간에는 "
                    u8"예보가 중지됩니다.");
            y += 82; /* 세로좌표(y): 82 더함 */
        }
        {
            ui_small(u, x, y, UI_MUTED, u8"%d일 갱신%s · 습격 제외", f.last_day, /* 작은 글씨로 안내 문구를 표시함 */
                     f.stale ? u8" (과거 기록)" : "");
            y += 26;
            ui_small(u,x,y,UI_TEXT,u8"관측 예보 %d건 · 상단 ‘사건 예보 목록’에서 확인",f.count); /* 작은 글씨로 안내 문구를 표시함 */
            y+=28; /* 긴 예보 본문은 독립 목록에 표시함 */
            if (!f.count) {
                ui_small(u, x, y, UI_MUTED, u8"관측된 예정 사건 없음"); /* 작은 글씨로 안내 문구를 표시함 */
                y += 28; /* 세로좌표(y): 28 더함 */
            }
        }
    } /* 현재 조건·반복 블록의 처리를 마침 */
    if (b->resident_slots > 0) {
        ui_text(u, x, y, UI_GOLD, u8"실제 거주자 %d명", b->residents);
        y += 34; /* 세로좌표(y): 34 더함 */
        for (int i = 0; i < a->session.villager_count; i++) {
            const CoreVillagerView *v = &a->session.villagers[i];
            if (v->home_id != b->id) /* v->home_id != b->id 조건에 따라 분기함 */
                continue;
            char label[192], job[80];
            game_building_label(&a->session, v->workplace_id, job, sizeof(job)); /* 건물 표시문구 처리에 game_building_label 함수를 이용함 */
            snprintf(label, sizeof(label), u8"#%d %s · %s", v->personal_id, v->name, job);
            game_portrait(a, v->appearance, box(x, y, 38, 38));
            if (ui_button(u, box(x + 44, y, width - 44, 35), label, 1, 0, u8"주민 프로필 열기")) { /* ui_button(u, box(x + 44, y, width - 44, 35), label, 1, 0, u8"주민 프로필 열기") 조건에 따라 분기함 */
                a->profile_home = b->id;
                game_select(a, 2, v->id);
                return y + 44; /* y + 44 반환 */
            }
            y += 41;
            ui_wrap(u, box(x, y, width, 88), UI_MUTED, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
                    TextFormat(u8"%s · 건강 %d · 행복 %d\n기분 %+d · 위생 %d · 식수 %d",
                               fmt_villager_state(v->state), v->health, v->happiness, v->mood, v->hygiene,
                               v->water)); /* fmt_villager_state 호출의 후속 인자를 지정함: v->water)) */
            y += 92; /* 세로좌표(y): 92 더함 */
        }
    }
    return y; /* 세로좌표(y) 반환 */
}

void game_ui_pest_status(GameApp *a,Rectangle panel) { /* 화면UI pest 처리상태 관련 처리를 수행함 */
    GameUi *u=&a->ui;GameSession *s=&a->session;CorePestSummaryView p=s->pest_summary; /* UI 상태(u): 초기값으로 &a->ui;GameSession *s=&a->session;CorePestSummaryView p=s->pest_summary 이용 */
    float x=panel.x+30,y=panel.y+76,width=panel.width-60;
    DrawTexturePro(a->assets.pest_icons[0],(Rectangle){0,0,64,64},box(x,y,48,48),(Vector2){0,0},0,WHITE);
    ui_text(u,x+62,y,UI_GOLD,u8"쥐 %d / %d · 오늘 포획 %d",p.total_rats,CORE_MAX_PESTS,p.removed_today); /* 서식에 맞춘 본문 문구를 화면에 표시함 */
    ui_small(u,x+62,y+30,UI_TEXT,u8"가동 방역소 %d / %d · 오늘 실제 순찰 %d명",p.active_pest_centers,p.installed_pest_centers,p.patrol_workers_today);
    y+=70;
    CoreEventLayers layers={0};(void)core_expansion_events(s->world,&layers); /* layers: 배열·구조체 초기 항목을 지정함 */
    if(layers.plague_days)
        ui_small(u,x,y,UI_TEXT,u8"주거 영향 쥐 %d · 오염도 R %d%% · 전파 %.1f%%",p.affected_rats,p.density_percent,p.plague_spread_permille/10.0);
    else ui_small(u,x,y,UI_TEXT,u8"평시 위생 저하 · 주거 영향 쥐 %d · 오늘 오염도 R %d%%",p.affected_rats,p.density_percent); /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    y+=29;
    ui_small(u,x,y,UI_MUTED,u8"R은 자정 집계 · 저장 시설 주변 쥐 %d · 쥐는 수렵·처치 보상 대상에서 제외",p.storage_rats);y+=32;
    CoreExpansionBuildingInfo info;core_expansion_building_info(CORE_BLD_PEST_CONTROL,&info); /* 정보(info) 저장 공간을 선언함 */
    ui_small(u,x,y,UI_MUTED,u8"방역소: %s 해금 · 반경 %d칸 · 1인 하루 %d마리 · 약초 %d마리당 1개",core_expansion_rank_name(info.rank),info.radius,CORE_PEST_DAILY_LIMIT,CORE_PEST_HERB_STEP);y+=31;
    float top=y,bottom=panel.y+panel.height-32;int rows=0;
    for(int i=0;i<s->villager_count;i++){CoreBuildingView *b=game_building(s,s->villagers[i].workplace_id);rows+=b && b->type==CORE_BLD_PEST_CONTROL;} /* int i=0부터 i<s->villager_count 동안 반복함 */
    int visible=(int)((bottom-top)/58),maximum=rows>visible?rows-visible:0;
    if(CheckCollisionPointRec(GetMousePosition(),box(x,top,width,bottom-top)))a->scroll-=(int)(GetMouseWheelMove()*3);
    if(a->scroll<0)a->scroll=0;if(a->scroll>maximum)a->scroll=maximum; /* a->scroll<0 조건에 따라 분기함 */
    ui_clip_begin((int)x,(int)top,(int)width,(int)(bottom-top));int row=0;
    for(int i=0;i<s->villager_count;i++){
        CoreVillagerView *v=&s->villagers[i];CoreBuildingView *b=game_building(s,v->workplace_id);if(!b || b->type!=CORE_BLD_PEST_CONTROL)continue; /* 주민 조회값(v): 초기값으로 &s->villagers[i];CoreBuildingView *b=game_building(s,v->workplace_id);if(… 이용 */
        if(row++<a->scroll)continue;if(y+54>bottom)break;
        CorePestWorkerView worker={0};(void)core_get_pest_worker(s->world,v->id,&worker,sizeof(worker));
        char label[96];game_building_label(s,b->id,label,sizeof(label)); /* label[96] 저장 공간을 선언함 */
        game_portrait(a,v->appearance,box(x,y,42,42));
        ui_small(u,x+52,y,UI_TEXT,u8"%s · %s",v->name,label);
        ui_small(u,x+52,y+25,UI_MUTED,u8"E %.2f · 오늘 %d/%d · 포획 대기 %d게임분%s",v->work_efficiency/100.0,worker.kills_today,CORE_PEST_DAILY_LIMIT,worker.cooldown_minutes,worker.working?u8" · 포획 중":"");y+=58; /* 작은 글씨로 안내 문구를 표시함 */
    }
    if(!rows)ui_wrap(u,box(x,y,width,80),UI_MUTED,u8"배치된 방역원이 없습니다. 방역소에 직원을 배치하면 근무 시간에 순찰하고 쥐를 제거합니다.");
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
}

/* 누적 일자를 읽기 쉬운 게임 달력 날짜로 바꿈 */
static void forecast_date(int day,char *out,size_t size) { /* forecast_date 함수의 처리 범위를 정의함 */
    static const char *const seasons[4]={u8"봄",u8"여름",u8"가을",u8"겨울"};
    int n=day>0?day-1:0; /* 저장된 과거 기록의 날짜도 안전하게 표시함 */
    snprintf(out,size,u8"%d년 %s %d일",n/48+1,seasons[n/12%4],n%12+1);
}
void game_forecast_panel(GameApp *a,Rectangle panel) { /* 사건별 아이콘과 예상 날짜를 목록으로 그림 */
    GameUi *u=&a->ui;CoreForecastView f={0};
    const CoreBuildingView *b=game_building(&a->session,a->selected_building);
    if(!b || b->type!=CORE_BLD_OBSERVATORY) { /* 철거된 천문대의 이전 선택을 처리함 */
        ui_small(u,panel.x+28,panel.y+72,UI_MUTED,u8"천문대를 선택해 주세요.");return;
    }
    core_expansion_forecast(a->session.world,b->id,&f); /* 예보 처리에 core_expansion_forecast 함수를 이용함 */
    ui_small(u,panel.x+28,panel.y+64,UI_GOLD,u8"%d건 · 관측 범위 최대 %d일 · 습격 제외",f.count,f.horizon);
    ui_small(u,panel.x+28,panel.y+94,f.stale||f.reason?UI_BAD:UI_MUTED,
             u8"%d일 갱신%s%s",f.last_day,f.stale?u8" · 과거 관측 기록":"",f.reason?u8" · 관측 근무 대기":""); /* 마지막 관측일과 갱신 지연 사유를 표시함 */
    Rectangle list={panel.x+24,panel.y+130,panel.width-48,panel.height-194}; /* 주민 목록처럼 창 안에서 스크롤함 */
    if(CheckCollisionPointRec(GetMousePosition(),list))a->forecast_scroll-=(int)(GetMouseWheelMove()*70);
    int maximum=(int)fmaxf(0,f.count*100.0f-list.height);
    a->forecast_scroll=a->forecast_scroll<0?0:a->forecast_scroll>maximum?maximum:a->forecast_scroll; /* a의 예보 스크롤(forecast_scroll): a->forecast_scroll<0?0:a->forecast_scroll>maximum?maximum:a->forecast_scr… 저장 */
    int order[CORE_EXP_FORECAST_MAX]; /* 날짜순으로 정렬하되 저장된 예보 배열은 보존함 */
    for(int i=0;i<f.count;i++) {
        int j=i;while(j && f.entries[order[j-1]].start_day>f.entries[i].start_day){order[j]=order[j-1];j--;}
        order[j]=i; /* order[j]: i 저장 */
    }
    ui_clip_begin((int)list.x,(int)list.y,(int)list.width,(int)list.height); /* 목록 바깥의 행을 잘라냄 */
    for(int i=0;i<f.count;i++) {
        const CoreForecastEntry *e=&f.entries[order[i]];
        Rectangle row={list.x,list.y+i*100-a->forecast_scroll,list.width,92}; /* 사각형(row): 배열·구조체 초기 항목을 지정함 */
        if(row.y+row.height<list.y || row.y>list.y+list.height)continue; /* 화면 밖 행은 생략함 */
        ui_box(row,UI_BG);
        int icon=e->type>0 && e->type<CORE_NATURE_COUNT?e->type-1:7;
        DrawTexturePro(a->assets.event_forecast,(Rectangle){(icon%4)*64.0f,(icon/4)*64.0f,64,64}, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                       (Rectangle){row.x+8,row.y+13,64,64},(Vector2){0,0},0,WHITE); /* 사건별 새 아이콘 이용 */
        float x=row.x+84;
        ui_small(u,x,row.y+6,UI_GOLD,u8"%s · 탐지율 %d%%",fmt_nature_name(e->type),e->confidence);
        char start[64],end[64];forecast_date(e->start_day,start,sizeof(start));forecast_date(e->end_day,end,sizeof(end)); /* 예상 시작일·종료일을 달력 문자열로 변환함 */
        ui_small(u,x,row.y+34,UI_TEXT,u8"예상 %s ~ %s",start,end); /* 단순 누적 일수 대신 달력 날짜를 표시함 */
        const char *status=e->status==1?u8"발생":e->status==2?u8"기간 내 미발생":e->status==3?u8"다른 사건 발생":u8"발생 여부 미확정";
        ui_small(u,x,row.y+62,e->status==2||e->status==3?UI_BAD:UI_MUTED,u8"%s%s",status,e->revised?u8" · 수정됨":""); /* 작은 글씨로 안내 문구를 표시함 */
    }
    if(!f.count)ui_small(u,list.x+16,list.y+24,UI_MUTED,u8"관측된 예정 사건이 없습니다."); /* 빈 목록도 명시함 */
    ui_clip_end();
    ui_small(u,panel.x+28,panel.y+panel.height-48,UI_MUTED,u8"직원이 실제 근무할 때 예보가 갱신됩니다. 예보는 확정 발생이 아닙니다."); /* 작은 글씨로 안내 문구를 표시함 */
}
