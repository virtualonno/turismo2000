#include "libsnd2_internal.h"

void SsSeqCalledTbyT(void)
{
    int i;
    int j;

    if (_snd_ev_flag == 1) {
        return;
    }

    _snd_ev_flag = 1;
    _SsVmFlush();

    for (i = 0; i < _snd_seq_s_max; i++) {
        if (_snd_openflag & (1 << i)) {
            for (j = 0; j < _snd_seq_t_max; j++) {
                if (_ss_score[i][j].flags & 0x01) {
                    _SsSndPlay(i, j);
                    if (_ss_score[i][j].flags & 0x10) {
                        _SsSndCrescendo(i, j);
                        printf("--- _SsSndCrescendo ---\n");
                    }
                    if (_ss_score[i][j].flags & 0x20) {
                        _SsSndCrescendo(i, j);
                        printf("--- _SsSndCrescendo(DE) ---\n");
                    }
                    if (_ss_score[i][j].flags & 0x40) {
                        _SsSndTempo(i, j);
                        printf("--- _SsSndTempo(ACE) ---\n");
                    }
                    if (_ss_score[i][j].flags & 0x80) {
                        _SsSndTempo(i, j);
                        printf("--- _SsSndTempo(RIT) ---\n");
                    }
                }
                if (_ss_score[i][j].flags & 0x02) {
                    _SsSndPause(i, j);
                    printf("--- _SsSndPause ---\n");
                }
                if (_ss_score[i][j].flags & 0x08) {
                    _SsSndReplay(i, j);
                    printf("--- _SsSndReplay ---\n");
                }
                if (_ss_score[i][j].flags & 0x04) {
                    _SsSndStop(i, j);
                    _ss_score[i][j].flags = 0;
                    printf("--- _SsSndStop ---\n");
                }
            }
        }
    }

    _snd_ev_flag = 0;
}
