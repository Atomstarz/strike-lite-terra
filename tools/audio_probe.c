/* Отдельный тест Linux. tools/check.sh создаёт виртуальное устройство ALSA. */
#define _POSIX_C_SOURCE 200809L
#include "audio_raylib.h"
#include "raylib.h"
#include <assert.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <time.h>

static atomic_uint captured;
static double power[2];

static void measure(void *data,unsigned frames)
{
    const float *pcm=data;
    for(unsigned i=0;i<frames*2;i++){
        float x=pcm[i];
        power[i%2]+=(double)x*x;
    }
    if(power[0]+power[1]>0)atomic_fetch_add(&captured,frames);
}

static void check_channel(int side)
{
    strike_raylib_audio a;
    assert(strike_raylib_audio_init(&a,.60f));
    captured=0;
    power[0]=power[1]=0;
    AttachAudioMixedProcessor(measure);
    strike_raylib_audio_play(&a,STRIKE_SOUND_RIFLE_SHOT,.8f,1,side?.9f:.1f);
    for(int i=0;i<200 && captured<44100;i++)nanosleep(&(struct timespec){0,10000000},NULL);
    DetachAudioMixedProcessor(measure);
    strike_raylib_audio_destroy(&a);
    assert(captured>=44100 && power[side]>1 && power[side]>6*power[1-side]);
    printf("Стерео %d, энергия слева %.4f, справа %.4f\n",side,power[0],power[1]);
}

int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
    check_channel(0);
    check_channel(1);
    for(int i=0;i<120;i++){
        strike_raylib_audio a;
        assert(strike_raylib_audio_init(&a,.6f));
        for(int j=0;j<20;j++)
            strike_raylib_audio_play(&a,STRIKE_SOUND_RIFLE_SHOT,.8f,1,.4f);
        nanosleep(&(struct timespec){0,3000000+(i%11)*220000},NULL);
        strike_raylib_audio_destroy(&a);
        assert(!a.initialized);
    }
    puts("Аудиоустройство, 120 циклов открытия, воспроизведения и закрытия пройдены");
    return 0;
}
