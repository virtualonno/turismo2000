/* The functions that draw a menu drawable, indexed by its shape.
 * Section: .data (0x00269E48..0x00269E60, 24 bytes)
 */
#include "vtable.h"

extern char drawRectangle__Q29gt2k_menu8Drawable[];
extern char drawImage__Q29gt2k_menu8Drawable[];
extern char drawNothing__Q29gt2k_menu8Drawable[];

struct VtableEntry g_menuShapeDrawers[3] __attribute__((aligned(8))) = {
    MEMBER_FUNCTION(drawRectangle__Q29gt2k_menu8Drawable),
    MEMBER_FUNCTION(drawImage__Q29gt2k_menu8Drawable),
    MEMBER_FUNCTION(drawNothing__Q29gt2k_menu8Drawable)
};
