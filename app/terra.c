#include "terra.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdlib.h>

/* Вершины всей улицы загружаются один раз. Альфа хранит номер поверхности.
   Обход без буферов сначала определяет точный размер модели. */
enum { PLAIN, PAVING, STUCCO, MASONRY, SHUTTER, DOOR, TILE, BOARDS, GLASS, SIGN };
enum { RES=1536 };
static Mesh town;
static Material paint;
static bool failed,flat_trim;
static int quality;
static const Color limestone={231,211,178,255}, ledge={185,154,121,255}, dark={70,56,48,255};
#define V(a,b,c) (Vector3){a,b,c}
#define C(a,b,c) (Color){a,b,c,255}

static void face(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color tint,int kind)
{
    if(town.vertices){
        Vector3 p[]={a,b,c,a,c,d};
        for(int i=0;i<6;i++){
            int n=town.vertexCount+i;
            town.vertices[3*n]=p[i].x;town.vertices[3*n+1]=p[i].y;town.vertices[3*n+2]=p[i].z;
            town.colors[4*n]=tint.r;town.colors[4*n+1]=tint.g;town.colors[4*n+2]=tint.b;
            town.colors[4*n+3]=(unsigned char)kind;
            town.texcoords[2*n]=(i==1 || i==2 || i==4)?1:0;
            town.texcoords[2*n+1]=(i==2 || i>=4)?1:0;
        }
    }
    town.vertexCount+=6;
}
static void solid(Vector3 a,Vector3 b,Color tint,int kind)
{
    Vector3 u=V(b.x,a.y,a.z),v=V(b.x,b.y,a.z),w=V(a.x,b.y,a.z);
    Vector3 e=V(a.x,a.y,b.z),f=V(b.x,a.y,b.z),g=V(a.x,b.y,b.z);
    face(e,f,b,g,tint,kind);face(u,a,w,v,tint,kind);
    face(f,u,v,b,tint,kind);face(a,e,g,w,tint,kind);
    face(g,b,v,w,tint,kind);face(a,u,f,e,tint,kind);
}
/* Ось U проходит слева направо вдоль фасада, D направлена на улицу. */
typedef struct {Vector3 p,u,d;} frame;
static Vector3 at(frame f,float u,float y,float depth)
{
    return V(f.p.x+u*f.u.x+depth*f.d.x,y,f.p.z+u*f.u.z+depth*f.d.z);
}
static void panel(frame f,float u,float y,float w,float h,float depth,Color c,int kind)
{
    face(at(f,u-w,y,depth),at(f,u+w,y,depth),at(f,u+w,y+h,depth),at(f,u-w,y+h,depth),c,kind);
}
static void trim(frame f,float u,float y,float w,float h,float depth,Color c)
{
    if(flat_trim){
        panel(f,u,y,w,h,fminf(.079f,depth),c,PLAIN);
        return;
    }
    Vector3 a=at(f,u-w,y,0),b=at(f,u+w,y+h,depth);
    solid(Vector3Min(a,b),Vector3Max(a,b),c,PLAIN);
}
static void front(frame f,float span,float base,float top,int seed)
{
    const Color shutters[]={C(54,92,91),C(66,93,109),C(103,71,56),C(76,99,81)};
    Color slat=shutters[seed%4];
    int bays=(int)fmaxf(1,roundf(span/3.5f));
    float spacing=span/(float)bays;
    if(top>13){
        /* Верхний ярус башни виден над кварталом с обоих дворов. */
        for(int i=-1;i<=1;i++){
            float x=1.36f*(float)i;
            panel(f,x,10.6f,.54f,2.23f,.077f,limestone,PLAIN);
            panel(f,x,10.62f,.399f,2.09f,.088f,dark,SHUTTER);
            trim(f,x,12.76f,.58f,.156f,.18f,limestone);
        }
        trim(f,0,10.2f,span*.5f+.18f,.28f,.24f,limestone);
        trim(f,0,10.05f,span*.5f+.12f,.15f,.145f,ledge);
        for(int j=-1;j<=1;j+=2){
            float x=(span*.5f-.11f)*(float)j;
            panel(f,x,0,.108f,13.66f,.069f,limestone,MASONRY);
        }
        top=10;
    }
    if(base<.01f){
        panel(f,0,0,span*.5f,.82f,.01f,C(189,169,143),MASONRY);
        trim(f,0,.81f,span*.5f,.075f,.058f,ledge);
    }
    if(span<2.6f || top-base<2.6f)return;
    for(int col=0;col<bays;col++){
        float x=spacing*((float)col+.5f-.5f*(float)bays);
        int row=0;
        bool sign=f.d.z==1 && f.p.z==18 && (fabsf(f.p.x+x+9.6f)<2 || fabsf(f.p.x+x-3.8f)<2);
        if(sign)row++;
        if(!sign && !base && col==seed%bays){
            panel(f,x,0,.97f,2.7f,.024f,dark,PLAIN);
            panel(f,x,0,.75f,2.55f,.041f,C(119,78,50),DOOR);
            for(int j=-1;j<=1;j+=2)trim(f,x+.86f*(float)j,0,.11f,2.65f,.095f,limestone);
            trim(f,x,2.62f,1.08f,.18f,.15f,limestone);
            trim(f,x,0,.84f,.104f,.18f,ledge);
            row++;
        }
        for(;row<5;row++){
            float y=base+(base?.52f:1.04f)+2.93f*(float)row;
            if(y+1.79f>top-.28f)break;
            bool open=spacing>2.9f && (col+seed+row)%3!=0;
            panel(f,x,y-.06f,.66f,1.78f,.026f,limestone,PLAIN);
            panel(f,x,y,.55f,1.58f,.04f,open?C(49,72,81):slat,open?GLASS:SHUTTER);
            if(open){
                for(int j=-1;j<=1;j+=2)
                    panel(f,x+.86f*(float)j,y,.29f,1.58f,.06f,slat,SHUTTER);
            }
            trim(f,x,y-.115f,.76f,.115f,.17f,limestone);
            trim(f,x,y+1.64f,.71f,.108f,.13f,limestone);
        }
    }
}
static void house(Vector3 a,Vector3 b,int seed)
{
    float x=(a.x+b.x)*.5f,z=(a.z+b.z)*.5f,h=b.y;
    float dx=b.x-a.x,dz=b.z-a.z;
    for(int i=-1;i<=1;i+=2){
        float s=(float)i;
        if(fabsf(z+s*dz*.5f)<33)
            front((frame){V(x,0,z+s*dz*.5f),V(s,0,0),V(0,0,s)},dx,a.y,h,seed);
        if(fabsf(x+s*dx*.5f)<33 && !a.y)
            {
                float side=x+s*dx*.5f;
                bool tunnel=(z>13 && z<16 && (side==-7.5f||side==-2.5f)) ||
                            (z<-13 && z>-17 && (side==2.5f||side==7.5f));
                if(!tunnel)front((frame){V(side,0,z),V(0,0,-s),V(s,0,0)},dz,a.y,h,seed+1);
            }
    }
    float o=.18f+.011f*(float)(seed%5);
    float e=h-.06f+.004f*(float)(seed%5);
    solid(V(a.x-o,e-.28f,a.z-o),V(b.x+o,e-.14f,b.z+o),limestone,PLAIN);
    solid(V(a.x-o-.07f,e-.14f,a.z-o-.07f),V(b.x+o+.07f,e,b.z+o+.07f),dark,PLAIN);
    float u=dx*.5f+.31f,v=dz*.5f+.31f,rise=fminf(u,v)*.42f;
    float m=fmaxf(0,u-v),n=fmaxf(0,v-u);
    Vector3 roof[]={V(x-u,e,z+v),V(x+u,e,z+v),V(x+u,e,z-v),V(x-u,e,z-v)};
    Vector3 peak[]={V(x-m,h+rise,z+n),V(x+m,h+rise,z+n),V(x+m,h+rise,z-n),V(x-m,h+rise,z-n)};
    for(int i=0;i<4;i++){
        int j=(i+1)%4;
        face(roof[i],roof[j],peak[j],peak[i],C(180,84,50),TILE);
    }
}
static void arch(float x,float z,float end)
{
    for(int k=0;k<2;k++){
        float s=k?1:-1;
        frame f={V(x,0,k?end:z),V(s,0,0),V(0,0,s)};
        for(int i=0;i<22;i++){
            float a=PI*(float)i/22,b=PI*(float)(i+1)/22;
            float r=2.48f,t=i==10||i==11?2.99f:2.86f;
            Vector3 p=at(f,r*cosf(a),2.45f+r*sinf(a),.08f);
            Vector3 q=at(f,r*cosf(b),2.45f+r*sinf(b),.08f);
            face(p,at(f,t*cosf(a),2.45f+t*sinf(a),.08f),
                   at(f,t*cosf(b),2.45f+t*sinf(b),.08f),q,i%2?limestone:C(214,190,152),PLAIN);
            /* За каменным обрамлением закрываем весь сегмент до перемычки. */
            face(at(f,r*cosf(a),2.45f+r*sinf(a),.02f),
                 at(f,r*cosf(a),4.951f,.02f),at(f,r*cosf(b),4.951f,.02f),
                 at(f,r*cosf(b),2.45f+r*sinf(b),.02f),ledge,MASONRY);
            if(k)face(p,q,V(q.x,q.y,z-.08f),V(p.x,p.y,z-.08f),ledge,MASONRY);
        }
        for(int i=-1;i<=1;i+=2){
            float u=(float)i*2.7f;
            panel(f,u,0,.21f,2.5f,.08f,limestone,MASONRY);
            trim(f,u,2.34f,.3f,.16f,.16f,limestone);
        }
    }
}
static void geometry(const strike_level *level)
{
    /* Сначала укрытия и внутренний квартал, дальние фасады и мостовая
       последними, чтобы ранний тест глубины сократил заливку. */
    for(size_t index=level->box_count;index>0;index--){
        size_t i=index-1;
        const strike_level_box *box=&level->boxes[i];
        mv_vec3 lo=box->box.min,hi=box->box.max;
        Vector3 a=V(lo.x,lo.y,lo.z),b=V(hi.x,hi.y,hi.z);
        Color c=C((unsigned char)box->color.x,(unsigned char)box->color.y,(unsigned char)box->color.z);
        bool home=box->material==STRIKE_MAT_PLASTER;
        bool crate=box->material==STRIKE_MAT_WOOD || box->material==STRIKE_MAT_METAL;
        if(a.y>0 && !home)continue; /* Свод построен по дуге ниже. */
        solid(a,b,c,home?STUCCO:crate?BOARDS:MASONRY);
        if(home)house(a,b,(int)i);
        else if(crate){
            for(int j=0;j<=1;j++){
                float h=j?b.y-.145f:.05f;
                solid(V(a.x-.024f,h,a.z-.024f),V(b.x+.024f,h+.1f,b.z+.024f),dark,PLAIN);
                for(int k=0;k<=1;k++){
                    float x=j?b.x-.115f:a.x-.025f,z=k?b.z-.115f:a.z-.025f;
                    solid(V(x,0,z),V(x+.14f,b.y,z+.14f),ledge,PLAIN);
                }
            }
        }else if(!a.y && b.y>=1.15f)
            solid(V(a.x-.035f,b.y-.13f,a.z-.035f),V(b.x+.035f,b.y+.004f,b.z+.035f),limestone,PLAIN);
    }
    for(int i=0;i<2;i++){
        float x=i?5:-5,z=i?-17:12,end=i?-13:18;
        for(int j=-1;j<=1;j+=2){
            float side=(float)j;
            frame f={V(x+side*2.48f,0,(z+end)*.5f),V(0,0,side),V(-side,0,0)};
            panel(f,0,0,(end-z)*.5f,2.46f,0,C(187,167,137),MASONRY);
        }
    }
    arch(-5,12,18);arch(5,-17,-13);
    face(V(-33,0,33),V(33,0,33),V(33,0,-33),V(-33,0,-33),C(195,181,160),PAVING);
    /* Метки ведут от базы атаки к разным выходам. */
    frame f={V(0,0,18),V(1,0,0),V(0,0,1)};
    panel(f,-9.6f,1.02f,.72f,1.27f,.105f,C(158,50,24),SIGN);
    panel(f,3.8f,1.02f,.72f,1.27f,.105f,C(28,92,120),SIGN);
}
/* Световое пространство X+.72Y, Z-.48Y. Красный канал — высота
   ближайшей к солнцу поверхности, зелёный — затенение у основания,
   синий — бесшовная таблица шума для штукатурки и каменной кладки. */
