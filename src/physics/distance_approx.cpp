/* Cheap component-weighted distance estimates used by collision and proximity code. */
#include "fixed_point.h"

#define ABS_COMPONENTS_2D(x, y) \
    do { \
        if ((x) < 0) \
            (x) = -(x); \
        if ((y) < 0) \
            (y) = -(y); \
    } while (0)

#define ORDER_COMPONENTS_3D(x, y, z) \
    do { \
        if ((x) < 0) \
            (x) = -(x); \
        if ((y) < 0) \
            (y) = -(y); \
        if ((z) < 0) \
            (z) = -(z); \
        if ((x) < (y)) { \
            int less = (x); \
            (x) = (y); \
            (y) = less; \
        } \
        if ((x) < (z)) { \
            int less = (x); \
            (x) = (z); \
            (z) = less; \
        } \
    } while (0)

/* Estimate a planar distance from absolute components without a square root. */
extern "C" int approximateDistance2D(int dx, int dy)
{
    int x = dx, y = dy;

    ABS_COMPONENTS_2D(x, y);
    int smaller = x < y ? x : y;
    return x + y - (smaller >> 1);
}

/* Estimate a 3D distance by ordering absolute components and weighting the two smaller ones. */
extern "C" int approximateDistance3D(int x, int y, int z)
{
    ORDER_COMPONENTS_3D(x, y, z);
    return x + ((y + z) >> 2);
}
