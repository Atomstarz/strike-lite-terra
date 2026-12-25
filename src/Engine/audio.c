#include "Engine/audio.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

static const strike_sound_spec SOUND_SPECS[] = {
    {400,120,.21f,.62f,.81f},
    {293,91,.28f,.74f,.95f},
    {208,67,.62f,.72f,1},
    {300.0f, 900.0f, 0.18f, 0.90f, 0.35f},
    {608,340,.36f,.67f,.64f},
    {1700.0f,1700.0f,0.07f, 0.00f, 0.55f},
    {1300.0f, 900.0f,0.05f, 0.00f, 0.50f},
    {2000.0f,1500.0f,0.12f, 0.00f, 0.60f},
    {750.0f, 140.0f, 0.12f, 0.60f, 0.70f},
    {220.0f,  90.0f, 0.22f, 0.30f, 0.80f},
    {1500.0f,1200.0f,0.03f,0.40f,0.40f},
    {118,  65,.19f,.56f,.78f}, /* бетон */
    {213, 122,.28f,.42f,.72f}, /* металл */
    {160,  97,.22f,.44f,.74f}, /* дерево */
    { 98,  61,.24f,.89f,.83f}, /* песок */
    {136,  90,.23f,.84f,.84f}, /* гравий */
    {122,  75,.29f,.92f,.86f}, /* вода */
    { 96,  53,.14f,.81f,.46f},
    {780, 400,.19f,.60f,.53f},
    {419, 151,.26f,.70f,.63f},
    {450, 640,.31f,.75f,.63f},
    {834,1200,.22f,.02f,.46f},
    {753, 393,.34f,.78f,.69f},
    {941, 400,.32f,.03f,.52f},
    {1770,1770,.085f,0,.49f},
    {103,  35,1.3f,.89f,1},
    {511, 300,.31f,.68f,.65f},
    {760, 420,.08f,.48f,.46f},
    {335, 120,.16f,.61f,.58f},
    {293,91,.28f,.74f,.95f},
    {258,89,.28f,.65f,.91f}
};

static const char *const SOUND_NAMES[] = {
    "pistol-shot", "rifle-shot", "sniper-shot", "knife", "reload", "beep",
    "hit", "headshot", "enemy-shot", "hurt", "click",
    "step-concrete","step-metal","step-wood","step-sand","step-gravel","step-water","jump","pickup","drop",
    "plant","armed","defuse","defused","bomb-tick","explosion","bolt","scope","suppressed","ak47","ak47-cover"
};

_Static_assert(sizeof SOUND_SPECS/sizeof *SOUND_SPECS==STRIKE_SOUND_COUNT,"Sound bank size");
_Static_assert(sizeof SOUND_NAMES/sizeof *SOUND_NAMES==STRIKE_SOUND_COUNT,"Sound name count");

static uint32_t next_random(uint32_t *state)
{
    uint32_t value = *state;
    if (value == 0u) value = UINT32_C(0x6D2B79F5);
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    *state = value;
    return value;
}

const strike_sound_spec *strike_audio_get_spec(strike_sound_id sound)
{
    if ((unsigned)sound >= (unsigned)STRIKE_SOUND_COUNT) return NULL;
    return &SOUND_SPECS[(unsigned)sound];
}

const char *strike_audio_sound_name(strike_sound_id sound)
{
    if ((unsigned)sound >= (unsigned)STRIKE_SOUND_COUNT) return "unknown";
    return SOUND_NAMES[(unsigned)sound];
}

/* Короткие переходные процессы. Считаются один раз при загрузке,
   независимо от генератора случайных чисел симуляции. */
static float pulse(float seconds,float length)
{
    if(seconds<=0 || seconds>=length)return 0;
    float decay=1-seconds/length;
    return fminf(1,seconds*1100)*decay*decay;
}

