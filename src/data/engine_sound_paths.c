/* Engine audio and exhaust sound bank paths for each car.
 * Section: .rodata (0x002A1628..0x002A1718, 240 bytes)
 */

#include "sound_driver.h"

const struct EngineSoundPaths kEngineSoundPaths __attribute__((section(".rodata"), aligned(8))) = {
    {
        { "sound/21201.es", "sound/21201_n0.es" },
        { "sound/21506.es", "sound/21506_n0.es" },
        { "sound/21509.es", "sound/21509_n0.es" },
        { "sound/21706.es", "sound/21706_n0.es" },
        { "sound/21609.es", "sound/21609_n0.es" },
        { "sound/10021.es", "sound/10021_n0.es" }
    }
};
