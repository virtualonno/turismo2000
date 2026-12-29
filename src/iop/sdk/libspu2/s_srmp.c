#include "iop/kernel.h"
#include "iop/libspu2.h"

typedef struct {
    unsigned long mask;
    unsigned short regs[32];
} SpuReverbReg;

extern volatile unsigned short *_spu_RXX;
extern unsigned long _spu_core;
extern unsigned long _spu_rev_offsetaddr;
extern SpuReverbAttr _spu_rev_attr;
extern unsigned long _spu_rev_workareasize[SPU_REV_MODE_MAX];
extern SpuReverbReg _spu_rev_param[SPU_REV_MODE_MAX];
extern void _spu_setReverbAttr(SpuReverbReg *attr);
extern void _spu_FsetRXX(long offset, unsigned long val, long flag);

static void _memcpy(unsigned char *dst, unsigned char *src, unsigned long size)
{
    while (size--) {
        *dst++ = *src++;
    }
}

long SpuSetReverbModeParam(SpuReverbAttr *attr)
{
    SpuReverbReg r_param;
    long clear_wa;
    long mode_set;
    long delay_set;
    long fb_set;
    long rev_on;
    unsigned long mask;
    unsigned long all;
    unsigned short tmp;

    rev_on = 0;
    mode_set = 0;
    delay_set = 0;
    clear_wa = 0;
    fb_set = 0;
    mask = attr->mask;
    all = (mask == 0);
    r_param.mask = 0;

    if (all || (mask & SPU_REV_MODE)) {
        long mode = attr->mode;
        unsigned long end_addr;
        unsigned long wa_size;

        if (mode & SPU_REV_MODE_CLEAR_WA) {
            mode &= ~SPU_REV_MODE_CLEAR_WA;
            clear_wa = 1;
        }
        if (mode < 0 || mode >= SPU_REV_MODE_MAX) {
            return -1;
        }
        mode_set = 1;
        _spu_rev_attr.mode = mode;
        end_addr = SpuGetReverbEndAddr();
        wa_size = (_spu_rev_workareasize[mode] << 3) - 2;
        _spu_rev_offsetaddr = end_addr - wa_size;
        printf("_spu_rev_offsetaddr %x\n", (unsigned int)_spu_rev_offsetaddr);
        _memcpy((unsigned char *)&r_param, (unsigned char *)&_spu_rev_param[_spu_rev_attr.mode], sizeof(SpuReverbReg));
        switch (_spu_rev_attr.mode) {
        case SPU_REV_MODE_ECHO:
            _spu_rev_attr.feedback = 127;
            _spu_rev_attr.delay = 127;
            break;
        case SPU_REV_MODE_DELAY:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 127;
            break;
        default:
            _spu_rev_attr.feedback = 0;
            _spu_rev_attr.delay = 0;
            break;
        }
    }

    if (all || (mask & SPU_REV_DELAYTIME)) {
        if (_spu_rev_attr.mode <= SPU_REV_MODE_DELAY) {
            if (_spu_rev_attr.mode >= SPU_REV_MODE_ECHO) {
                long delay;
                long d_l;
                long d_r;

                delay_set = 1;
                if (!mode_set) {
                    _memcpy((unsigned char *)&r_param, (unsigned char *)&_spu_rev_param[_spu_rev_attr.mode], sizeof(SpuReverbReg));
                    r_param.mask = 0x0c011c00;
                }
                delay = attr->delay;
                d_l = (delay << 13) / 127;
                d_r = (delay << 12) / 127;
                _spu_rev_attr.delay = delay;
                r_param.regs[10] = d_l - r_param.regs[0];
                r_param.regs[11] = d_r - r_param.regs[1];
                r_param.regs[12] = r_param.regs[13] + d_r;
                r_param.regs[16] = r_param.regs[17] + d_r;
                r_param.regs[26] = r_param.regs[28] + d_r;
                r_param.regs[27] = r_param.regs[29] + d_r;
            }
        }
    }

    if (all || (mask & SPU_REV_FEEDBACK)) {
        if (_spu_rev_attr.mode <= SPU_REV_MODE_DELAY) {
            if (_spu_rev_attr.mode >= SPU_REV_MODE_ECHO) {
                long fb;

                fb_set = 1;
                if (!mode_set) {
                    if (!delay_set) {
                        _memcpy((unsigned char *)&r_param, (unsigned char *)&_spu_rev_param[_spu_rev_attr.mode], sizeof(SpuReverbReg));
                        r_param.mask = 0x80;
                    } else {
                        r_param.mask |= 0x80;
                    }
                }
                fb = attr->feedback;
                r_param.regs[7] = (fb * 0x8100) / 127;
                _spu_rev_attr.feedback = fb;
            }
        }
    }

    if (mode_set) {
        rev_on = (_spu_RXX[(_spu_core << 9) + 0xcd] >> 7) & 1;
        if (rev_on) {
            tmp = _spu_RXX[(_spu_core << 9) + 0xcd];
            _spu_RXX[(_spu_core << 9) + 0xcd] = tmp & ~0x80;
        }
    }

    if (!mode_set) {
        if (all || (mask & SPU_REV_DEPTHL)) {
            _spu_RXX[_spu_core * 20 + 0x3b2] = attr->depth.left;
            _spu_rev_attr.depth.left = attr->depth.left;
        }
        if (all || (mask & SPU_REV_DEPTHR)) {
            _spu_RXX[_spu_core * 20 + 0x3b3] = attr->depth.right;
            _spu_rev_attr.depth.right = attr->depth.right;
        }
    } else {
        _spu_RXX[_spu_core * 20 + 0x3b2] = 0;
        _spu_RXX[_spu_core * 20 + 0x3b3] = 0;
        _spu_rev_attr.depth.left = 0;
        _spu_rev_attr.depth.right = 0;
    }

    if (mode_set || delay_set || fb_set) {
        _spu_setReverbAttr(&r_param);
    }
    if (clear_wa) {
        SpuClearReverbWorkArea(_spu_rev_attr.mode);
    }
    if (mode_set) {
        _spu_FsetRXX(368, _spu_rev_offsetaddr, 1);
        if (rev_on) {
            tmp = _spu_RXX[(_spu_core << 9) + 0xcd];
            _spu_RXX[(_spu_core << 9) + 0xcd] = tmp | 0x80;
        }
    }

    return 0;
}
