#include "Engine/audio.h"
#include "Engine/mixer.h"
#include <math.h>
#include <time.h>

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void variants(void)
{
    int16_t pcm[4]={0};
    float out[16];
    sl_mixer *m=sl_mixer_create();
    assert(m && !sl_mixer_add(m,STRIKE_SOUND_AK,pcm,1));
    for(unsigned i=1;i<=SL_STEP_VARIANTS;i++){
        pcm[0]=(int16_t)(i*1024);
        assert(sl_mixer_add(m,STRIKE_SOUND_STEP_CONCRETE,pcm,4));
    }
    assert(!sl_mixer_add(m,STRIKE_SOUND_STEP_CONCRETE,pcm,4));
    for(unsigned i=0;i<16;i++){
        assert(sl_mixer_push(m,STRIKE_SOUND_STEP_CONCRETE,1,1,0));
        sl_mixer_render(m,out,8);
        assert(out[0]==(float)(1+i%SL_STEP_VARIANTS)/32 && out[1]==0);
    }
    assert(!sl_mixer_add(m,STRIKE_SOUND_AK,pcm,4));
    sl_mixer_destroy(m);
}

static void mixer_test(void)
{
    sl_mixer *m=sl_mixer_create();
    float block[2048];
    assert(m);
    assert(!sl_mixer_push(m,STRIKE_SOUND_CLICK,NAN,1,.5f));
    for(unsigned id=0;id<STRIKE_SOUND_COUNT;id++){
        assert(sl_mixer_push(m,(strike_sound_id)id,.9f,.93f,0));
        sl_mixer_render(m,block,1024);
        double energy=0;
        for(int i=0;i<2048;i+=2){
            energy+=block[i]*block[i];
            assert(block[i+1]==0);
        }
        assert(energy>.001);
        for(int i=0;i<64;i++)sl_mixer_render(m,block,1024);
    }
    /* Занять все каналы, подать бомбу справа, затем ещё 24 выстрела слева. */
    clock_t start=clock();
    for(int j=0;j<100;j++){
        for(int n=0;n<SL_MIX_VOICES;n++)assert(sl_mixer_push(m,STRIKE_SOUND_RIFLE_SHOT,.8f,1,0));
        assert(sl_mixer_push(m,STRIKE_SOUND_BOMB_TICK,.2f,1,1));
        for(int n=0;n<SL_MIX_VOICES;n++)assert(sl_mixer_push(m,STRIKE_SOUND_RIFLE_SHOT,.8f,1,0));
        sl_mixer_render(m,block,1024);
        for(int i=0;i<2048;i++)assert(isfinite(block[i]) && fabsf(block[i])<=1);
        assert(block[22]!=0 && block[23]!=0);
    }
    printf("24 канала, мс на блок 1024 отсчёта %.4f\n",
           (double)(clock()-start)*10/CLOCKS_PER_SEC);
    for(int i=0;i<64;i++)sl_mixer_render(m,block,1024);
    for(int i=0;i<2048;i++)assert(!block[i]);
    int count=0;
    while(sl_mixer_push(m,STRIKE_SOUND_CLICK,1,1,.5f))assert(++count<1024);
    assert(count>=SL_MIX_VOICES);
    sl_mixer_render(m,block,1024);
    assert(sl_mixer_push(m,STRIKE_SOUND_CLICK,1,1,.5f));
    sl_mixer_destroy(m);
}

int main(void)
{
    int16_t first[16000];
    int16_t second[16000];
    size_t count;
    size_t i;
    bool any_nonzero = false;

    count = strike_audio_synthesize(STRIKE_SOUND_RIFLE_SHOT, first,
                                    sizeof(first) / sizeof(first[0]), 44100u, 12345u);
    assert(count > 0u);
    assert(strike_audio_synthesize(STRIKE_SOUND_RIFLE_SHOT, second,
                                   sizeof(second) / sizeof(second[0]), 44100u, 12345u) == count);
    assert(memcmp(first, second, count * sizeof(first[0])) == 0);
    for (i = 0u; i < count; ++i) if (first[i] != 0) any_nonzero = true;
    assert(any_nonzero);
    assert(strike_audio_synthesize(STRIKE_SOUND_CLICK, first, 16u, 44100u, 1u) == 0u);
    assert(strike_audio_synthesize((strike_sound_id)STRIKE_SOUND_COUNT, first,
                                   sizeof(first) / sizeof(first[0]), 44100u, 1u) == 0u);
    assert(strcmp(strike_audio_sound_name(STRIKE_SOUND_HEADSHOT), "headshot") == 0);
    assert(strike_audio_get_spec(STRIKE_SOUND_HURT) != NULL);
    variants();
    mixer_test();
    puts("audio_test: ok");
    return 0;
}
