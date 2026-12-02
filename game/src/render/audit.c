/* 실제 게임 세계의 모든 건물을 모든 모드·계절·방향·시각으로 제출하는 비저장 검수입니다. */
#include "app.h"
#include "platform.h"
#include "expansion.h" /* expansion.h의 선언을 이용함 */
#include <stdio.h>
#include <string.h> /* string.h의 선언을 이용함 */
static struct {int active,configuration,frames,rows,errors,seen[CORE_BLD_COUNT];char directory[GAME_PATH_BYTES];FILE *csv;} audit;
int game_render_audit_start(GameApp *a,const char *directory) { /* audit 시작 처리를 그림 */
    if(!game_make_dirs(directory))return 0; /* !game_make_dirs(directory) 조건에 따라 분기함 */
    memset(&audit,0,sizeof(audit));snprintf(audit.directory,sizeof(audit.directory),"%s",directory);
    char path[GAME_PATH_BYTES];if(!game_join_path(path,sizeof(path),directory,"world_matrix.csv"))return 0;
    audit.csv=platform_fopen_utf8(path,"wb");if(!audit.csv)return 0; /* audit의 파일 스트림(csv): platform_fopen_utf8(path,"wb");if(!audit.csv)return 0 저장 */
    fputs("mode,season,rotation,minute,type,texture,source_x,source_y,source_w,source_h,dest_x,dest_y,dest_w,dest_h\n",audit.csv);
    World *w=a->session.world;w->rank=5;world_refresh_keep_definitions(w);world_keep(w)->hp=6000;
    for(int y=0;y<w->grid.height;y++)for(int x=0;x<w->grid.width;x++) { /* int y=0부터 y<w->grid.height 동안 반복함 */
        int i=grid_index(&w->grid,x,y);w->grid.terrain[i]=CORE_TERRAIN_GRASS;
        w->expansion->tiles[i].tree_kind=0;w->expansion->tiles[i].tree_logs_milli=0;w->expansion->tiles[i].rock_variant=0;w->expansion->tiles[i].explored=1; /* w->expansion->tiles[i].tree_kind: 0;w->expansion->tiles[i].tree_logs_milli=0;w->expansion->tiles[i].rock_va… 저장 */
    }
    for(int type=0;type<CORE_BLD_COUNT;type++) {
        Building *b=type==CORE_BLD_KEEP?world_keep(w):entity_add_building(w,type);if(!b){audit.errors++;continue;} /* 건물(b): 초기값으로 type==CORE_BLD_KEEP?world_keep(w):entity_add_building(w,type);if(!b){audi… 이용 */
        const ExpansionBuildingSpec *spec=expansion_spec(type);
        b->x=w->keep_x-35+type%10*7;b->y=w->keep_y-28+type/10*7;
        b->w=spec->w;b->h=spec->h;b->hp=world_building_def(w,type)->max_hp;b->state=CORE_BSTATE_ACTIVE; /* b의 월드(w): spec->w;b->h=spec->h;b->hp=world_building_def(w,type)->max_hp;b->state=CO… 저장 */
        b->completed_day=-100;b->door_x=b->x+b->w/2;b->door_y=b->y+b->h;
    }
    expansion_ensure_building_serials(w);expansion_rebuild(w); /* 건물 종류별 표시 일련번호를 보장함 */
    a->camera=(Camera2D){{GetScreenWidth()/2.0f,GetScreenHeight()/2.0f},{(w->keep_x-1)*16.0f,(w->keep_y-2)*16.0f},0,1};
    a->speed=0;a->panel=PANEL_NONE;a->in_game=1;audit.active=1;return 1; /* a의 속도(speed): 0;a->panel=PANEL_NONE;a->in_game=1;audit.active=1;return 1 저장 */
}
void game_render_audit_prepare(GameApp *a) { /* audit 준비 처리를 그림 */
    if(!audit.active)return; /* !audit.active이면 현재 처리를 종료함 */
    int c=audit.configuration,rotation=c%4,season=c/4%4,mode=c/16%4,time=c/64;
    game_settings_graphics_preset(&a->settings,mode);
    World *w=a->session.world;w->clock.tick=season*12*144+(int[]){36,72,126}[time]; /* 월드(w): 초기값으로 a->session.world;w->clock.tick=season*12*144+(int[]){36,72,126}[time] 이용 */
    for(int i=0;i<w->building_count;i++) {
        Building *b=w->buildings[i];const ExpansionBuildingSpec *spec=expansion_spec(b->type);
        b->rotation=rotation;b->w=rotation&1?spec->h:spec->w;b->h=rotation&1?spec->w:spec->h; /* b의 회전방향(rotation): rotation;b->w=rotation&1?spec->h:spec->w;b->h=rotation&1?spec->w:spec->h 저장 */
    }
    game_session_refresh(&a->session);memset(a->session.visibility,2,(size_t)a->session.cells);memset(audit.seen,0,sizeof(audit.seen)); /* 화면·실행기가 읽는 월드 조회 목록을 갱신함 */
}
void game_render_audit_record(GameApp *a,const CoreBuildingView *b,Texture2D t,Rectangle s,Rectangle d) { /* audit 기록 처리를 그림 */
    if(!audit.active||audit.frames%3!=2)return; /* !audit.active||audit.frames%3!=2이면 현재 처리를 종료함 */
    int c=audit.configuration;
    audit.seen[b->type]++;audit.rows++;
    if(!t.id||s.width<=0||s.height<=0||d.width<=0||d.height<=0||s.x<0||s.y<0||s.x+s.width>t.width+.1f||s.y+s.height>t.height+.1f)audit.errors++; /* !t.id||s.width<=0||s.height<=0||d.width<=0||d.height<=0||s.x<0||s.y<0||s.x+s.width>t.width+.1f|… 조건에 따라 분기함 */
    fprintf(audit.csv,"%d,%d,%d,%d,%d,%u,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\n",c/16%4,c/4%4,c%4,a->session.summary.minute_of_day,b->type,t.id,s.x,s.y,s.width,s.height,d.x,d.y,d.width,d.height);
}
int game_render_audit_finish_frame(GameApp *a) { /* audit 마무리 프레임 처리를 그림 */
    (void)a;
    if(!audit.active)return 0;
    if(audit.frames++%3!=2)return 0; /* audit.frames++%3!=2 조건에 따라 분기함 */
    for(int type=0;type<CORE_BLD_COUNT;type++)if(!audit.seen[type])audit.errors++;
    int c=audit.configuration;
    if(c%16==0 || c==191) { /* c%16==0 || c==191 조건에 따라 분기함 */
        char file[80],path[GAME_PATH_BYTES];snprintf(file,sizeof(file),"world_%03d.png",c);
        if(game_join_path(path,sizeof(path),audit.directory,file))audit.errors+=!game_screenshot(path); /* 출력 버퍼가 요구 구조체 크기보다 작은지 확인함 */
    }
    if(++audit.configuration<192)return 0;
    fclose(audit.csv);audit.csv=NULL;audit.active=0; /* 파일 스트림을 닫음 */
    printf("WORLD RENDER AUDIT: configurations=192 buildings=%d submissions=%d errors=%d\n",CORE_BLD_COUNT,audit.rows,audit.errors);
    return audit.errors?-1:1; /* audit.errors?-1:1 반환 */
}
