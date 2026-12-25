#include "Game/fall.h"
#include "Engine/match_session.h"
#include <math.h>

#define H (1.f/60.f)
#define REACTION 8
#define REST 120
/* Скелет в локальной системе персонажа. Высоты головы и груди
   следуют семи игровым зонам, сгиб ног компенсирует приседание. */
void sl_pose_joints(mv_vec3 p[SL_JOINTS],bool ct,bool rifle,float walk,float breath,float duck)
{
    float h=1-.5f*duck/1.85f;
    float lift=.008f*breath+.012f*fabsf(walk);
    p[SL_HIP]=mv_vec3_make(0,.889f-.435f*duck,.125f*duck);
    p[SL_CHEST]=mv_vec3_make(0,1.35f*h+lift,-.044f*duck);
    p[SL_HEAD]=mv_vec3_make(.009f,1.637f*h+lift,-.037f-.023f*duck);
    for(int j=0;j<2;j++){
        float side=j?1:-1,z=walk*side;
        p[SL_LHIP+j]=mv_vec3_make(.108f*side,p[SL_HIP].y,p[SL_HIP].z);
        p[SL_LKNEE+j]=mv_vec3_make(side*(.128f+.049f*duck),
            .475f-.126f*duck+.072f*fmaxf(0,z),-.064f+.118f*z-.213f*duck);
        p[SL_LFOOT+j]=mv_vec3_make(.134f*side,.106f+.085f*fmaxf(0,z),
            .219f*z+.118f*duck+.05f*side);
        p[SL_LSH+j]=mv_vec3_make(.206f*side,p[SL_CHEST].y+.012f,-.015f);
        p[SL_LEL+j]=mv_vec3_make(side*(ct?.277f:.294f),
            p[SL_CHEST].y-(ct?.237f:.281f)+.024f*z,j?-.129f:-.237f);
    }
    p[SL_RHAND]=mv_vec3_make(.085f,p[SL_CHEST].y-.055f,rifle?-.294f:-.43f);
    p[SL_LHAND]=mv_vec3_make(rifle?-.019f:-.006f,p[SL_CHEST].y-.04f,rifle?-.539f:-.445f);
}
static const float radius[SL_JOINTS]={
    .18f,.20f,.18f,.11f,.11f,.09f,.09f,.08f,.08f,.135f,.135f,.11f,.11f,.105f,.105f
};
static const unsigned char links[][2]={
    {SL_HIP,SL_CHEST},{SL_CHEST,SL_HEAD},{SL_LSH,SL_RSH},{SL_LHIP,SL_RHIP},
    {SL_LSH,SL_RHIP},{SL_RSH,SL_LHIP},{SL_LHIP,SL_LSH},{SL_RHIP,SL_RSH},
    {SL_HIP,SL_LHIP},{SL_HIP,SL_RHIP},{SL_CHEST,SL_LSH},{SL_CHEST,SL_RSH},
    {SL_LSH,SL_HEAD},{SL_RSH,SL_HEAD},{SL_LSH,SL_LEL},{SL_RSH,SL_REL},
    {SL_LEL,SL_LHAND},{SL_REL,SL_RHAND},{SL_LHIP,SL_LKNEE},{SL_RHIP,SL_RKNEE},
    {SL_LKNEE,SL_LFOOT},{SL_RKNEE,SL_RFOOT}
};

static void begin_fall(sl_fall *f,const strike_enemy *e)
{
    *f=(sl_fall){.active=true};
    mv_vec3 pose[SL_JOINTS];
    sl_pose_joints(pose,e->team==STRIKE_TEAM_DEFEND,e->rifle,0,0,e->crouching);
    float s=sinf(e->yaw),c=cosf(e->yaw);
    mv_vec3 dir=mv_vec3_sub(e->pos,e->last_known);
    dir.y=0;
    f->push=mv_vec3_length(dir)>.001f ? mv_vec3_normalize(dir) : mv_vec3_make(-s,0,c);
    for(int j=0;j<SL_JOINTS;j++){
        mv_vec3 a=pose[j];
        mv_vec3 local={c*a.x-s*a.z,a.y,s*a.x+c*a.z};
        f->start[j]=f->prev[j]=f->p[j]=mv_vec3_add(e->pos,local);
    }
}

