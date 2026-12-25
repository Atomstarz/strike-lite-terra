#include "Game/game_loop.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>

typedef struct recording {
    strike_game_loop *game;
    unsigned long shot[32];
    float spread[32], pitch[32], remaining, x, z, penalty;
    int count, bots;
} recording;

static void record(void *user, strike_sound_id id, float volume, float pitch, float pan)
{
    recording *log=user;
    strike_game_loop *g=log->game;
    (void)volume; (void)pitch; (void)pan;
    if(id!=STRIKE_SOUND_AK || g->runtime.level.map_id!=STRIKE_MAP_RANGE)return;
    int n=log->count++;
    assert(n<32);
    log->shot[n]=g->simulation_ticks;
    log->spread[n]=g->practice.shot_spread;
    log->pitch[n]=g->runtime.player.punch_pitch;
}

static bool mouse(void *user,int button){return !button && *(bool *)user;}
static bool key(void *user,int code){(void)user;return code=='D';}

static recording play(int map,int fps,int hz)
{
    strike_game_loop g;
    strike_settings s;
    strike_settings_default(&s);
    s.map=map;
    mv_config cfg=mv_config_default();
    cfg.tick_rate=(float)hz;
    bool shooting=false;
    strike_input_backend b={.context=&shooting,.mouse_down=mouse,.key_down=key};
    assert(strike_game_loop_init(&g,&s,NULL,&cfg,&b,42,NULL,NULL));
    assert(strike_game_loop_start_match(&g));
    recording log={.game=&g};
    strike_game_loop_set_audio_callback(&g,record,&log);
    strike_match_runtime *r=&g.runtime;
    int duration=map==STRIKE_MAP_RANGE?4:25;
    if(map==STRIKE_MAP_RANGE)strike_player_give_weapon(&r->player,0);
    for(int i=0;i<duration*fps;i++){
        shooting=map==STRIKE_MAP_RANGE && i>=fps && i<3*fps;
        strike_game_loop_update(&g,1.f/(float)fps);
    }
    assert(g.simulation_ticks==(unsigned long)(duration*hz));
    log.x=r->player.pos.x;
    log.z=r->player.pos.z;
    log.penalty=strike_player_spread_degrees(&r->player);
    log.remaining=r->match.round_time;
    for(size_t j=0;j<r->enemy_count;++j)log.bots+=r->bot_shots[j];
    if(map==STRIKE_MAP_RANGE){
        assert(log.count==20 && log.shot[0]==(unsigned long)hz+1);
        for(int i=1;i<log.count;i++){
            float expected=(float)i*strike_player_weapon(&r->player)->def.interval;
            float real=(float)(log.shot[i]-log.shot[0])/(float)hz;
            assert(fabsf(real-expected)<1.f/(float)hz);
        }
    }
    log.game=NULL;
    strike_game_loop_destroy(&g);
    return log;
}

int main(void)
{
    const int fps[]={30,60,120,144,240,360};
    const int maps[]={STRIKE_MAP_RANGE,STRIKE_MAP_FOUNDRY,STRIKE_MAP_BOXES};
    for(int hz=64;hz<=128;hz*=2)for(int m=0;m<3;m++){
        recording ref=play(maps[m],hz,hz);
        for(int k=0;k<6;k++){
            recording log=play(maps[m],fps[k],hz);
            assert(log.x==ref.x && log.z==ref.z && log.remaining==ref.remaining);
            assert(log.bots==ref.bots && log.count==ref.count && log.penalty==ref.penalty);
            for(int i=0;i<ref.count;i++){
                assert(log.shot[i]==ref.shot[i] && log.spread[i]==ref.spread[i]);
                assert(log.pitch[i]==ref.pitch[i]);
            }
        }
        printf("%s %d Hz, 30–360 FPS, совпали тики, позиция, оружие и раунд, выстрелов %d/%d\n",
               strike_level_map_name(maps[m]),hz,ref.count,ref.bots);
    }
    return 0;
}
