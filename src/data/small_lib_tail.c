/* Callbacks of the clients of the IOP sound driver and of cdstream.irx.
 * Section: .sdata (0x002B2F00..0x002B2F28, 40 bytes)
 */

struct SoundCallbacks {
    void (*spu2EndFunction)(void *);
    void (*spu2Event1Callback)(int, int);
    void (*spu2Event2Callback)(int);
    void (*spu2Event3Callback)(int, int);
    void (*spu2Event4Callback)(void);
    void (*spu2Event5Callback)(void);
    void (*spu2Event6Callback)(void);
    void (*cdStreamEndFunction)(void *);
    unsigned int cdStreamRpcMode;
    void (*cdStreamCallback)(void);
};

struct SoundCallbacks g_soundCallbacks __attribute__((section(".sdata"), aligned(8))) = { 0 };

__asm__(".globl g_spu2EndFunction\ng_spu2EndFunction = g_soundCallbacks + 0\n");
__asm__(".globl g_spu2Event1Callback\ng_spu2Event1Callback = g_soundCallbacks + 4\n");
__asm__(".globl g_spu2Event2Callback\ng_spu2Event2Callback = g_soundCallbacks + 8\n");
__asm__(".globl g_spu2Event3Callback\ng_spu2Event3Callback = g_soundCallbacks + 12\n");
__asm__(".globl g_spu2Event4Callback\ng_spu2Event4Callback = g_soundCallbacks + 16\n");
__asm__(".globl g_spu2Event5Callback\ng_spu2Event5Callback = g_soundCallbacks + 20\n");
__asm__(".globl g_spu2Event6Callback\ng_spu2Event6Callback = g_soundCallbacks + 24\n");
__asm__(".globl g_cdStreamEndFunction\ng_cdStreamEndFunction = g_soundCallbacks + 28\n");
__asm__(".globl g_cdStreamRpcMode\ng_cdStreamRpcMode = g_soundCallbacks + 32\n");
__asm__(".globl g_cdStreamCallback\ng_cdStreamCallback = g_soundCallbacks + 36\n");
