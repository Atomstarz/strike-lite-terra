#include "Game/sound_scene.h"

#include <math.h>
#include <string.h>

/* Камера и звук следуют за одним и тем же живым союзником. */
const strike_enemy *sl_follow_ally(const strike_match_runtime *r)
{
    if(r->level.map_id!=STRIKE_MAP_BOXES || strike_player_alive(&r->player))return NULL;
    for(size_t i=0;i<r->enemy_count;i++){
        const strike_enemy *e=&r->enemies[i];
        if(e->team==(int)r->match.player_team && strike_enemy_alive(e))return e;
    }
    return NULL;
}

void sl_emit(strike_game_loop *g,strike_sound_id id,float gain,float pitch,float pan)
{
    if(!g->audio_callback)return;
    const strike_settings *s=&g->settings;
    if(id==STRIKE_SOUND_CLICK || id==STRIKE_SOUND_BEEP)gain*=s->volume_ui;
    else if(id>=STRIKE_SOUND_STEP_CONCRETE && id<=STRIKE_SOUND_JUMP)gain*=s->volume_steps;
    else if(id>=STRIKE_SOUND_PLANT && id<=STRIKE_SOUND_EXPLOSION)gain*=s->volume_objectives;
    else if(id!=STRIKE_SOUND_HURT)gain*=s->volume_weapons;
    if(gain>0)g->audio_callback(g->audio_context,id,gain,pitch,pan);
}

void sl_world_sound(strike_game_loop *g,strike_sound_id id,mv_vec3 pos,
                    float radius,float gain,float pitch)
{
    if(!g->audio_callback || !(radius>0))return;
    const strike_match_runtime *r=&g->runtime;
    const strike_enemy *ally=sl_follow_ally(r);
    mv_vec3 ear=ally?strike_enemy_eye_position(ally):strike_player_eye_position(&r->player);
    float yaw=ally?ally->yaw:strike_player_view_yaw(&r->player);
    mv_vec3 delta=mv_vec3_sub(pos,ear);
    float d=mv_vec3_length(delta);
    if(!(d<radius) || !isfinite(yaw))return;
    float pan=.5f;
    if(d>.05f){
        mv_vec3 dir=mv_vec3_scale(delta,1/d);
        float right=dir.x*cosf(yaw)+dir.z*sinf(yaw);
        float front=dir.x*sinf(yaw)-dir.z*cosf(yaw);
        pan+=.44f*right;
        float range=d/radius;
        gain*=(1-range*range)/(1+3*range*range);
        gain*=1+.18f*fminf(0,front);
        if(d>.3f && strike_level_raycast(&r->level,ear,dir,d-.08f,NULL)){
            if(id==STRIKE_SOUND_AK){
                id=STRIKE_SOUND_AK_COVER;
                gain*=.52f;
            }else{
                gain*=.38f;
                pitch*=.96f;
            }
        }
    }
    sl_emit(g,id,gain,pitch,pan);
}

void sl_shot_sound(strike_game_loop *g,const strike_weapon_def *gun,const mv_vec3 *pos)
{
    if(!gun || !g->audio_callback)return;
    strike_sound_id id=STRIKE_SOUND_PISTOL_SHOT;
    float pitch=1,range=43;
    if(gun->melee){id=STRIKE_SOUND_KNIFE;range=9;}
    else if(!strcmp(gun->id,"usp") || !strcmp(gun->id,"m4s")){
        id=STRIKE_SOUND_SUPPRESSED;
        range=32;
        pitch=gun->sound==1?.86f:1.13f;
    }else if(gun->sound==2){
        id=STRIKE_SOUND_SNIPER_SHOT;
        range=86;
        if(!strcmp(gun->id,"awp"))pitch=.82f;
        if(!strcmp(gun->id,"ssg"))pitch=1.19f;
    }else if(gun->sound==1){
        id=!strcmp(gun->id,"ak47")?STRIKE_SOUND_AK:STRIKE_SOUND_RIFLE_SHOT;
        range=65;
        if(!strcmp(gun->id,"m4"))pitch=1.13f;
        if(!strcmp(gun->id,"galil"))pitch=1.06f;
        if(!strcmp(gun->id,"famas"))pitch=1.23f;
    }else{
        if(!strcmp(gun->id,"deagle"))pitch=.72f;
        if(!strcmp(gun->id,"glock"))pitch=1.18f;
        if(!strcmp(gun->id,"p250"))pitch=.89f;
    }
    if(pos)sl_world_sound(g,id,*pos,range,.78f,pitch);
    else sl_emit(g,id,.8f,pitch,.5f);
}

static void bomb_sound(strike_game_loop *g,const strike_objective_event *e)
{
    mv_vec3 pos=e->to;
    pos.y+=.22f;
    strike_sound_id id;
    float radius=24,level=.75f;
    switch(e->type){
    case STRIKE_OBJECTIVE_BOMB_PICKED_UP:id=STRIKE_SOUND_PICKUP;radius=12;break;
    case STRIKE_OBJECTIVE_PLANT_STARTED:id=STRIKE_SOUND_PLANT;break;
    case STRIKE_OBJECTIVE_BOMB_PLANTED:id=STRIKE_SOUND_ARMED;radius=48;break;
    case STRIKE_OBJECTIVE_DEFUSE_STARTED:id=STRIKE_SOUND_DEFUSE;break;
    case STRIKE_OBJECTIVE_BOMB_DEFUSED:id=STRIKE_SOUND_DEFUSED;radius=48;break;
    case STRIKE_OBJECTIVE_BOMB_BEEP:id=STRIKE_SOUND_BOMB_TICK;radius=45;level=.52f;break;
    case STRIKE_OBJECTIVE_BOMB_EXPLODED:id=STRIKE_SOUND_EXPLOSION;radius=110;level=1;break;
    default:return;
    }
    sl_world_sound(g,id,pos,radius,level,1);
}

