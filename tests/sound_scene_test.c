#include "Game/sound_scene.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

typedef struct trace {
    int count[STRIKE_SOUND_COUNT], rounds, bot_shots;
    float pan, gain, pitch;
    bool keys[512];
} trace;

static void receive(void *context,strike_sound_id id,float gain,float pitch,float pan)
{
    trace *s=context;
    assert(gain>0 && gain<=1 && pitch>0 && pan>=0 && pan<=1);
    s->count[id]++;
    s->pan=pan; s->gain=gain; s->pitch=pitch;
}

static void event(void *context,const strike_runtime_event *e)
{
    trace *s=context;
    if(e->type==STRIKE_RUNTIME_ROUND_STARTED)s->rounds++;
    if(e->type==STRIKE_RUNTIME_BOT_SHOT)s->bot_shots++;
}

static bool held(void *context,int k)
{
    return k>=0 && k<512 && ((trace *)context)->keys[k];
}

static void setup(strike_game_loop *g,trace *s,int map,int side)
{
    strike_settings cfg;
    strike_settings_default(&cfg);
    cfg.map=map; cfg.side=side; cfg.mode=STRIKE_MODE_DEFUSAL;
    strike_input_backend input={.context=s,.key_down=held};
    assert(strike_game_loop_init(g,&cfg,NULL,NULL,&input,42,event,s));
    strike_game_loop_set_audio_callback(g,receive,s);
    assert(strike_game_loop_start_match(g));
    assert(s->rounds==1);
}

static void spatial(void)
{
    strike_game_loop g;
    trace s={0};
    setup(&g,&s,STRIKE_MAP_BOXES,0);
    strike_match_runtime *r=&g.runtime;
    r->level.box_count=0;
    strike_player_reset(&r->player,mv_vec3_make(0,0,0));
    mv_vec3 right={4,1.65f,0},left={-4,1.65f,0};
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,right,16,.8f,1);
    assert(s.pan>.9f);
    float open=s.gain;
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,left,16,.8f,1);
    assert(s.pan<.1f && s.gain==open);
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,mv_vec3_make(12,1.65f,0),16,.8f,1);
    assert(s.gain<open);
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,right,3,.8f,1);
    assert(s.count[STRIKE_SOUND_RIFLE_SHOT]==3);
    const strike_weapon_def *ak=strike_weapon_find(&r->weapons,"ak47");
    sl_shot_sound(&g,ak,&right);
    assert(s.count[STRIKE_SOUND_AK]==1 && s.pan>.9f);
    r->player.yaw=STRIKE_PI;
    assert(strike_level_add_box(&r->level,2,0,.2f,4,3,STRIKE_MAT_CONCRETE,left));
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,right,16,.8f,1);
    assert(s.gain<open*.4f && s.pan<.1f);
    printf("4 м, открыто %.3f, бетон %.3f\n",(double)open,(double)s.gain);
    sl_shot_sound(&g,ak,&right);
    assert(s.count[STRIKE_SOUND_AK_COVER]==1 && s.pan<.1f);
    r->player.hp=0;
    r->enemies[0].pos=mv_vec3_make(0,0,0);
    r->enemies[0].yaw=0;
    assert(sl_follow_ally(r)==&r->enemies[0]);
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,right,16,.8f,1);
    assert(s.pan>.9f);
    g.settings.volume_weapons=0;
    sl_world_sound(&g,STRIKE_SOUND_RIFLE_SHOT,left,16,.8f,1);
    assert(s.count[STRIKE_SOUND_RIFLE_SHOT]==5);
    sl_emit(&g,STRIKE_SOUND_HURT,.5f,1,.5f);
    assert(s.count[STRIKE_SOUND_HURT]==1);
    strike_game_loop_destroy(&g);
}

static void steps(int fps,bool quiet)
{
    strike_game_loop g;
    trace s={0};
    setup(&g,&s,STRIKE_MAP_RANGE,0);
    strike_match_runtime *r=&g.runtime;
    r->level.box_count=0;
    strike_player_reset(&r->player,mv_vec3_make(0,0,8));
    s.keys['W']=true;
    s.keys[g.settings.keys[STRIKE_ACT_QUIET]]=quiet;
    for(int i=0;i<fps;i++)strike_game_loop_update(&g,1.f/(float)fps);
    int n=s.count[STRIKE_SOUND_STEP_CONCRETE];
    printf("FPS %d, Shift %d, шагов %d, скорость %.3f, z %.2f\n",fps,quiet,n,(double)strike_player_speed2d(&r->player),(double)r->player.pos.z);
    assert(quiet?n==0:n==3);
    if(quiet)assert(!r->player.noise);
    s.keys[g.settings.keys[STRIKE_ACT_QUIET]]=false;
    assert(strike_level_add_box(&r->level,0,0,10,10,.3f,STRIKE_MAT_METAL,(mv_vec3){0}));
    strike_player_reset(&r->player,mv_vec3_make(0,.3f,4));
    for(int i=0;i<fps;i++)strike_game_loop_update(&g,1.f/(float)fps);
    assert(s.count[STRIKE_SOUND_STEP_METAL]>=3);
    r->level.boxes[0].material=STRIKE_MAT_WOOD;
    s.keys['W']=false;
    for(int i=0;i<fps/2;i++)strike_game_loop_update(&g,1.f/(float)fps);
    int wood=s.count[STRIKE_SOUND_STEP_WOOD];
    sl_player_steps(&g,r->player.pos,(mv_events){.jumped=true});
    sl_player_steps(&g,r->player.pos,(mv_events){.landed=true,.fall_speed=300});
    assert(s.count[STRIKE_SOUND_JUMP]==1 && s.count[STRIKE_SOUND_STEP_WOOD]==wood+1);
    g.settings.volume_steps=0;
    sl_player_steps(&g,r->player.pos,(mv_events){.jumped=true});
    assert(s.count[STRIKE_SOUND_JUMP]==1);
    strike_game_loop_destroy(&g);
}

