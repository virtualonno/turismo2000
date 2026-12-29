#include "libsnd2_internal.h"

extern int printf(const char *fmt, ...);

void SsQueueKeyOn(long voices)
{
    char i;

    for (i = 0; i < _SsVmMaxVoice; i++) {
        if ((1 << i) & voices) {
            if (i < 16) {
                _svm_okon1 |= 1 << i;
                _svm_okof1 &= ~(1 << i);
            } else {
                _svm_okon2 |= 1 << (i - 16);
                _svm_okof2 &= ~(1 << (i - 16));
            }
        }
    }
}

void SsQueueReverb(long voices, long reverb)
{
    char i;

    for (i = 0; i < 24; i++) {
        if ((1 << i) & voices) {
            if (i < 16) {
                if ((1 << i) & reverb) {
                    _svm_orev1 |= 1 << i;
                } else {
                    _svm_orev1 &= ~(1 << i);
                }
            } else {
                if ((1 << i) & reverb) {
                    _svm_orev2 |= 1 << (i - 16);
                } else {
                    _svm_orev2 &= ~(1 << (i - 16));
                }
            }
        }
    }
}

void SsQueueRegisters(long voice, SndRegisterAttr *sra)
{
    short reg;
    int all;

    reg = voice * 8;
    all = (sra->mask == 0);
    printf("SsQueueRegisters \n");

    if ((sra->mask & SND_VOLL) || all) {
        _svm_sreg_buf.raw[(short)(voice * 8)] = sra->volume.left & 0x7fff;
        _svm_sreg_dirty[voice] |= 0x01;
    }
    if ((sra->mask & SND_VOLR) || all) {
        _svm_sreg_buf.raw[reg + 1] = sra->volume.right & 0x7fff;
        _svm_sreg_dirty[voice] |= 0x02;
    }
    if ((sra->mask & SND_ADSR1) || all) {
        _svm_sreg_buf.raw[reg + 3] = sra->adsr1;
        _svm_sreg_dirty[voice] |= 0x10;
    }
    if ((sra->mask & SND_ADSR2) || all) {
        _svm_sreg_buf.raw[reg + 4] = sra->adsr2;
        _svm_sreg_dirty[voice] |= 0x20;
    }
    if ((sra->mask & SND_PITCH) || all) {
        _svm_sreg_buf.raw[reg + 2] = sra->pitch;
        _svm_sreg_dirty[voice] |= 0x04;
    }
    if ((sra->mask & SND_ADDR) || all) {
        _svm_sreg_buf.raw[reg + 224] = sra->addr;
        _svm_sreg_dirty[voice] |= 0x08;
    }
}

short SsGetActualProgFromProg(short vabId, short prog)
{
    if (vabId < 0 || vabId > 16 || prog < 0 || prog > kMaxPrograms) {
        return -1;
    }
    return (short)_svm_vab_pg[vabId][prog].reserved1;
}

void SsSetVoiceSettings(long voice, SndVoiceStats *svs)
{
    _svm_voice[voice].vagIdx = svs->vagId;
    _svm_voice[voice].pitch = svs->pitch;
    _svm_voice[voice].tone = svs->vol;
    _svm_voice[voice].pan = svs->pan;
    _svm_voice[voice].pad0e = svs->note;
    _svm_voice[voice].seq_sep_no = 33;
    _svm_voice[voice].fake_program = svs->prog_actual;
    _svm_voice[voice].prog = svs->prog_num;
    _svm_voice[voice].priority = svs->tone;
    _svm_voice[voice].auto_vol_start = svs->vabId;
    _svm_voice[voice].key_stat = svs->vol;
}

short SsVoiceCheck(long voice, long vabId, short note)
{
    if (voice >= 0 && voice < 24) {
        if (_svm_voice[voice].auto_vol_start == (vabId >> 8) &&
            _svm_voice[voice].prog == (vabId & 0xff) &&
            _svm_voice[voice].pad0e == note) {
            return 0;
        }
        return -1;
    }
    return -1;
}
