#ifndef IOP_LIBSPU2_H
#define IOP_LIBSPU2_H

#include "iop/types.h"

#define SPU_SUCCESS                 0
#define SPU_INVALID_ARGS            (-3)
#define SPU_DIAG                    (-2)
#define SPU_CHECK                   (-1)
#define SPU_OFF                     0
#define SPU_ON                      1
#define SPU_CLEAR                   2
#define SPU_RESET                   3
#define SPU_DONT_CARE               4
#define SPU_ALL                     0
#define SPU_CDONLY                  5
#define SPU_VOICEONLY               6
#define SPU_CONT                    7
#define SPU_BIT                     8
#define SPU_NULL                    0
#define SPU_OFF_ENV_ON              2
#define SPU_ON_ENV_OFF              3
#define SPU_ERROR                   (-1)

#define SPU_TRANSFER_BY_DMA         0L
#define SPU_TRANSFER_BY_IO          1L
#define SPU_TRANSFER_WAIT           1
#define SPU_TRANSFER_PEEK           0

#define SPU_AUTODMA_ONESHOT         0
#define SPU_AUTODMA_LOOP            1
#define SPU_AUTODMA_START_ADDR      (1 << 1)

#define SPU_ALLCH                   0x00ffffffL
#define SPU_KEYCH(x)                (0x1L << (x))
#define SPU_VOICECH(x)              SPU_KEYCH(x)

#define SPU_VOICE_VOLL              (0x01 << 0)
#define SPU_VOICE_VOLR              (0x01 << 1)
#define SPU_VOICE_VOLMODEL          (0x01 << 2)
#define SPU_VOICE_VOLMODER          (0x01 << 3)
#define SPU_VOICE_PITCH             (0x01 << 4)
#define SPU_VOICE_NOTE              (0x01 << 5)
#define SPU_VOICE_SAMPLE_NOTE       (0x01 << 6)
#define SPU_VOICE_WDSA              (0x01 << 7)
#define SPU_VOICE_ADSR_AMODE        (0x01 << 8)
#define SPU_VOICE_ADSR_SMODE        (0x01 << 9)
#define SPU_VOICE_ADSR_RMODE        (0x01 << 10)
#define SPU_VOICE_ADSR_AR           (0x01 << 11)
#define SPU_VOICE_ADSR_DR           (0x01 << 12)
#define SPU_VOICE_ADSR_SR           (0x01 << 13)
#define SPU_VOICE_ADSR_RR           (0x01 << 14)
#define SPU_VOICE_ADSR_SL           (0x01 << 15)
#define SPU_VOICE_LSAX              (0x01 << 16)
#define SPU_VOICE_ADSR_ADSR1        (0x01 << 17)
#define SPU_VOICE_ADSR_ADSR2        (0x01 << 18)

#define SPU_VOICE_DIRECT            0
#define SPU_VOICE_LINEARIncN        1
#define SPU_VOICE_LINEARIncR        2
#define SPU_VOICE_LINEARDecN        3
#define SPU_VOICE_LINEARDecR        4
#define SPU_VOICE_EXPIncN           5
#define SPU_VOICE_EXPIncR           6
#define SPU_VOICE_EXPDec            7
#define SPU_VOICE_EXPDecN           SPU_VOICE_EXPDec
#define SPU_VOICE_EXPDecR           SPU_VOICE_EXPDec

#define SPU_DECODED_FIRSTHALF       0
#define SPU_DECODED_SECONDHALF      1

#define SPU_COMMON_MVOLL            (0x01 << 0)
#define SPU_COMMON_MVOLR            (0x01 << 1)
#define SPU_COMMON_MVOLMODEL        (0x01 << 2)
#define SPU_COMMON_MVOLMODER        (0x01 << 3)
#define SPU_COMMON_RVOLL            (0x01 << 4)
#define SPU_COMMON_RVOLR            (0x01 << 5)
#define SPU_COMMON_CDVOLL           (0x01 << 6)
#define SPU_COMMON_CDVOLR           (0x01 << 7)
#define SPU_COMMON_CDREV            (0x01 << 8)
#define SPU_COMMON_CDMIX            (0x01 << 9)
#define SPU_COMMON_EXTVOLL          (0x01 << 10)
#define SPU_COMMON_EXTVOLR          (0x01 << 11)
#define SPU_COMMON_EXTREV           (0x01 << 12)
#define SPU_COMMON_EXTMIX           (0x01 << 13)

#define SPU_REV_MODE                (0x01 << 0)
#define SPU_REV_DEPTHL              (0x01 << 1)
#define SPU_REV_DEPTHR              (0x01 << 2)
#define SPU_REV_DELAYTIME           (0x01 << 3)
#define SPU_REV_FEEDBACK            (0x01 << 4)

