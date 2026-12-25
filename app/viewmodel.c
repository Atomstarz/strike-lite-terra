#include "surfaces.h"
#include "rlgl.h"
#include "raymath.h"
#include <string.h>

#define V(x,y,z) (Vector3){x,y,z}
static sl_style finish;
static int gloves;
static bool showroom,low_detail;
void sl_hand_quality(bool low){low_detail=low;}
void sl_style_view(sl_style style,int glove_id,bool preview)
{
    finish=style;
    gloves=glove_id;
    showroom=preview;
}
static const Color black={24,30,39,255},steel={75,87,102,255},silver={176,191,198,255};
static void block(float x,float y,float z,float w,float h,float len,Color c)
{
    DrawCube(V(x,y,z),w,h,len,c);
}
static void rod(Vector3 a,Vector3 b,float ra,float rb,Color c)
{
    DrawCylinderEx(a,b,ra,rb,low_detail?9:16,c);
}
static void tube(float y,float z,float end,float radius,Color c)
{
    rod(V(0,y,z),V(0,y,end),radius,radius,c);
}
static void oval(Vector3 pos,float x,float y,float z,Color c)
{
    rlPushMatrix();
    rlTranslatef(pos.x,pos.y,pos.z);
    rlScalef(x,y,z);
    DrawSphereEx(V(0,0,0),1,low_detail?4:7,low_detail?7:12,c);
    rlPopMatrix();
}

/* Bevelled shells with continuous skin coordinates along the bore. */
static void shell(float y,float z,float end,float w,float h,Color c)
{
    static const float X[]={1,.72f,-.72f,-1,-1,-.72f,.72f,1};
    static const float Y[]={.68f,1,1,.68f,-.68f,-1,-1,-.68f};
    rlBegin(RL_TRIANGLES);
    rlColor4ub(c.r,c.g,c.b,c.a);
    for(int i=0;i<8;i++){
        int j=(i+1)%8;
        int idx[]={i,i,j,i,j,j,-1,i,j,-1,j,i};
        for(int k=0;k<12;k++){
            int n=idx[k];
            float u=n<0?0:X[n]*w,v=n<0?0:Y[n]*h;
            float d=(k==1||k==2||k==4||k>=9)?end:z;
            rlTexCoord2f(d,u+v+y);
            rlVertex3f(u,v+y,d);
        }
    }
    rlEnd();
}

/* Сегменты пальца задаются в сантиметрах. Подушечки и швы повторяют
   поворот фаланг, а предплечье тянется от фиксированного локтя камеры. */
