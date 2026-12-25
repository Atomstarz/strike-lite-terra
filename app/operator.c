#include "interface.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#define V(x,y,z) (Vector3){x,y,z}
static void limb(Vector3 a,Vector3 b,float r,Color color){
    DrawCylinderEx(a,b,r,r*.79f,8,color);
}
static void shape(Vector3 v,float x,float y,float z,Color c)
{
    rlPushMatrix();
    rlTranslatef(v.x,v.y,v.z);
    rlScalef(x,y,z);
    DrawSphereEx(V(0,0,0),1,6,10,c);
    rlPopMatrix();
}
static const Color black={29,34,41,255},gunmetal={62,69,76,255};
static void mask(bool ct,bool detail,Color cloth)
{
    Color skin={172,116,82,255},lens=ct?(Color){45,82,101,255}:(Color){39,39,37,255};
    shape(V(0,-.021f,0),.141f,.167f,.146f,ct?black:skin);
    shape(V(0,.009f,-.076f),.131f,.066f,.094f,black);
    for(int j=-1;j<=1;j+=2){
        float s=(float)j;
        shape(V(.063f*s,.014f,-.149f),.064f,.039f,.028f,lens);
        if(detail){
            DrawCube(V(.064f*s,.029f,-.174f),.069f,.006f,.009f,(Color){140,162,165,255});
            DrawCube(V(.127f*s,.014f,-.074f),.022f,.023f,.122f,black);
        }
    }
    if(ct){
        shape(V(0,.077f,.021f),.181f,.129f,.181f,gunmetal);
        limb(V(0,.052f,.015f),V(0,.075f,.015f),.192f,black);
        shape(V(0,-.077f,-.115f),.113f,.083f,.076f,gunmetal);
        if(detail){
            for(int j=-1;j<=1;j+=2){
                float s=(float)j;
                shape(V(s*.153f,-.006f,.019f),.041f,.076f,.068f,black);
                DrawCube(V(s*.172f,.089f,.01f),.029f,.039f,.133f,black);
                DrawCube(V(s*.186f,.087f,.01f),.009f,.019f,.084f,cloth);
                limb(V(s*.14f,-.052f,-.044f),V(s*.082f,-.112f,-.114f),.018f,black);
            }
            DrawCube(V(0,.115f,-.144f),.074f,.085f,.05f,black);
            DrawCube(V(0,.115f,-.17f),.04f,.05f,.012f,gunmetal);
            for(int i=0;i<4;i++)DrawCube(V(0,-.057f-.014f*(float)i,-.187f),.087f,.007f,.012f,black);
        }
    }else{
        Color scarf={113,60,44,255};
        shape(V(0,.079f,.012f),.163f,.12f,.165f,(Color){65,47,45,255});
        limb(V(0,.048f,0),V(0,.095f,0),.174f,black);
        shape(V(0,-.099f,-.052f),.15f,.101f,.135f,scarf);
        if(detail)for(int j=0;j<4;j++){
            float y=-.049f-.032f*(float)j;
            shape(V(0,y,-.074f),.148f,.027f,.104f,j%2?scarf:cloth);
        }
    }
}
static void carried(bool rifle,bool ct,bool detail)
{
    rlPushMatrix();
    if(rifle){
        rlRotatef(21,0,1,0);
        DrawCube(V(0,0,-.06f),.084f,.11f,.368f,black);
        DrawCube(V(0,-.013f,.18f),.083f,.131f,.165f,gunmetal);
        DrawCube(V(0,-.124f,-.133f),.064f,.169f,.083f,gunmetal);
        DrawCube(V(0,0,-.32f),.08f,.082f,.235f,ct?gunmetal:(Color){118,79,49,255});
        limb(V(0,0,-.39f),V(0,0,-.617f),.023f,black);
        if(detail){
            DrawCube(V(0,.069f,-.422f),.019f,.091f,.035f,black);
            DrawCube(V(0,.072f,-.058f),.048f,.055f,.152f,gunmetal);
            limb(V(0,0,-.564f),V(0,0,-.642f),.032f,black);
            for(int i=0;i<5;i++)DrawCube(V(0,0,-.245f-.026f*(float)i),.088f,.061f,.013f,black);
        }
    }else{
        DrawCube(V(0,0,-.067f),.064f,.075f,.228f,black);
        DrawCube(V(0,-.065f,0),.052f,.127f,.06f,gunmetal);
        if(ct)limb(V(0,0,-.15f),V(0,0,-.335f),.026f,black);
    }
    rlPopMatrix();
}

