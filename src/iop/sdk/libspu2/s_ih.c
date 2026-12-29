#include "libspu2_internal.h"

void SpuInitHot(void)
{
    _spu2_config_initialize();
    _SpuInit(1);
    _spu2_config_initialize_hot();
}
