#define _svm_auto_kof_mode _svm_auto_kof_mode_hdr
#include "libsnd2_internal.h"
#undef _svm_auto_kof_mode

extern char _svm_auto_kof_mode;

void SsSetAutoKeyOffMode(short mode)
{
    _svm_auto_kof_mode = mode;
}