static void finger(Vector3 a,Vector3 b,Vector3 c,Vector3 d,float r,Color shell_color,Color pad)
{
    rod(a,b,r,.91f*r,shell_color);
    oval(b,r,.94f*r,.96f*r,shell_color);
    rod(b,c,.9f*r,.8f*r,pad);
    oval(c,.84f*r,.82f*r,.81f*r,shell_color);
    rod(c,d,.8f*r,.7f*r,shell_color);
    oval(d,.72f*r,.76f*r,.74f*r,pad);
}
static void glove(Vector3 pos,bool left,bool ct,Color trim,float trigger,bool knife)
{
    Color cloth=ct?(Color){59,74,89,255}:(Color){125,85,56,255};
    if(gloves==1)cloth=(Color){155,131,84,255};
    if(gloves==2)cloth=(Color){52,53,60,255};
    if(gloves==3)cloth=(Color){63,88,69,255};
    Color leather=ct?(Color){32,38,47,255}:(Color){58,42,37,255};
    Color pad=ct?(Color){88,99,106,255}:(Color){150,107,74,255};
    Color skin={180,122,85,255};
    Vector3 wrist=Vector3Add(pos,left?V(-3,-1.7f,4.7f):V(2,-2.4f,5.7f));
    Vector3 elbow=Vector3Transform(V(left?-21:34,-34,-8),MatrixInvert(rlGetMatrixTransform()));
    Vector3 cuff=Vector3Lerp(wrist,elbow,.18f);
    Vector3 seam=Vector3Lerp(cuff,elbow,.52f);
    rod(elbow,seam,7,5.84f,cloth);
    rod(seam,cuff,5.84f,4.16f,ct?cloth:skin);
    if(ct){
        for(int i=0;i<4;i++){
            float t=(float)i*.18f,r=6.16f-1.6f*t;
            rod(Vector3Lerp(seam,cuff,t),Vector3Lerp(seam,cuff,t+.13f),r,r-.48f,cloth);
        }
    }else{
        rod(seam,Vector3Lerp(seam,cuff,.14f),6,5.98f,leather);
        for(int i=1;i<=3;i++){
            float u=(float)i*.091f;
            rod(Vector3Lerp(cuff,seam,u),Vector3Lerp(cuff,seam,u+.048f),4.6f+u,4.7f+u,i==1?trim:leather);
        }
    }
    rod(cuff,wrist,4.62f,3.54f,leather);
    rod(cuff,Vector3Lerp(cuff,wrist,.18f),4.74f,4.65f,pad);
    if(left && ct){
        Vector3 dial=Vector3Add(cuff,V(-2.2f,3.78f,1.66f)),axis=V(-.38f,.79f,.49f);
        Vector3 top=Vector3Add(dial,Vector3Scale(axis,.68f));
        rod(cuff,dial,2.52f,2.62f,black);
        rod(dial,top,2.64f,2.57f,steel);
        rod(top,Vector3Add(top,Vector3Scale(axis,.09f)),2.28f,2.26f,black);
        Vector3 u=Vector3Normalize(Vector3CrossProduct(axis,V(0,0,1)));
        Vector3 v=Vector3CrossProduct(axis,u);
        top=Vector3Add(top,Vector3Scale(axis,.14f));
        for(int i=0;i<12;i++){
            float t=(float)i*PI/6;
            Vector3 d=Vector3Add(Vector3Scale(u,sinf(t)),Vector3Scale(v,cosf(t)));
            rod(Vector3Add(top,Vector3Scale(d,1.73f)),Vector3Add(top,Vector3Scale(d,2.03f)),.082f,.08f,silver);
        }
        rod(top,Vector3Add(top,Vector3Scale(u,1.45f)),.11f,.07f,silver);
        rod(top,Vector3Add(top,Vector3Scale(v,-1.15f)),.14f,.09f,trim);
    }
    oval(wrist,3.66f,3.4f,3.98f,leather);
    rod(wrist,pos,3.36f,3.59f,leather);
    rlPushMatrix();
    rlTranslatef(pos.x,pos.y,pos.z);
    if(knife)rlRotatef(29,1,0,0);
    if(left){
        oval(V(.2f,.4f,0),3.22f,2.19f,4.75f,leather);
        oval(V(-1.3f,.33f,.1f),2.27f,2.25f,4.17f,cloth);
        for(int i=0;i<4;i++){
            float j=(float)i,z=2.7f-1.86f*j;
            float y=3.65f-.22f*fabsf(j-2);
            Vector3 a=V(2.07f,-.05f,z),b=V(4.01f,1.29f,z),c=V(4.1f,y,z),d=V(2.96f,y+1.29f,z-.13f);
            finger(a,b,c,d,i?.92f:.82f,cloth,leather);
            oval(V(.49f,-1.21f,z),1.89f,.91f,.86f,cloth);
        }
        /* Большой палец проходит вдоль левой стенки цевья. */
        finger(V(-1.35f,.83f,2.84f),V(-2.12f,3.23f,1.98f),V(-2.02f,4.93f,-.54f),
               V(-1.76f,5.28f,-3.14f),1.27f,cloth,leather);
        oval(V(-3.06f,3.16f,1.75f),.36f,.81f,1.1f,pad);
        for(int j=0;j<3;j++)
            rod(V(-3.4f,.58f,1.95f-(float)j),V(-3.1f,-.84f,1.35f-(float)j),.12f,.1f,pad);
    }else{
        oval(V(1,0,.68f),2.48f,4.08f,4.04f,cloth);
        oval(V(1.47f,.09f,-1.46f),2.21f,3.49f,2.34f,leather);
        for(int i=0;i<4;i++){
            float y=2.68f-1.83f*(float)i;
            float t=i || knife?1:trigger;
            Vector3 a=V(1.57f,y,-1.84f);
            Vector3 b=V(1.46f-.32f*t,y,-4.26f+.85f*t);
            Vector3 c=V(1.44f-2.28f*t,y+.52f*(1-t),-6.53f+2.55f*t);
            Vector3 d=V(1.28f-3.74f*t,y+.94f*(1-t),-8.42f+5.25f*t);
            finger(a,b,c,d,i==3?.83f:.94f,cloth,leather);
            oval(V(3.08f,y,-1.02f),.73f,.9f,1.41f,pad);
        }
        finger(V(.07f,.84f,2.53f),V(-2.7f,2.29f,2.55f),V(-3.47f,3.25f,.53f),
               V(-3.61f,3.42f,-1.48f),1.26f,cloth,leather);
    }
    rlPopMatrix();
}
/* Свободная рука не наследует вращение ножа вокруг шарнира. */
static void free_hand(strike_pose p,bool ct,Color trim)
{
    Color cloth=ct?(Color){59,74,89,255}:(Color){125,85,56,255};
    if(gloves==1)cloth=(Color){155,131,84,255};
    if(gloves==2)cloth=(Color){52,53,60,255};
    if(gloves==3)cloth=(Color){63,88,69,255};
    Color pad=ct?(Color){29,35,43,255}:(Color){55,41,38,255};
    Vector3 wrist=V(-16+p.x*.12f,-14.5f+p.y*.19f,-30-p.y*.16f);
    Vector3 cuff=Vector3Add(wrist,V(-3,-4.3f,4.7f));
    rod(V(-29,-32,-11),cuff,6.12f,4.48f,ct?cloth:(Color){179,121,86,255});
    rod(cuff,wrist,4.76f,3.54f,pad);
    rod(cuff,Vector3Lerp(cuff,wrist,.18f),4.87f,4.63f,trim);
    rlPushMatrix();
    rlTranslatef(wrist.x,wrist.y,wrist.z);
    rlRotatef(-24,0,1,0);rlRotatef(19,1,0,0);rlRotatef(37,0,0,1);
    oval(V(0,0,-2.61f),3.83f,2.54f,5.69f,cloth);
    oval(V(-.2f,1.66f,-3.04f),3.18f,1.21f,3.94f,pad);
    for(int i=0;i<4;i++){
        float f=(float)i,x=1.79f*(f-1.5f),length=1-.09f*fabsf(f-2);
        finger(V(x,1,-5.66f),V(x*1.12f,.83f,-9*length),
               V(1.24f*x,-.29f,-11.5f*length),V(x*1.24f,-1.7f,-12.68f*length),
               i?.923f:.78f,cloth,pad);
    }
    finger(V(2.33f,-.79f,-1.74f),V(4.09f,-1.13f,-3.08f),
           V(5.85f,-1.44f,-4.66f),V(6.65f,-2.22f,-6.2f),1.25f,cloth,pad);
    rlPopMatrix();
}
static void blade(const char *id,float spin,float hinge,Color skin,Color trim)
{
    rlPushMatrix();
    rlRotatef(spin,1,0,0);
    rlRotatef(46,1,0,0);
    rlRotatef(35,0,1,0);
    if(strcmp(id,"butterfly")){
        tube(0,6,-6,1.75f,black);
        for(int i=0;i<9;i++)tube(0,5-1.2f*(float)i,4.45f-1.2f*(float)i,1.84f,i==0?trim:steel);
    }
    if(strcmp(id,"knife")!=0){
        bool butterfly=!strcmp(id,"butterfly"),wide=!strcmp(id,"hunter");
        if(butterfly){
            for(int j=-1;j<=1;j+=2){
                rlPushMatrix();
                rlTranslatef(0,(float)j,-6);
                float angle=j>0?hinge:.21f*hinge;
                rlRotatef((float)j*(3+angle+36*fabsf(sinf(spin*DEG2RAD*.5f))),1,0,0);
                rod(V(-1.3f,0,0),V(1.3f,0,0),.88f,.88f,steel);
                block(0,0,6,2,1.48f,13,skin);
                for(int n=0;n<5;n++)block(0,0,2+2*(float)n,2.1f,.68f,.78f,black);
                rlPopMatrix();
            }
        }else{
            block(0,0,-6,2.7f,7,1,steel);
            if(!wide){
                rod(V(0,3.75f,-5.47f),V(0,3.75f,-6.57f),1.51f,1.51f,black);
                for(int i=0;i<12;i++)block(0,1.91f,-7.2f-(float)i*.71f,1.21f,.31f,.42f,steel);
                for(int i=-1;i<=1;i+=2)
                    block(.55f*(float)i,.21f,-10.65f,.14f,.66f,6.6f,black);
            }
        }
        float len=wide?16:butterfly?13:22,h=wide?3:1.88f;
        Vector3 a=V(0,h,-6),b=V(0,-h,-6),tip=V(0,h*.45f,-6-len);
        for(int j=-1;j<=1;j+=2){
            Vector3 ridge=V(.65f*(float)j,-.4f,-6-len*.66f);
            Vector3 root=V(.65f*(float)j,-.4f,-6);
            rlDisableBackfaceCulling();
            DrawTriangle3D(a,root,ridge,skin); DrawTriangle3D(a,ridge,tip,skin);
            DrawTriangle3D(b,ridge,root,silver);DrawTriangle3D(b,tip,ridge,silver);
            rlDrawRenderBatchActive();
            rlEnableBackfaceCulling();
        }
        rlPopMatrix();
        return;
    }
    for(int i=0;i<16;i++){
        float a=(float)i*PI/8,b=a+PI/8;
        rod(V(0,2*sinf(a),8+2*cosf(a)),V(0,2*sinf(b),8+2*cosf(b)),.56f,.56f,steel);
    }
    /* A continuous curved bevel, spine and polished cutting edge. */
    for(int i=0;i<22;i++){
        Vector3 ring[2][4];
        for(int j=0;j<2;j++){
            float t=(float)(i+j)/22, a=t*1.52f;
            float radius=14, h=(1-t*t)*2.1f;
            for(int k=0;k<4;k++){
                float r=radius+(k==0?h:k==2?-h:-.42f*h);
                ring[j][k]=V((k==1?1:k==3?-1:0)*.39f*h,r*cosf(a)-radius,-6-r*sinf(a));
            }
        }
        for(int k=0;k<4;k++){
            int next=(k+1)%4;
            Color c=(k==1||k==2)?silver:skin;
            DrawTriangle3D(ring[0][k],ring[1][k],ring[1][next],c);
            DrawTriangle3D(ring[0][k],ring[1][next],ring[0][next],c);
        }
    }
    rlPopMatrix();
}
static float barrel_end(const strike_weapon *w)
{
    const char *id=w->def.id;
    if(w->def.slot==1)return !strcmp(id,"deagle")?-23.f:-18.f;
    if(w->def.sound==2)return !strcmp(id,"ssg")?-69.f:-78.f;
    return !strcmp(w->def.visual,"ak47")?-62.f:-55.f;
}
static float muzzle_end(const strike_weapon *w)
{
    bool suppressed=!strcmp(w->def.id,"usp") || !strcmp(w->def.id,"m4s");
    return barrel_end(w)-(suppressed?16.f:0.f);
}
static const float hand_fov=61.f;
static void apply_pose(strike_pose p)
{
    rlTranslatef(p.x,p.y,p.z);
    rlRotatef(p.yaw,0,1,0);
    rlRotatef(p.pitch,1,0,0);
    rlRotatef(p.roll,0,0,1);
}