void sl_sound_runtime(void *context,const strike_runtime_event *event)
{
    strike_game_loop *g=context;
    if(event->type==STRIKE_RUNTIME_ROUND_STARTED){
        memset(g->stride,0,sizeof g->stride);
    }else if(event->type==STRIKE_RUNTIME_BOT_SHOT && g->audio_callback){
        const strike_weapon_def *gun=strike_weapon_find(&g->runtime.weapons,event->text);
        const strike_enemy *watch=sl_follow_ally(&g->runtime);
        sl_shot_sound(g,gun,watch && watch->id==event->actor_id?NULL:&event->from);
    }else if(event->type==STRIKE_RUNTIME_OBJECTIVE){
        bomb_sound(g,&event->objective);
    }
    if(g->event_callback)g->event_callback(g->event_context,event);
}

static strike_sound_id ground(const strike_level *level,mv_vec3 feet)
{
    strike_ray_box_hit hit;
    strike_material m=STRIKE_MAT_CONCRETE;
    if(feet.y<=.01f){
        for(size_t i=0;i<level->patch_count;i++){
            const strike_floor_patch *f=level->patches+i;
            if(feet.x>=f->x0 && feet.x<f->x1 && feet.z>=f->z0 && feet.z<f->z1){
                m=f->material;
                break;
            }
        }
    }else{
        feet.y+=.08f;
        if(strike_level_ray_boxes(level,feet,mv_vec3_make(0,-1,0),.52f,&hit,1))
            m=level->boxes[hit.box_index].material;
    }
    switch(m){
    case STRIKE_MAT_WOOD:return STRIKE_SOUND_STEP_WOOD;
    case STRIKE_MAT_METAL:return STRIKE_SOUND_STEP_METAL;
    case STRIKE_MAT_SAND:return STRIKE_SOUND_STEP_SAND;
    case STRIKE_MAT_GRAVEL:return STRIKE_SOUND_STEP_GRAVEL;
    case STRIKE_MAT_WATER:return STRIKE_SOUND_STEP_WATER;
    default:return STRIKE_SOUND_STEP_CONCRETE;
    }
}

static void stride(strike_game_loop *g,int slot,mv_vec3 pos,float distance,bool loud,bool climbing)
{
    sl_stride *step=&g->stride[slot];
    if(!loud || distance<.0001f || distance>.5f){
        step->distance=0;
        return;
    }
    /* Первый шаг короче. Остальные привязаны к пути после разрешения коллизий. */
    if(!step->distance)step->distance=climbing?.22f:.74f;
    step->distance+=distance;
    float length=climbing?.58f:1.46f;
    if(step->distance<length)return;
    step->distance-=length;
    float pitch=step->foot?.95f:1.04f;
    step->foot=!step->foot;
    strike_sound_id id=climbing?STRIKE_SOUND_STEP_METAL:ground(&g->runtime.level,pos);
    if(!slot)sl_emit(g,id,.48f,pitch,.5f);
    else{
        pos.y+=.2f;
        sl_world_sound(g,id,pos,16,.77f,pitch);
    }
}

void sl_player_steps(strike_game_loop *g,mv_vec3 before,mv_events events)
{
    const strike_player *p=&g->runtime.player;
    if(!g->audio_callback || !strike_player_alive(p))return;
    if(events.jumped)sl_emit(g,STRIKE_SOUND_JUMP,.62f,1,.5f);
    if(events.landed && events.fall_speed>135){
        float gain=fminf(.94f,events.fall_speed*.0028f);
        sl_emit(g,ground(&g->runtime.level,p->pos),gain,.77f,.5f);
        g->stride[0].distance=0;
        return;
    }
    mv_vec3 delta=mv_vec3_sub(p->pos,before);
    float d=g->climbing?mv_vec3_length(delta):mv_speed2d(delta);
    bool run=p->on_ground && events.speed2d>p->movement.config.footstep_speed;
    stride(g,0,p->pos,d,!p->quiet && !p->crouching && (g->climbing || run),g->climbing);
}

void sl_bot_steps(strike_game_loop *g,float dt)
{
    const strike_match_runtime *r=&g->runtime;
    if(!g->audio_callback || r->duel || r->level.map_id==STRIKE_MAP_RANGE)return;
    for(size_t i=0;i<r->enemy_count;i++){
        const strike_enemy *e=&r->enemies[i];
        sl_stride *step=&g->stride[i+1];
        float moved=mv_speed2d(mv_vec3_sub(e->pos,step->last));
        step->last=e->pos;
        bool run=r->match.phase==STRIKE_MATCH_LIVE && strike_enemy_alive(e) &&
            !e->crouching && e->vel.y==0 && moved>dt*3 && moved<dt*7;
        stride(g,(int)i+1,e->pos,moved,run,false);
    }
}
