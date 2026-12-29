#include "libsnd2_internal.h"

void _SsSetNrpnVabAttr0(short vab_id, short prog, short tone, VagAtr vag_atr,
                        short fn_idx, unsigned char data)
{
    SsUtGetVagAtr(vab_id, prog, tone, &vag_atr);
    vag_atr.prior = data;
    SsUtSetVagAtr(vab_id, prog, tone, &vag_atr);
}
