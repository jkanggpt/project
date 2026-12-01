/* 실제 게임 세계의 모든 건물을 모든 모드·계절·방향·시각으로 제출하는 비저장 검수입니다. */
#include "app.h"
#include "platform.h"
#include "expansion.h"
#include <stdio.h>
#include <string.h>
static struct {int active,configuration,frames,rows,errors,seen[CORE_BLD_COUNT];char directory[GAME_PATH_BYTES];FILE *csv;} audit;
int game_render_audit_start(GameApp *a,const char *directory) {
    if(!game_make_dirs(directory))return 0;
    memset(&audit,0,sizeof(audit));snprintf(audit.directory,sizeof(audit.directory),"%s",directory);
    char path[GAME_PATH_BYTES];if(!game_join_path(path,sizeof(path),directory,"world_matrix.csv"))return 0;
    audit.csv=platform_fopen_utf8(path,"wb");if(!audit.csv)return 0;
    fputs("mode,season,rotation,minute,type,texture,source_x,source_y,source_w,source_h,dest_x,dest_y,dest_w,dest_h\n",audit.csv);
    World *w=a->session.world;w->rank=5;world_refresh_keep_definitions(w);world_keep(w)->hp=6000;
    for(int y=0;y<w->grid.height;y++)for(int x=0;x<w->grid.width;x++) {
        int i=grid_index(&w->grid,x,y);w->grid.terrain[i]=CORE_TERRAIN_GRASS;
        w->expansion->tiles[i].tree_kind=0;w->expansion->tiles[i].tree_logs_milli=0;w->expansion->tiles[i].rock_variant=0;w->expansion->tiles[i].explored=1;
    }
    for(int type=0;type<CORE_BLD_COUNT;type++) {
        Building *b=type==CORE_BLD_KEEP?world_keep(w):entity_add_building(w,type);if(!b){audit.errors++;continue;}
        const ExpansionBuildingSpec *spec=expansion_spec(type);
        b->x=w->keep_x-35+type%10*7;b->y=w->keep_y-28+type/10*7;
        b->w=spec->w;b->h=spec->h;b->hp=world_building_def(w,type)->max_hp;b->state=CORE_BSTATE_ACTIVE;
        b->completed_day=-100;b->door_x=b->x+b->w/2;b->door_y=b->y+b->h;
    }
    expansion_ensure_building_serials(w);expansion_rebuild(w);
    a->camera=(Camera2D){{GetScreenWidth()/2.0f,GetScreenHeight()/2.0f},{(w->keep_x-1)*16.0f,(w->keep_y-2)*16.0f},0,1};
    a->speed=0;a->panel=PANEL_NONE;a->in_game=1;audit.active=1;return 1;
}
void game_render_audit_prepare(GameApp *a) {
    if(!audit.active)return;
    int c=audit.configuration,rotation=c%4,season=c/4%4,mode=c/16%4,time=c/64;
    game_settings_graphics_preset(&a->settings,mode);
    World *w=a->session.world;w->clock.tick=season*12*144+(int[]){36,72,126}[time];
    for(int i=0;i<w->building_count;i++) {
        Building *b=w->buildings[i];const ExpansionBuildingSpec *spec=expansion_spec(b->type);
        b->rotation=rotation;b->w=rotation&1?spec->h:spec->w;b->h=rotation&1?spec->w:spec->h;
    }
    game_session_refresh(&a->session);memset(a->session.visibility,2,(size_t)a->session.cells);memset(audit.seen,0,sizeof(audit.seen));
}
void game_render_audit_record(GameApp *a,const CoreBuildingView *b,Texture2D t,Rectangle s,Rectangle d) {
    if(!audit.active||audit.frames%3!=2)return;
    int c=audit.configuration;
    audit.seen[b->type]++;audit.rows++;
    if(!t.id||s.width<=0||s.height<=0||d.width<=0||d.height<=0||s.x<0||s.y<0||s.x+s.width>t.width+.1f||s.y+s.height>t.height+.1f)audit.errors++;
    fprintf(audit.csv,"%d,%d,%d,%d,%d,%u,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f\n",c/16%4,c/4%4,c%4,a->session.summary.minute_of_day,b->type,t.id,s.x,s.y,s.width,s.height,d.x,d.y,d.width,d.height);
}
int game_render_audit_finish_frame(GameApp *a) {
    (void)a;
    if(!audit.active)return 0;
    if(audit.frames++%3!=2)return 0;
    for(int type=0;type<CORE_BLD_COUNT;type++)if(!audit.seen[type])audit.errors++;
    int c=audit.configuration;
    if(c%16==0 || c==191) {
        char file[80],path[GAME_PATH_BYTES];snprintf(file,sizeof(file),"world_%03d.png",c);
        if(game_join_path(path,sizeof(path),audit.directory,file))audit.errors+=!game_screenshot(path);
    }
    if(++audit.configuration<192)return 0;
    fclose(audit.csv);audit.csv=NULL;audit.active=0;
    printf("WORLD RENDER AUDIT: configurations=192 buildings=%d submissions=%d errors=%d\n",CORE_BLD_COUNT,audit.rows,audit.errors);
    return audit.errors?-1:1;
}