/* Проекция на ближайшую грань с учётом уклона пандуса. */
static void contact(mv_vec3 *p,float r,const strike_level_box *b)
{
    mv_vec3 lo=b->box.min,hi=b->box.max;
    if(p->x<=lo.x-r || p->x>=hi.x+r || p->z<=lo.z-r || p->z>=hi.z+r)return;
    if(b->slope>0)hi.y=fminf(hi.y,(hi.z-p->z+r)*b->slope);
    if(p->y<=lo.y-r || p->y>=hi.y+r)return;
    float d[]={p->x-lo.x+r,hi.x+r-p->x,p->z-lo.z+r,hi.z+r-p->z,
               lo.y>0 ? p->y-lo.y+r : INFINITY,hi.y+r-p->y};
    int k=0;
    for(int i=1;i<6;i++)if(d[i]<d[k])k=i;
    switch(k){
        case 0:p->x=lo.x-r;break;
        case 1:p->x=hi.x+r;break;
        case 2:p->z=lo.z-r;break;
        case 3:p->z=hi.z+r;break;
        case 4:p->y=lo.y-r;break;
        default:p->y=hi.y+r;break;
    }
}

static void step(sl_fall *f,const strike_level *level)
{
    ++f->tick;
    float t=(float)f->tick/REACTION;
    for(int j=0;j<SL_JOINTS;j++){
        mv_vec3 p=f->p[j],delta=mv_vec3_sub(p,f->prev[j]);
        f->prev[j]=p;
        if(f->tick<=REACTION){
            /* Ключевая поза удара. Колени сгибаются, руки отпускают оружие. */
            float shift=(f->start[j].y-f->start[SL_LFOOT].y+.106f)*.125f;
            if(j==SL_LKNEE || j==SL_RKNEE)shift=-.08f;
            p=mv_vec3_add(f->start[j],mv_vec3_scale(f->push,shift*t*t));
            if(j<SL_LFOOT)p.y-=t*t*(j==SL_LHAND || j==SL_RHAND ? .24f : .07f);
        }else{
            float drag=p.y<=radius[j]+.001f ? .63f : .983f;
            p=mv_vec3_add(p,mv_vec3_scale(delta,drag));
            p.y-=9.81f*H*H;
        }
        f->p[j]=p;
    }
    for(int pass=0;pass<4;pass++){
        for(size_t i=0;i<sizeof links/sizeof *links;i++){
            int a=links[i][0],b=links[i][1];
            mv_vec3 v=mv_vec3_sub(f->p[b],f->p[a]);
            float len=mv_vec3_length(v);
            if(len<.00001f)continue;
            float rest=mv_vec3_length(mv_vec3_sub(f->start[b],f->start[a]));
            mv_vec3 adjust=mv_vec3_scale(v,.5f*(1-rest/len));
            f->p[a]=mv_vec3_add(f->p[a],adjust);
            f->p[b]=mv_vec3_sub(f->p[b],adjust);
        }
        for(size_t i=0;i<level->box_count;i++){
            const strike_level_box *b=&level->boxes[i];
            mv_vec3 hip=f->p[SL_HIP];
            if(hip.x<b->box.min.x-2 || hip.x>b->box.max.x+2 ||
               hip.z<b->box.min.z-2 || hip.z>b->box.max.z+2)continue;
            for(int j=0;j<SL_JOINTS;j++)contact(&f->p[j],radius[j],b);
        }
        for(int j=0;j<SL_JOINTS;j++)f->p[j].y=fmaxf(radius[j],f->p[j].y);
    }
}

void sl_fall_update(sl_fall *f,const strike_enemy *e,const strike_level *level,float dt)
{
    if(strike_enemy_alive(e)){f->active=false;return;}
    if(!f->active)begin_fall(f,e);
    if(f->tick>=REST)return;
    f->remainder+=dt;
    while(f->remainder+1e-7f>=H && f->tick<REST){
        f->remainder-=H;
        step(f,level);
    }
}
