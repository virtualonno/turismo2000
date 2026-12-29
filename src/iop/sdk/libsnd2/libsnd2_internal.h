#ifndef LIBSND2_INTERNAL_H
#define LIBSND2_INTERNAL_H

#include "iop/kernel.h"
#include "iop/libspu2.h"
#include "iop/libsnd2.h"

#define SEQ_MAX_ACC   32
#define SEQ_MAX_TRK   16
#define VAB_MAX       16
#define VOICE_MAX     24

typedef struct SeqStruct {
    unsigned char *read_pos;            /* 0x00 */
    unsigned char *loop_pos;            /* 0x04 */
    unsigned char *next_sep_pos;        /* 0x08 */
    unsigned char *loop_start_pos;      /* 0x0c */
    unsigned char *play_pos;            /* 0x10 */
    unsigned char running_status;       /* 0x14 */
    unsigned char channel;              /* 0x15 */
    unsigned char is_rpn;               /* 0x16 */
    unsigned char fn_idx;               /* 0x17 */
    unsigned char rpn_msb;              /* 0x18 */
    unsigned char rpn_lsb;              /* 0x19 */
    unsigned char nrpn_msb;             /* 0x1a */
    unsigned char nrpn_lsb;             /* 0x1b */
    unsigned char active_prog;          /* 0x1c */
    unsigned char nrpn_prog;            /* 0x1d */
    unsigned char nrpn_active;          /* 0x1e */
    unsigned char nrpn_vab;             /* 0x1f */
    unsigned char nrpn_init;            /* 0x20 */
    unsigned char loop_flag;            /* 0x21 */
    unsigned char play_mode_byte;       /* 0x22 */
    unsigned char loop_count_byte;      /* 0x23 */
    unsigned char rhythm_n;             /* 0x24 */
    unsigned char rhythm_d;             /* 0x25 */
    unsigned char vab_id;               /* 0x26 */
    unsigned char panpot[16];           /* 0x27 */
    unsigned char programs[16];         /* 0x37 */
    unsigned char pad_47;               /* 0x47 */
    short next_seq;                     /* 0x48 */
    short next_sep;                     /* 0x4a */
    short vol_l_orig;                   /* 0x4c */
    short vol_r_orig;                   /* 0x4e */
    short resolution_of_quarter_note;   /* 0x50 */
    short l_count;                      /* 0x52 */
    short voll;                         /* 0x54 */
    short volr;                         /* 0x56 */
    short voll_save;                    /* 0x58 */
    short volr_save;                    /* 0x5a */
    short vol_target;                   /* 0x5c */
    short vol_cur;                      /* 0x5e */
    short vol[16];                      /* 0x60 */
    short crescendo_time;               /* 0x80 */
    short crescendo_step;               /* 0x82 */
    long delta_value;                   /* 0x84 */
    unsigned long channel_mute;         /* 0x88 */
    long tempo;                         /* 0x8c */
    long next_delta;                    /* 0x90 */
    long tempo_orig;                    /* 0x94 */
    unsigned long flags;                /* 0x98 */
    long tempo_delta;                   /* 0x9c */
    long tempo_acc;                     /* 0xa0 */
    long tempo_time;                    /* 0xa4 */
    long tempo_count;                   /* 0xa8 */
    long tempo_target;                  /* 0xac */
} SeqStruct; /* 0xb0 = 176 bytes */

typedef struct SndVoice {
    short vagIdx;                       /* 0x00 */
    short vabId;                        /* 0x02 */
    unsigned short pitch;               /* 0x04 */
    short note;                         /* 0x06 */
    short tone;                         /* 0x08 */
    char pan;                           /* 0x0a */
    char pad0b;                         /* 0x0b */
    short vol;                          /* 0x0c */
    short pad0e;                        /* 0x0e */
    short seq_sep_no;                   /* 0x10 */
    short fake_program;                 /* 0x12 */
    short prog;                         /* 0x14 */
    short priority;                     /* 0x16 */
    short auto_vol_start;               /* 0x18 */
    short auto_vol_end;                 /* 0x1a */
    unsigned char auto_vol_active;      /* 0x1c */
    unsigned char b_auto_vol;           /* 0x1d */
    short auto_vol_dt1;                 /* 0x1e */
    short auto_vol_dt2;                 /* 0x20 */
    short auto_vol_cnt;                 /* 0x22 */
    short auto_vol_step;                /* 0x24 */
    short auto_pan_start;               /* 0x26 */
    short auto_pan_end;                 /* 0x28 */
    short auto_pan_dt1;                 /* 0x2a */
    short auto_pan_dt2;                 /* 0x2c */
    short auto_pan_cnt;                 /* 0x2e */
    short auto_pan_step;                /* 0x30 */
    short voll;                         /* 0x32 */
    short volr;                         /* 0x34 */
    short key_stat;                     /* 0x36 */
} SndVoice; /* 0x38 = 56 bytes */

