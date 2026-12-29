#include "libsnd2_internal.h"

void _SsSetNrpnVabAttr12(short vab_id, short prog, short tone, VagAtr vag_atr,
                         short fn_idx, unsigned char data)
{
    unsigned short adsr[9];

    SsUtGetVagAtr(vab_id, prog, tone, &vag_atr);
    if (data >= 1 && data <= 63) {
        adsr[8] = 0;
    } else if (data >= 64 && data <= 127) {
        adsr[8] = 1;
    }
    _SsUtBuildADSR(adsr, &vag_atr.adsr1, &vag_atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vag_atr);
}