void sl_operator(Vector3 pos,float facing,bool ct,float gait,float breath,float duck,
                 bool rifle,bool detail,Color band)
{
    Color cloth=ct?(Color){54,86,117,255}:(Color){181,117,67,255};
    Color pants=ct?(Color){47,68,88,255}:(Color){105,88,67,255};
    Color vest=ct?(Color){45,56,66,255}:(Color){81,68,55,255};
    Color skin={177,120,87,255};
    mv_vec3 joint[SL_JOINTS];
    Vector3 p[SL_JOINTS];
    sl_pose_joints(joint,ct,rifle,gait,breath,duck);
    for(int j=0;j<SL_JOINTS;j++)p[j]=V(joint[j].x,joint[j].y,joint[j].z);
    rlPushMatrix();
    rlTranslatef(pos.x,pos.y,pos.z);
    rlRotatef(-facing*RAD2DEG,0,1,0);
    for(int j=0;j<2;j++){
        float s=j?1:-1;
        Vector3 knee=p[SL_LKNEE+j],foot=p[SL_LFOOT+j];
        limb(p[SL_LHIP+j],knee,.124f,pants);
        limb(knee,foot,.095f,pants);
        DrawCube(V(foot.x,foot.y-.021f,foot.z-.044f),.161f,.165f,.279f,black);
        if(detail){
            shape(knee,.097f,.116f,.097f,pants);
            shape(V(knee.x,knee.y,knee.z-.069f),.083f,.098f,.045f,vest);
            DrawCube(V(foot.x,foot.y-.08f,foot.z-.045f),.171f,.042f,.292f,gunmetal);
            limb(foot,Vector3Lerp(foot,knee,.36f),.093f,black);
            Vector3 thigh=Vector3Lerp(p[SL_LHIP+j],knee,.43f);
            DrawCube(V(thigh.x+.111f*s,thigh.y,thigh.z),.067f,.171f,.151f,vest);
        }
        Vector3 a=p[SL_LSH+j],b=p[SL_LEL+j],c=p[SL_LHAND+j];
        limb(a,b,.098f,cloth);
        limb(b,c,.079f,ct?cloth:skin);
        shape(c,.074f,.075f,.086f,black);
        limb(Vector3Lerp(a,b,.36f),Vector3Lerp(a,b,.57f),.101f,band);
        if(detail){
            shape(a,.104f,.105f,.109f,cloth);
            shape(b,.081f,.082f,.077f,ct?vest:cloth);
            limb(Vector3Lerp(b,c,.71f),c,.071f,black);
        }
    }
    Vector3 hip=p[SL_HIP],chest=p[SL_CHEST],head=p[SL_HEAD];
    float belt=hip.y+.039f;
    shape(hip,.215f,.147f,.157f,pants);
    limb(hip,chest,.19f,cloth);
    limb(chest,head,.098f,black);
    float mid=.5f*(chest.y+belt);
    shape(V(0,mid,chest.z),.234f,(chest.y-belt)*.64f,.187f,vest);
    DrawCube(V(0,mid,chest.z),.398f,chest.y-belt+.042f,.311f,vest);
    DrawCube(V(0,belt,hip.z),.426f,.068f,.344f,black);
    DrawCube(V(0,chest.y-.033f,chest.z+.16f),.297f,.05f,.026f,band);
    if(detail){
        for(int i=-1;i<=1;i++){
            float x=.126f*(float)i;
            DrawCube(V(x,mid-.073f,chest.z-.181f),.11f,.159f,.075f,gunmetal);
            DrawCube(V(x,mid-.028f,chest.z-.224f),.114f,.049f,.024f,vest);
            if(i){
                DrawCube(V(x,chest.y+.007f,chest.z),.07f,.123f,.323f,vest);
                DrawCube(V(x,chest.y-.03f,chest.z-.165f),.055f,.039f,.019f,band);
            }
        }
        for(int i=0;i<3;i++)DrawCube(V(0,mid+.046f+.033f*(float)i,chest.z-.18f),.231f,.012f,.02f,black);
        DrawCube(V(0,mid-.038f,chest.z+.181f),.309f,.174f,.067f,gunmetal);
    }
    rlPushMatrix();
    rlTranslatef(head.x,head.y,head.z);
    mask(ct,detail,cloth);
    rlPopMatrix();
    Vector3 grip=p[SL_RHAND];
    rlTranslatef(grip.x,grip.y+.064f,grip.z);
    carried(rifle,ct,detail);
    rlPopMatrix();
}

void sl_fallen(const sl_fall *body,bool ct,Color band)
{
    Vector3 p[SL_JOINTS];
    for(int i=0;i<SL_JOINTS;i++)p[i]=V(body->p[i].x,body->p[i].y,body->p[i].z);
    Color cloth=ct?(Color){44,84,119,255}:(Color){184,114,61,255};
    Color gear={47,55,58,255},boot={26,32,40,255};
    limb(p[SL_HIP],p[SL_CHEST],.245f,gear);
    limb(p[SL_LSH],p[SL_RSH],.118f,band);
    limb(p[SL_CHEST],p[SL_HEAD],.114f,boot);
    DrawSphereEx(p[SL_HEAD],.184f,6,9,ct?gear:boot);
    for(int i=0;i<2;i++){
        limb(p[SL_LHIP+i],p[SL_LKNEE+i],.14f,cloth);
        limb(p[SL_LKNEE+i],p[SL_LFOOT+i],.108f,cloth);
        limb(p[SL_LSH+i],p[SL_LEL+i],.115f,cloth);
        limb(p[SL_LEL+i],p[SL_LHAND+i],.09f,ct?cloth:(Color){179,128,96,255});
        DrawSphereEx(p[SL_LHAND+i],.085f,4,7,boot);
        DrawSphereEx(p[SL_LFOOT+i],.117f,5,7,boot);
    }
}
