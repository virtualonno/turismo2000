#define _SsVabOpenHeadWithMode _SsVabOpenHeadWithMode_hdr
#define gVabOffet gVabOffet_hdr
#include "libsnd2_internal.h"
#undef _SsVabOpenHeadWithMode
#undef gVabOffet

extern short gVabOffet[VAB_MAX];
extern long _spu_getInTransfer(void);
extern void _spu_setInTransfer(long mode);

static unsigned long VsGetAddr(unsigned long size, unsigned long sbaddr, short vabid);
short _SsVabOpenHeadWithMode(unsigned char *addr, short vabid,
                             unsigned long (*get_addr)(unsigned long, unsigned long, short),
                             unsigned long sbaddr);

short SsVabOpenHeadSticky(unsigned char *addr, short vabid, unsigned long sbaddr)
{
    return _SsVabOpenHeadWithMode(addr, vabid, VsGetAddr, sbaddr);
}

short SsVabFakeHead(unsigned char *addr, short vabid, unsigned long sbaddr)
{
    return _SsVabOpenHeadWithMode(addr, vabid, VsGetAddr, sbaddr);
}

static unsigned long VsGetAddr(unsigned long size, unsigned long sbaddr, short vabid)
{
    return sbaddr;
}

short _SsVabOpenHeadWithMode(unsigned char *addr, short vabid,
                             unsigned long (*get_addr)(unsigned long, unsigned long, short),
                             unsigned long sbaddr)
{
    unsigned long vag_sizes[256];
    VabHdr *vh;
    ProgAtr *pg;
    unsigned char *ptr;
    unsigned long total;
    unsigned long form;
    unsigned long spu_addr;
    unsigned char vs;
    short id;
    int i;

    id = 16;
    if (_spu_getInTransfer() == 1) {
        return -1;
    }

    _spu_setInTransfer(1);
    if (vabid >= 16) {
        _spu_setInTransfer(0);
        return -1;
    }

    if (vabid == -1) {
        for (i = 0; i < 16; i++) {
            if (_svm_vab_used[i] == 0) {
                _svm_vab_used[i] = 1;
                id = i;
                _svm_vab_count++;
                break;
            }
        }
    } else if (_svm_vab_used[vabid] == 0) {
        _svm_vab_used[vabid] = 1;
        id = vabid;
        _svm_vab_count++;
    }

    if (id >= 16) {
        _spu_setInTransfer(0);
        return -1;
    }

    ptr = addr;
    _svm_vab_vh[id] = (VabHdr *)ptr;
    ptr += sizeof(VabHdr);
    vh = (VabHdr *)addr;
    _svm_vab_not_send_size = 0;
    form = vh->form;
    if ((form >> 8) != 0x564142) {
        _svm_vab_used[id] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }

    if ((form & 0xff) == 0x70 && vh->ver >= 5) {
        kMaxPrograms = 128;
    } else {
        kMaxPrograms = 64;
    }

    if (vh->ps > kMaxPrograms) {
        _svm_vab_used[id] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }

    _svm_vab_pg[id] = (ProgAtr *)ptr;
    pg = (ProgAtr *)ptr;
    ptr += kMaxPrograms * sizeof(ProgAtr);

    total = 0;
    for (i = 0; i < kMaxPrograms; i++) {
        pg[i].reserved1 = total;
        if (pg[i].tones != 0) {
            total++;
        }
    }

    total = 0;
    _svm_vab_tn[id] = (VagAtr *)ptr;
    ptr += vh->ps * 16 * sizeof(VagAtr);
    vs = vh->vs;

    for (i = 0; i < 256; i++) {
        if (i <= vs) {
            unsigned long vag_size = *(unsigned short *)ptr;
            if (vh->ver >= 5) {
                vag_sizes[i] = vag_size << 3;
            } else {
                vag_sizes[i] = vag_size << 2;
            }
            total += vag_sizes[i];
        }
        ptr += 2;
    }

    total = (total + 63) & ~63;
    spu_addr = get_addr(total, sbaddr, id);
    if (spu_addr == (unsigned long)-1) {
        return -1;
    }

    if (spu_addr > 0xfffff) {
        gVabOffet[id] = 1;
    } else {
        gVabOffet[id] = 0;
    }

    if (spu_addr + total > 0x1faff0) {
        _svm_vab_used[id] = 0;
        _spu_setInTransfer(0);
        _svm_vab_count--;
        return -1;
    }

    _svm_vab_start[id] = spu_addr;
    total = 0;
    for (i = 0; i <= vs; i++) {
        total += vag_sizes[i];
        if ((i & 1) == 0) {
            ((unsigned short *)&pg[i / 2].reserved2)[0] = (spu_addr + total) >> 4;
        } else {
            ((unsigned short *)&pg[i / 2].reserved2)[1] = (spu_addr + total) >> 4;
        }
    }

    _svm_vab_total[id] = total;
    _svm_vab_used[id] = 2;
    return id;
}
