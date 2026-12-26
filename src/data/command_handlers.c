/* The functions that carry out the commands of the menu scripts, indexed by opcode.
 * Section: .data (0x0026AA90..0x0026AB50, 192 bytes)
 */
#include "vtable.h"

#define HANDLER(member) \
    member##__Q29gt2k_menu11ScriptTrackPC17MenuScriptCommandPQ29gt2k_menu8Drawable

extern char
    HANDLER(next)[], HANDLER(jump)[], HANDLER(repeat)[], HANDLER(restart)[], HANDLER(wait)[],
    HANDLER(finish)[], HANDLER(setRect)[], HANDLER(moveBy)[], HANDLER(moveTo)[],
    HANDLER(scaleBy)[], HANDLER(scaleTo)[], HANDLER(skip)[], HANDLER(setColor)[],
    HANDLER(setVertexColor)[], HANDLER(stepColor)[], HANDLER(stepVertexColors)[],
    HANDLER(fadeToColor)[], HANDLER(setShrink)[], HANDLER(stepShrink)[], HANDLER(setStep)[],
    HANDLER(stepStep)[], HANDLER(setParams)[], HANDLER(stepParams)[], HANDLER(call)[];

struct VtableEntry g_menuScriptHandlers[24] __attribute__((section(".data"), aligned(8))) = {
    MEMBER_FUNCTION(HANDLER(next)),
    MEMBER_FUNCTION(HANDLER(jump)),
    MEMBER_FUNCTION(HANDLER(repeat)),
    MEMBER_FUNCTION(HANDLER(restart)),
    MEMBER_FUNCTION(HANDLER(wait)),
    MEMBER_FUNCTION(HANDLER(finish)),
    MEMBER_FUNCTION(HANDLER(setRect)),
    MEMBER_FUNCTION(HANDLER(moveBy)),
    MEMBER_FUNCTION(HANDLER(moveTo)),
    MEMBER_FUNCTION(HANDLER(scaleBy)),
    MEMBER_FUNCTION(HANDLER(scaleTo)),
    MEMBER_FUNCTION(HANDLER(skip)),
    MEMBER_FUNCTION(HANDLER(setColor)),
    MEMBER_FUNCTION(HANDLER(setVertexColor)),
    MEMBER_FUNCTION(HANDLER(stepColor)),
    MEMBER_FUNCTION(HANDLER(stepVertexColors)),
    MEMBER_FUNCTION(HANDLER(fadeToColor)),
    MEMBER_FUNCTION(HANDLER(setShrink)),
    MEMBER_FUNCTION(HANDLER(stepShrink)),
    MEMBER_FUNCTION(HANDLER(setStep)),
    MEMBER_FUNCTION(HANDLER(stepStep)),
    MEMBER_FUNCTION(HANDLER(setParams)),
    MEMBER_FUNCTION(HANDLER(stepParams)),
    MEMBER_FUNCTION(HANDLER(call))
};
