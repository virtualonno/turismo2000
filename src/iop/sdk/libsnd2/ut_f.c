#include "libsnd2_internal.h"

void SsUtFlush(void)
{
    if (_snd_ev_flag == 1) {
        return;
    }
    _snd_ev_flag = 1;
    _SsVmFlush();
    _snd_ev_flag = 0;
}
