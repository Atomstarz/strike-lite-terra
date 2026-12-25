#include "Engine/mixer.h"
#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>

#define QUEUE 128u

typedef struct sample {
    int16_t *pcm;
    size_t frames;
} sample;

typedef struct voice {
    const sample *clip;
    float cursor, pitch, left, right, priority;
} voice;

struct sl_mixer {
    sample bank[STRIKE_SOUND_COUNT];
    sample steps[SL_STEP_VARIANTS];
    unsigned step_count,next_step,shot_index;
    bool started;
    voice active[SL_MIX_VOICES], queue[QUEUE];
    atomic_uint read,write;
};

void sl_mixer_destroy(sl_mixer *m)
{
    if(!m)return;
    for(int id=0;id<STRIKE_SOUND_COUNT;id++)free(m->bank[id].pcm);
    for(unsigned i=0;i<m->step_count;i++)free(m->steps[i].pcm);
    free(m);
}

sl_mixer *sl_mixer_create(void)
{
    sl_mixer *m=calloc(1,sizeof *m);
    if(!m)return NULL;
    atomic_init(&m->read,0);
    atomic_init(&m->write,0);
    for(unsigned id=0;id<STRIKE_SOUND_COUNT;id++){
        sample *clip=&m->bank[id];
        const strike_sound_spec *s=strike_audio_get_spec((strike_sound_id)id);
        size_t cap=(size_t)((double)s->duration_seconds*SL_MIX_RATE)+1;
        clip->pcm=malloc(cap*sizeof *clip->pcm);
        clip->frames=strike_audio_synthesize((strike_sound_id)id,clip->pcm,cap,
                            SL_MIX_RATE,UINT32_C(0x51A7E11E)+id*7919u);
        if(!clip->frames){sl_mixer_destroy(m);return NULL;}
    }
    return m;
}

bool sl_mixer_add(sl_mixer *m,strike_sound_id id,const int16_t *pcm,size_t frames)
{
    if(!m || m->started || !pcm || frames<2 || frames>2*SL_MIX_RATE)return false;
    bool step=id==STRIKE_SOUND_STEP_CONCRETE;
    if(step ? m->step_count>=SL_STEP_VARIANTS : (id!=STRIKE_SOUND_AK && id!=STRIKE_SOUND_AK_COVER))
        return false;
    int16_t *copy=malloc(frames*sizeof *copy);
    if(!copy)return false;
    memcpy(copy,pcm,frames*sizeof *copy);
    sample *dest=step?&m->steps[m->step_count++]:&m->bank[id];
    free(dest->pcm);
    *dest=(sample){copy,frames};
    return true;
}

bool sl_mixer_push(sl_mixer *m,strike_sound_id id,float gain,float pitch,float pan)
{
    if(!m || (unsigned)id>=STRIKE_SOUND_COUNT || !isfinite(gain) || gain<=0 ||
       !isfinite(pan) || !isfinite(pitch) || pitch<=0)return false;
    unsigned w=atomic_load_explicit(&m->write,memory_order_relaxed);
    unsigned next=(w+1)%QUEUE;
    if(next==atomic_load_explicit(&m->read,memory_order_acquire))return false;
    gain=fminf(1,gain);
    pan=fminf(1,fmaxf(0,pan));
    float priority=gain;
    if(id>=STRIKE_SOUND_PLANT && id<=STRIKE_SOUND_EXPLOSION)priority+=2;
    if(id==STRIKE_SOUND_HURT)priority+=1;
    m->started=true;
    const sample *clip=&m->bank[id];
    if(id==STRIKE_SOUND_STEP_CONCRETE && m->step_count)
        clip=&m->steps[m->next_step++ % m->step_count];
    if(id==STRIKE_SOUND_AK || id==STRIKE_SOUND_AK_COVER){
        static const float shifts[]={1,.98f,1.028f,1.008f};
        pitch*=shifts[m->shot_index++ % 4];
    }
    m->queue[w]=(voice){clip,0,fminf(4,fmaxf(.25f,pitch)),
                         gain*sqrtf(1-pan),gain*sqrtf(pan),priority};
    atomic_store_explicit(&m->write,next,memory_order_release);
    return true;
}

static void start(sl_mixer *m,voice v)
{
    voice *weak=NULL;
    float lowest=v.priority;
    for(int i=0;i<SL_MIX_VOICES;i++){
        voice *slot=&m->active[i];
        if(!slot->clip){*slot=v;return;}
        float score=slot->priority*(1-slot->cursor/(float)slot->clip->frames);
        if(score<=lowest){weak=slot;lowest=score;}
    }
    if(weak)*weak=v;
}

void sl_mixer_render(sl_mixer *m,float *stereo,size_t frames)
{
    memset(stereo,0,2*frames*sizeof *stereo);
    if(!m)return;
    /* Не блокируем устройство и не выделяем память в звуковом потоке. */
    unsigned r=atomic_load_explicit(&m->read,memory_order_relaxed);
    unsigned w=atomic_load_explicit(&m->write,memory_order_acquire);
    while(r!=w){
        start(m,m->queue[r]);
        r=(r+1)%QUEUE;
    }
    atomic_store_explicit(&m->read,r,memory_order_release);
    for(int i=0;i<SL_MIX_VOICES;i++){
        voice *v=&m->active[i];
        if(!v->clip)continue;
        const int16_t *pcm=v->clip->pcm;
        for(size_t j=0;j<frames;j++){
            size_t k=(size_t)v->cursor;
            if(k+1>=v->clip->frames){v->clip=NULL;break;}
            float f=v->cursor-(float)k;
            float x=((float)pcm[k]+f*(float)(pcm[k+1]-pcm[k]))/32768.f;
            stereo[2*j]+=x*v->left;
            stereo[2*j+1]+=x*v->right;
            v->cursor+=v->pitch;
        }
    }
    for(size_t i=0;i<2*frames;i++){
        float x=stereo[i];
        float excess=fabsf(x)-.72f;
        if(excess>0)stereo[i]=copysignf(.72f+.28f*excess/(.28f+excess),x);
    }
}
