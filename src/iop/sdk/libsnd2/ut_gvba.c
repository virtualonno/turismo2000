#include "libsnd2_internal.h"

unsigned long SsUtGetVBaddrInSB(short vabId)
{
    if (vabId < 0 || vabId > 16) {
        return (unsigned long)-1;
    }
    if (_svm_vab_used[vabId] != 1) {
        return (unsigned long)-1;
    }
    return _svm_vab_start[vabId];
}
