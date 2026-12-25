#include "audio_raylib.h"
#include "Engine/mixer.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>

/* Raylib 5.0 не передаёт контекст в AudioCallback. У клиента одно
   устройство. Указатель живёт до завершения потока устройства. */
static sl_mixer *device_mixer;
static AudioStream stream;
static float dc[2];

/* Фильтр постоянной составляющей после пересчёта частоты устройства. */
static void remove_dc(void *buffer,unsigned int frames)
{
    float *out=buffer;
    for(unsigned int i=0;i<frames*2;i++){
        unsigned channel=i%2;
        float value=out[i]-dc[channel];
        dc[channel]+=.002f*value;
        out[i]=value;
    }
}

static void mix(void *buffer,unsigned int frames)
{
    sl_mixer_render(device_mixer,buffer,frames);
}

static unsigned load_sample(strike_sound_id id,const char *path)
{
    if(!FileExists(path))return 0;
    Wave w=LoadWave(path);
    bool ok=IsWaveReady(w) && w.sampleRate==SL_MIX_RATE && w.sampleSize==16 &&
            w.channels==1 && sl_mixer_add(device_mixer,id,w.data,w.frameCount);
    if(w.data)UnloadWave(w);
    return ok?1u:0u;
}

static void load_pack(void)
{
    unsigned ak=load_sample(STRIKE_SOUND_AK,"assets/sounds/ak47.wav");
    ak+=load_sample(STRIKE_SOUND_AK_COVER,"assets/sounds/ak47_cover.wav");
    unsigned steps=0;
    for(unsigned i=1;i<=SL_STEP_VARIANTS;i++){
        char name[64];
        snprintf(name,sizeof name,"assets/sounds/concrete_%u.wav",i);
        steps+=load_sample(STRIKE_SOUND_STEP_CONCRETE,name);
    }
    TraceLog(ak==2 && steps==SL_STEP_VARIANTS?LOG_INFO:LOG_WARNING,
             "Sound pack: AK %u/2, concrete %u/%u",ak,steps,SL_STEP_VARIANTS);
}

bool strike_raylib_audio_init(strike_raylib_audio *audio,float master_volume)
{
    if(!audio || device_mixer)return false;
    memset(audio,0,sizeof *audio);
    InitAudioDevice();
    if(!IsAudioDeviceReady())return false;
    device_mixer=sl_mixer_create();
    if(!device_mixer){CloseAudioDevice();return false;}
    load_pack();
    stream=LoadAudioStream(SL_MIX_RATE,32,2);
    if(!IsAudioStreamReady(stream)){
        CloseAudioDevice();
        sl_mixer_destroy(device_mixer);
        device_mixer=NULL;
        return false;
    }
    SetMasterVolume(master_volume);
    SetAudioStreamCallback(stream,mix);
    dc[0]=dc[1]=0;
    AttachAudioStreamProcessor(stream,remove_dc);
    PlayAudioStream(stream);
    audio->initialized=true;
    return true;
}

void strike_raylib_audio_destroy(strike_raylib_audio *audio)
{
    if(!audio || !audio->initialized)return;
    /* В Raylib 5.0 UnloadAudioStream освобождает конвертер до захвата
       блокировки. После паузы снимаем фильтр под блокировкой устройства,
       чтобы дождаться завершения текущего блока перед освобождением. */
    PauseAudioStream(stream);
    DetachAudioStreamProcessor(stream,remove_dc);
    UnloadAudioStream(stream);
    CloseAudioDevice();
    sl_mixer_destroy(device_mixer);
    device_mixer=NULL;
    audio->initialized=false;
}

void strike_raylib_audio_play(void *context,strike_sound_id id,float volume,float pitch,float pan)
{
    strike_raylib_audio *audio=context;
    if(audio && audio->initialized)sl_mixer_push(device_mixer,id,volume,pitch,pan);
}
