/* The registration of the exception frame tables that collect2 adds to the link, with the
 * names collect2 gives it.
 * Compiled with -O1 -G8 -fno-omit-frame-pointer. */

#include "tconfig.h"
#include <stddef.h>
#include "frame.h"

extern void *frame_table[];
extern char __main[];
const void *g_mainReference = __main;
static struct object g_frameTableObject __attribute__((aligned(8)));

/* Registers collect2's merged DWARF2 frame_table at startup. */
void reg_frame(void)
{
    void (*reg)(void *, struct object *) = __register_frame_info_table;
    reg(frame_table, &g_frameTableObject);
}

/* Deregisters collect2's merged DWARF2 frame_table at teardown. */
void dereg_frame(void)
{
    void *(*dereg)(void *) = __deregister_frame_info;
    dereg(frame_table);
}
