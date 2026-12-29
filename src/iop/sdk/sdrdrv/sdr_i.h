#ifndef SDRDRV_SDR_I_H
#define SDRDRV_SDR_I_H

#define sce_SDR_DEV  0x80000701
#define sce_SDRST_CB 0x80000704

typedef struct {
    int mode;
    int voice_bit;
    int status;
    int opt;
    int pad[12];
} SdrEECBData;

extern int sce_sdr_loop(void);
extern int sce_sdrcb_loop(void);

extern int _sce_sdrDMA0CallBackProc(void *common);
extern int _sce_sdrDMA1CallBackProc(void *common);
extern int _sce_sdrIRQCallBackProc(void *common);

#endif /* SDRDRV_SDR_I_H */
