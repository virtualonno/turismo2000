#define _svm_voice _svm_voice_hdr
#include "libsnd2_internal.h"
#undef _svm_voice

typedef struct SndVoiceState {
    short vagIdx;
    short age;
    unsigned short pitch;
    unsigned short envx;
    short vol;
    char pan;
    char pad0b;
    short channel;
    short note;
    short seq_sep_no;
    short fake_program;
    short prog;
    short tone;
    short vabId;
    short priority;
    unsigned char auto_vol_active;
    char voice_stat;
    short auto_vol_dt1;
    short auto_vol_dt2;
    short auto_vol_cnt;
    short auto_vol_step;
    short auto_pan_start;
    short auto_pan_end;
    short auto_pan_dt1;
    short auto_pan_dt2;
    short auto_pan_cnt;
    short auto_pan_step;
    short voll;
    short volr;
    short key_stat;
} SndVoiceState;

extern SndVoiceState _svm_voice[VOICE_MAX];

char SsBlockVoiceAllocation(void)
{
    if (_snd_ev_flag == 1) {
        return -1;
    }
    _snd_ev_flag = 1;
    return 1;
}

char SsUnBlockVoiceAllocation(void)
{
    if (_snd_ev_flag == 0) {
        return -1;
    }
    _snd_ev_flag = 0;
    return 1;
}

long SsAllocateVoices(unsigned char voices, unsigned char priority)
{
    unsigned char i;
    unsigned char j;
    unsigned char best_used;
    unsigned char best_free;
    unsigned short min_prior;
    unsigned short min_envx;
    unsigned short max_age;
    long mask;

    mask = 0;
    for (j = 0; j < voices; j++) {
        min_envx = 0xffff;
        min_prior = priority;
        max_age = 0;
        best_used = 99;
        best_free = 99;
        for (i = 0; i < _SsVmMaxVoice; i++) {
            if (((1 << i) & mask) != 0) {
                continue;
            }
            if (_svm_voice[i].voice_stat == 0 && _svm_voice[i].envx == 0) {
                best_free = i;
                break;
            }
            if (_svm_voice[i].priority < min_prior) {
                min_prior = _svm_voice[i].priority;
                min_envx = _svm_voice[i].envx;
                max_age = _svm_voice[i].age;
                best_used = i;
            } else if (_svm_voice[i].priority == min_prior) {
                if (_svm_voice[i].envx < min_envx) {
                    min_envx = _svm_voice[i].envx;
                    max_age = _svm_voice[i].age;
                    best_used = i;
                } else if (_svm_voice[i].envx == min_envx) {
                    if (_svm_voice[i].age > max_age) {
                        max_age = _svm_voice[i].age;
                        best_used = i;
                    }
                }
            }
        }
        if (best_free == 99) {
            if (best_used == 99) {
                return -1;
            }
            mask |= (1 << best_used);
        } else {
            mask |= (1 << best_free);
        }
    }

    j = voices;
    for (i = 0; i < _SsVmMaxVoice; i++) {
        if (((1 << i) & mask) == 0) {
            _svm_voice[i].age += voices;
        } else {
            j--;
            _svm_voice[i].age = j;
            _svm_voice[i].priority = priority;
            _svm_voice[i].auto_vol_dt1 = 0;
            _svm_voice[i].auto_pan_dt1 = 0;
            if (_svm_voice[i].voice_stat == 2) {
                SpuSetNoiseVoice(SPU_OFF, 1 << i);
            }
            _svm_voice[i].voice_stat = 1;
        }
    }

    return mask;
}