static void lane(void)
{
    strike_game_loop g;
    trace s={0};
    setup(&g,&s,STRIKE_MAP_RANGE,0);
    strike_player_reset(&g.runtime.player,mv_vec3_make(-12,0,23));
    s.keys['W']=true;
    for(int i=0;i<64*6;i++)strike_game_loop_update(&g,1.f/64);
    assert(g.runtime.player.pos.z< -11 && g.runtime.player.on_ground);
    for(int id=STRIKE_SOUND_STEP_CONCRETE;id<=STRIKE_SOUND_STEP_WATER;id++){
        assert(s.count[id]>=3 && s.count[id]<=5);
        printf("%s %d\n",strike_audio_sound_name((strike_sound_id)id),s.count[id]);
    }
    strike_game_loop_destroy(&g);
}

static void objectives(void)
{
    strike_game_loop g;
    trace s={0};
    setup(&g,&s,STRIKE_MAP_FOUNDRY,0);
    strike_match_runtime *r=&g.runtime;
    strike_objectives *o=&r->objectives;
    r->match.phase=STRIKE_MATCH_LIVE;
    strike_player_reset(&r->player,r->level.site_a.pos);
    o->bomb_carrier=0;
    o->bomb_state=STRIKE_BOMB_CARRIED;
    r->match.rules.plant_time=.5f;
    s.keys[g.settings.keys[STRIKE_ACT_USE]]=true;
    for(int i=0;i<64;i++)strike_game_loop_update(&g,1.f/128);
    assert(o->bomb_state==STRIKE_BOMB_PLANTED);
    assert(s.count[STRIKE_SOUND_PLANT]==1 && s.count[STRIKE_SOUND_ARMED]==1);
    assert(s.count[STRIKE_SOUND_BOMB_TICK]==1);
    for(int i=0;i<64;i++)strike_game_loop_update(&g,1.f/64);
    assert(s.count[STRIKE_SOUND_BOMB_TICK]==2);
    o->bomb_timer=4;
    o->beep_timer=0;
    for(int i=0;i<64;i++)strike_game_loop_update(&g,1.f/64);
    assert(s.count[STRIKE_SOUND_BOMB_TICK]==6);
    o->bomb_timer=.01f;
    strike_game_loop_update(&g,1.f/64);
    assert(s.count[STRIKE_SOUND_EXPLOSION]==1);
    strike_game_loop_destroy(&g);

    s=(trace){0};
    setup(&g,&s,STRIKE_MAP_FOUNDRY,1);
    r->match.phase=STRIKE_MATCH_LIVE;
    strike_player_reset(&r->player,r->level.site_a.pos);
    o->bomb_position=r->player.pos;
    o->bomb_state=STRIKE_BOMB_PLANTED;
    o->bomb_timer=10;
    o->defuser=-1;
    r->match.rules.defuse_time=.5f;
    for(int i=0;i<42;i++){
        s.keys[g.settings.keys[STRIKE_ACT_USE]]=i!=9;
        strike_game_loop_update(&g,1.f/64);
    }
    assert(s.count[STRIKE_SOUND_DEFUSE]==2 && s.count[STRIKE_SOUND_DEFUSED]==1);
    strike_game_loop_destroy(&g);
}

static void match(void)
{
    strike_game_loop g;
    trace s={0};
    setup(&g,&s,STRIKE_MAP_BOXES,0);
    clock_t start=clock();
    while(g.state==STRIKE_GAME_LOOP_PLAYING && g.simulation_ticks<110000)
        strike_game_loop_update(&g,1.f/64);
    assert(g.state==STRIKE_GAME_LOOP_MATCH_OVER);
    int shots=s.count[STRIKE_SOUND_RIFLE_SHOT]+s.count[STRIKE_SOUND_PISTOL_SHOT]+
              s.count[STRIKE_SOUND_AK]+s.count[STRIKE_SOUND_AK_COVER];
    assert(s.bot_shots>0 && shots>0 && shots<=s.bot_shots && s.count[STRIKE_SOUND_STEP_CONCRETE]>50);
    assert(!s.count[STRIKE_SOUND_HIT] && !s.count[STRIKE_SOUND_HEADSHOT]);
    printf("5×5, %lu тиков, слышно %d из %d выстрелов, %d шагов, %.4f мс/тик\n",
           g.simulation_ticks,shots,s.bot_shots,s.count[STRIKE_SOUND_STEP_CONCRETE],
           (double)(clock()-start)*1000/CLOCKS_PER_SEC/(double)g.simulation_ticks);
    strike_game_loop_destroy(&g);
}

int main(void)
{
    spatial();
    lane();
    const int fps[]={30,60,120,144,240,360};
    for(int i=0;i<6;i++){steps(fps[i],false);steps(fps[i],true);}
    objectives();
    match();
    puts("Проверены шаги, тихий ход, прыжок, панорама, препятствия, бомба и матч");
    return 0;
}
