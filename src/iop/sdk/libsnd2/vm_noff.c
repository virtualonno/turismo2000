#include "libsnd2_internal.h"

void vmNoiseOff(unsigned char vc)
{
    _svm_voice[vc].b_auto_vol = 0;
    _svm_voice[vc].vagIdx = 0;
    _svm_voice[vc].pitch = 0;
}
