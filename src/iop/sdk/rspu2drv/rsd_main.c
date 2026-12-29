#include "iop/kernel.h"
#include "iop/sif.h"

ModuleInfo Module = { "rspu2_driver", 0x0101 };
static char __ps2_libinfo__[] __attribute__((unused)) = "PsIIrspu2drv14";

#define BASE_priority 32

extern int sce_spu2_loop(void);
extern volatile int gStThid;

int start(void)
{
    BootParam *bp;
    struct ThreadParam param;
    int th;

    FlushDcache();

    bp = QueryBootParam(KEY_IOPbootparam);
    if (bp != NULL && (bp->eword[0] & IBP_no_iop_service) != 0) {
        printf(" No rspu2 driver \n");
        return 1;
    }

    CpuEnableIntr();

    printf("rspu2 driver module version 1.2.0 (C)SCEI\n");

    param.attr = TH_C;
    param.entry = sce_spu2_loop;
    param.initPriority = BASE_priority + 2;
    param.stackSize = 0x800;
    param.option = 0;
    th = CreateThread(&param);
    if (th > 0) {
        StartThread(th, 0);
        printf(" Exit rsd_main_main \n");
        return 0;
    } else {
        return 1;
    }
}
