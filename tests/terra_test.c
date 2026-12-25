#include "Game/game_loop.h"
#include "Game/armory.h"
#include "Game/pose.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static void check_streets(const strike_level *l)
{
    float distance;
    for(int k=0;k<2;k++){
        float x=k?5:-5,z=k?-15:15;
        assert(!strike_level_overlaps_any(l,strike_make_body((mv_vec3){x,0,z},.35f,1.85f)));
        assert(strike_level_raycast(l,(mv_vec3){x,0,z},(mv_vec3){0,1,0},10,&distance));
        assert(distance>4.8f && distance<5.01f);
        assert(strike_level_raycast(l,(mv_vec3){x,1.6f,z},(mv_vec3){1,0,0},8,&distance));
        assert(fabsf(distance-2.5f)<.001f);
    }
    for(int i=0;i<5;i++){
        for(int j=0;j<5;j++){
            mv_vec3 from=l->attack_spawn[i],to=l->defense_spawn[j];
            from.y=to.y=1.65f;
            mv_vec3 delta=mv_vec3_sub(to,from);
            assert(strike_level_raycast(l,from,mv_vec3_normalize(delta),mv_vec3_length(delta),&distance));
        }
        const mv_vec3 hold[]={l->hold_defuse[i],l->hold_push[i],l->hold_core[i]};
        for(int j=0;j<3;j++)
            assert(!strike_level_overlaps_any(l,strike_make_body(hold[j],.35f,1.8f)));
    }
}
static void check_pose(const strike_weapon_catalog *c)
{
    for(size_t i=0;i<c->count;i++){
        strike_weapon w;
        strike_weapon_init(&w,&c->items[i],7);
        strike_weapon_equip(&w);
        strike_weapon_update(&w,w.equip_duration*.51f);
        strike_pose mid=strike_pose_sample(&w,true,0,0,0,0);
        if(!strcmp(w.def.id,"awp"))assert(mid.cycle>.95f && mid.bolt>.95f);
        if(!strcmp(w.def.id,"butterfly"))assert(mid.hinge>120);
        strike_weapon_update(&w,w.equip_duration*.5f);
        strike_pose ready=strike_pose_sample(&w,true,0,0,0,0);
        assert(ready.cycle==0 && ready.support==0 && ready.hinge==0 && ready.trigger==0);
        assert(strike_pose_sample(&w,false,0,0,0,0).trigger==1);
        assert(strike_weapon_fire(&w));
        assert(strike_pose_sample(&w,true,0,0,0,0).trigger==1);
    }
    for(int j=0;j<=10;j++){
        float duck=(float)j*.1f;
        for(int i=0;i<4;i++){
            mv_vec3 joints[SL_JOINTS];
            sl_pose_joints(joints,(i&1)!=0,(i&2)!=0,1,1,duck);
            strike_aabb head=strike_zone_box(HIT_HEAD,duck),body=strike_zone_box(HIT_CHEST,duck);
            assert(joints[SL_HEAD].y>head.min.y && joints[SL_HEAD].y<head.max.y);
            assert(joints[SL_CHEST].y>body.min.y && joints[SL_CHEST].y<body.max.y);
            assert(joints[SL_LKNEE].y>joints[SL_LFOOT].y && joints[SL_LKNEE].y<joints[SL_HIP].y);
        }
    }
}
int main(void)
{
    strike_weapon_catalog c;
    strike_weapon_catalog_default(&c);
    sl_expand(&c);
    check_pose(&c);
    for(int team=0;team<=1;team++){
        strike_settings s;
        strike_settings_default(&s);
        s.map=STRIKE_MAP_TERRA;s.side=team;s.ally_bots=4;s.enemy_bots=5;
        strike_match_runtime r;
        assert(strike_match_runtime_init(&r,&s,&c,NULL,42,NULL,NULL));
        assert(strike_match_runtime_start(&r));
        assert(r.level.map_id==STRIKE_MAP_TERRA && r.enemy_count==9);
        check_streets(&r.level);
        const strike_weapon *w=strike_player_weapon_const(&r.player);
        assert(w && !strcmp(w->def.id,team?"usp":"glock"));
        assert(!strike_refund_price(&r,r.player.current));
        for(size_t i=0;i<r.enemy_count;i++){
            strike_enemy e=r.enemies[i];
            e.rifle=false;
            assert(!strcmp(strike_bot_weapon(&r,&e)->id,e.team==STRIKE_TEAM_ATTACK?"glock":"usp"));
        }
        clock_t start=clock();
        for(int j=0;j<64*45;j++)strike_match_runtime_update(&r,1.f/64,false,false,false);
        printf("Terra 5x5, %s, 2880 шагов, среднее %.3f мс CPU на шаг\n",team?"CT":"T",
            (double)(clock()-start)*1000/CLOCKS_PER_SEC/2880);
        strike_match_runtime_destroy(&r);
    }
}
