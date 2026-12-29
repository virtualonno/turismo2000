#define _svm_cur _svm_cur_decl_mismatch
#include "libsnd2_internal.h"
#undef _svm_cur

typedef struct {
    unsigned char field_00;
    char vab_id;
    unsigned char field_02;
    unsigned char field_03;
    unsigned char field_04;
    unsigned char field_05;
    unsigned char field_06;
    char fake_program;
    unsigned char field_08;
    unsigned char field_09;
    unsigned short field_0a;
    char tone;
    unsigned char field_0d;
    unsigned char field_0e;
    char prior;
    unsigned short field_10;
    unsigned short field_12;
    short seq_sep_no;
    short vag_idx;
    short voice;
} SvmCurLocal;

extern SvmCurLocal _svm_cur;

void _SsVmDoAllocate(void)
{
    int i;
    short reg;
    short vc;
    int idx;
    unsigned short adsr2;
    short rr;

    vc = _svm_cur.voice;
    reg = vc << 3;
    _svm_voice[vc].note = 0x7fff;

    for (i = 0; i < 16; i++) {
        ((unsigned long *)_svm_envx_hist)[i] &= ~(1 << _svm_cur.voice);
    }

    if ((_svm_cur.vag_idx & 1) > 0) {
        _svm_sreg_buf.raw[reg + 224] = ((unsigned short *)&_svm_pg[(_svm_cur.vag_idx - 1) / 2].reserved2)[0];
        _svm_sreg_dirty[_svm_cur.voice] |= 0x08;
    } else {
        _svm_sreg_buf.raw[reg + 224] = ((unsigned short *)&_svm_pg[(_svm_cur.vag_idx - 1) / 2].reserved2)[1];
        _svm_sreg_dirty[_svm_cur.voice] |= 0x08;
    }

    _svm_sreg_buf.raw[reg + 226] = gVabOffet[_svm_cur.vab_id];

    idx = _svm_cur.fake_program * 16 + _svm_cur.tone;
    _svm_sreg_buf.raw[reg + 3] = _svm_tn[idx].adsr1;

        adsr2 = _svm_tn[idx].adsr2;
    rr = (adsr2 & 0x1f) + _svm_damper;
    adsr2 &= 0xffe0;
    if (rr >= 32) {
        rr = 31;
    }
    rr |= adsr2;
    _svm_sreg_buf.raw[reg + 4] = rr;
    _svm_sreg_dirty[_svm_cur.voice] |= 0x30;
}
