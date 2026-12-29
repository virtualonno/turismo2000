#ifndef LIBSPU2_INTERNAL_H
#define LIBSPU2_INTERNAL_H

#include "iop/kernel.h"
#include "iop/libspu2.h"

#define SPU2_CORE_MAX 2

typedef struct {
    unsigned long addr;
    unsigned long size;
} SPU_MALLOC;

typedef struct {
    unsigned short attr_mask;
    unsigned short work_area_mask;
    unsigned short regs[32];
} SpuReverbPreset;

/* Global SPU2 state defined across libspu2 / common_storage */
extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_tsa[SPU2_CORE_MAX];
extern long _spu_transMode;
extern long _spu_addrMode;
extern long _spu_inTransfer;
extern SpuTransferCallbackProc _spu_transferCallback;
extern SpuTransferCallbackProc _spu_AutoDMACallback;
extern SpuIRQCallbackProc _spu_IRQCallback;

extern unsigned long _spu_eea[SPU2_CORE_MAX];
extern unsigned long _spu_core;
extern long SpuCommonError;
extern short gDMADeliverEvent;

extern long _spu_EVdma;
extern unsigned long _spu_keystat[SPU2_CORE_MAX];
extern long _spu_trans_mode;
extern long _spu_rev_flag;
extern long _spu_rev_reserve_wa;
extern unsigned long _spu_rev_offsetaddr;
extern SpuReverbAttr _spu_rev_attr;
extern unsigned long _spu_RQvoice;
extern unsigned long _spu_RQmask;
extern unsigned short _spu_voice_centerNote[2][24];
extern unsigned long _spu_env;
extern long _spu_isCalled;
extern SpuIRQCallbackProc _spu_irq_callback;

extern unsigned long _spu_AllocBlockNum;
extern unsigned long _spu_AllocLastNum;
extern unsigned char *_spu_memList;
extern unsigned char _spu_zerobuf[1024];

extern unsigned long _spu_rev_workareasize[SPU_REV_MODE_MAX];
extern SpuReverbPreset _spu_rev_param[SPU_REV_MODE_MAX];

extern unsigned long _spu_RQ[5];

/* Internal libspu2 functions */
extern void _spu2_config_iop(void);
extern void _spu2_config_initialize(void);
extern void _spu2_config_initialize_typically(void);
extern void _spu2_config_initialize_hot(void);
extern void _spu2_config_before_compatible(void);

extern void _spu_init(long hot);
extern void _SpuInit(long hot);
extern void _SpuCallback(SpuIRQCallbackProc func);
extern void _SpuDataCallback(void (*func)(void));
extern void _SpuAutoDMACallback(void (*func)(void));
extern long _SpuDefaultCallback(void *arg);
extern void SpuStopFreeRun(void);

extern void _spu_FsetRXX(long offset, unsigned long val, long flag);
extern unsigned long _spu_FsetRXXa(long offset, unsigned long val);
extern void _spu_MGFsetRXX2(long offset, unsigned long val);
extern unsigned long _spu_MGFgetRXX2(long offset);
extern void _spu_FsetPCR(long flag);
extern void _spu_FsetDelayW(long flag);
extern void _spu_FsetDelayR(long flag);
extern void _spu_Fw1ts(void);
extern void _spu_FwriteByIO(unsigned char *addr, unsigned long size);
extern void _spu_FiDMA(void);
extern void _spu_FiAutoDMA(void);
extern long _spu_Fr_(unsigned char *addr, unsigned long size);
extern long _spu_t(long mode, ...);

extern void _spu_setInTransfer(long mode);
extern long _spu_getInTransfer(void);
extern long _spu_setReverbAttr(SpuReverbAttr *attr);
extern long _spu_gcSPU(void);
extern long _SpuIsInAllocateArea(unsigned long addr);
extern long _SpuIsInAllocateArea_(unsigned long addr);
extern unsigned long _SpuSetAnyVoice(long on_off, unsigned long voice_bit,
                                     int reg_lo, int reg_hi);
extern unsigned long _SpuGetAnyVoice(int reg_lo, int reg_hi);
extern unsigned short _spu_note2pitch(unsigned short center_note, unsigned short center_fine,
                                      unsigned short note, unsigned short fine);
extern unsigned short _spu_pitch2note(unsigned short center_note, unsigned short center_fine,
                                      unsigned short pitch);

#endif /* LIBSPU2_INTERNAL_H */
