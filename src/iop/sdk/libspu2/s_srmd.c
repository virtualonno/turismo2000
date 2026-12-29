#include "libspu2_internal.h"

void SpuSetReverbModeDepth(short depth_left, short depth_right)
{
    _spu_RXX[0x3b2 + _spu_core * 20] = depth_left;
    _spu_RXX[0x3b3 + _spu_core * 20] = depth_right;
    _spu_rev_attr.depth.left = depth_left;
    _spu_rev_attr.depth.right = depth_right;
}
