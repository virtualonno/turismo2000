#include "libsnd2_internal.h"

void _SsSetNrpnVabAttr1(short vab_id, short prog, short tone, VagAtr vag_atr,
                        short fn_idx, unsigned char data)
{
    SsUtGetVagAtr(vab_id, prog, tone, &vag_atr);
    vag_atr.mode = data;
    SsUtSetVagAtr(vab_id, prog, tone, &vag_atr);
    if (data == 0) {
        SsUtReverbOff();
    } else if (data == 4) {
        SsUtReverbOn();
    }
}
