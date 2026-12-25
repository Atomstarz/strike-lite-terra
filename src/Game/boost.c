#include "Game/match_runtime.h"
#include <math.h>

/* Опора привязана к индексу бота только на время раунда. Все координаты
   здесь в метрах. Статические стены уже проверены в strike_level_move. */
static strike_enemy *helper(strike_match_runtime *r)
{
    size_t slot=r->boost.slot;
    return slot && slot<=r->enemy_count ? &r->enemies[slot-1] : NULL;
}

void strike_boost_cancel(strike_match_runtime *r)
{
    strike_enemy *e=helper(r);
    if(e)e->crouching=0;
    r->boost=(strike_boost){0};
}

static bool over_helper(mv_vec3 pos,const strike_enemy *e,float radius)
{
    float dx=pos.x-e->pos.x,dz=pos.z-e->pos.z;
    return dx*dx+dz*dz<radius*radius;
}

int strike_boost_request(strike_match_runtime *r)
{
    strike_player *p=&r->player;
    if(!r->started || r->duel || !strike_player_alive(p) || r->level.map_id==STRIKE_MAP_RANGE ||
       (r->match.phase!=STRIKE_MATCH_LIVE && r->match.phase!=STRIKE_MATCH_FREEZE))return 0;
    if(r->boost.mounted)return 0;
    mv_vec3 eye=strike_player_eye_position(p),aim=strike_player_aim_direction(p);
    size_t slot=0;
    float best=6;
    for(size_t i=0;i<r->enemy_count;i++){
        strike_enemy *e=&r->enemies[i];
        if(e->team!=(int)r->match.player_team || !strike_enemy_alive(e) ||
           over_helper(p->pos,e,.56f) ||
           fabsf(e->vel.y)>.05f || fabsf(e->pos.y-p->pos.y)>.5f)continue;
        float t;
        if(!strike_trace_body(e->pos,e->yaw,e->crouching,eye,aim,best,&t,NULL))continue;
        if(strike_level_raycast(&r->level,eye,aim,t,NULL))continue;
        /* Не оставляем напарника висеть над краем платформы. */
        mv_vec3 foot=e->pos;
        foot.y+=.02f;
        if(!strike_level_snap_down(&r->level,&foot,.35f) || fabsf(foot.y-e->pos.y)>.02f)continue;
        best=t;
        slot=i+1;
    }
    if(!slot)return 0;
    strike_boost_cancel(r);
    r->boost.slot=slot;
    r->boost.wait=8;
    strike_enemy *e=helper(r);
    e->crouching=1;
    e->vel=(mv_vec3){0};
    e->speed_now=0;
    e->noise_timer=e->flash=0;
    return e->id;
}

void strike_boost_tick(strike_match_runtime *r,float dt)
{
    strike_enemy *e=helper(r);
    if(!e)return;
    strike_player *p=&r->player;
    if(!strike_enemy_alive(e) || !strike_player_alive(p) || e->team!=(int)r->match.player_team ||
       r->duel || (r->match.phase!=STRIKE_MATCH_LIVE && r->match.phase!=STRIKE_MATCH_FREEZE)){
        strike_boost_cancel(r);
        return;
    }
    if(r->match.phase==STRIKE_MATCH_FREEZE)return;
    if(!r->boost.mounted){
        r->boost.wait-=dt;
        if(r->boost.wait<=0 || !over_helper(p->pos,e,8))strike_boost_cancel(r);
        return;
    }
    /* Подъём за 0,25 с. Под потолком остаёмся на безопасной высоте. */
    if(e->crouching<=0 || !p->on_ground)return;
    float next=fmaxf(0,e->crouching-4*dt);
    float dy=.5f*(e->crouching-next);
    float radius=p->movement.config.hull_half_width/STRIKE_PLAYER_UNITS_PER_METER;
    strike_aabb sweep=strike_make_body(p->pos,radius,strike_player_height(p)+dy);
    if(strike_level_overlaps_any(&r->level,sweep))return;
    e->crouching=next;
    p->pos.y+=dy;
    p->movement_state.pos.y=p->pos.y*STRIKE_PLAYER_UNITS_PER_METER;
}

void strike_boost_contact(strike_match_runtime *r,mv_vec3 old,float radius,float height,
                          mv_move_result *move)
{
    strike_enemy *e=helper(r);
    if(!e || !strike_enemy_alive(e) || !strike_player_alive(&r->player))return;
    float top=e->pos.y+1.85f-.5f*e->crouching;
    float reach=radius+.21f;
    if(!over_helper(move->pos,e,reach)){
        if(r->boost.mounted)strike_boost_cancel(r);
        return;
    }
    if(old.y<top-.001f){
        /* Войти в бота сбоку и оказаться наверху без прыжка нельзя. */
        if(move->pos.y+height>e->pos.y && move->pos.y<top &&
           !over_helper(old,e,reach)){
            move->pos.x=old.x;
            move->pos.z=old.z;
            move->vel.x=move->vel.z=0;
        }
        return;
    }
    if(move->vel.y>0 || move->pos.y>top+.001f)return;
    mv_vec3 feet=move->pos;
    feet.y=top;
    if(strike_level_overlaps_any(&r->level,strike_make_body(feet,radius,height)))return;
    move->pos=feet;
    move->vel.y=0;
    move->on_ground=true;
    r->boost.mounted=true;
}