/* Both passes use the same aspect ratio, but different vertical FOVs.
   Place the start just in front of the camera along the projected muzzle ray.
   World depth still clips the far part of the tracer, and the gun draws over it. */
bool sl_muzzle_world(const strike_weapon *w,strike_pose pose,Camera3D camera,Vector3 *start)
{
    if(!w || w->def.melee || !start)return false;
    rlPushMatrix();
    apply_pose(pose);
    Vector3 m=Vector3Transform(V(0,.6f,muzzle_end(w)),rlGetMatrixTransform());
    rlPopMatrix();
    if(m.z>=-1)return false;
    Vector3 forward=Vector3Normalize(Vector3Subtract(camera.target,camera.position));
    Vector3 right=Vector3Normalize(Vector3CrossProduct(forward,camera.up));
    Vector3 up=Vector3CrossProduct(right,forward);
    float depth=.08f;
    float scale=-depth*tanf(camera.fovy*DEG2RAD*.5f)/(m.z*tanf(hand_fov*DEG2RAD*.5f));
    *start=Vector3Add(camera.position,Vector3Scale(forward,depth));
    *start=Vector3Add(*start,Vector3Scale(right,m.x*scale));
    *start=Vector3Add(*start,Vector3Scale(up,m.y*scale));
    return true;
}

