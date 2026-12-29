#include "iop/loadcore.h"
#include "iop/stdio.h"
#include "iop/thbase.h"
#include "sdr_i.h"

ModuleInfo Module = { "sdr_driver", 0x0104 };

int start(void)
{
    struct BootMode *bootmode;
    struct ThreadParam param;
    int th;

    FlushDcache();
    bootmode = (struct BootMode *)QueryBootMode(3);
    if (bootmode != NULL && (bootmode->flags & 2) != 0) {
        printf(" No sdr driver \n");
        return NO_RESIDENT_END;
    }

    printf("sdr driver version 1.4.0 (C)SCEI\n");

    param.attr = TH_C;
    param.entry = (void (*)(void *))sce_sdr_loop;
    param.initPriority = 34;
    param.stackSize = 0x800;
    param.option = 0;
    th = CreateThread(&param);
    if (th > 0) {
        StartThread(th, 0);
        printf(" Exit rsd_main \n");
        return RESIDENT_END;
    } else {
        return NO_RESIDENT_END;
    }
}