static float timbre(strike_sound_id id,float t,float u,float tone,float white,
                    float middle,float bass,const strike_sound_spec *spec)
{
    float length=spec->duration_seconds;
    const float tau=6.283185307f;
    if(id==STRIKE_SOUND_AK || id==STRIKE_SOUND_AK_COVER ||
       id==STRIKE_SOUND_PISTOL_SHOT || id==STRIKE_SOUND_RIFLE_SHOT ||
       id==STRIKE_SOUND_SNIPER_SHOT || id==STRIKE_SOUND_SUPPRESSED ||
       id==STRIKE_SOUND_EXPLOSION){
        float crack=id==STRIKE_SOUND_SUPPRESSED?.1f:.68f;
        float attack=crack*white*pulse(t,.023f);
        float body=(tone*.44f+middle*.97f)*pulse(u,.52f);
        float tail=(bass*2.35f+middle*.34f)*pulse(u-.042f,.95f);
        return tanhf(attack+body+tail);
    }
    if(id>=STRIKE_SOUND_STEP_CONCRETE && id<=STRIKE_SOUND_JUMP){
        float heel=pulse(t,.088f),toe=pulse(t-.064f,.104f);
        float grit=middle-.7f*bass;
        float sole=(.36f*tone+.92f*bass+.47f*grit)*heel+(.65f*grit+.18f*tone)*toe;
        if(id==STRIKE_SOUND_STEP_METAL)
            sole+=(.18f*sinf(tau*653*t)+.09f*sinf(tau*1084*t)+.1f*white)*pulse(t,length);
        if(id==STRIKE_SOUND_STEP_WOOD)
            sole+=(.17f*sinf(tau*314*t)+.46f*middle)*pulse(t,.126f);
        if(id==STRIKE_SOUND_STEP_SAND)
            sole=.35f*sole+(.76f*middle+.09f*white)*pulse(t,.24f);
        if(id==STRIKE_SOUND_STEP_GRAVEL){
            float chips=pulse(t-.016f,.025f)+pulse(t-.04f,.04f)+pulse(t-.108f,.056f);
            sole=.53f*sole+(.18f*white+.58f*grit)*(chips+.62f*pulse(t,.23f));
        }
        if(id==STRIKE_SOUND_STEP_WATER){
            float drops=.17f*sinf(tau*t*(395+1100*t))+.1f*sinf(tau*t*(820+2700*t));
            sole=.45f*sole+(.22f*white+.64f*middle)*pulse(t-.022f,.21f)+drops*pulse(t-.072f,.21f);
        }
        if(id==STRIKE_SOUND_JUMP)sole=(middle+.14f*white)*pulse(t,length);
        return sole;
    }
    if(id==STRIKE_SOUND_PICKUP || id==STRIKE_SOUND_DROP || id==STRIKE_SOUND_RELOAD ||
       id==STRIKE_SOUND_BOLT || id==STRIKE_SOUND_SCOPE || id==STRIKE_SOUND_PLANT ||
       id==STRIKE_SOUND_DEFUSE){
        float snap=pulse(u,.20f)+.6f*pulse(u-.26f,.16f)+.82f*pulse(u-.68f,.31f);
        float slide=pulse(u-.18f,.61f);
        return (.36f*tone+.54f*white+.35f*middle)*snap+.55f*middle*slide;
    }
    return (tone*(1-spec->noise_mix)+white*spec->noise_mix)*pulse(u,1);
}

size_t strike_audio_synthesize(strike_sound_id sound, int16_t *samples,
                               size_t sample_capacity, unsigned sample_rate,
                               uint32_t seed)
{
    const strike_sound_spec *spec = strike_audio_get_spec(sound);
    size_t frames;
    size_t i;
    float phase = 0.0f, middle=0, bass=0;
    float low=1-expf(-1400.f/(float)(sample_rate?sample_rate:1));
    float mid=1-expf(-14000.f/(float)(sample_rate?sample_rate:1));
    uint32_t random_state = seed;
    if (spec == NULL || samples == NULL || sample_rate == 0u) return 0u;
    frames = (size_t)((double)spec->duration_seconds * (double)sample_rate);
    if (frames == 0u || frames > sample_capacity) return 0u;
    for (i = 0u; i < frames; ++i) {
        const float t = (float)i / (float)frames;
        const float frequency = spec->frequency_start +
            (spec->frequency_end - spec->frequency_start) * t;
        const float random_value = (float)(next_random(&random_state) % 2001u) / 1000.0f - 1.0f;
        const float tone = sinf(phase);
        middle+=mid*(random_value-middle);
        bass+=low*(random_value-bass);
        float shape=timbre(sound,(float)i/(float)sample_rate,t,tone,random_value,middle,bass,spec);
        const float value = shape * spec->amplitude * 30000.f;
        phase += 6.2831853071795864769f * frequency / (float)sample_rate;
        if (value > 32767.0f) samples[i] = INT16_MAX;
        else if (value < -32768.0f) samples[i] = INT16_MIN;
        else samples[i] = (int16_t)value;
    }
    return frames;
}
