#include "libsnd2_internal.h"

void _SsSetNrpnVabAttr10(short vab_id, short prog, short tone, VagAtr vag_atr,
                         short fn_idx, unsigned char data)
{
    unsigned short adsr[9];

    SsUtGetVagAtr(vab_id, prog, tone, &vag_atr);
    _SsUtResolveADSR(vag_atr.adsr1, vag_atr.adsr2, adsr);
    adsr[7] = 0;
    adsr[4] = data;
    _SsUtBuildADSR(adsr, &vag_atr.adsr1, &vag_atr.adsr2);
    SsUtSetVagAtr(vab_id, prog, tone, &vag_atr);
}
