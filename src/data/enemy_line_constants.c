/* The two names of course lines that are too long for small data, and the message at the
 * loading of the lines. The type names are copies left by the common headers.
 * Section: .rodata (0x002AA7E8..0x002AA870, 136 bytes)
 */

struct EnemyLineConstants {
    char controlDevicePortName1[24];
    char unitArenaName[24];
    char controlDevicePortName2[24];
    char standardName[16];
    char emergencyName[16];
    char initializingMessage[32];
};

const struct EnemyLineConstants g_enemyLineConstants
    __attribute__((section(".rodata"), aligned(8))) = {
    "17ControlDevicePort",
    "t9UnitArena1Ui64",
    "17ControlDevicePort",
    "STANDARD",
    "EMERGENCY",
    "Initializing Enemy Line....\n"
};

__asm__(".globl g_standardLineName\ng_standardLineName = g_enemyLineConstants + 72\n");
__asm__(".globl g_emergencyLineName\ng_emergencyLineName = g_enemyLineConstants + 88\n");
