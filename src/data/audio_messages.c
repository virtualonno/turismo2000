/* Texts of audiodec.c. The long one is a single string of the original, one line for each field
 * of the header of the sound data.
 * Section: .rodata (0x002AC3C8..0x002AC630, 616 bytes)
 */

typedef struct AudioDecMessages {
    char audioInfoBanner[56];
    char audioHeaderInfoFormat[320];
    char audioDataInfoFormat[56];
    char audioPresetOkMessage[16];
    char audioPresetNgMessage[16];
    char audioDecStartEnterMessage[24];
    char audioDecStartExitFormat[40];
    char audioStatePlayFormat[32];
    char illegalDmaAddressMessage[32];
    char audioStatePlayShortFormat[24];
} AudioDecMessages;

const AudioDecMessages g_audioDecMessages __attribute__((section(".rodata"), aligned(8))) = {
    "-------- audio information --------------------\n",
    "[%c%c%c%c]\n"
    "header size:                            %d\n"
    "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
    "sampling rate:                          %dHz\n"
    "channels:                               %d\n"
    "interleave size:                        %d\n"
    "interleave start block address:         %d\n"
    "interleave end block address:           %d\n",
    "[%c%c%c%c]\ndata size:                              %d\n",
    "preset OK\n",
    "preset NG\n",
    "===>audioDecStart\n",
    "<===audioDecStart 0x%08x + %dbyte\n",
    "au_state_play: %08x %08x %d\n",
    "WARNING: illegal DMA address\n",
    "au_state_play:%d %d %d\n"
};

__asm__(".globl kMsgAudioInfoBanner\nkMsgAudioInfoBanner = g_audioDecMessages + 0\n");
__asm__(".globl kFmtAudioHeaderInfo\nkFmtAudioHeaderInfo = g_audioDecMessages + 56\n");
__asm__(".globl kFmtAudioDataInfo\nkFmtAudioDataInfo = g_audioDecMessages + 376\n");
__asm__(".globl kMsgAudioPresetOk\nkMsgAudioPresetOk = g_audioDecMessages + 432\n");
__asm__(".globl kMsgAudioPresetNg\nkMsgAudioPresetNg = g_audioDecMessages + 448\n");
__asm__(".globl kMsgAudioDecStartEnter\nkMsgAudioDecStartEnter = g_audioDecMessages + 464\n");
__asm__(".globl kFmtAudioDecStartExit\nkFmtAudioDecStartExit = g_audioDecMessages + 488\n");
__asm__(".globl kFmtAudioStatePlay\nkFmtAudioStatePlay = g_audioDecMessages + 528\n");
__asm__(".globl kMsgIllegalDmaAddress\nkMsgIllegalDmaAddress = g_audioDecMessages + 560\n");
__asm__(".globl kFmtAudioStatePlayShort\nkFmtAudioStatePlayShort = g_audioDecMessages + 592\n");
