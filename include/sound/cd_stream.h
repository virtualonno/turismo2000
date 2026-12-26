#ifndef CD_STREAM_H
#define CD_STREAM_H

/* Client of cdstream.irx, the IOP module that plays the race music from the disc.
   The commands are named after how the game uses them. */

enum CdStreamCommand {
    CD_STREAM_RESET = 0x1000,
    CD_STREAM_SET_OUTPUT_VOLUME = 0x1004,
    CD_STREAM_SET_VOLUME = 0x1005,
    CD_STREAM_SET_BUFFER_SIZE = 0x1006,
    CD_STREAM_OPEN = 0x1009,
    CD_STREAM_PLAY = 0x1010,
    CD_STREAM_STOP = 0x1011,
    CD_STREAM_START_CALLBACKS = 0x2000,
    CD_STREAM_SET_CALLBACK = 0x2001
};

#ifdef __cplusplus
extern "C" {
#endif

extern void (*g_cdStreamCallback)(void);

int initializeCdStream(int callbackPriority);
void setCdStreamNoWait(unsigned int enabled);
int isCdStreamBusy(void);
int resetCdStream(unsigned int mode);
int setCdStreamBufferSize(unsigned int size);
int setCdStreamOutputVolume(unsigned int output, unsigned int left, unsigned int right);
int setCdStreamVolume(unsigned int stream, unsigned int left, unsigned int right);
int openCdStream(unsigned int size, unsigned int sector);
int playCdStream(unsigned int stream);
int stopCdStream(unsigned int stream);
int sendCdStreamCommand1012(unsigned int argument);
void setCdStreamCallback(void (*function)(void));

/* What the three numbers mean depends on the command. Returns the first word of the
   module's answer. */
int callCdStream(unsigned int command, unsigned int first, unsigned int second,
                 unsigned int third);

#ifdef __cplusplus
}
#endif
#endif