static void gun(const strike_weapon *w,strike_pose p,bool ct,Color skin,Color trim)
{
    bool pistol=w->def.slot==1,ak=!strcmp(w->def.visual,"ak47"),scope=w->def.sound==2;
    const char *id=w->def.id;

    bool heavy=!strcmp(id,"deagle");
    float muzzle=muzzle_end(w);
    float barrel=barrel_end(w);
    if(muzzle<barrel){
        tube(.6f,barrel+2,muzzle,1.98f,black);
        tube(.6f,muzzle+2,muzzle+1,2,steel);
    }
    if(!strcmp(id,"galil"))shell(1,-23,-39,2.9f,2.6f,steel);
    if(!strcmp(id,"famas"))shell(-2,17,5,3.06f,4.05f,black);
    if(!strcmp(id,"awp")){
        shell(-2,-24,-48,2.8f,2.9f,skin);
        shell(-2,17,-32,2.91f,2.57f,skin);
        for(int j=0;j<4;j++){
            float z=-26-(float)j*4.3f;
            block(-2.84f,-1.52f,z,.3f,.82f,2.27f,black);
        }
    }
    if(!strcmp(id,"p250"))block(0,-2,-12,4,2,7,steel);
    if(!strcmp(id,"glock")){
        block(0,1.65f,-6+3*p.bolt,4.08f,1.6f,16,skin);
        block(0,-1.7f,-12,4.25f,1.15f,6.1f,black);
    }
    if(heavy)shell(1.7f,-3,-22,2.1f,2.1f,skin);
    if(finish.emblem){
        Color mark=finish.emblem==1?GOLD:finish.emblem==2?SKYBLUE:RED;
        float z=pistol?-9:-5,y=pistol?1.6f:-1.55f,x=pistol?-2.13f:-2.76f;
        rod(V(x,y,z),V(x-.16f,y,z),1.09f,1.09f,mark);
        block(x-.2f,y,z,.16f,.48f,1.36f,black);
    }
    rlPushMatrix();
    rlRotatef(-13,1,0,0);
    block(0,-6,0,3.8f,12,5,black);
    for(int i=0;i<6;i++)block(0,-4-(float)i,0,4,.39f,5.1f,steel);
    rlPopMatrix();
    block(0,-5,-5,.9f,.65f,6,steel);
    block(0,-3,-8,.9f,4,.7f,steel);
    tube(.6f,-6,muzzle,1.12f,steel);
    tube(.6f,muzzle+5,muzzle,1.52f,black);
    tube(.6f,muzzle+2,muzzle+1.5f,1.56f,trim);
    if(pistol){
        float slide=3*p.bolt;
        shell(-1,4,-15,2,1.6f,black);
        shell(1.45f,4+slide,-17+slide,1.95f,1.65f,skin);
        for(int i=0;i<7;i++)block(0,1.45f,3+slide-.55f*(float)i,4.18f,1.79f,.26f,black);
        block(0,3.1f,-5+slide,2.55f,.13f,4.3f,steel);
        block(-2.02f,-.51f,-3.19f,.32f,.53f,2.55f,steel);
        block(0,1.14f,4.04f+slide,2.53f,1.84f,.19f,black);
        if(!strcmp(id,"usp")){
            block(0,.29f,4.5f+slide,1.17f,1.86f,1.57f,steel);
            for(int j=0;j<4;j++)tube(.6f,barrel-(float)j*1.1f,barrel-.49f-(float)j*1.1f,2.04f,steel);
        }
        block(0,3.3f,-15+slide,.6f,.68f,.6f,trim);
        for(int j=-1;j<=1;j+=2)block(1.1f*(float)j,3.37f,3+slide,.8f,.8f,1,black);
    }else{
        shell(0,7,-21,2.65f,3.45f,skin);
        shell(.4f,7.2f,-20,2.3f,2.1f,steel);
        shell(2.9f,6,-20,2.35f,.86f,black);
        tube(0,22,6,2.05f,black);
        shell(-1,20,10,2.8f,3.55f,skin);
        shell(-.45f,-20,scope?-54:-41,2.45f,2.64f,skin);
        for(int j=0;j<10;j++){
            float z=-21-2*(float)j;
            block(0,.3f,z,5.05f,1.1f,1.18f,black);
            if(!ak)block(0,2.4f,z,3.1f,.53f,1,steel);
        }
        if(!ak)for(int j=0;j<16;j++)block(0,3.98f,5-1.5f*(float)j,3.25f,.53f,.78f,steel);
        for(int j=0;j<4;j++){
            float z=3-5.8f*(float)j;
            rod(V(-2.6f,-1,z),V(-2.8f,-1,z),.38f,.38f,silver);
        }
        block(-2.66f,1,-9, .18f,1.45f,12,black);
        block(-2.88f,1,-12+p.bolt*7,.7f,1.1f,5,silver);
        block(-3.55f,1,-10+p.bolt*7,1.6f,.98f,1,black);
        if(!ak && !scope){
            bool quiet=!strcmp(id,"m4s");
            tube(.43f,-20,-22,3.16f,black);
            tube(.43f,-40,-42,2.99f,black);
            for(int j=0;j<9;j++){
                float z=-23-1.89f*(float)j;
                block(-2.57f,.44f,z,.32f,quiet?1.27f:1.75f,.91f,quiet?steel:black);
                block(-2.66f,-1.44f,z,.21f,.44f,.98f,black);
            }
            block(-2.15f,-2.31f,-13,1.7f,2.21f,7.99f,skin);
            block(-2.94f,-.93f,-4.75f,.55f,.51f,2.39f,black);
            block(0,3.1f,7.71f+p.bolt*2.9f,5.95f,1.03f,1.19f,black);
            if(quiet)for(int j=0;j<6;j++)tube(.6f,barrel-1-(float)j*1.2f,barrel-1.55f-(float)j*1.2f,2.08f,steel);
        }
        if(scope){
            for(int j=0;j<2;j++)block(0,5,-2-13*(float)j,2.4f,3,2,black);
            tube(7,4,-28,2.18f,steel);
            tube(7,-20,-30,3.3f,black);
            tube(7,6,-1,2.94f,black);
            tube(7,6.1f,6,2.37f,(Color){24,57,68,243});
            for(int i=0;i<5;i++){
                float z=5.8f-(float)i*.56f;
                tube(7,z,z-.24f,3.02f,i%2?black:steel);
            }
            float bolt=-7+8*p.bolt;
            Vector3 knob=V(6.75f,1.53f+1.91f*p.bolt,bolt);
            rod(V(1,.15f,bolt),knob,.61f,.48f,steel);
            oval(knob,1.24f,1.25f,1.24f,black);
            rod(V(-2,7,-9),V(-4.3f,7,-9),1.56f,1.66f,black);
            rod(V(-4.3f,7,-9),V(-4.5f,7,-9),1.34f,1.34f,steel);
            tube(7,2,1,3,trim);
            rod(V(0,8,-9),V(0,11,-9),1.64f,1.64f,black);
        }else{
            if(ak){
            tube(2.25f,-18,-46,.89f,black);
            tube(2.42f,6,-17,1.93f,steel);
            block(0,4.6f,-15,2.8f,1.15f,4,black);
        }
            else{
                for(int j=0;j<2;j++)block(0,5,-3-10*(float)j,2,2.5f,1.7f,black);
                shell(6.4f,-1,-15,1.3f,.6f,steel);
            }
            block(0,2.7f,barrel+9,1.6f,4,1.6f,black);
            block(0,5.3f,barrel+9,.44f,1.4f,.55f,trim);
        }
    }
    float mag=pistol?2:-14;
    rlPushMatrix();
    float time=strike_weapon_reload_progress(w);
    float fall=w->empty_reload && time<.5f?fmaxf(0,(time-.22f)*4):0;
    rlTranslatef(-4*p.drop,-22*p.drop-45*fall*fall,mag+4*p.drop+6*fall);
    rlRotatef(68*fall,0,0,1);
    rlRotatef((ak?13:0)+p.drop*21,1,0,0);
    float h=scope?7:14;
    block(0,-h*.5f-1,0,3.7f,h,pistol?4:7,black);
    if(!pistol)for(int j=0;j<3;j++)block(0,-h*.5f-1,2-2*(float)j,3.86f,h-2,.66f,steel);
    block(0,-h,0,4,1,pistol?4.6f:7.4f,trim);
    rlPopMatrix();
    if(showroom)return;
    if(w->since_shot<.34f){
        float t=w->since_shot;
        rlPushMatrix();
        rlTranslatef(-3-78*t,3+73*t-430*t*t,-7+32*t);
        rlRotatef(t*1530,1,1,0);
        tube(0,1.2f,-1.2f,.45f,(Color){214,161,68,255});
        rlPopMatrix();
    }
    {
        Vector3 grip=pistol?V(-1.3f,-9.75f,-.29f):V(-1.13f,-4.35f,scope?-34:-30);
        grip=Vector3Lerp(grip,V(-12,-19,-12),p.support);
        if(!scope)grip=Vector3Lerp(grip,V(-4,1.3f,-11+7*p.bolt),p.cycle);
        grip=Vector3Lerp(grip,V(-1-4*p.drop,-10-22*p.drop,mag+4*p.drop),p.reach);
        glove(grip,true,ct,trim,0,false);
    }
    if(p.flash>0){
        rod(V(0,.6f,muzzle),V(0,.6f,muzzle-14*p.flash),4*p.flash,0,GOLD);
        DrawSphere(V(0,.6f,muzzle),2.6f*p.flash,RAYWHITE);
    }
}