typedef struct SvmCur {
    unsigned char field_00;             /* 0x00 */
    unsigned char field_01;             /* 0x01 */
    unsigned char field_02;             /* 0x02 */
    unsigned char field_03;             /* 0x03 */
    unsigned char field_04;             /* 0x04 */
    unsigned char field_05;             /* 0x05 */
    unsigned char field_06;             /* 0x06 */
    unsigned char field_07;             /* 0x07 */
    unsigned char field_08;             /* 0x08 */
    unsigned char field_09;             /* 0x09 */
    unsigned short field_0a;            /* 0x0a */
    unsigned short field_0c;            /* 0x0c */
    unsigned short field_0e;            /* 0x0e */
    unsigned short field_10;            /* 0x10 */
    unsigned short field_12;            /* 0x12 */
    unsigned short field_14;            /* 0x14 */
    unsigned short field_16;            /* 0x16 */
    unsigned short field_18;            /* 0x18 */
} SvmCur; /* 0x1a = 26 bytes */

typedef union SvmRegBuf {
    unsigned short raw[368];
    struct {
        unsigned short vol_l;
        unsigned short vol_r;
        unsigned short pitch;
        unsigned short addr;
        unsigned short adsr1;
        unsigned short adsr2;
        unsigned short envx;
        unsigned short loop_addr;
    } voice[24];
} SvmRegBuf; /* 736 bytes */

typedef struct SeqTickEnv {
    long tick_mode;
    long manual_tick;
    void (*tick_callback)(void);
    void (*vsync_callback)(void);
    unsigned char vsync_tick;
    unsigned char alarm_tick;
    unsigned char vsync_count;
    unsigned char pad;
} SeqTickEnv; /* 20 bytes */

/* Global libsnd2 state */
extern unsigned long _snd_vmask;
extern short gPitchCorrect;
extern SeqTickEnv _snd_seq_tick_env;

extern SsMarkCallbackProc _SsMarkCallback[SEQ_MAX_ACC][SEQ_MAX_TRK];
extern long VBLANK_MINUS;
extern unsigned long _snd_openflag;
extern unsigned long _snd_ev_flag;
extern SeqStruct *_ss_score[SEQ_MAX_ACC];
extern short _snd_seq_s_max;
extern short _snd_seq_t_max;

extern unsigned short _svm_onos2;
extern unsigned short _svm_okon2;
extern long _autovol;
extern long _svm_envx_ptr;
extern unsigned short _svm_okof2;
extern unsigned short _svm_orev1;
extern unsigned short _svm_onos1;
extern unsigned short _svm_okon1;
extern unsigned short _svm_okof1;
extern long _autopan;
extern unsigned short _svm_orev2;

extern SndVoice _svm_voice[VOICE_MAX];
extern unsigned short _svm_envx_hist[32];
extern unsigned char _svm_sreg_dirty[VOICE_MAX];
extern SvmRegBuf _svm_sreg_buf;

extern VabHdr *_svm_vh;
extern short _svm_stereo_mono;
extern ProgAtr *_svm_pg;
extern short _svm_damper;
extern unsigned char _svm_auto_kof_mode;
extern short kMaxPrograms;
extern unsigned long *_svm_vg;
extern VagAtr *_svm_tn;
extern long _svm_vab_not_send_size;
extern char _SsVmMaxVoice;
extern short _svm_vab_count;

extern unsigned long _svm_vab_total[VAB_MAX];
extern SpuReverbAttr _svm_rattr;
extern unsigned long _svm_vab_start[VAB_MAX];
extern ProgAtr *_svm_vab_pg[VAB_MAX];
extern VabHdr *_svm_vab_vh[VAB_MAX];
extern VagAtr *_svm_vab_tn[VAB_MAX];
extern unsigned char _svm_vab_used[VAB_MAX];
extern SvmCur _svm_cur;
extern unsigned short gVabOffet[VAB_MAX];

