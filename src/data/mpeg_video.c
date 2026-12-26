/* The decoders and the ring of decoded pictures of the movie that plays.
 * Section: .data (0x0029BC28..0x0029BD4C, 292 bytes)
 */
#include "movie_decoder.h"

struct VoBuf g_mpegVoBuf __attribute__((section(".data"), aligned(4))) = { 0 };
struct VideoDec g_mpegVideoDec __attribute__((section(".data"), aligned(8))) = { { 0 } };
AudioDec g_mpegAudioDec __attribute__((section(".data"), aligned(4))) = { 0 };

__asm__(".globl g_mpegViBuf\ng_mpegViBuf = g_mpegVideoDec + 72\n");
