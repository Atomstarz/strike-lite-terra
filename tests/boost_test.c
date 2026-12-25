#include "Game/console.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct controls { bool forward, jump; } controls;
static bool down(void *ctx,int key){return key=='W' && ((controls *)ctx)->forward;}
static bool pressed(void *ctx,int key){return key==32 && ((controls *)ctx)->jump;}

static void setup(strike_game_loop *g,controls *input)
{
    strike_settings s;
    strike_settings_default(&s);
    s.map=STRIKE_MAP_BOXES;
    strike_input_backend b={.context=input,.key_down=down,.key_pressed=pressed};
    assert(strike_game_loop_init(g,&s,NULL,NULL,&b,42,NULL,NULL));
    assert(strike_game_loop_start_match(g));
    strike_match_runtime *r=&g->runtime;
    /* Тот же участок карты и коллизии, что при игре за атаку. */
    strike_player_reset(&r->player,(mv_vec3){8,0,21});
    r->enemies[0].pos=(mv_vec3){8,0,20.25f};
    for(size_t i=1;i<r->enemy_count;i++)r->enemies[i].hold=true;
}
static void trial(int fps,bool ceiling)
{
    strike_game_loop g;
    controls input={0};
    setup(&g,&input);
    strike_match_runtime *r=&g.runtime;
    char out[200];
    if(ceiling)assert(strike_level_add_box_y(&r->level,7,3.32f,19,9,4,22,STRIKE_MAT_CONCRETE,(mv_vec3){0}));
    assert(strike_command(&g,"boost",out,sizeof out) && r->boost.slot==1);
    strike_match_runtime_update(r,6,false,false,false);
    float dt=1.f/(float)fps;
    input.forward=true;
    for(int j=0;j<fps;j++){
        input.jump=j==0;
        strike_game_loop_update(&g,dt);
        if(r->boost.mounted)input.forward=false;
    }
    strike_player *p=&r->player;
    assert(r->boost.mounted && p->on_ground);
    assert(!strike_level_overlaps_any(&r->level,strike_make_body(p->pos,.35f,1.8f)));
    if(ceiling)assert(p->pos.y>=1.35f && p->pos.y<=1.52f && r->enemies[0].crouching>0);
    else assert(fabsf(p->pos.y-1.85f)<.0001f && r->enemies[0].crouching==0);
    printf("%d FPS, опора %.4f м, потолок %d\n",fps,p->pos.y,ceiling);
    if(ceiling){
        assert(strike_match_runtime_apply_damage(r,r->enemies[0].id,1000,0,p->pos,1));
        assert(!r->boost.slot);
    }else{
        input.forward=true;
        input.jump=true;
        for(int i=0;i<fps;i++){
            strike_game_loop_update(&g,dt);
            input.jump=false;
        }
        assert(p->jump_height>1.4f);
    }
    for(int i=0;i<fps;i++)strike_game_loop_update(&g,dt);
    assert(!r->boost.slot && p->on_ground && p->pos.y==0);
    strike_game_loop_destroy(&g);
}

static void limits(void)
{
    strike_game_loop g;
    controls input={0};
    setup(&g,&input);
    strike_match_runtime *r=&g.runtime;
    char out[200];
    r->duel=true;
    assert(!strike_command(&g,"boost",out,sizeof out));
    r->duel=false;
    assert(!strike_command(&g,"boost on",out,sizeof out));
    size_t count=r->level.box_count;
    assert(strike_level_add_box(&r->level,8,20.6f,2,.05f,3,STRIKE_MAT_CONCRETE,(mv_vec3){0}));
    assert(!strike_command(&g,"boost",out,sizeof out));
    r->level.box_count=count;
    assert(strike_command(&g,"boost",out,sizeof out));
    assert(strike_command(&g,"boost off",out,sizeof out) && !r->boost.slot);
    r->enemies[0].team=STRIKE_TEAM_DEFEND;
    assert(!strike_command(&g,"boost",out,sizeof out));
    r->enemies[0].team=STRIKE_TEAM_ATTACK;
    assert(strike_command(&g,"boost",out,sizeof out));
    strike_match_runtime_update(r,6,false,false,false);
    assert(strike_match_session_end_round(&r->match,STRIKE_TEAM_ATTACK,"test"));
    strike_match_runtime_update(r,2,false,false,false);
    assert(!r->boost.slot && !r->enemies[0].crouching);
    strike_game_loop_destroy(&g);
    setup(&g,&input);
    assert(strike_command(&g,"boost",out,sizeof out));
    strike_match_runtime_update(r,6,false,false,false);
    input.forward=true;
    for(int j=0;j<32;j++)strike_game_loop_update(&g,1.f/64);
    assert(!r->boost.mounted && r->player.pos.y==0 && r->player.pos.z>=20.80f);
    input.forward=false;
    for(int j=0;j<512;j++)strike_game_loop_update(&g,1.f/64);
    assert(!r->boost.slot && !r->enemies[0].crouching);
    strike_game_loop_destroy(&g);
}
int main(void)
{
    int fps[]={30,60,120,144,240,360};
    for(size_t i=0;i<sizeof fps/sizeof *fps;i++)trial(fps[i],false);
    trial(64,true);
    limits();
    puts("Проверены запрос, отказ, прыжок, подъём, потолок, сход, отмена и гибель");
}
