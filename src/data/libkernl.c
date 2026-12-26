/* The version tag of libkernl and its variables.
 * Section: .data (0x002A1430..0x002A1460, 48 bytes)
 */

extern char _end[];
extern void serialPutchar(int ch);

char gLibkernlVersion[16] __attribute__((aligned(8))) = "PsIIlibkernl144";
int gConsoleReady = 0;
char *gHeapBreak = _end;
int gConsoleLineLength = 0;
void (*gConsolePutChar)(int ch) = serialPutchar;
int gSifRpcReady = 0;
int gFileRpcReady = 0;
int gIopHeapRpcState = -1;
int gLoadFileRpcState = -1;
