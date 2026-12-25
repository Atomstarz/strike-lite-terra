#include "Game/pose.h"
#include <math.h>
#include <string.h>

static float ease(float a,float b,float t)
{
    float u=fminf(1,fmaxf(0,(t-a)/(b-a)));
    return u*u*(3-2*u);
}
static float hold(float t,float a,float b,float c,float d)
{
    return ease(a,b,t)-ease(c,d,t);
}

strike_pose strike_pose_sample(const strike_weapon *w,bool ct,float time,
                               float phase,float stride,float fall)
{
    strike_pose p={0};
    float t=strike_weapon_equip_progress(w);
    float e=1-t;
    const char *id=w->def.id;
    bool sniper=w->def.zoom_fov>0;
    bool m4=!strcmp(id,"m4") || !strcmp(id,"m4s");
    bool butterfly=!strcmp(id,"butterfly"),bayonet=!strcmp(id,"bayonet");
    float i=strike_weapon_inspect_progress(w);
    float r=strike_weapon_reload_progress(w);
    float inspect=hold(i,0,.24f,.75f,1);
    float reload=hold(r,0,.2f,.78f,1);
    float kick=expf(-w->since_shot*21);
    float sway=(ct?.68f:1)*stride;
    float slash=w->def.melee?hold(w->since_shot,0,.11f,.14f,.38f):0;
    float lift=e*e*(3-2*e);
    float power=(w->def.sound==2?1.7f:1)*w->def.kick_scale;
    p.x=13+sinf(phase)*sway-7*inspect-3*reload-23*slash+e*(ct?3:12);
    p.y=-13+.33f*sinf(time*1.9f)+.52f*cosf(2*phase)*sway-23*lift
        +4*inspect+3*reload+2*slash-.22f*fall;
    p.z=-37+kick*power*(w->def.melee?3:3.6f)-5*slash-6*inspect;
    p.pitch=4+(w->def.melee?kick*5:0)-36*lift+7*reload-11*inspect+15*slash;
    p.yaw=9+inspect*(ct?36:48)+reload*18-42*slash;
    p.roll=(ct?-3:-11)+sway*2*cosf(phase)+(ct?22:-55)*lift+
        inspect*((ct?20:36)*cosf(i*6.283f))+reload*(ct?-30:-48)+slash*70;
    p.drop=hold(r,.22f,.43f,.51f,.69f);
    p.reach=hold(r,.02f,.21f,.7f,.96f);
    p.bolt=kick+(w->empty_reload?hold(r,.72f,.81f,.82f,.9f):0);
    if(w->def.zoom_fov>0 && w->def.interval>0)
        p.bolt=fmaxf(p.bolt,hold(w->since_shot/w->def.interval,.1f,.36f,.51f,.86f));
    if(w->def.melee && !(w->swings%2)){
        p.x+=slash*29;
        p.yaw+=slash*57;
        p.z-=slash*14;
        p.roll-=slash*95;
    }
    if(w->inspections && w->inspections%5==0){
        p.roll+=inspect*68*sinf(i*6.283185f);
        p.y+=inspect*2;
    }
    p.flash=(!w->def.melee && w->since_shot<.045f)?1-w->since_shot/.045f:0;
    p.spin=(ct?360:-360)*ease(0,1,strike_weapon_trick_spin_progress(w));
    /* Общий таймер захвата. Движение заканчивается в том же тике,
       в котором разрешается выстрел. Положение ствола общее с трассером. */
    float catch=hold(t,.16f,.43f,.52f,1);
    float ready=hold(t,.46f,.72f,.73f,1);
    p.support=1-ease(.13f,.64f,t);
    p.trigger=ct?hold(w->since_shot,-.03f,0,.068f,.18f):1;
    if(sniper){
        bool awp=!strcmp(id,"awp");
        float chamber=hold(t,.28f,.47f,.58f,.8f);
        p.bolt=fmaxf(p.bolt,chamber);
        p.cycle=fmaxf(hold(t,.18f,.34f,.78f,.98f),
                      hold(w->since_shot/w->def.interval,.08f,.23f,.84f,.97f));
        p.x-=catch*4;
        p.y+=catch*9.4f-ready*.9f;
        p.z-=catch*(awp?7:4);
        p.roll+=(awp?36:24)*catch;
        p.yaw+=catch*15;
        p.pitch+=ready*3;
        p.support*=1-ease(.06f,.3f,t);
    }else if(m4){
        bool silenced=!strcmp(id,"m4s");
        p.roll+=(silenced?-33:-24)*catch;
        p.yaw+=(silenced?22:14)*catch;
        p.pitch+=ready*5;
        p.y+=catch*8;
        p.x-=catch*5;
        p.z+=catch*4-ready*3;
        p.bolt=fmaxf(p.bolt,hold(t,.34f,.52f,.56f,.72f));
        p.cycle=hold(t,.19f,.42f,.63f,.94f);
    }else if(w->def.slot==1){
        bool usp=!strcmp(id,"usp");
        p.z+=9*catch;
        p.pitch+=catch*(usp?22:31)-ready*5;
        p.yaw+=catch*(usp?-19:17);
        p.roll+=catch*(usp?-19:22);
        p.x-=catch*3.5f;
        p.y+=catch*4.5f;
    }else if(butterfly || bayonet){
        p.x-=5*catch+3*inspect;
        p.y+=12*catch+3*inspect;
        p.z-=7*catch;
        p.yaw+=catch*23;
        if(butterfly){
            float flip=ease(.11f,.86f,t);
            p.spin+=360*(flip-1)+360*ease(.08f,.52f,i);
            p.hinge=155*hold(t,.08f,.34f,.48f,.78f)+
                    148*hold(i,.08f,.23f,.28f,.5f)+78*hold(i,.55f,.65f,.7f,.85f);
            p.roll+=33*ready-36*catch;
        }else{
            p.roll-=52*catch;
            p.spin-=86*catch+18*ready;
            p.pitch+=13*ready;
            p.yaw-=11*inspect;
            p.roll+=61*inspect*sinf(i*6.283185f);
        }
    }
    return p;
}