/* Internal libsnd2 functions */
extern void _SsInit(void);
extern void _SsVmInit(char voice_count);
extern void _SsVmFlush(void);
extern long _SsReadDeltaValue(short seq_access_num, short seq_num);
extern void _SsSndSetAccele(short sep_no, short seq_no, long tempo, long v_time);
extern void _SsSndSetCres(short sep_no, short seq_no, short vol, long v_time);
extern void _SsSndSetDecres(short sep_no, short seq_no, short vol, long v_time);
extern void _SsSndSetPauseMode(short sep_no, short seq_no);
extern void _SsSndSetReplayMode(short sep_no, short seq_no);
extern void _SsSndSetRit(short sep_no, short seq_no, long tempo, long v_time);
extern void _SsSndSetStopMode(short sep_no, short seq_no);
extern void _SsSndSetVolData(short sep_no, short seq_no, short vol, long v_time);
extern void _SsSndPlay(short sep_no, short seq_no);
extern void _SsSndPause(short sep_no, short seq_no);
extern void _SsSndReplay(short sep_no, short seq_no);
extern void _SsSndStop(short sep_no, short seq_no);
extern void _SsSndNextSep(short sep_no, short seq_no);
extern void _SsSndCrescendo(short sep_no, short seq_no);
extern void _SsSndDecrescendo(short sep_no, short seq_no);
extern void _SsSndTempo(short sep_no, short seq_no);
extern void _SsSeqPlay(short sep_no, short seq_no);
extern void _SsSeqGetEof(short sep_no, short seq_no);
extern int _SsGetSeqData(short sep_no, short seq_no);
extern void _SsInitSoundSep(short sep_no, short seq_num, short vab_id, unsigned char *addr);
extern int _SsInitSoundSeq(short seq_no, short vab_id, unsigned char *addr);
extern void _SsClose(short sep_no);
extern void _SsUtResolveADSR(unsigned short adsr1, unsigned short adsr2, unsigned short *regs);
extern void _SsUtBuildADSR(unsigned short *regs, unsigned short *adsr1, unsigned short *adsr2);

extern short _SsVmAlloc(unsigned char voice_count);
extern void _SsVmDoAllocate(void);
extern void _SsVmDamperOff(void);
extern void _SsVmDamperOn(void);
extern short _SsVmKeyOn(short seq_sep_no, short vab_id, short prog, short note, short voll, short volr);
extern short _SsVmKeyOff(short seq_sep_no, short vab_id, short prog, short note);
extern short _SsVmSeKeyOn(short vab_id, short prog, unsigned short note, short pitch, unsigned short voll, unsigned short volr);
extern short _SsVmSeKeyOff(short vab_id, short prog, unsigned short note, short pitch);
extern void _SsVmKeyOffNow(void);
extern void _SsVmKeyOnNow(short voice, short pitch);
extern short _SsVmPitchBend(short seq_sep_no, int vab_id, int prog, short pitch);
extern short _SsVmSetProgVol(short vab_id, short prog, unsigned char mvol);
extern short _SsVmGetProgVol(short vab_id, short prog);
extern short _SsVmSetProgPan(short vab_id, short prog, unsigned char mpan);
extern short _SsVmGetProgPan(short vab_id, short prog);
extern void _SsVmSetSeqVol(short seq_sep_no, unsigned short voll, unsigned short volr);
extern void _SsVmGetSeqVol(short seq_sep_no, short *voll, short *volr);
extern short _SsVmGetSeqLVol(short seq_sep_no);
extern short _SsVmGetSeqRVol(short seq_sep_no);
extern void _SsVmSeqKeyOff(short seq_sep_no);
extern void _SsVmSetVol(short seq_sep_no, short vab_id, short prog, short voll, short volr);
extern short _SsVmVSetUp(short vab_id, short prog);
extern unsigned short _SsVmNote2Pitch(short center_note, short center_fine, short note, short fine);
extern short _SsVabOpenHeadWithMode(unsigned char *addr, short vabid, short mode, unsigned long sbaddr);

#endif /* LIBSND2_INTERNAL_H */
