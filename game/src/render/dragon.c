/* 결전 그림은 저장된 좌표·공격 단계만 읽습니다. 피해 판정은 코어가 처리합니다. */
#include "app.h"
#include "gpu_bridge.h"
#include "gpu.h" /* gpu.h의 선언을 이용함 */
#include "dragon_anchors.h"
#include <math.h>

static int visible(GameApp *a, int x, int y) { /* visible: 태양·점광원 캐시와 실제 차폐를 결합해 가시도를 구함 */
    int w = a->session.summary.map_width, h = a->session.summary.map_height;
    x /= 1000; y /= 1000;
    return x >= 0 && y >= 0 && x < w && y < h && /* x >= 0 && y >= 0 && x < w && y < h && 반환 */
           (!a->session.visibility || a->session.visibility[y*w+x] >= 2);
}
static void draw(Texture2D t, Rectangle source, Rectangle destination, Color color) { /* 그리기 관련 처리를 수행함 */
    if (!game_gpu_sprite(t, source, destination, color) && t.id)
        DrawTexturePro(t, source, destination, (Vector2){0,0}, 0, color); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
}
void game_render_wyvern(GameApp *a, int index) { /* 와이번 처리를 그림 */
    const CoreWyvernView *v = &a->session.wyverns[index]; /* v: 초기값으로 &a->session.wyverns[index] 이용 */
    if (!v->alive || !visible(a, v->x_milli, v->y_milli)) return;
    int attacking = v->attack_remaining_milli > 0;
    int frame = attacking ? (6000 - v->attack_remaining_milli) * 4 / 6000 : v->walk_milli / 220 % 4; /* 프레임(frame): 초기값으로 attacking ? (6000 - v->attack_remaining_milli) * 4 / 6000 : v->walk_milli… 이용 */
    frame = frame < 0 ? 0 : frame > 3 ? 3 : frame;
    draw(a->assets.wyvern, (Rectangle){frame*96.0f,attacking*96.0f,v->facing==3?-96.0f:96.0f,96},
         (Rectangle){v->x_milli*.016f-24,v->y_milli*.016f-44,48,48}, WHITE); /* 원본·대상 사각형의 좌표와 너비·높이를 지정함 */
}
static void effect(GameApp *a, int row, int frame, Vector2 position, float width, float height, float angle) { /* 효과 관련 처리를 수행함 */
    Texture2D t = a->assets.boss_fx; /* 텍스처(t): 초기값으로 a->assets.boss_fx 이용 */
    if (t.id) DrawTexturePro(t, (Rectangle){frame*128.0f,row*128.0f,128,128},
                             (Rectangle){position.x,position.y,width,height},
                             (Vector2){width*.5f,height*.5f},angle,WHITE); /* 그리기 기준점·방향을 벡터 성분으로 지정함 */
}
static Vector2 aim(GameApp *a) { /* aim 함수의 처리 범위를 정의함 */
    const CoreDragonRaidView *d=&a->session.dragon; /* 드래곤 상태(d): 초기값으로 &a->session.dragon 이용 */
    CoreDragonAttackGeometry geometry;
    core_dragon_attack_geometry(a->session.world,&geometry,sizeof(geometry));
    Vector2 target={geometry.keep_x_milli*.016f,geometry.keep_y_milli*.016f}; /* 2차원 벡터(target): 배열·구조체 초기 항목을 지정함 */
    if(d->air_state==CORE_DRAGON_GROUNDED && d->ground_target_id){
        if(d->ground_target_kind==CORE_BATTLE_BUILDING){CoreBuildingView *b=game_building(&a->session,d->ground_target_id);if(b)target=(Vector2){(b->x+b->w*.5f)*16,(b->y+b->h*.5f)*16};}
        else {GameActor *v=game_actor(&a->session,d->ground_target_id);if(v)target=(Vector2){v->position.x*16,v->position.y*16};} /* 앞 조건이 맞지 않는 경우의 처리를 수행함 */
    }
    return target; /* 2차원 벡터(target) 반환 */
}
static void ground_decal(Texture2D t,int size,int frame,Rectangle destination,Color tint,float angle) { /* 지상 decal 관련 처리를 수행함 */
    if(!t.id)return; /* !t.id이면 현재 처리를 종료함 */
    Rectangle source={frame*(float)size,0,(float)size,(float)size};
    if(!game_gpu_decal(t,source,destination,tint,angle))
        DrawTexturePro(t,source,(Rectangle){destination.x+destination.width*.5f,destination.y+destination.height*.5f,destination.width,destination.height},(Vector2){destination.width*.5f,destination.height*.5f},angle,tint); /* 원본 영역을 위치·크기·회전·색조에 맞춰 그림 */
}
void game_render_dragon_ground(GameApp *a) { /* 드래곤 지상 처리를 그림 */
    const CoreDragonRaidView *d = &a->session.dragon; /* 드래곤 상태(d): 초기값으로 &a->session.dragon 이용 */
    if (d->state != CORE_DRAGON_ACTIVE || !visible(a,d->x_milli,d->y_milli)) return;
    Vector2 p = {d->x_milli*.016f,d->y_milli*.016f};
    Vector2 k=aim(a); /* 2차원 벡터(k): 초기값으로 aim 반환값 이용 */
    float angle=atan2f(k.y-p.y,k.x-p.x)*RAD2DEG-90;
    int shadow=(int)(a->battle.anim_clock*5)%8/2;
    float grounded=d->air_state==CORE_DRAGON_GROUNDED?1:d->air_state==CORE_DRAGON_DESCENDING?d->animation_progress_milli*.001f:d->air_state==CORE_DRAGON_ASCENDING?1-d->animation_progress_milli*.001f:0; /* grounded: 초기값으로 d->air_state==CORE_DRAGON_GROUNDED?1:d->air_state==CORE_DRAGON_DESCENDING… 이용 */
    float sw=240-64*grounded,sh=72-16*grounded;
    ground_decal(a->assets.dragon_shadow,256,shadow,(Rectangle){p.x-sw*.5f,p.y-sh*.5f,sw,sh},(Color){255,255,255,95},angle);
    if(d->air_state==CORE_DRAGON_DESCENDING && d->animation_progress_milli>=500){ /* d->air_state==CORE_DRAGON_DESCENDING && d->animation_progress_milli>=500 조건에 따라 분기함 */
        int f=(d->animation_progress_milli-500)*8/500;if(f>7)f=7;
        ground_decal(a->assets.dragon_ground_fx[0],128,f,(Rectangle){p.x-64,p.y-32,128,64},WHITE,0);
    }else if(d->air_state==CORE_DRAGON_ASCENDING){ /* 앞 조건이 아니면 d->air_state==CORE_DRAGON_ASCENDING 조건에 따라 분기함 */
        int f=d->animation_progress_milli*8/1000;if(f>7)f=7;
        ground_decal(a->assets.dragon_ground_fx[1],128,f,(Rectangle){p.x-72,p.y-36,144,72},WHITE,0);
    }else if(d->air_state==CORE_DRAGON_GROUNDED && d->ground_impact_serial && !d->roar_remaining_milli){ /* 앞 조건이 아니면 d->air_state==CORE_DRAGON_GROUNDED && d->ground_impact_serial && !d->roar_remaining_milli 조건에 따라 분기함 */
        static const int cooldown[3][3]={{30,40,45},{28,38,40},{25,35,35}};
        int elapsed=cooldown[d->phase-1][d->ground_action]*1000-d->ground_attack_cooldowns[d->ground_action];
        if(elapsed>=0 && elapsed<10000)ground_decal(a->assets.dragon_ground_fx[2],128,elapsed*8/10000,(Rectangle){p.x-40,p.y-20,80,64},WHITE,angle); /* elapsed>=0 && elapsed<10000 조건에 따라 분기함 */
    }
    if (d->action_stage != 1) return;
    Color warning = (Color){255,95,30,65}; /* 색상(warning): 초기값으로 (Color){255,95,30,65} 이용 */
    if (d->action == CORE_DRAGON_BREATH) {
        CoreDragonAttackGeometry g;core_dragon_attack_geometry(a->session.world,&g,sizeof(g));
        Vector2 start={g.start_x_milli*.016f,g.start_y_milli*.016f},end={g.end_x_milli*.016f,g.end_y_milli*.016f}; /* 2차원 벡터(start): 배열·구조체 초기 항목을 지정함 */
        DrawLineEx(start,end,g.half_width_milli*.032f,warning);DrawLineEx(start,end,1,ORANGE);
    } else if (d->action == CORE_DRAGON_STORM) {
        DrawCircleV(p,48,warning); DrawCircleLinesV(p,48,ORANGE); /* DrawCircleV 함수를 호출함 */
    } else if (d->action == CORE_DRAGON_FIREBALL) {
        CoreDragonAttackGeometry g;core_dragon_attack_geometry(a->session.world,&g,sizeof(g));
        DrawCircleV(k,g.fireball_radius_milli*.016f,warning); DrawCircleLinesV(k,g.fireball_radius_milli*.016f,ORANGE); /* DrawCircleV 함수를 호출함 */
    } else DrawCircleLinesV(k,12,ORANGE);
}
void game_render_dragon_air(GameApp *a) { /* 드래곤 공중 처리를 그림 */
    const CoreDragonRaidView *d = &a->session.dragon;
    float death = a->battle.anim_clock-a->battle.death_started;
    int dying = d->state==CORE_DRAGON_DEFEATED && death>=0 && death<1.6f; /* dying: 초기값으로 d->state==CORE_DRAGON_DEFEATED && death>=0 && death<1.6f 이용 */
    if ((!dying && d->state != CORE_DRAGON_ACTIVE) || !visible(a,d->x_milli,d->y_milli)) return;
    Vector2 p = {d->x_milli*.016f,d->y_milli*.016f};
    Vector2 k=aim(a); /* 2차원 벡터(k): 초기값으로 aim 반환값 이용 */
    float dx=k.x-p.x,dy=k.y-p.y;
    int facing = fabsf(dx)>fabsf(dy)?1:dy<0?2:0;
    int motion=0,frame=(int)(a->battle.anim_clock*5)%8; /* motion: 초기값으로 0,frame=(int)(a->battle.anim_clock*5)%8 이용 */
    float impact=a->battle.anim_clock-a->battle.impact_started;
    if(dying){motion=7;frame=(int)(death*5);}
    else if(d->air_state==CORE_DRAGON_DESCENDING){motion=1;frame=d->animation_progress_milli*8/1000;} /* 앞 조건이 아니면 d->air_state==CORE_DRAGON_DESCENDING 조건에 따라 분기함 */
    else if(d->air_state==CORE_DRAGON_ASCENDING){motion=4;frame=d->animation_progress_milli*8/1000;}
    else if(d->roar_remaining_milli>0){motion=6;frame=(30000-d->roar_remaining_milli)*8/30000;}
    else if(d->air_state==CORE_DRAGON_GROUNDED){ /* 앞 조건이 아니면 d->air_state==CORE_DRAGON_GROUNDED 조건에 따라 분기함 */
        motion=2;
        if(d->ground_action_remaining_milli>0){motion=3;frame=(10000-d->ground_action_remaining_milli)*4/10000;}
        else if(d->ground_impact_serial>0){ /* 앞 조건이 아니면 d->ground_impact_serial>0 조건에 따라 분기함 */
            static const int cooldowns[3][3]={{30,40,45},{28,38,40},{25,35,35}};
            int action=d->ground_action,phase=d->phase-1;
            int elapsed=cooldowns[phase][action]*1000-d->ground_attack_cooldowns[action]; /* 경과량(elapsed): 초기값으로 cooldowns[phase][action]*1000-d->ground_attack_cooldowns[action] 이용 */
            if(elapsed>=0 && elapsed<10000){motion=3;frame=4+elapsed*4/10000;}
        }
    }else if(d->action_stage==1){ /* 앞 조건이 아니면 d->action_stage==1 조건에 따라 분기함 */
        motion=d->action==CORE_DRAGON_BREATH || d->action==CORE_DRAGON_FIREBALL?5:6;
        int duration=d->action==CORE_DRAGON_BREATH?(45-d->phase*5)*1000:d->action==CORE_DRAGON_STORM?20000:d->action==CORE_DRAGON_FIREBALL?25000:8000;
        frame=(duration-d->windup_remaining_milli)*4/duration; /* 프레임(frame): (duration-d->windup_remaining_milli)*4/duration 저장 */
    }else if(impact>=0 && impact<1.2f){motion=a->battle.impact_action==CORE_DRAGON_BREATH || a->battle.impact_action==CORE_DRAGON_FIREBALL?5:6;frame=4+(int)(impact*4/1.2f);}
    frame=frame<0?0:frame>7?7:frame;
    int skin=a->session.summary.difficulty; /* skin: 초기값으로 a->session.summary.difficulty 이용 */
    const DragonFrameAnchor *anchor=&DRAGON_ANCHORS[skin][facing][motion][frame];
    float grounded=d->air_state==CORE_DRAGON_GROUNDED?1:d->air_state==CORE_DRAGON_DESCENDING?d->animation_progress_milli*.001f:d->air_state==CORE_DRAGON_ASCENDING?1-d->animation_progress_milli*.001f:0;
    float width=256-32*grounded,scale=width/320,height=256*scale; /* 너비(width): 초기값으로 256-32*grounded,scale=width/320,height=256*scale 이용 */
    float altitude=24;
    if(motion==0)altitude+=1-cosf(a->battle.anim_clock*2*PI/1.6f);
    if(d->air_state==CORE_DRAGON_GROUNDED)altitude=0; /* d->air_state==CORE_DRAGON_GROUNDED 조건에 따라 분기함 */
    else if(d->air_state==CORE_DRAGON_DESCENDING)altitude*=1-d->animation_progress_milli*.001f;
    else if(d->air_state==CORE_DRAGON_ASCENDING)altitude*=d->animation_progress_milli*.001f;
    /* 모든 프레임은 320×256 전신 원화이며 발판 중심을 같은 위치에 둡니다. */
    game_gpu_object(GPU_MATERIAL_ACTOR,0x71000000u,p.y);
    Rectangle body={p.x-width*.5f,p.y-anchor->foot_y*scale-altitude+(dying?death*12:0),width,height};
    int flip=facing==1&&dx<0; /* flip: 초기값으로 facing==1&&dx<0 이용 */
    draw(a->assets.dragon[facing][motion],(Rectangle){frame*320.0f,0,flip?-320.0f:320.0f,256},body,WHITE);
    int mx=DRAGON_MOUTH[skin][facing][frame][0],my=DRAGON_MOUTH[skin][facing][frame][1];
    Vector2 mouth={body.x+(flip?320-mx:mx)*scale,body.y+my*scale}; /* 2차원 벡터(mouth): 배열·구조체 초기 항목을 지정함 */
    if(a->debug_dragon_visuals){
        DrawRectangleLinesEx((Rectangle){p.x-16,p.y-16,32,32},1,GREEN);DrawCircleV(p,2,GREEN);DrawCircleV(mouth,2,YELLOW);
        int left=flip?320-anchor->bbox[2]:anchor->bbox[0]; /* 왼쪽(left): 초기값으로 flip?320-anchor->bbox[2]:anchor->bbox[0] 이용 */
        DrawRectangleLinesEx((Rectangle){body.x+left*scale,body.y+anchor->bbox[1]*scale,(anchor->bbox[2]-anchor->bbox[0])*scale,(anchor->bbox[3]-anchor->bbox[1])*scale},1,MAGENTA);
        CoreDragonAttackGeometry g;core_dragon_attack_geometry(a->session.world,&g,sizeof(g));
        DrawCircleLinesV((Vector2){g.keep_x_milli*.016f,g.keep_y_milli*.016f},g.hover_radius_milli*.016f,GREEN); /* DrawCircleLinesV 함수를 호출함 */
        DrawLineEx((Vector2){g.start_x_milli*.016f,g.start_y_milli*.016f},(Vector2){g.end_x_milli*.016f,g.end_y_milli*.016f},g.half_width_milli*.032f,Fade(ORANGE,.2f));
        DrawCircleLinesV(k,g.fireball_radius_milli*.016f,ORANGE); /* DrawCircleLinesV 함수를 호출함 */
    }
    if (!dying && impact>=0 && impact<1.2f) {
        int action=a->battle.impact_action,f=(int)(impact*8/1.2f); /* action: 초기값으로 a->battle.impact_action,f=(int)(impact*8/1.2f) 이용 */
        if (action==CORE_DRAGON_BREATH) {
            CoreDragonAttackGeometry g;core_dragon_attack_geometry(a->session.world,&g,sizeof(g));
            Vector2 end={g.end_x_milli*.016f,g.end_y_milli*.016f};float ex=end.x-mouth.x,ey=end.y-mouth.y,len=hypotf(ex,ey); /* 2차원 벡터(end): 배열·구조체 초기 항목을 지정함 */
            if(len>0){Vector2 middle={(mouth.x+end.x)*.5f,(mouth.y+end.y)*.5f};effect(a,0,f,middle,len,g.half_width_milli*.032f,atan2f(ey,ex)*RAD2DEG);}
        } else effect(a,action==CORE_DRAGON_STORM?2:action==CORE_DRAGON_FIREBALL?3:1,f,
                      action==CORE_DRAGON_STORM?p:k,action==CORE_DRAGON_STORM?96.0f:80.0f,action==CORE_DRAGON_STORM?96.0f:80.0f,0); /* if의 조건식에 action==CORE_DRAGON_STORM?p:k,action==CORE_DRAGON_STORM?96.0f:80.0f,action… 항목을 결합함 */
    }
    for (int i=0;i<a->session.battle_shot_count;i++) {
        CoreBattleShotView *s=&a->session.battle_shots[i]; /* 전투 발사체(s): 초기값으로 &a->session.battle_shots[i] 이용 */
        float t=1-s->remaining_milli/(float)s->duration_milli;
        Vector2 from={s->from_x_milli*.016f,s->from_y_milli*.016f-12};
        Vector2 to={s->to_x_milli*.016f,s->to_y_milli*.016f-(s->target_kind==CORE_BATTLE_DRAGON?32:10)}; /* 2차원 벡터(to): 배열·구조체 초기 항목을 지정함 */
        Vector2 at={from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t-sinf(t*PI)*10};
        DrawLineEx((Vector2){at.x-(to.x-from.x)*.04f,at.y-(to.y-from.y)*.04f},at,1.5f,GOLD); /* 두 점을 잇는 선을 지정 두께로 그림 */
    }
}
