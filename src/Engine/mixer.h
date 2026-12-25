#ifndef STRIKE_ENGINE_MIXER_H
#define STRIKE_ENGINE_MIXER_H

#include <stdbool.h>
#include "Engine/audio.h"

#define SL_MIX_RATE 44100
#define SL_MIX_VOICES 24
#define SL_STEP_VARIANTS 8
typedef struct sl_mixer sl_mixer;

/* Владельцем является клиент. Один поток ставит события в очередь,
   один заполняет стереобуфер. Освобождать после остановки аудиопотока. */
sl_mixer *sl_mixer_create(void);
/* Только до запуска вывода. Копирует моно PCM16 с частотой SL_MIX_RATE. */
bool sl_mixer_add(sl_mixer *m,strike_sound_id id,const int16_t *pcm,size_t frames);
void sl_mixer_destroy(sl_mixer *m);
bool sl_mixer_push(sl_mixer *m,strike_sound_id id,float gain,float pitch,float pan);
void sl_mixer_render(sl_mixer *m,float *stereo,size_t frames);

#endif
