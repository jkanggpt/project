/* 결전 그림은 저장된 좌표·공격 단계만 읽습니다. 피해 판정은 코어가 처리합니다. */
#include "app.h"
#include "gpu_bridge.h"
#include "gpu.h"
#include <math.h>

static int visible(GameApp *a, int x, int y) {
    int w = a->session.summary.map_width, h = a->session.summary.map_height;
    x /= 1000; y /= 1000;
    return x >= 0 && y >= 0 && x < w && y < h &&
           (!a->session.visibility || a->session.visibility[y*w+x] >= 2);
}
static void draw(Texture2D t, Rectangle source, Rectangle destination, Color color) {
    if (!game_gpu_sprite(t, source, destination, color) && t.id)
        DrawTexturePro(t, source, destination, (Vector2){0,0}, 0, color);
}
void game_render_wyvern(GameApp *a, int index) {
    const CoreWyvernView *v = &a->session.wyverns[index];
    if (!v->alive || !visible(a, v->x_milli, v->y_milli)) return;
    int attacking = v->attack_remaining_milli > 0;
    int frame = attacking ? (6000 - v->attack_remaining_milli) * 4 / 6000 : v->walk_milli / 220 % 4;
    frame = frame < 0 ? 0 : frame > 3 ? 3 : frame;
    draw(a->assets.wyvern, (Rectangle){frame*96.0f,attacking*96.0f,v->facing==3?-96.0f:96.0f,96},
         (Rectangle){v->x_milli*.016f-16,v->y_milli*.016f-27,32,32}, WHITE);
}
static void effect(GameApp *a, int row, int frame, Vector2 position, float width, float height, float angle) {
    Texture2D t = a->assets.boss_fx;
    if (t.id) DrawTexturePro(t, (Rectangle){frame*128.0f,row*128.0f,128,128},
                             (Rectangle){position.x,position.y,width,height},
                             (Vector2){width*.5f,height*.5f},angle,WHITE);
}
static Vector2 aim(GameApp *a) {
    const CoreDragonRaidView *d=&a->session.dragon;
    Vector2 target={(a->session.summary.keep_x+.5f)*16,(a->session.summary.keep_y+.5f)*16};
    if(d->air_state==CORE_DRAGON_GROUNDED && d->ground_target_id){
        if(d->ground_target_kind==CORE_BATTLE_BUILDING){CoreBuildingView *b=game_building(&a->session,d->ground_target_id);if(b)target=(Vector2){(b->x+b->w*.5f)*16,(b->y+b->h*.5f)*16};}
        else {GameActor *v=game_actor(&a->session,d->ground_target_id);if(v)target=(Vector2){v->position.x*16,v->position.y*16};}
    }
    return target;
}
static void ground_decal(Texture2D t,int size,int frame,Rectangle destination,Color tint,float angle) {
    if(!t.id)return;
    Rectangle source={frame*(float)size,0,(float)size,(float)size};
    if(!game_gpu_decal(t,source,destination,tint,angle))
        DrawTexturePro(t,source,(Rectangle){destination.x+destination.width*.5f,destination.y+destination.height*.5f,destination.width,destination.height},(Vector2){destination.width*.5f,destination.height*.5f},angle,tint);
}
void game_render_dragon_ground(GameApp *a) {
    const CoreDragonRaidView *d = &a->session.dragon;
    if (d->state != CORE_DRAGON_ACTIVE || !visible(a,d->x_milli,d->y_milli)) return;
    Vector2 p = {d->x_milli*.016f,d->y_milli*.016f};
    Vector2 k=aim(a);
    float angle=atan2f(k.y-p.y,k.x-p.x)*RAD2DEG-90;
    int shadow=(int)(a->battle.anim_clock*5)%8/2;
    ground_decal(a->assets.dragon_shadow,256,shadow,(Rectangle){p.x-120,p.y-36,240,72},(Color){255,255,255,95},angle);
    if(d->air_state==CORE_DRAGON_DESCENDING && d->animation_progress_milli>=500){
        int f=(d->animation_progress_milli-500)*8/500;if(f>7)f=7;
        ground_decal(a->assets.dragon_ground_fx[0],128,f,(Rectangle){p.x-64,p.y-32,128,64},WHITE,0);
    }else if(d->air_state==CORE_DRAGON_ASCENDING){
        int f=d->animation_progress_milli*8/1000;if(f>7)f=7;
        ground_decal(a->assets.dragon_ground_fx[1],128,f,(Rectangle){p.x-72,p.y-36,144,72},WHITE,0);
    }else if(d->air_state==CORE_DRAGON_GROUNDED && d->ground_impact_serial && !d->roar_remaining_milli){
        static const int cooldown[3][3]={{30,40,45},{28,38,40},{25,35,35}};
        int elapsed=cooldown[d->phase-1][d->ground_action]*1000-d->ground_attack_cooldowns[d->ground_action];
        if(elapsed>=0 && elapsed<10000)ground_decal(a->assets.dragon_ground_fx[2],128,elapsed*8/10000,(Rectangle){p.x-40,p.y-20,80,64},WHITE,angle);
    }
    if (d->action_stage != 1) return;
    Color warning = (Color){255,95,30,65};
    if (d->action == CORE_DRAGON_BREATH) {
        float dx=k.x-p.x,dy=k.y-p.y,len=sqrtf(dx*dx+dy*dy);
        if (len>0) { Vector2 end={k.x+dx/len*16,k.y+dy/len*16};
            DrawLineEx(p,end,32,warning); DrawLineEx(p,end,1,ORANGE); }
    } else if (d->action == CORE_DRAGON_STORM) {
        DrawCircleV(p,48,warning); DrawCircleLinesV(p,48,ORANGE);
    } else if (d->action == CORE_DRAGON_FIREBALL) {
        DrawCircleV(k,40,warning); DrawCircleLinesV(k,40,ORANGE);
    } else DrawCircleLinesV(k,12,ORANGE);
}
void game_render_dragon_air(GameApp *a) {
    const CoreDragonRaidView *d = &a->session.dragon;
    float death = a->battle.anim_clock-a->battle.death_started;
    int dying = d->state==CORE_DRAGON_DEFEATED && death>=0 && death<1.6f;
    if ((!dying && d->state != CORE_DRAGON_ACTIVE) || !visible(a,d->x_milli,d->y_milli)) return;
    Vector2 p = {d->x_milli*.016f,d->y_milli*.016f};
    Vector2 k=aim(a);
    float dx=k.x-p.x,dy=k.y-p.y;
    int facing = fabsf(dx)>fabsf(dy)?1:dy<0?2:0;
    int motion=0,frame=(int)(a->battle.anim_clock*5)%8;
    float impact=a->battle.anim_clock-a->battle.impact_started;
    if(dying){motion=7;frame=(int)(death*5);}
    else if(d->air_state==CORE_DRAGON_DESCENDING){motion=1;frame=d->animation_progress_milli*8/1000;}
    else if(d->air_state==CORE_DRAGON_ASCENDING){motion=4;frame=d->animation_progress_milli*8/1000;}
    else if(d->roar_remaining_milli>0){motion=6;frame=(30000-d->roar_remaining_milli)*8/30000;}
    else if(d->air_state==CORE_DRAGON_GROUNDED){
        motion=2;
        if(d->ground_action_remaining_milli>0){motion=3;frame=(10000-d->ground_action_remaining_milli)*4/10000;}
        else if(d->ground_impact_serial>0){
            static const int cooldowns[3][3]={{30,40,45},{28,38,40},{25,35,35}};
            int action=d->ground_action,phase=d->phase-1;
            int elapsed=cooldowns[phase][action]*1000-d->ground_attack_cooldowns[action];
            if(elapsed>=0 && elapsed<10000){motion=3;frame=4+elapsed*4/10000;}
        }
    }else if(d->action_stage==1){
        motion=d->action==CORE_DRAGON_BREATH || d->action==CORE_DRAGON_FIREBALL?5:6;
        int duration=d->action==CORE_DRAGON_BREATH?(45-d->phase*5)*1000:d->action==CORE_DRAGON_STORM?20000:d->action==CORE_DRAGON_FIREBALL?25000:8000;
        frame=(duration-d->windup_remaining_milli)*4/duration;
    }else if(impact>=0 && impact<1.2f){motion=a->battle.impact_action==CORE_DRAGON_BREATH || a->battle.impact_action==CORE_DRAGON_FIREBALL?5:6;frame=4+(int)(impact*4/1.2f);}
    frame=frame<0?0:frame>7?7:frame;
    float altitude=24;
    if(motion==0)altitude+=1-cosf(a->battle.anim_clock*2*PI/1.6f);
    if(d->air_state==CORE_DRAGON_GROUNDED)altitude=0;
    else if(d->air_state==CORE_DRAGON_DESCENDING)altitude*=1-d->animation_progress_milli*.001f;
    else if(d->air_state==CORE_DRAGON_ASCENDING)altitude*=d->animation_progress_milli*.001f;
    /* 모든 프레임은 320×256 전신 원화이며 발판 중심을 같은 위치에 둡니다. */
    game_gpu_object(GPU_MATERIAL_ACTOR,0x71000000u,p.y);
    draw(a->assets.dragon[facing][motion],(Rectangle){frame*320.0f,0,facing==1&&dx<0?-320.0f:320.0f,256},
         (Rectangle){p.x-128,p.y-148.48f-altitude+(dying?death*12:0),256,204.8f},WHITE);
    if (!dying && impact>=0 && impact<1.2f) {
        int action=a->battle.impact_action,f=(int)(impact*8/1.2f);
        if (action==CORE_DRAGON_BREATH) {
            float len=sqrtf(dx*dx+dy*dy);
            if (len>0) { Vector2 middle={p.x+dx/len*(len+16)*.5f,p.y+dy/len*(len+16)*.5f};
                effect(a,0,f,middle,len+16,32,atan2f(dy,dx)*RAD2DEG); }
        } else effect(a,action==CORE_DRAGON_STORM?2:action==CORE_DRAGON_FIREBALL?3:1,f,
                      action==CORE_DRAGON_STORM?p:k,action==CORE_DRAGON_STORM?96.0f:80.0f,action==CORE_DRAGON_STORM?96.0f:80.0f,0);
    }
    for (int i=0;i<a->session.battle_shot_count;i++) {
        CoreBattleShotView *s=&a->session.battle_shots[i];
        float t=1-s->remaining_milli/(float)s->duration_milli;
        Vector2 from={s->from_x_milli*.016f,s->from_y_milli*.016f-12};
        Vector2 to={s->to_x_milli*.016f,s->to_y_milli*.016f-(s->target_kind==CORE_BATTLE_DRAGON?32:10)};
        Vector2 at={from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t-sinf(t*PI)*10};
        DrawLineEx((Vector2){at.x-(to.x-from.x)*.04f,at.y-(to.y-from.y)*.04f},at,1.5f,GOLD);
    }
}