static void render_hand(Shader shader,const strike_weapon *w,strike_pose p,bool ct,float aspect,bool simple)
{
    Color skin=ct?(Color){66,79,91,255}:(Color){89,78,66,255};
    if(w->def.slot==1)skin=(Color){55,62,70,255};
    if(w->def.zoom_fov>0)skin=(Color){100,114,74,255};
    if(w->def.melee)skin=(Color){98,124,145,255};
    Color trim=ct?(Color){98,152,163,255}:(Color){192,123,57,255};
    Color palette[]={{0},{96,112,75,255},{55,61,72,255},{40,84,165,255},
        {165,35,53,255},{218,158,55,255},{173,186,202,255}};
    if(!finish.finish){
        skin=ct?(Color){25,104,144,255}:(Color){187,44,31,255};
        trim=ct?(Color){64,205,225,255}:(Color){248,142,38,255};
    }else if(finish.finish>0 && finish.finish<7){
        skin=palette[finish.finish];
        trim=finish.finish==3?SKYBLUE:finish.finish==4?ORANGE:skin;
    }
    int layer=finish.finish==7?13:finish.finish?finish.finish:ct?10:11;
    skin.a=(unsigned char)(255-layer-20*finish.wear);
    Matrix proj=rlGetMatrixProjection(),view=rlGetMatrixModelview();
    rlDrawRenderBatchActive();
    rlSetMatrixProjection(MatrixPerspective(hand_fov*DEG2RAD,aspect,1,200));
    rlSetMatrixModelview(MatrixIdentity());
    rlEnableDepthTest();
    rlDisableColorBlend();
    BeginShaderMode(shader);
    rlPushMatrix();
    if(w->def.melee && !simple && !showroom)free_hand(p,ct,trim);
    apply_pose(p);
    if(simple){
        float end=w->def.melee ? -20 : muzzle_end(w);
        float len=w->def.slot==0 ? 28 : 10;
        block(0,0,-len*.5f,5,6,len,black);
        block(0,-5,-4,4,8,5,steel);
        block(0,.6f,(end-len)*.5f,2,2,-end-len,silver);
        if(w->def.slot==0)block(0,-6,-16,4,10,7,steel);
        if(p.flash>0 && !w->def.melee)block(0,.6f,end,3,3,4,WHITE);
    }else if(w->def.melee) {
        skin.a=255;
        blade(w->def.id,p.spin,p.hinge,skin,trim);
    }
    else gun(w,p,ct,skin,trim);
    if(!showroom && !simple){
        bool bolt_action=w->def.zoom_fov>0;
        Vector3 pos=V(1,w->def.melee?0:-6.45f,1);
        if(bolt_action)pos=Vector3Lerp(pos,V(5.97f,1.8f,-7+8*p.bolt),p.cycle);
        glove(pos,false,ct,trim,p.trigger,w->def.melee);
    }
    rlPopMatrix();
    EndShaderMode();
    rlDrawRenderBatchActive();
    rlEnableColorBlend();
    rlDisableDepthTest();
    rlSetMatrixProjection(proj);
    rlSetMatrixModelview(view);
}

