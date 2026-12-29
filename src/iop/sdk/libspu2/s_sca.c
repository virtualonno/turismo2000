#include "libspu2_internal.h"

void SpuSetCommonAttr(SpuCommonAttr *attr)
{
    unsigned long mask;
    unsigned long all;
    unsigned short vol_l;
    unsigned short vol_r;
    unsigned short val;
    unsigned short mode;

    vol_l = 0;
    vol_r = 0;
    mask = attr->mask;
    all = (mask == 0);

    if (all || (mask & SPU_COMMON_MVOLL)) {
        if (all || (mask & SPU_COMMON_MVOLMODEL)) {
            switch (attr->mvolmode.left) {
            case SPU_VOICE_LINEARIncN:
                mode = 0x8000;
                break;
            case SPU_VOICE_LINEARIncR:
                mode = 0x9000;
                break;
            case SPU_VOICE_LINEARDecN:
                mode = 0xa000;
                break;
            case SPU_VOICE_LINEARDecR:
                mode = 0xb000;
                break;
            case SPU_VOICE_EXPIncN:
                mode = 0xc000;
                break;
            case SPU_VOICE_EXPIncR:
                mode = 0xd000;
                break;
            case SPU_VOICE_EXPDec:
                mode = 0xe000;
                break;
            case SPU_VOICE_DIRECT:
            default:
                vol_l = attr->mvol.left;
                mode = 0;
                break;
            }
        } else {
            vol_l = attr->mvol.left;
            mode = 0;
        }
        if (mode != 0) {
            if (attr->mvol.left > 127) {
                vol_l = 127;
            } else if (attr->mvol.left < 0) {
                vol_l = 0;
            } else {
                vol_l = attr->mvol.left;
            }
        }
        val = vol_l & 0x7fff;
        _spu_RXX[_spu_core * 20 + 0x3b0] = val | mode;
    }

    if (all || (mask & SPU_COMMON_MVOLR)) {
        if (all || (mask & SPU_COMMON_MVOLMODER)) {
            switch (attr->mvolmode.right) {
            case SPU_VOICE_LINEARIncN:
                mode = 0x8000;
                break;
            case SPU_VOICE_LINEARIncR:
                mode = 0x9000;
                break;
            case SPU_VOICE_LINEARDecN:
                mode = 0xa000;
                break;
            case SPU_VOICE_LINEARDecR:
                mode = 0xb000;
                break;
            case SPU_VOICE_EXPIncN:
                mode = 0xc000;
                break;
            case SPU_VOICE_EXPIncR:
                mode = 0xd000;
                break;
            case SPU_VOICE_EXPDec:
                mode = 0xe000;
                break;
            case SPU_VOICE_DIRECT:
                vol_r = attr->mvol.right;
                mode = 0;
                break;
            default:
                vol_r = attr->mvol.right;
                mode = 0;
                break;
            }
        } else {
            vol_r = attr->mvol.right;
            mode = 0;
        }
        if (mode != 0) {
            if (attr->mvol.right > 127) {
                vol_r = 127;
            } else if (attr->mvol.right < 0) {
                vol_r = 0;
            } else {
                vol_r = attr->mvol.right;
            }
        }
        val = vol_r & 0x7fff;
        _spu_RXX[_spu_core * 20 + 0x3b1] = val | mode;
    }

    if (all || (mask & SPU_COMMON_CDVOLL)) {
        _spu_RXX[_spu_core * 20 + 0x3c8] = attr->cd.volume.left;
    }
    if (all || (mask & SPU_COMMON_CDVOLR)) {
        _spu_RXX[_spu_core * 20 + 0x3c9] = attr->cd.volume.right;
    }
    if (all || (mask & SPU_COMMON_EXTVOLL)) {
        _spu_RXX[_spu_core * 20 + 0x3ca] = attr->ext.volume.left;
    }
    if (all || (mask & SPU_COMMON_EXTVOLR)) {
        _spu_RXX[_spu_core * 20 + 0x3cb] = attr->ext.volume.right;
    }

    if (all || (mask & SPU_COMMON_CDREV)) {
        if (attr->cd.reverb == SPU_OFF) {
            _spu_RXX[(_spu_core << 9) + 0xcd] &= ~0x4;
        } else {
            _spu_RXX[(_spu_core << 9) + 0xcd] |= 0x4;
        }
    }
    if (all || (mask & SPU_COMMON_CDMIX)) {
        if (attr->cd.mix == SPU_OFF) {
            _spu_RXX[(_spu_core << 9) + 0xcd] &= ~0x1;
        } else {
            _spu_RXX[(_spu_core << 9) + 0xcd] |= 0x1;
        }
    }
    if (all || (mask & SPU_COMMON_EXTREV)) {
        if (attr->ext.reverb == SPU_OFF) {
            _spu_RXX[(_spu_core << 9) + 0xcd] &= ~0x8;
        } else {
            _spu_RXX[(_spu_core << 9) + 0xcd] |= 0x8;
        }
    }
    if (all || (mask & SPU_COMMON_EXTMIX)) {
        if (attr->ext.mix == SPU_OFF) {
            _spu_RXX[(_spu_core << 9) + 0xcd] &= ~0x2;
        } else {
            _spu_RXX[(_spu_core << 9) + 0xcd] |= 0x2;
        }
    }
}