#define SPU_REV_MODE_CHECK          (-1)
#define SPU_REV_MODE_OFF            0
#define SPU_REV_MODE_ROOM           1
#define SPU_REV_MODE_STUDIO_A       2
#define SPU_REV_MODE_STUDIO_B       3
#define SPU_REV_MODE_STUDIO_C       4
#define SPU_REV_MODE_HALL           5
#define SPU_REV_MODE_SPACE          6
#define SPU_REV_MODE_ECHO           7
#define SPU_REV_MODE_DELAY          8
#define SPU_REV_MODE_PIPE           9
#define SPU_REV_MODE_MAX            10
#define SPU_REV_MODE_CLEAR_WA       0x100

#define SPU_EVENT_KEY               (0x01 << 0)
#define SPU_EVENT_PITCHLFO          (0x01 << 1)
#define SPU_EVENT_NOISE             (0x01 << 2)
#define SPU_EVENT_REVERB            (0x01 << 3)
#define SPU_EVENT_ALL               0

#define SPU_SPDIF_OUT_OFF           0
#define SPU_SPDIF_OUT_PCM           1
#define SPU_SPDIF_OUT_BITSTREAM     2
#define SPU_SPDIF_COPY_NORMAL       0x00
#define SPU_SPDIF_COPY_PROHIBIT     0x80
#define SPU_SPDIF_MEDIA_CD          0x000
#define SPU_SPDIF_MEDIA_DVD         0x800

#define SPU_MALLOC_RECSIZ           8
#define SPU_ENV_EVENT_QUEUEING      (0x01 << 0)
#define SPU_DECODEDDATA_SIZE        0x200

#define SPU_ST_NOT_AVAILABLE        0
#define SPU_ST_ACCEPT               1
#define SPU_ST_ERROR                (-1)
#define SPU_ST_INVALID_ARGUMENT     (-2)
#define SPU_ST_WRONG_STATUS         (-3)
#define SPU_ST_STOP                 2
#define SPU_ST_IDLE                 3
#define SPU_ST_PREPARE              4
#define SPU_ST_START                5
#define SPU_ST_PLAY                 6
#define SPU_ST_TRANSFER             7
#define SPU_ST_FINAL                8
#define SPU_ST_VAG_HEADER_SIZE      0x30

typedef struct {
    short left;
    short right;
} SpuVolume;

typedef struct {
    unsigned long voice;
    unsigned long mask;
    SpuVolume volume;
    SpuVolume volmode;
    SpuVolume volumex;
    unsigned short pitch;
    unsigned short note;
    unsigned short sample_note;
    short envx;
    unsigned long addr;
    unsigned long loop_addr;
    long a_mode;
    long s_mode;
    long r_mode;
    unsigned short ar;
    unsigned short dr;
    unsigned short sr;
    unsigned short rr;
    unsigned short sl;
    unsigned short adsr1;
    unsigned short adsr2;
} SpuVoiceAttr;

typedef struct {
    unsigned long mask;
    long mode;
    SpuVolume depth;
    long delay;
    long feedback;
} SpuReverbAttr;

typedef struct {
    short cd_left[SPU_DECODEDDATA_SIZE];
    short cd_right[SPU_DECODEDDATA_SIZE];
    short voice1[SPU_DECODEDDATA_SIZE];
    short voice3[SPU_DECODEDDATA_SIZE];
} SpuDecodedData;

typedef struct {
    SpuVolume volume;
    long reverb;
    long mix;
} SpuExtAttr;

typedef struct {
    unsigned long mask;
    SpuVolume mvol;
    SpuVolume mvolmode;
    SpuVolume mvolx;
    SpuExtAttr cd;
    SpuExtAttr ext;
} SpuCommonAttr;

typedef struct {
    unsigned long mask;
    unsigned long queueing;
} SpuEnv;

typedef struct {
    char status;
    char pad1;
    char pad2;
    char pad3;
    long last_size;
    unsigned long buf_addr;
    unsigned long data_addr;
} SpuStVoiceAttr;

typedef struct {
    long size;
    long low_priority;
    SpuStVoiceAttr voice[24];
} SpuStEnv;

typedef void (*SpuIRQCallbackProc)(void);
typedef void (*SpuTransferCallbackProc)(void);
typedef void (*SpuStCallbackProc)(unsigned long, long);

