#ifndef SPU2_REMOTE_H
#define SPU2_REMOTE_H

/* The SDK's remote client for the sound chip, which rspu2drv.irx serves on the IOP.
   These names say what the sound driver does with a command. The SDK has its own in
   <librspu2.h>, which the movie player uses: rSpuSetCore is SPU2_SET_CORE. */

enum Spu2Command {
    SPU2_INIT = 0x0001,
    SPU2_SET_CORE = 0x0002,
    SPU2_SET_KEY = 0x0005,              /* on or off, voice mask */
    SPU2_SET_REVERB = 0x0006,
    SPU2_SET_REVERB_END = 0x0008,
    SPU2_SET_REVERB_VOICES = 0x000b,    /* on or off, voice mask */
    SPU2_SET_TRANSFER_MODE = 0x000e,
    SPU2_SET_TRANSFER_ADDRESS = 0x0010,
    SPU2_WRITE = 0x0011,                /* IOP address, size */
    SPU2_WAIT_TRANSFER = 0x0013,
    SPU2_SET_VOICE_COUNT = 0x1030,      /* records that SPU2_SET_VOICES sends */
    SPU2_GET_KEY_STATUS = 0x6418,       /* one byte a voice */
    SPU2_SET_COMMON = 0x7128,           /* Spu2CommonAttributes */
    SPU2_SET_REVERB_ATTRIBUTES = 0x7314,
    SPU2_SET_VOICES = 0x7600,           /* array of Spu2VoiceAttributes */
    /* The client keeps the function given with these and calls it when the server
       sends the event. */
    SPU2_SET_EVENT5_CALLBACK = 0x8100,
    SPU2_SET_EVENT6_CALLBACK = 0x8200,
    SPU2_SET_EVENT1_CALLBACK = 0x8300,
    SPU2_SET_EVENT2_CALLBACK = 0x8400,
    SPU2_SET_EVENT3_CALLBACK = 0x8500,
    SPU2_SET_EVENT4_CALLBACK = 0x8600,
    SPU2_START_CALLBACKS = 0xe621
};

enum { /* what SPU2_GET_KEY_STATUS returns */
    SPU2_KEY_OFF = 0,
    SPU2_KEY_ON_SILENT = 3              /* the envelope has run out */
};

struct Spu2CommonAttributes {
    unsigned int mask;
    short left, right;
    unsigned char unused8[32];
};

enum { /* Spu2CommonAttributes.mask */
    SPU2_COMMON_LEFT = 1 << 0,
    SPU2_COMMON_RIGHT = 1 << 1
};

struct Spu2ReverbAttributes {
    unsigned int mask;
    int mode;
    short left, right;
    int delay, feedback;
};

enum { /* Spu2ReverbAttributes.mask */
    SPU2_REVERB_MODE = 1 << 0,
    SPU2_REVERB_LEFT = 1 << 1,
    SPU2_REVERB_RIGHT = 1 << 2,
    SPU2_REVERB_DELAY = 1 << 3,
    SPU2_REVERB_FEEDBACK = 1 << 4
};

struct Spu2VoiceAttributes {
    unsigned int voices, mask;
    short left, right;
    short unused12[4];
    unsigned short pitch;
    unsigned short unused22[3];
    unsigned int address;               /* in bytes */
    unsigned short unused32[13];
    unsigned short envelopeLow, envelopeHigh;
};

enum { /* Spu2VoiceAttributes.mask */
    SPU2_VOICE_LEFT = 1 << 0,
    SPU2_VOICE_RIGHT = 1 << 1,
    SPU2_VOICE_PITCH = 1 << 4,
    SPU2_VOICE_ADDRESS = 1 << 7,
    SPU2_VOICE_ENVELOPE_LOW = 1 << 17,
    SPU2_VOICE_ENVELOPE_HIGH = 1 << 18
};

#ifdef __cplusplus
extern "C" {
#endif

extern void (*g_spu2Event1Callback)(int, int);
extern void (*g_spu2Event2Callback)(int);
extern void (*g_spu2Event3Callback)(int, int);
extern void (*g_spu2Event4Callback)(void);
extern void (*g_spu2Event5Callback)(void);
extern void (*g_spu2Event6Callback)(void);

int sceSpu2RemoteInit(void);
int sceSpu2Remote(int sync, ...);

#ifdef __cplusplus
}
#endif
#endif
