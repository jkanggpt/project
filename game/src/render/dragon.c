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
void game_render_dragon_ground(GameApp *a) {
    const CoreDragonRaidView *d = &a->session.dragon;
    if (d->state != CORE_DRAGON_ACTIVE) return;
    Vector2 p = {d->x_milli*.016f,d->y_milli*.016f};
    Vector2 k = {(a->session.summary.keep_x+.5f)*16,(a->session.summary.keep_y+.5f)*16};
    if (visible(a, d->x_milli, d->y_milli))
        DrawEllipse((int)p.x,(int)p.y,24,10,(Color){15,10,20,75});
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
    Vector2 k = {(a->session.summary.keep_x+.5f)*16,(a->session.summary.keep_y+.5f)*16};
    float dx=k.x-p.x,dy=k.y-p.y;
    int facing = fabsf(dx)>fabsf(dy)?1:dy<0?2:0;
    int row=0,frame=(int)(a->battle.anim_clock*5)%8;
    float impact=a->battle.anim_clock-a->battle.impact_started;
    if (dying) { row=6; frame=(int)(death*5); }
    else if (d->roar_remaining_milli>0) { row=1; frame=(30000-d->roar_remaining_milli)*8/30000; }
    else if (d->action_stage==1) {
        row=d->action==CORE_DRAGON_BREATH?2:d->action==CORE_DRAGON_STORM?4:d->action==CORE_DRAGON_FIREBALL?5:1;
        int duration=d->action==CORE_DRAGON_BREATH?(45-d->phase*5)*1000:d->action==CORE_DRAGON_STORM?20000:d->action==CORE_DRAGON_FIREBALL?25000:8000;
        frame=(duration-d->windup_remaining_milli)*8/duration;
    } else if (impact>=0 && impact<1.2f) {
        row=a->battle.impact_action==CORE_DRAGON_BREATH?3:a->battle.impact_action==CORE_DRAGON_STORM?4:a->battle.impact_action==CORE_DRAGON_FIREBALL?5:1;
        frame=(int)(impact*8/1.2f);
    }
    frame=frame<0?0:frame>7?7:frame;
    int skin=d->difficulty>=0 && d->difficulty<3?d->difficulty:1;
    game_gpu_object(GPU_MATERIAL_ACTOR,0x71000000u,p.y+40);
    draw(a->assets.dragon[skin][facing],(Rectangle){frame*192.0f,row*192.0f,facing==1&&dx<0?-192.0f:192.0f,192},
         (Rectangle){p.x-48,p.y-76+(dying?death*12:0),96,96},WHITE);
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
