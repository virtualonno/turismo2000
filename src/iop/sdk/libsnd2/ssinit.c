#include "libsnd2_internal.h"

SsMarkCallbackProc _SsMarkCallback[SEQ_MAX_ACC][SEQ_MAX_TRK];
_SsFCALL SsFCALL;
long VBLANK_MINUS;
unsigned long _snd_openflag;
unsigned long _snd_ev_flag;
SeqStruct *_ss_score[SEQ_MAX_ACC];
short _snd_seq_s_max;
short _snd_seq_t_max;

unsigned long _snd_vmask = 0;
static char __ps2_libinfo__[] __attribute__((unused)) = "PsIIlibsnd2 14";
static short volume_dat[16] = {
    0x3fff, 0x3fff, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0
};

void _SsInit(void)
{
    int i, j;
    volatile short *p = (volatile short *)0xbf900760;
    for (j = 0; j < 16; j++) {
        *p++ = volume_dat[j];
    }
    _SsVmInit(24);

    for (i = 0; i < 32; i++) {
        for (j = 15; j >= 0; j--) {
            _SsMarkCallback[i][j] = 0;
        }
    }

    VBLANK_MINUS = 60;
    _snd_openflag = 0;
    _snd_ev_flag = 0;
}