static int pixel(float p){return (int)Clamp((p+48)*16,0,RES-1);}
static Texture2D bake(const strike_level *level)
{
    Color *pixels=MemAlloc(RES*RES*sizeof(Color));
    if(!pixels)return (Texture2D){0};
    unsigned rng=737;
    for(int i=0;i<RES*RES;i++){
        rng=rng*1664525u+1013904223u;
        pixels[i]=(Color){0,255,(unsigned char)(rng>>24),255};
    }
    for(size_t i=0;i<level->box_count;i++){
        strike_aabb box=level->boxes[i].box;
        mv_vec3 a=box.min,b=box.max;
        for(int j=pixel(a.z-b.y*.48f-1);j<=pixel(b.z+1);j++)
        for(int k=pixel(a.x-1);k<=pixel(b.x+b.y*.72f+1);k++){
            float x=((float)k+.5f)/16-48,z=((float)j+.5f)/16-48;
            Color *p=&pixels[j*RES+k];
            float low=fmaxf(a.y,fmaxf((x-b.x)/.72f,(a.z-z)/.48f));
            float high=fminf(b.y,fminf((x-a.x)/.72f,(b.z-z)/.48f));
            if(low<=high && high*16>p->r)p->r=(unsigned char)(high*16);
            if(a.y==0){
                float dx=fmaxf(0,fmaxf(a.x-x,x-b.x)),dz=fmaxf(0,fmaxf(a.z-z,z-b.z));
                float light=1-.38f/(1+8*(dx*dx+dz*dz));
                if(light*255<p->g)p->g=(unsigned char)(light*255);
            }
        }
    }
    Image im={pixels,RES,RES,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D t=LoadTextureFromImage(im);
    UnloadImage(im);
    SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);
    return t;
}
void sl_terra_release(void)
{
    if(!town.vertices && !paint.maps)return;
    if(town.vertices)UnloadMesh(town);
    if(paint.maps)UnloadMaterial(paint);
    paint=(Material){0};town=(Mesh){0};
}
static bool build(const strike_level *level)
{
    geometry(level);
    unsigned n=(unsigned)town.vertexCount;
    town.vertexCount=0;
    town.vertices=MemAlloc(n*3*sizeof(float));
    town.texcoords=MemAlloc(n*2*sizeof(float));
    town.colors=MemAlloc(n*4);
    if(!town.vertices || !town.texcoords || !town.colors){
        MemFree(town.vertices);MemFree(town.texcoords);MemFree(town.colors);
        town=(Mesh){0};return false;
    }
    geometry(level);
    town.triangleCount=town.vertexCount/3;
    UploadMesh(&town,false);
    TraceLog(LOG_INFO,"Terra: %d triangles, %dx%d daylight",town.triangleCount,RES,RES);
    if(paint.maps)return true;
    paint=LoadMaterialDefault();
    paint.shader=LoadShader("assets/terra/terrace.vs","assets/terra/terrace.fs");
    if(paint.shader.id==rlGetShaderIdDefault() || !paint.shader.id)return false;
    quality=GetShaderLocation(paint.shader,"lite");
    paint.maps[MATERIAL_MAP_DIFFUSE].texture=bake(level);
    return quality>=0 && paint.maps[MATERIAL_MAP_DIFFUSE].texture.id;
}
bool sl_terra_draw(const strike_level *level,bool lite)
{
    if(failed)return false;
    /* Переключение качества заменяет геометрию, сохраняя карту света. */
    if(flat_trim!=lite){
        flat_trim=lite;
        if(town.vertices)UnloadMesh(town);
        town=(Mesh){0};
    }
    if(!town.vertices && !build(level)){
        TraceLog(LOG_WARNING,"Terra: static mesh unavailable, using standard materials");
        sl_terra_release();failed=true;return false;
    }
    int value=lite?1:0;
    rlDrawRenderBatchActive();
    rlDisableColorBlend();
    SetShaderValue(paint.shader,quality,&value,SHADER_UNIFORM_INT);
    DrawMesh(town,paint,MatrixIdentity());
    rlEnableColorBlend();
    return true;
}