extern void SpuInit(void);
extern void SpuInitHot(void);
extern unsigned long SpuSetCore(unsigned long core);
extern unsigned long SpuGetCore(void);
extern void SpuSetReverbEndAddr(unsigned long eea);
extern unsigned long SpuGetReverbEndAddr(void);
extern void SpuStart(void);
extern void SpuQuit(void);
extern long SpuSetMute(long on_off);
extern long SpuGetMute(void);
extern void SpuSetEnv(SpuEnv *env);
extern long SpuSetNoiseClock(long n_clock);
extern long SpuGetNoiseClock(void);
extern unsigned long SpuSetNoiseVoice(long on_off, unsigned long voice_bit);
extern unsigned long SpuGetNoiseVoice(void);
extern long SpuSetReverb(long on_off);
extern long SpuGetReverb(void);
extern long SpuSetReverbModeParam(SpuReverbAttr *attr);
extern void SpuGetReverbModeParam(SpuReverbAttr *attr);
extern void SpuSetReverbModeDepth(short depth_left, short depth_right);
extern long SpuReserveReverbWorkArea(long on_off);
extern long SpuIsReverbWorkAreaReserved(long on_off);
extern unsigned long SpuSetReverbVoice(long on_off, unsigned long voice_bit);
extern unsigned long SpuGetReverbVoice(void);
extern long SpuClearReverbWorkArea(long mode);
extern unsigned long SpuWrite(unsigned char *addr, unsigned long size);
extern unsigned long SpuAutoDMAWrite(unsigned char *addr, unsigned long size, unsigned long mode, ...);
extern long SpuAutoDMAStop(void);
extern long SpuAutoDMAGetStatus(void);
extern void SpuSetAutoDMAAttr(short vol_l, short vol_r, short dry_on, short effect_on);
extern void SpuSetSerialInAttr(short dry_on, short effect_on);
extern unsigned long SpuWrite0(unsigned long size);
extern unsigned long SpuRead(unsigned char *addr, unsigned long size);
extern long SpuSetTransferMode(long mode);
extern long SpuGetTransferMode(void);
extern unsigned long SpuSetTransferStartAddr(unsigned long addr);
extern unsigned long SpuGetTransferStartAddr(void);
extern unsigned long SpuWritePartly(unsigned char *addr, unsigned long size);
extern long SpuIsTransferCompleted(long flag);
extern SpuTransferCallbackProc SpuSetTransferCallback(SpuTransferCallbackProc func);
extern SpuTransferCallbackProc SpuAutoDMASetCallback(SpuTransferCallbackProc func);
extern long SpuReadDecodedData(SpuDecodedData *d_data, long flag);
extern long SpuSetIRQ(long on_off);
extern long SpuGetIRQ(void);
extern unsigned long SpuSetIRQAddr(unsigned long addr);
extern unsigned long SpuGetIRQAddr(void);
extern unsigned long SpuGetNextAddr(int vNum);
extern SpuIRQCallbackProc SpuSetIRQCallback(SpuIRQCallbackProc func);
extern void SpuSetVoiceAttr(SpuVoiceAttr *arg);
extern void SpuGetVoiceAttr(SpuVoiceAttr *arg);
extern void SpuGetVoicePitch(int vNum, unsigned short *pitch);
extern void SpuSetKey(long on_off, unsigned long voice_bit);
extern void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
extern long SpuGetKeyStatus(unsigned long voice_bit);
extern void SpuGetAllKeysStatus(char *status);
extern long SpuRGetAllKeysStatus(long min_, long max_, char *status);
extern unsigned long SpuFlush(unsigned long ev);
extern unsigned long SpuSetPitchLFOVoice(long on_off, unsigned long voice_bit);
extern unsigned long SpuGetPitchLFOVoice(void);
extern void SpuSetCommonAttr(SpuCommonAttr *attr);
extern void SpuGetCommonAttr(SpuCommonAttr *attr);
extern long SpuInitMalloc(long num, char *top);
extern long SpuMalloc(long size);
extern long SpuMallocWithStartAddr(unsigned long addr, long size);
extern void SpuFree(unsigned long addr);
extern SpuStEnv *SpuStInit(long size);
extern long SpuStQuit(void);
extern long SpuStGetStatus(void);
extern unsigned long SpuStGetVoiceStatus(void);
extern long SpuStTransfer(long flag, unsigned long voice_bit);
extern SpuStCallbackProc SpuStSetPreparationFinishedCallback(SpuStCallbackProc func);
extern SpuStCallbackProc SpuStSetTransferFinishedCallback(SpuStCallbackProc func);
extern SpuStCallbackProc SpuStSetStreamFinishedCallback(SpuStCallbackProc func);
extern unsigned long SpuStSetCore(unsigned long core);
extern void SpuSetDigitalOut(int mode);
#define SpuSetDegitalOut(x) SpuSetDigitalOut(x)

#endif /* IOP_LIBSPU2_H */
