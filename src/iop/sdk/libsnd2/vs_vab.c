#include "libsnd2_internal.h"

extern long _spu_getInTransfer(void);
extern void _spu_setInTransfer(long mode);

void SsVabClose(short vabid)
{
    if (vabid >= 0 && vabid <= 15) {
        switch (_svm_vab_used[vabid]) {
        case 1:
        case 2:
            SpuFree(_svm_vab_start[vabid]);
            _svm_vab_used[vabid] = 0;
            _svm_vab_count--;
            if (_spu_getInTransfer() == 1) {
                _spu_setInTransfer(0);
            }
            break;
        }
    }
}
