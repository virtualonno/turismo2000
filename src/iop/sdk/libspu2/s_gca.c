#include "libspu2_internal.h"

void SpuGetCommonAttr(SpuCommonAttr *attr)
{
    unsigned short val_l;
    unsigned short val_r;
    short mode_l;
    short mode_r;
    unsigned long vl;
    unsigned long vr;

    mode_l = 0;
    mode_r = 0;
    val_l = _spu_RXX[_spu_core * 20 + 0x3b0];
    val_r = _spu_RXX[_spu_core * 20 + 0x3b1];

    if (val_l & 0x8000) {
        switch (val_l & 0xf000) {
        case 0x8000:
            mode_l = SPU_VOICE_LINEARIncN;
            break;
        case 0x9000:
            mode_l = SPU_VOICE_LINEARIncR;
            break;
        case 0xa000:
            mode_l = SPU_VOICE_LINEARDecN;
            break;
        case 0xb000:
            mode_l = SPU_VOICE_LINEARDecR;
            break;
        case 0xc000:
            mode_l = SPU_VOICE_EXPIncN;
            break;
        case 0xd000:
            mode_l = SPU_VOICE_EXPIncR;
            break;
        case 0xe000:
        case 0xf000:
            mode_l = SPU_VOICE_EXPDec;
            break;
        }
        val_l &= 0x0fff;
    } else {
        mode_l = SPU_VOICE_DIRECT;
    }

    if (!(val_r & 0x8000)) {
        mode_r = SPU_VOICE_DIRECT;
    } else {
        switch (val_r & 0xf000) {
        case 0x8000:
            mode_r = SPU_VOICE_LINEARIncN;
            break;
        case 0x9000:
            mode_r = SPU_VOICE_LINEARIncR;
            break;
        case 0xa000:
            mode_r = SPU_VOICE_LINEARDecN;
            break;
        case 0xb000:
            mode_r = SPU_VOICE_LINEARDecR;
            break;
        case 0xc000:
            mode_r = SPU_VOICE_EXPIncN;
            break;
        case 0xd000:
            mode_r = SPU_VOICE_EXPIncR;
            break;
        case 0xe000:
        case 0xf000:
            mode_r = SPU_VOICE_EXPDec;
            break;
        }
        val_r &= 0x0fff;
    }

    vl = val_l;
    if (vl >= 0x4000) {
        unsigned long sub = 0x8000;
        attr->mvol.left = vl - sub;
    } else {
        attr->mvol.left = val_l;
    }
    vr = val_r;
    if (vr >= 0x4000) {
        unsigned long sub = 0x8000;
        attr->mvol.right = vr - sub;
    } else {
        attr->mvol.right = val_r;
    }

    attr->mvolmode.left = mode_l;
    attr->mvolmode.right = mode_r;
    attr->mvolx.left = _spu_RXX[_spu_core * 20 + 0x3cc];
    attr->mvolx.right = _spu_RXX[_spu_core * 20 + 0x3cd];

    attr->cd.volume.left = _spu_RXX[_spu_core * 20 + 0x3c8];
    attr->cd.volume.right = _spu_RXX[_spu_core * 20 + 0x3c9];
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x4) {
        attr->cd.reverb = SPU_ON;
    } else {
        attr->cd.reverb = SPU_OFF;
    }
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x1) {
        attr->cd.mix = SPU_ON;
    } else {
        attr->cd.mix = SPU_OFF;
    }

    attr->ext.volume.left = _spu_RXX[_spu_core * 20 + 0x3ca];
    attr->ext.volume.right = _spu_RXX[_spu_core * 20 + 0x3cb];
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x8) {
        attr->ext.reverb = SPU_ON;
    } else {
        attr->ext.reverb = SPU_OFF;
    }
    if (_spu_RXX[(_spu_core << 9) + 0xcd] & 0x2) {
        attr->ext.mix = SPU_ON;
    } else {
        attr->ext.mix = SPU_OFF;
    }
}
