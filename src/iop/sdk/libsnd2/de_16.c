#include "libsnd2_internal.h"

void _SsSetNrpnVabAttr16(short vab_id, short prog, short tone, VagAtr vag_atr,
                         short fn_idx, unsigned char data)
{
    SsUtSetReverbDepth(data, data);
}
