/* 드래곤 경보·습격 정산·전리품 보관함. 게임 판정과 지급은 코어에서만 합니다. */
#include "app.h"
#include "format.h"
#include <math.h> /* math.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h>

static const char *dragon_name(int difficulty) { /* 드래곤 이름 관련 처리를 수행함 */
    (void)difficulty;
    return u8"드래곤"; /* u8"드래곤" 반환 */
}
static const char *direction_name(int direction) { /* 방향 이름 관련 처리를 수행함 */
    static const char *const names[4] = {u8"북쪽", u8"동쪽", u8"남쪽", u8"서쪽"}; /* static const char *const names[4]: 배열·구조체 초기 항목을 지정함 */
    return direction >= 0 && direction < 4 ? names[direction] : u8"미공개";
}
static const char *action_name(int action) { /* action 이름 관련 처리를 수행함 */
    static const char *const names[4] = {u8"공중 충격파", u8"화염 브레스", u8"날개 폭풍", u8"화염탄"};
    return names[action >= 0 && action < 4 ? action : 0]; /* names[action >= 0 && action < 4 ? action : 0] 반환 */
}
void game_battle_reset(GameApp *a) { /* 전투 처리를 초기화함 */
    if (a->battle.minimap.id) /* a->battle.minimap.id 조건에 따라 분기함 */
        UnloadTexture(a->battle.minimap);
    memset(&a->battle, 0, sizeof(a->battle));
    memset(&a->loot, 0, sizeof(a->loot)); /* &a의 전리품(loot) 메모리를 0으로 채움 */
    a->battle.mini_tick = -1;
    a->battle.death_started = a->battle.impact_started = -100; /* a->battle.death_started: a->battle.impact_started = -100 저장 */
}
void game_battle_update_visual(GameApp *a, float delta) { /* 전투 갱신 visual 관련 처리를 수행함 */
    if (a->in_game && a->speed > 0 && a->panel == PANEL_NONE && !a->raid_alert_id) /* a->in_game && a->speed > 0 && a->panel == PANEL_NONE && !a->raid_alert_id 조건에 따라 분기함 */
        a->battle.anim_clock += delta;
    CoreDragonRaidView *d = &a->session.dragon;
    if (d->impact_serial != a->battle.impact_serial) { /* d->impact_serial != a->battle.impact_serial 조건에 따라 분기함 */
        a->battle.impact_serial = d->impact_serial;
        a->battle.impact_action = d->impact_action;
        if(d->action_stage==3)a->battle.impact_started = a->battle.anim_clock; /* d->action_stage==3 조건에 따라 분기함 */
    }
}
void game_battle_profile_sync(GameApp *a) { /* 전투 기준점 동기화 관련 처리를 수행함 */
    if(a->automated || a->review || a->stress)return;
    char dir[GAME_PATH_BYTES];if(!game_join_path(dir,sizeof(dir),a->user_dir,"profile"))return;
    if(!a->dragon_profile_loaded){(void)game_dragon_profile_load(&a->dragon_profile,dir);a->dragon_profile_loaded=1;} /* a의 드래곤 기준점 불러옴(dragon_profile_loaded) 값이 비어 있는지 확인함 */
    CoreDragonRaidView *d=&a->session.dragon;
    if(a->in_game && d->state==CORE_DRAGON_DEFEATED && d->medal_owned && !d->medal_disqualified && !(a->test_tools.flags&CORE_TEST_ENABLED)) {
        int difficulty=a->session.summary.difficulty; /* 난이도(difficulty): 초기값으로 a->session.summary.difficulty 이용 */
        if(game_dragon_profile_award(&a->dragon_profile,difficulty,d->raid_balance_revision<2?"":a->session.summary.castle_name,d->raid_balance_revision<2?0:a->session.summary.day,1)) {a->dragon_profile_dirty=1;a->dragon_medal_new_mask|=1<<difficulty;}
    }
    if(a->dragon_profile_dirty && GetTime()>=a->dragon_profile_retry_after){ /* a->dragon_profile_dirty && GetTime()>=a->dragon_profile_retry_after 조건에 따라 분기함 */
        if(game_dragon_profile_save(&a->dragon_profile,dir))a->dragon_profile_dirty=0;
        else a->dragon_profile_retry_after=GetTime()+5; /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    }
}
void game_battle_sync(GameApp *a) { /* 전투 동기화 관련 처리를 수행함 */
    game_battle_profile_sync(a);
    if (!a->in_game || !a->session.world || a->automated || a->review || a->stress ||
        a->panel == PANEL_TEST_TOOLS || a->panel == PANEL_OUTCOME || /* if의 조건식에 a->panel == PANEL_TEST_TOOLS || a->panel == PANEL_OUTCOME || 항목을 결합함 */
        a->session.summary.outcome == CORE_OUTCOME_LOST)
        return;
    CoreBattleNoticeView notice; /* 알림(notice) 저장 공간을 선언함 */
    CoreRaidResultView report;
    int has_notice = core_get_battle_notice(a->session.world, &notice, sizeof(notice)) == CORE_OK;
    while (has_notice && notice.kind >= CORE_BATTLE_NOTICE_PREPARATION) { /* has_notice && notice.kind >= CORE_BATTLE_NOTICE_PREPARATION인 동안 반복함 */
        game_app_notice(a, notice.kind == CORE_BATTLE_NOTICE_PREPARATION
            ? u8"드래곤 레이드 임박 — 새로운 돌발 사건이 발생하지 않습니다"
            : u8"드래곤이 영지의 시야에 포착되었습니다! 접근 속도가 느려집니다."); /* game_app_notice 호출의 후속 인자를 지정함: : u8"드래곤이 영지의 시야에 포착되었습니다! 접근 속도가 느려집니다.") */
        if(notice.kind==CORE_BATTLE_NOTICE_SPOTTED)a->battle.spotted_until=a->battle.anim_clock+12;
        (void)core_acknowledge_battle_notice(a->session.world, notice.sequence);
        has_notice=core_get_battle_notice(a->session.world,&notice,sizeof(notice))==CORE_OK; /* has 알림(has_notice): core_get_battle_notice(a->session.world,&notice,sizeof(notice))==CORE_OK 저장 */
    }
    int has_report = core_get_raid_result(a->session.world, 0, &report, sizeof(report)) == CORE_OK && /* has 보고서(has_report): 초기값으로 core_get_raid_result(a->session.world, 0, &report, sizeof(report)) == COR… 이용 */
                     !report.acknowledged;
    if (has_report && report.reason == CORE_RAID_FORCED) {
        (void)core_acknowledge_raid_result(a->session.world, report.raid_id); /* acknowledge 습격 결과 처리에 core_acknowledge_raid_result 함수를 이용함 */
        has_report = 0; /* 결전 대비 철수는 기록에 남기고 긴급 경보와 연속 팝업을 만들지 않습니다. */
    }
    if (!has_notice && !has_report) {
        if (a->panel == PANEL_BATTLE && a->battle.automatic) { /* a->panel == PANEL_BATTLE && a->battle.automatic 조건에 따라 분기함 */
            a->battle.automatic = 0;
            game_app_close(a); /* 앱 닫기 처리에 game_app_close 함수를 이용함 */
        }
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (a->panel == PANEL_BATTLE && !a->battle.automatic)
        return; /* 현재 함수 처리를 끝냄 */
    if (a->panel != PANEL_BATTLE) {
        if (a->raid_alert_id) {
            a->speed = a->raid_alert_speed; /* a의 속도(speed): a의 습격 alert 속도(raid_alert_speed) 저장 */
            a->raid_alert_id = 0;
        }
        game_app_open(a, PANEL_BATTLE); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
        a->battle.scroll = 0;
    }
    a->battle.automatic = 1; /* a->battle.automatic: 1 저장 */
    if (has_notice) {
        if (a->battle.mode != 1 || a->battle.notice.sequence != notice.sequence)
            a->battle.scroll = 0; /* a->battle.scroll: 0 저장 */
        a->battle.mode = 1;
        if(a->battle.notice.sequence!=notice.sequence)a->battle.notice_started=GetTime();
        a->battle.notice = notice; /* a->battle.notice: 알림(notice) 저장 */
        if (notice.kind == CORE_BATTLE_NOTICE_SPAWN)
            a->camera.target = (Vector2){a->session.dragon.x_milli * .016f, a->session.dragon.y_milli * .016f};
    } else { /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        if (a->battle.mode != 2 || a->battle.report.raid_id != report.raid_id)
            a->battle.scroll = 0;
        a->battle.mode = 2; /* a->battle.mode: 2 저장 */
        a->battle.report = report; /* a->battle.report: 보고서(report) 저장 */
    }
}
void game_battle_dismiss(GameApp *a) { /* 전투 dismiss 관련 처리를 수행함 */
    if (!a->battle.automatic) {
        game_app_close(a);
        return; /* 현재 함수 처리를 끝냄 */
    }
    if (a->battle.mode == 1)
        (void)core_acknowledge_battle_notice(a->session.world, a->battle.notice.sequence); /* acknowledge 전투 알림 처리에 core_acknowledge_battle_notice 함수를 이용함 */
    else if (a->battle.mode == 2)
        (void)core_acknowledge_raid_result(a->session.world, a->battle.report.raid_id);
    game_battle_sync(a); /* 전투 동기화 처리에 game_battle_sync 함수를 이용함 */
}
int game_battle_event(GameApp *a, const CoreEventView *event) { /* 전투 사건 관련 처리를 수행함 */
    if (event->type == CORE_EVT_LOOT_GRANTED) { /* event->type == CORE_EVT_LOOT_GRANTED 조건에 따라 분기함 */
        game_loot_event(a, event->a);
        return 1; /* 1 반환 */
    }
    if (event->type == CORE_EVT_BATTLE_SHOT)
        return 1; /* 1 반환 */
    if (event->type == CORE_EVT_RAID_RESULT_READY) {
        game_battle_sync(a);
        return 1; /* 1 반환 */
    }
    if (event->type < CORE_EVT_DRAGON_WARNING || event->type > CORE_EVT_DRAGON_DEFEATED)
        return 0; /* 0 반환 */
    if (event->type == CORE_EVT_WYVERN_SPAWNED)
        return 1;
    char text[256]; /* text[256] 저장 공간을 선언함 */
    if (event->type == CORE_EVT_DRAGON_WARNING)
        snprintf(text, sizeof(text), u8"드래곤 경보 %d/6 · 5년 겨울1일 정오에 결전이 시작됩니다.", event->a);
    else if (event->type == CORE_EVT_DRAGON_SPAWNED) /* 앞 조건이 아니면 event->type == CORE_EVT_DRAGON_SPAWNED 조건에 따라 분기함 */
        snprintf(text, sizeof(text), u8"%s에서 %s 출현! 대공 방어탑으로 대응하세요.", direction_name(event->a),
                 dragon_name(a->session.summary.difficulty));
    else if (event->type == CORE_EVT_DRAGON_PHASE) /* 앞 조건이 아니면 event->type == CORE_EVT_DRAGON_PHASE 조건에 따라 분기함 */
        snprintf(text, sizeof(text), u8"드래곤 페이즈%d · 지상 와이번이 방어탑을 노립니다.", event->a);
    else
        snprintf(text, sizeof(text), u8"드래곤 토벌! 용의 심장을 획득했습니다. 왕성 승급 조건을 확인하세요."); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
    if (event->type == CORE_EVT_DRAGON_DEFEATED)
        a->battle.death_started = a->battle.anim_clock;
    game_app_notice(a, text); /* 화면에 표시할 알림 문구를 등록함 */
    game_sound(&a->assets, event->type == CORE_EVT_DRAGON_DEFEATED ? SND_FANFARE : SND_ALARM,
                a->settings.sfx_volume);
    game_battle_sync(a); /* 전투 동기화 처리에 game_battle_sync 함수를 이용함 */
    return 1;
}
static float resources(GameApp *a, const int *amounts, float x, float y, float width, Color color) { /* 자원목록 관련 처리를 수행함 */
    int slot = 0, columns = (int)(width / 160);
    if (columns < 1) columns = 1;
    for (int order = 0; order < CORE_RES_COUNT; order++) { /* int order = 0부터 order < CORE_RES_COUNT 동안 반복함 */
        int r = core_expansion_display_resource(order);
        if (!amounts[r]) continue;
        Texture2D icon = a->assets.resources[r]; /* 텍스처(icon): 초기값으로 a->assets.resources[r] 이용 */
        float xx = x + slot % columns * (width / columns), yy = y + slot / columns * 27;
        DrawTexturePro(icon, (Rectangle){0, 0, (float)icon.width, (float)icon.height},
                       (Rectangle){xx, yy, 23, 23}, (Vector2){0, 0}, 0, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
        ui_small(&a->ui, xx + 27, yy + 3, color, u8"%s %d", fmt_resource_name(r), amounts[r]);
        slot++; /* 슬롯(slot)를 1 증가시킴 */
    }
    if (!slot) ui_small(&a->ui, x, y + 3, UI_MUTED, u8"없음");
    return y + ((slot ? slot : 1) + columns - 1) / columns * 27; /* y + ((slot ? slot : 1) + columns - 1) / columns * 27 반환 */
}
static void notice_panel(GameApp *a, Rectangle box) { /* 알림 패널 관련 처리를 수행함 */
    CoreDragonRaidView *d = &a->session.dragon; /* 드래곤 상태(d): 초기값으로 &a->session.dragon 이용 */
    CoreBattleNoticeView *n = &a->battle.notice;
    const char *title = u8"최종 결전 준비";
    const char *description = u8"5년 겨울1일 정오, 영지 등급과 무관하게 드래곤이 찾아옵니다."; /* 설명(description): 초기값으로 u8"5년 겨울1일 정오, 영지 등급과 무관하게 드래곤이 찾아옵니다." 이용 */
    if (a->battle.automatic && n->kind == CORE_BATTLE_NOTICE_WARNING) {
        static const char *const titles[6] = {u8"드래곤의 전조", u8"그림자가 가까워집니다", u8"마지막 준비의 계절",
                                               u8"최종 방어 명령", u8"결전의 날", u8"드래곤 접근!"}; /* titles의 순서에 맞춰 u8"최종 방어 명령", u8"결전의 날", u8"드래곤 접근!"} 초기 데이터를 배치함 */
        title = titles[n->value >= 1 && n->value <= 6 ? n->value - 1 : 0];
        if (n->value == 6) description = u8"두 게임시간 후 출현합니다. 등장 방향은 출현할 때 공개됩니다.";
        else if (n->value == 5) description = u8"오늘 정오에 출현합니다. 일반 습격과 무작위 사건은 잠시 중지됩니다."; /* 앞 조건이 아니면 n->value == 5 조건에 따라 분기함 */
    } else if (a->battle.automatic && n->kind == CORE_BATTLE_NOTICE_SPAWN) {
        title = dragon_name(d->difficulty);
        description = u8"드래곤이 지도 외곽에서 영주관을 향해 직선으로 비행합니다. 영주관·대공탑이 공격하며, 착지 때 군사도 공격합니다."; /* 설명(description): u8"드래곤이 지도 외곽에서 영주관을 향해 직선으로 비행합니다. 영주관·대공탑이 공격하며, 착지 때 군사도 공격합니다." 저장 */
    } else if (a->battle.automatic && n->kind == CORE_BATTLE_NOTICE_PHASE) {
        title = n->value == 2 ? u8"P2 · 재앙의 날개" : u8"P3 · 종말의 화염";
        description = u8"새 공격과 지상 와이번 웨이브에 대비하세요. 와이번은 군사와 성벽으로 막을 수 있습니다."; /* 설명(description): u8"새 공격과 지상 와이번 웨이브에 대비하세요. 와이번은 군사와 성벽으로 막을 수 있습니다." 저장 */
    } else if (d->state == CORE_DRAGON_DEFEATED) {
        title = u8"드래곤 토벌 · 용의 심장 획득";
        description = u8"이제 왕성 승급에 필요한 심장을 갖췄습니다. 나머지 승급 조건을 채우고 왕성으로 올라가세요."; /* 설명(description): u8"이제 왕성 승급에 필요한 심장을 갖췄습니다. 나머지 승급 조건을 채우고 왕성으로 올라가세요." 저장 */
    }
    int level=a->battle.automatic && n->kind==CORE_BATTLE_NOTICE_WARNING?n->value:0;
    float icon_size=level?(float[]){48,52,56,60,64,72}[level-1]:n->kind==CORE_BATTLE_NOTICE_SPAWN?80.0f:n->kind==CORE_BATTLE_NOTICE_DEFEATED?72.0f:56.0f; /* icon 크기(icon_size): 초기값으로 level?(float[]){48,52,56,60,64,72}[level-1]:n->kind==CORE_BATTLE_NOTICE_S… 이용 */
    float title_size=level?(float[]){22,24,26,28,30,32}[level-1]:n->kind==CORE_BATTLE_NOTICE_SPAWN?34.0f:28.0f;
    float elapsed=(float)(GetTime()-a->battle.notice_started),duration=level==1?.25f:level>=5?.6f:.45f;
    float fade=a->battle.automatic?fminf(1,elapsed/duration):1; /* fade: 초기값으로 a->battle.automatic?fminf(1,elapsed/duration):1 이용 */
    float scale=fmaxf(.75f,fminf(1,box.width/800));icon_size*=scale;title_size*=scale;
    float pulse=level==2 && elapsed<.45f?1+.05f*sinf(elapsed/.45f*PI):1;
    DrawTexturePro(a->assets.dragon_raid_icon,(Rectangle){0,0,96,96},(Rectangle){box.x+24,box.y+18,icon_size*pulse,icon_size*pulse},(Vector2){0,0},0,Fade(WHITE,fade)); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
    DrawTextEx(a->assets.font,title,(Vector2){box.x+36+icon_size,box.y+25},title_size,0,Fade(UI_GOLD,fade));
    if(level>=3 && elapsed<duration)DrawRectangleLinesEx(box,level>=5?3.0f:1.5f,Fade(level>=5?MAROON:UI_GOLD,(1-fade)*.65f));
    Texture2D image = a->assets.dragon[0][0]; /* 텍스처(image): 초기값으로 a->assets.dragon[0][0] 이용 */
    if (image.id)
        DrawTexturePro(image, (Rectangle){image.width / 8.0f, 0, image.width / 8.0f, (float)image.height},
                       (Rectangle){box.x + box.width - 185, box.y + 70, 144, 115.2f}, (Vector2){0, 0}, 0, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
    float content_top=fmaxf(85,icon_size+32);
    float width = box.width - (image.id ? 225 : 56), y = box.y + content_top;
    y = ui_wrap_height(&a->ui, width, description) + y; /* 세로좌표(y): ui_wrap_height(&a->ui, width, description) + y 저장 */
    ui_wrap(&a->ui, (Rectangle){box.x + 28, box.y + content_top, width, y - box.y}, UI_TEXT, description);
    y += 30;
    if (d->state < CORE_DRAGON_ACTIVE) /* d->state < CORE_DRAGON_ACTIVE 조건에 따라 분기함 */
        ui_small(&a->ui, box.x + 28, y, UI_GOLD, u8"결전까지 %d일 %02d시간 %02d분 · 방향 미공개",
                 d->countdown_ticks / 144, d->countdown_ticks % 144 / 6, d->countdown_ticks % 6 * 10);
    else /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
        ui_small(&a->ui, box.x + 28, y, UI_GOLD, u8"%s · HP %d/%d · P%d · %s 출현", dragon_name(d->difficulty),
                 d->hp, d->max_hp, d->phase, direction_name(d->spawn_direction));
    y += 45; /* 세로좌표(y): 45 더함 */
    ui_wrap(&a->ui, (Rectangle){box.x + 28, y, box.width - 56, 72}, UI_TEXT,
             u8"드래곤: 영주관·대공탑 공격 가능, 착지 때 군사도 유효\n와이번: 지상 · 군사·성벽·성문이 유효\n영주관 수리와 대공 방어탑 사수의 근무 상태를 확인하세요.");
    y += 100; /* 세로좌표(y): 100 더함 */
    if (d->state == CORE_DRAGON_DEFEATED) {
        int rewards[CORE_RES_COUNT] = {0};
        rewards[CORE_RES_GOLD] = 500; rewards[CORE_RES_MANA] = 200; /* rewards[CORE_RES_GOLD]: 500; rewards[CORE_RES_MANA] = 200 저장 */
        ui_small(&a->ui, box.x + 28, y, UI_GOOD, u8"용의 심장1 · 휘장1 · 마정석 보관상한 +200 (영구)");
        y = resources(a, rewards, box.x + 28, y + 30, box.width - 56, UI_GOOD);
        ui_small(&a->ui, box.x + 28, y + 7, UI_MUTED, u8"보상은 이미 확정됐습니다. 초과분은 전리품 보관함에 남습니다."); /* 작은 글씨로 안내 문구를 표시함 */
    } else
        ui_small(&a->ui, box.x + 28, y, UI_MUTED, u8"드래곤 토벌은 왕성 승급의 선행 조건이며, 최종 승리는 왕성 승급 완료입니다."); /* 작은 글씨로 안내 문구를 표시함 */
}
static void report_panel(GameApp *a, Rectangle box) { /* 보고서 패널 관련 처리를 수행함 */
    CoreRaidResultView *r = &a->battle.report; /* r: 초기값으로 &a->battle.report 이용 */
    if (!r->raid_id && core_get_raid_result(a->session.world, 0, r, sizeof(*r)) != CORE_OK) {
        ui_text(&a->ui, box.x + 28, box.y + 30, UI_GOLD, u8"습격 기록");
        ui_small(&a->ui, box.x + 28, box.y + 110, UI_MUTED, u8"아직 종료된 습격이 없습니다."); /* 작은 글씨로 안내 문구를 표시함 */
        return;
    }
    if(!a->battle.automatic) { /* !a->battle.automatic 조건에 따라 분기함 */
        CoreRaidResultView candidate;
        if(ui_button(&a->ui,(Rectangle){box.x+box.width-194,box.y+16,78,28},u8"이전",1,0,NULL)) {
            for(int id=r->raid_id-1;id>0&&id>=r->raid_id-CORE_RAID_HISTORY;id--) /* int id=r->raid_id-1부터 id>0&&id>=r->raid_id-CORE_RAID_HISTORY 동안 반복함 */
                if(core_get_raid_result(a->session.world,id,&candidate,sizeof(candidate))==CORE_OK){*r=candidate;a->battle.scroll=0;break;}
        }
        if(ui_button(&a->ui,(Rectangle){box.x+box.width-108,box.y+16,78,28},u8"다음",1,0,NULL)) { /* ui_button(&a->ui,(Rectangle){box.x+box.width-108,box.y+16,78,28},u8"다음",1,0,NULL) 조건에 따라 분기함 */
            for(int id=r->raid_id+1;id<=r->raid_id+CORE_RAID_HISTORY;id++)
                if(core_get_raid_result(a->session.world,id,&candidate,sizeof(candidate))==CORE_OK){*r=candidate;a->battle.scroll=0;break;} /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
        }
    }
    const char *title = r->reason == CORE_RAID_FORCED ? u8"결전 대비 강제 철수" /* 제목(title): 초기값으로 r->reason == CORE_RAID_FORCED ? u8"결전 대비 강제 철수" 이용 */
                        : r->full_clear ? u8"습격 방어 성공"
                        : r->resident_damage || r->building_damage ? u8"습격 종료 · 피해 발생"
                                                                   : u8"습격 종료 · 일부 철수"; /* : u8"습격 종료 · 일부 철수" 식의 인자·연산을 이어 구성함 */
    ui_text(&a->ui, box.x + 28, box.y + 22, UI_GOLD, "%s", title);
    ui_small(&a->ui, box.x + 28, box.y + 61, UI_TEXT,
             u8"%s · %s · %d일째 · 소요 %d시간 %d분 · 최초 편성%d / 처치%d / 철수%d", /* 보상목록(rewards)의 순서에 맞춰 u8"%s · %s · %d일째 · 소요 %d시간 %d분 · 최초 편성%d / 처치%d / 철수%d" 초기 데이터를 배치함 */
             game_faction_name(r->faction), direction_name(r->direction), r->started_tick / 144 + 1,
             (r->ended_tick - r->started_tick) / 6, (r->ended_tick - r->started_tick) % 6 * 10,
             r->initial_count, r->killed, r->escaped); /* game_faction_name 호출의 후속 인자를 지정함: r->initial_count, r->killed, r->escaped) */
    ui_small(&a->ui, box.x + 28, box.y + 89, UI_TEXT, u8"주민 피해%d · 사망%d명 · 건물 피해 HP%d · 완전 토벌 %s",
             r->resident_damage, r->resident_deaths, r->building_damage, r->full_clear ? u8"성공" : u8"아님");
    float y = box.y + 122; /* 세로좌표(y): 초기값으로 box.y + 122 이용 */
    ui_small(&a->ui, box.x + 28, y, UI_GOLD, u8"처치 전리품 (확정)");
    y = resources(a, r->loot, box.x + 210, y - 3, box.width - 240, UI_GOOD) + 8;
    ui_small(&a->ui, box.x + 28, y, UI_GOLD, u8"완전 토벌 보너스"); /* 작은 글씨로 안내 문구를 표시함 */
    y = resources(a, r->bonus, box.x + 210, y - 3, box.width - 240, UI_GOOD) + 8;
    ui_small(&a->ui, box.x + 28, y, UI_BAD, u8"빼앗긴 자원");
    y = resources(a, r->stolen, box.x + 210, y - 3, box.width - 240, UI_BAD) + 12; /* 세로좌표(y): resources(a, r->stolen, box.x + 210, y - 3, box.width - 240, UI_BAD) + 12 저장 */
    Rectangle list = {box.x + 24, y, box.width - 48,
                       box.y + box.height - (a->battle.automatic ? 83 : 136) - y};
    int kinds = 0, columns = box.width >= 1000 ? 2 : 1; /* kinds: 초기값으로 0, columns = box.width >= 1000 ? 2 : 1 이용 */
    for (int i = 0; i < CORE_RAIDER_TYPES; i++) kinds += r->initial[i] + r->summoned[i] > 0;
    int maximum = (int)fmaxf(0, ((kinds + columns - 1) / columns) * 110 - list.height);
    if (CheckCollisionPointRec(GetMousePosition(), list)) a->battle.scroll -= (int)(GetMouseWheelMove() * 66); /* CheckCollisionPointRec(GetMousePosition(), list) 조건에 따라 분기함 */
    a->battle.scroll = a->battle.scroll < 0 ? 0 : a->battle.scroll > maximum ? maximum : a->battle.scroll;
    ui_clip_begin((int)list.x, (int)list.y, (int)list.width, (int)fmaxf(1, list.height));
    int slot = 0; /* 슬롯(slot): 초기값으로 0 이용 */
    for (int type = 0; type < CORE_RAIDER_TYPES; type++) {
        if (!r->initial[type] && !r->summoned[type]) continue;
        float width = list.width / columns; /* 너비(width): 초기값으로 list.width / columns 이용 */
        Rectangle card = {list.x + slot % columns * width, list.y + slot / columns * 110 - a->battle.scroll,
                           width - 8, 104};
        slot++; /* 슬롯(slot)를 1 증가시킴 */
        if (card.y + card.height < list.y || card.y > list.y + list.height) continue;
        ui_box(card, UI_BG);
        Rectangle src = {(type % 4 * 4 + 1) * 96.0f, type / 4 * 3 * 96.0f, 96, 96}; /* 사각형(src): 배열·구조체 초기 항목을 지정함 */
        DrawTexturePro(a->assets.enemies, src, (Rectangle){card.x + 3, card.y + 10, 70, 83},
                       (Vector2){0, 0}, 0, WHITE);
        CoreRaiderInfo info; /* 정보(info) 저장 공간을 선언함 */
        core_expansion_raider_info(type, &info);
        ui_small(&a->ui, card.x + 80, card.y + 8, UI_GOLD, "%s", info.name);
        ui_small(&a->ui, card.x + 80, card.y + 32, UI_TEXT, u8"편성%d · 처치%d · 철수%d · 소환%d/처치%d", /* 작은 글씨로 안내 문구를 표시함 */
                 r->initial[type], r->killed_types[type], r->initial[type] - r->killed_types[type],
                 r->summoned[type], r->summoned_killed[type]);
        resources(a, r->type_loot[type], card.x + 80, card.y + 59, card.width - 88, UI_GOOD); /* 자원목록 처리에 resources 함수를 이용함 */
    }
    ui_clip_end(); /* 패널의 그리기 자르기를 해제함 */
}
static void storage_panel(GameApp *a, Rectangle box) { /* 저장고 패널 관련 처리를 수행함 */
    CoreLootStorageView storage; /* 저장고(storage) 저장 공간을 선언함 */
    core_get_loot_storage(a->session.world, &storage, sizeof(storage));
    ui_text(&a->ui, box.x + 28, box.y + 22, UI_GOLD, u8"전리품 보관함");
    ui_wrap(&a->ui, (Rectangle){box.x + 28, box.y + 85, box.width - 56, 60}, UI_TEXT, /* 가용 너비에 맞춰 안내 문구를 줄바꿈해 표시함 */
             u8"처치·토벌 보상 중 저장 공간이 부족했던 확정 자원입니다. 저장고에 여유가 생긴 만큼 수령할 수 있습니다.");
    ui_small(&a->ui,box.x+28,box.y+145,UI_MUTED,u8"기본 보관 %d/4096 · 자원별999 초과분도 유실 없이 별도 보존",storage.nominal_total);
    float y = resources(a, storage.amounts, box.x + 28, box.y + 170, box.width - 56, UI_GOOD); /* 세로좌표(y): 초기값으로 resources 반환값 이용 */
    if (ui_button(&a->ui, (Rectangle){box.x + 28, y + 24, box.width - 56, 40}, u8"보관 공간만큼 수령", 1, 0, NULL)) {
        int rc = core_claim_loot_storage(a->session.world);
        if (rc == CORE_IGNORED) game_app_notice(a, u8"수령할 전리품이 없거나 저장 공간이 부족합니다."); /* rc == CORE_IGNORED 조건에 따라 분기함 */
        else game_app_result(a, rc, 0, 0);
        game_session_refresh(&a->session); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
    }
}
void game_battle_panel(GameApp *a) { /* 전투 패널 관련 처리를 수행함 */
    float width = fminf(1100, GetScreenWidth() - 32.0f), height = fminf(740, GetScreenHeight() - 28.0f);
    Rectangle box = {(GetScreenWidth() - width) / 2, (GetScreenHeight() - height) / 2, width, height};
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, .55f)); /* 단색 사각형을 그림 */
    ui_box(box, UI_PANEL);
    float old_font = a->ui.font_size;
    a->ui.font_size = 16; /* a->ui.font_size: 16 저장 */
    if (!a->battle.automatic) {
        int first=(a->session.dragon.warning_mask&1)?0:1;
        if(a->battle.tab<first)a->battle.tab=first; /* a->battle.tab<first 조건에 따라 분기함 */
        for(int i=first;i<3;i++)
            if(ui_button(&a->ui,(Rectangle){box.x+24+(i-first)*170.0f,box.y+height-112,162,32},(const char *[]){u8"최종 결전",u8"습격 기록",u8"전리품 보관함"}[i],1,a->battle.tab==i,NULL))a->battle.tab=i;
        if (a->battle.tab == 1) report_panel(a, box); /* a->battle.tab == 1 조건에 따라 분기함 */
        else if (a->battle.tab == 2) storage_panel(a, box);
        else notice_panel(a, box);
    } else if (a->battle.mode == 1) notice_panel(a, box); /* 앞 조건이 아니면 a->battle.mode == 1) notice_panel(a, box 조건에 따라 분기함 */
    else report_panel(a, box);
    if (ui_button(&a->ui, (Rectangle){box.x + 24, box.y + height - 62, box.width - 48, 38},
                   a->battle.automatic ? u8"확인하고 계속" : u8"닫기", 1, 0, /* if의 조건식에 a->battle.automatic ? u8"확인하고 계속" : u8"닫기", 1, 0 항목을 결합함 */
                   u8"이미 확정된 보상을 다시 지급하지 않습니다.")) game_battle_dismiss(a);
    a->ui.font_size = old_font; /* a->ui.font_size: 이전값 글꼴(old_font) 저장 */
}
static void minimap(GameApp *a, Rectangle box) { /* minimap 함수의 처리 범위를 정의함 */
    GameSession *s = &a->session; /* 게임 세션(s): 초기값으로 &a의 게임세션(session) 이용 */
    if (!a->battle.minimap.id || a->battle.mini_tick != s->summary.tick) {
        int w = s->summary.map_width, h = s->summary.map_height;
        Image image = GenImageColor(w, h, BLACK); /* 이미지(image): 초기값으로 지정 크기·바탕색의 이미지 이용 */
        Color *pixels = image.data;
        static const Color colors[10] = {{74,105,45,255},{35,75,38,255},{49,78,65,255},{105,103,95,255},
                                          {71,104,76,255},{190,205,213,255},{162,135,73,255},{35,91,117,255}, /* 색상(colors)의 순서에 맞춰 {71,104,76,255},{190,205,213,255},{162,135,73,255},{35,91,117,255} 초기 데이터를 배치함 */
                                          {49,72,52,255},{132,124,65,255}};
        for (int i = 0; i < s->cells; i++) {
            if (!s->visibility || !s->visibility[i]) continue; /* !s->visibility || !s->visibility[i]이면 이번 항목을 건너뜀 */
            int biome = s->exp_tiles[i].biome;
            Color c = colors[biome >= 0 && biome < 10 ? biome : 0];
            if (s->visibility[i] == 1) { c.r /= 2; c.g /= 2; c.b /= 2; } /* s->visibility[i] == 1 조건에 따라 분기함 */
            pixels[i] = c;
        }
        if (!a->battle.minimap.id) a->battle.minimap = LoadTextureFromImage(image); /* !a->battle.minimap.id 조건에 따라 분기함 */
        else UpdateTexture(a->battle.minimap, image.data);
        UnloadImage(image);
        a->battle.mini_tick = s->summary.tick; /* a->battle.mini_tick: s->summary.tick 저장 */
    }
    if (a->battle.minimap.id)
        DrawTexturePro(a->battle.minimap, (Rectangle){0,0,(float)a->battle.minimap.width,(float)a->battle.minimap.height}, /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
                       box, (Vector2){0,0}, 0, WHITE);
    DrawRectangleLinesEx(box, 1, UI_GOLD);
    float kx = box.x + s->summary.keep_x / (float)s->summary.map_width * box.width; /* kx: 초기값으로 box.x + s->summary.keep_x / (float)s->summary.map_width * box.width 이용 */
    float ky = box.y + s->summary.keep_y / (float)s->summary.map_height * box.height;
    DrawRectangle((int)kx - 2, (int)ky - 2, 4, 4, UI_GOLD);
    int dx=s->dragon.x_milli/1000,dy=s->dragon.y_milli/1000; /* 가로차이(dx): 초기값으로 s->dragon.x_milli/1000,dy=s->dragon.y_milli/1000 이용 */
    int currently_visible=dx>=0 && dy>=0 && dx<s->summary.map_width && dy<s->summary.map_height &&
        s->visibility && s->visibility[dy*s->summary.map_width+dx]>=2;
    if (s->dragon.state == CORE_DRAGON_ACTIVE && currently_visible) { /* s->dragon.state == CORE_DRAGON_ACTIVE && currently_visible 조건에 따라 분기함 */
        float x = box.x + s->dragon.x_milli / (s->summary.map_width * 1000.0f) * box.width;
        float y = box.y + s->dragon.y_milli / (s->summary.map_height * 1000.0f) * box.height;
        DrawCircle((int)x, (int)y, 3, UI_BAD); /* 원형을 그림 */
        if(a->battle.anim_clock<a->battle.spotted_until)
            DrawCircleLines((int)x,(int)y,7+2*sinf(a->battle.anim_clock*7),GOLD);
        DrawLine((int)x, (int)y, (int)kx, (int)ky, Fade(UI_BAD, .5f)); /* DrawLine 함수를 호출함 */
    }
}
float game_battle_header_height(const GameApp *a) { /* 전투 header 높이 관련 처리를 수행함 */
    const CoreDragonRaidView *d = &a->session.dragon;
    if (!a->in_game || !d->warning_mask || d->state >= CORE_DRAGON_DEFEATED)
        return 0; /* 0 반환 */
    return d->state == CORE_DRAGON_ACTIVE ? (GetScreenHeight() < 700 ? 88.0f : 114.0f) : 52.0f;
}
void game_battle_hud(GameApp *a) { /* 전투 hud 관련 처리를 수행함 */
    CoreDragonRaidView *d = &a->session.dragon;
    if (!d->warning_mask || d->state >= CORE_DRAGON_DEFEATED)
        return; /* 현재 함수 처리를 끝냄 */
    int active = d->state == CORE_DRAGON_ACTIVE;
    float h = active ? (GetScreenHeight() < 700 ? 78.0f : 104.0f) : 42.0f;
    Rectangle box = {12, 138, GetScreenWidth() - 24.0f, h}; /* 사각형(box): 배열·구조체 초기 항목을 지정함 */
    ui_box(box, Fade(UI_PANEL, .96f));
    DrawRectangleLinesEx(box, 1, active ? UI_BAD : UI_GOLD);
    float old_font = a->ui.font_size; /* 이전값 글꼴(old_font): 초기값으로 a->ui.font_size 이용 */
    a->ui.font_size = 16;
    float icon_size=active?40.0f:28.0f;
    DrawTexturePro(a->assets.dragon_raid_icon,(Rectangle){0,0,96,96},(Rectangle){22,box.y+6,icon_size,icon_size},(Vector2){0,0},0,WHITE); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
    if (!active) {
        ui_small(&a->ui, 60, box.y + 12, UI_GOLD, u8"드래곤의 전조 · 결전까지 %d일 %02d:%02d · 대공 방어탑을 준비하세요.",
                 d->countdown_ticks / 144, d->countdown_ticks % 144 / 6, d->countdown_ticks % 6 * 10); /* ui_small 호출의 후속 인자를 지정함: d->countdown_ticks / 144, d->countdown_ticks % 144 / 6, d->countdown_… */
    } else {
        float text_width = box.width - h - 95;
        int keep_hp = 0, keep_max = 1; /* 영주관 체력(keep_hp): 초기값으로 0, keep_max = 1 이용 */
        for (int i = 0; i < a->session.building_count; i++)
            if (a->session.buildings[i].type == CORE_BLD_KEEP) {
                keep_hp = a->session.buildings[i].hp; keep_max = a->session.buildings[i].max_hp; break; /* 영주관 체력(keep_hp): a->session.buildings[i].hp; keep_max = a->session.buildings[i].max_hp; br… 저장 */
            }
        ui_small(&a->ui, 72, box.y + 7, UI_GOLD, u8"최종 결전 · %s %d/%d · P%d    영주관 %d/%d",
                 dragon_name(d->difficulty), d->hp, d->max_hp, d->phase, keep_hp, keep_max); /* 드래곤 이름 처리에 dragon_name 함수를 이용함 */
        static const char *const states[5]={u8"비행 접근",u8"비행",u8"착륙 중",u8"착지",u8"이륙 중"};
        Rectangle bar = {72, box.y + 31, text_width, 7};
        ui_bar(bar, d->max_hp ? d->hp / (float)d->max_hp : 0, UI_BAD); /* 현재량과 한도로 상태 막대를 그림 */
        DrawLine((int)(bar.x + bar.width * .7f), (int)bar.y - 2, (int)(bar.x + bar.width * .7f), (int)bar.y + 9, UI_GOLD);
        DrawLine((int)(bar.x + bar.width * .35f), (int)bar.y - 2, (int)(bar.x + bar.width * .35f), (int)bar.y + 9, UI_GOLD);
        ui_small(&a->ui, 72, box.y + 45, d->action_stage == 1 ? UI_BAD : UI_TEXT, /* 작은 글씨로 안내 문구를 표시함 */
                 u8"%s · %s%s %.1f분 · 와이번%d/%d · 누적%d/%d · 대기%d",
                 states[d->air_state],
                 d->action_stage == 1 ? action_name(d->action) : u8"체공", /* ui_small 호출의 후속 인자를 지정함: d->action_stage == 1 ? action_name(d->action) : u8"체공" */
                 d->action_stage == 1 ? u8" 준비 중" : "", d->action_stage == 1 ? d->windup_remaining_milli / 1000.0 : 0,
                 d->wyvern_alive, d->wyvern_limit, d->wyvern_total, d->wyvern_total_limit, d->wyvern_pending);
        if (h > 80) ui_small(&a->ui, 72, box.y + 76, UI_MUTED, /* h > 80 조건에 따라 분기함 */
                             u8"드래곤: 영주관·대공탑 / 착지 중 군사 유효 | 와이번: 지상");
        minimap(a, (Rectangle){box.x + box.width - h + 5, box.y + 5, h - 10, h - 10}); /* minimap 함수를 호출함 */
    }
    if (CheckCollisionPointRec(GetMousePosition(), box)) {
        snprintf(a->ui.tooltip, sizeof(a->ui.tooltip), u8"클릭: 최종 결전·습격 기록·전리품 보관함"); /* 버퍼 한도 안에서 서식 문자열을 만듦 */
        if (!a->ui.input_blocked && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            a->battle.automatic = a->battle.tab = 0;
            game_app_open(a, PANEL_BATTLE); /* 앱 열기 처리에 game_app_open 함수를 이용함 */
            a->ui.consumed = 1; /* a->ui.consumed: 1 저장 */
        }
    }
    a->ui.font_size = old_font; /* a->ui.font_size: 이전값 글꼴(old_font) 저장 */
}
