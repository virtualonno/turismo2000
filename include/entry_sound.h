#ifndef ENTRY_SOUND_H
#define ENTRY_SOUND_H

#include "sound_driver.h"

/* The sounds of one car. */
struct EntrySound {
    /* What the race passes for each frame. Volumes are factors up to 1. */
    struct Params {
        float position[4];          /* seen from the camera */
        float distance;
        float pitch;                /* Doppler factor of every sound */
        float rpm;
        float engineVolume, exhaustVolume;
        float boostRelease;         /* unused */
        float volumes[4];           /* of the effects */
        float impactVolume;
        float turboPitch, kerbPitch, offRoadPitch;
        int viewKind;               /* CameraViewKind */
        int primary;                /* the car the camera follows */
    };

    enum { ENGINE, EXHAUST };
    enum { TURBO, SQUEAL, KERB, OFF_ROAD };

    SoundBankState *banks;          /* engine audio and exhaust sample banks */
    EngineSoundState engines[2];
    SoundEffectVoice effects[4];
    int started;

    EntrySound();
    ~EntrySound();
    void start();
    void update(Params *params);
    void stop();
};

/* Loaded by sound_banks.cpp: shared effects plus per-car engine audio and exhaust banks. */
extern SoundBankState g_effectSoundBank;
extern SoundBankState g_engineSoundBanks[][2];

#endif
