#include "libsnd2_internal.h"

short SsUtSetReverbType(short type)
{
    int clear_flag = 0;
    short t = type;

    if (type < 0) {
        clear_flag = 1;
        t = -type;
    }
    if (t >= 0 && t < 10) {
        _svm_rattr.mask = SPU_REV_MODE;
        if (clear_flag) {
            _svm_rattr.mode = (short)(t | SPU_REV_MODE_CLEAR_WA);
        } else {
            _svm_rattr.mode = t;
        }
        if (t == 0) {
            SpuSetReverb(SPU_OFF);
        }
        SpuSetReverbModeParam(&_svm_rattr);
        return t;
    }
    return -1;
}

short SsUtGetReverbType(void)
{
    return _svm_rattr.mode;
}
