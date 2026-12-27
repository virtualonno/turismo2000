/* Updates one race entry's engine, exhaust, and surface-effect voices. */
#include "camera_view.h"
#include "entry_sound.h"

enum { /* samples of the effect bank */
    SAMPLE_IMPACT = 5,
    SAMPLE_SQUEAL = 11,
    SAMPLE_OFF_ROAD = 14,
    SAMPLE_KERB = 15,
    SAMPLE_TURBO = 17
};

/* Binds the shared effect samples to this entry's voice slots. */
EntrySound::EntrySound()
{
    initializeEffectVoice(&effects[TURBO], getSoundSample(&g_effectSoundBank, SAMPLE_TURBO));
    initializeEffectVoice(&effects[SQUEAL], getSoundSample(&g_effectSoundBank, SAMPLE_SQUEAL));
    initializeEffectVoice(&effects[KERB], getSoundSample(&g_effectSoundBank, SAMPLE_KERB));
    initializeEffectVoice(&effects[OFF_ROAD], getSoundSample(&g_effectSoundBank, SAMPLE_OFF_ROAD));
    started = 0;
}

/* The sound state owns no sample-bank resources. */
EntrySound::~EntrySound()
{
}

/* Starts both engine voices once for this entry. */
void EntrySound::start()
{
    if (!started) {
        started = 1;
        for (int i = 0; i < 2; ++i)
            initializeEngineSound(&engines[i], (EngineSoundBank *)banks[i].header, 0, 0);
    }
}

/* Limits a normalized gain to the SPU volume input range. */
float clampSoundGain(float value)
{
    if (value < -1.0f)
        return -1.0f;
    if (value > 1.0f)
        return 1.0f;
    return value;
}

/* Converts normalized gain to a signed 14-bit SPU volume. */
int toSpuVolume(float volume)
{
    return (int)(clampSoundGain(volume) * 16383.0f);
}

/* Converts a pitch scale to the SPU pitch range. */
int toSpuPitch(float scale)
{
    int pitch = (int)(scale * 4096.0f);
    if (pitch <= 0)
        return 0;
    if (pitch > 16383)
        return 16383;
    return pitch;
}

/* Updates spatialized engine, exhaust, and effect voices for one frame. */
void EntrySound::update(Params *params)
{
    float distance = params->distance;
    float pan = params->position[0];
    if (distance != 0.0f)
        pan /= distance;
    if (distance < 0.01f)
        distance = 0.01f;
    int priority = (int)distance * 6;
    float range = 32.0f;
    if (params->primary)
        priority = 0;
    else if (params->viewKind != VIEW_OUTSIDE)
        range = 8.0f;

    float gain = range / distance;
    float leftGain = (pan + 1.0f) * gain * 0.5f;
    float rightGain = (1.0f - pan) * gain * 0.5f;
    float left = clampSoundGain(leftGain) * 0.5f;
    float right = clampSoundGain(rightGain) * 0.5f;
    static const float kViewGains[3][2] = {
        { 1.0f, 0.4f }, { 0.7f, 0.71999997f }, { 0.5f, 0.8f }
    };
    float engineGain = params->engineVolume * kViewGains[params->viewKind][ENGINE];
    float exhaustGain = params->exhaustVolume * kViewGains[params->viewKind][EXHAUST];
    float pitch = params->pitch;

    EngineSoundState *engine = &engines[ENGINE];
    EngineSoundState *exhaust = &engines[EXHAUST];
    engine->rpm = exhaust->rpm = (int)params->rpm;
    engine->pitchScale = exhaust->pitchScale = toSpuPitch(pitch);
    engine->left = toSpuVolume(left * engineGain);
    engine->right = toSpuVolume(right * engineGain);
    setEngineSoundPriority(engine, priority);
    updateEngineSound(engine);
    exhaust->left = toSpuVolume(left * exhaustGain);
    exhaust->right = toSpuVolume(right * exhaustGain);
    setEngineSoundPriority(exhaust, priority + 1);
    updateEngineSound(exhaust);

    updateEffectVoice(&effects[TURBO], toSpuVolume(left * params->volumes[TURBO]),
                      toSpuVolume(right * params->volumes[TURBO]), priority + 2,
                      toSpuPitch(pitch * params->turboPitch));
    updateEffectVoice(&effects[SQUEAL], toSpuVolume(left * params->volumes[SQUEAL]),
                      toSpuVolume(right * params->volumes[SQUEAL]), priority + 4,
                      toSpuPitch(pitch));
    updateEffectVoice(&effects[KERB], toSpuVolume(left * params->volumes[KERB]),
                      toSpuVolume(right * params->volumes[KERB]), priority + 3,
                      toSpuPitch(pitch * params->kerbPitch));
    updateEffectVoice(&effects[OFF_ROAD], toSpuVolume(left * params->volumes[OFF_ROAD]),
                      toSpuVolume(right * params->volumes[OFF_ROAD]), priority + 5,
                      toSpuPitch(pitch * params->offRoadPitch));

    int position = (int)((pan + 1.0f) * 0.5f * 127.0f);
    if (params->impactVolume > 0.0f)
        playSoundEffect(&g_effectSoundBank, SAMPLE_IMPACT, position,
                        toSpuVolume(params->impactVolume), priority);
}

/* Stops all voices belonging to this entry. */
void EntrySound::stop()
{
    if (started) {
        started = 0;
        for (int i = 0; i < 2; ++i)
            stopEngineSound(&engines[i]);
        for (int i = 0; i < 4; ++i)
            stopEffectVoice(&effects[i]);
    }
}
