#include "app_display.h"
#include "c_library.h"
#include "ee_scalar.h"
#include "game_font.h"
#include "volume.h"

extern "C" void rebaseFontFile(FontFile *file)
{
    int delta = (char *)file - file->base;
    file->base = (char *)file;
    RELOCATE(file->texture, delta);
    pgluMapTexFile(file->texture);
    for (int i = 0; i < FONT_SIZE_COUNT; ++i)
        RELOCATE(file->glyphs[i], delta);
}

extern "C" GameFont *constructGameFont(GameFont *font)
{
    font->file = 0;
    return font;
}

extern "C" void loadGameFont(GameFont *font)
{
    FontFile *&file = font->file;
    file = (FontFile *)loadVolumeFile("font.dat", 0, 0);
    rebaseFontFile(file);
    font->textureBase =
        g_appDisplay.allocateTextureMemory(file->texture->blockCount << 6, 0xf8000);
    pgluRemapTextures(file->texture, font->textureBase);
    file->texture = file->texture;
    pgluUploadTextures(file->texture->images);
    font->select(1);
}

extern "C" void freeGameFont(GameFont *font)
{
    free(font->file);
    g_appDisplay.freeTextureMemory(font->textureBase);
}

extern "C" void constructGameFontInstance(void)
{
    constructGameFont(&g_gameFont);
}