/* Та же геометрия, что в руках, в сантиметрах. Не меняем проекцию
   и буфер глубины мира. Вдали предметы не требуют мелких деталей. */
void sl_ground_gun(const strike_weapon_def *def,Vector3 pos,float yaw,bool selected)
{
    strike_weapon w={.def=*def,.since_shot=10,.since_equip=10};
    sl_style saved=finish;
    bool preview=showroom;
    finish=(sl_style){0};
    showroom=true;
    rlPushMatrix();
    rlTranslatef(pos.x,pos.y,pos.z);
    rlRotatef(90-yaw*RAD2DEG,0,1,0);
    rlRotatef(90,0,0,1);
    rlScalef(.01f,.01f,.01f);
    rlTranslatef(0,0,def->slot==1?7:21);
    Color body=def->team==1?(Color){153,82,45,255}:(Color){72,100,122,255};
    gun(&w,(strike_pose){0},false,body,selected?GOLD:silver);
    rlPopMatrix();
    finish=saved;
    showroom=preview;
}


void strike_viewmodel(Shader shader,const strike_weapon *w,strike_pose p,bool ct,float aspect)
{
    render_hand(shader,w,p,ct,aspect,false);
}

void sl_box_weapon(Shader shader,const strike_weapon *w,strike_pose p,float aspect)
{
    render_hand(shader,w,p,false,aspect,true);
}
