#include "iop/loadcore.h"
#include "sd_internal.h"

MODULE_ID("Sound_Device_Library", 0x0104);

int start(void)
{
    if (RegisterLibraryEntries(&_exp_libsd) != 0)
        return NO_RESIDENT_END;
    return RESIDENT_END;
}
