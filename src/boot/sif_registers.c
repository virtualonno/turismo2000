#include "sif_internal.h"

unsigned int sceSifSetSreg(int index, unsigned int value)
{
    return gSifSregs[index] = value;
}

struct SifCmdState *sceSifGetDataTable(void)
{
    return &gSifCmdState;
}
