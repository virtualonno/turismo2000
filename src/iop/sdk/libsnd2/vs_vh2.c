#define _SsVabOpenHeadWithMode _SsVabOpenHeadWithMode_hdr
#include "libsnd2_internal.h"
#undef _SsVabOpenHeadWithMode

extern void _spu_setInTransfer(long mode);
extern short _SsVabOpenHeadWithMode(unsigned char *addr, short vabid,
                                    unsigned long (*get_addr)(unsigned long, unsigned long, short),
                                    unsigned long sbaddr);

static unsigned long VsGetAddrSpuMalloc(unsigned long size, unsigned long sbaddr, short vabid);

short SsVabOpenHead(unsigned char *addr, short vabid)
{
    return _SsVabOpenHeadWithMode(addr, vabid, VsGetAddrSpuMalloc, 0);
}

static unsigned long VsGetAddrSpuMalloc(unsigned long size, unsigned long sbaddr, short vabid)
{
    unsigned long addr;

    addr = SpuMalloc(size);
    if (addr == (unsigned long)-1) {
        _svm_vab_used[vabid] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }

    return addr;
}
