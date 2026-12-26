/* The registration of the exception frame tables that collect2 adds to the link, with the
 * names collect2 gives it.
 * Compiled with -O1 -G8 -fno-omit-frame-pointer. */

struct object {
    void *f[6];
};

extern void __register_frame_info_table(void *begin, struct object *ob);
extern void *__deregister_frame_info(void *begin);

extern void *frame_table[];
extern char __main[];
const void *g_mainReference = __main;
static struct object g_frameTableObject __attribute__((aligned(8)));

void reg_frame(void)
{
    void (*reg)(void *, struct object *) = __register_frame_info_table;
    reg(frame_table, &g_frameTableObject);
}

void dereg_frame(void)
{
    void *(*dereg)(void *) = __deregister_frame_info;
    dereg(frame_table);
}
