#include "literals.h"
#include "texture_pool.h"
#include "app_display.h"
#include "pglu.h"

extern TexFile g_texPoolTexture;
extern const float g_texPoolOpacityScales[];

UTexPool::UTexPool()
{
    reset();
    load(0);
}

UTexPool::~UTexPool()
{
}

void UTexPool::reset()
{
    activeHead = -1;
    freeHead = 0;
    for (int i = 0; i < ENTRY_COUNT - 1; ++i)
        entries[i].next = i + 1;
    entries[ENTRY_COUNT - 1].next = -1;
    addCount = 0;
}

void UTexPool::load(int)
{
    texture = &g_texPoolTexture;
    pgluMapTexFile(texture);
}

void UTexPool::add(int direction, float x, float y, float z, float opacity)
{
    if (opacity < g_litLowestSmokeOpacity)
        return;
    int index = freeHead;
    if (index < 0)
        return;
    int variant = ++addCount & VARIANT_MASK;
    Entry *entry = &entries[index];
    freeHead = entry->next;
    entry->next = activeHead;
    activeHead = index;
    entry->color = 0x7083b3;
    entry->flags = variant;
    opacity *= g_texPoolOpacityScales[variant];
    entry->scale = g_litSmokeStartScale;
    entry->opacity = opacity;
    if (direction == 1)
        entry->flags |= POSITIVE_ANGLES;
    entry->angle = addCount & 255;
    entry->x = x;
    entry->y = y;
    entry->z = z;
}

extern const float g_texPoolSpinScales[];

void UTexPool::update()
{
    int prev = -1;
    int next;
    for (int i = activeHead; i >= 0; i = next) {
        Entry *entry = &entries[i];
        next = entry->next;
        float step = entry->flags & POSITIVE_ANGLES ? 1.9f : -1.9f;
        step *= g_texPoolSpinScales[entry->flags & VARIANT_MASK];
        entry->scale += 0.05f;
        entry->opacity -= 0.01f;
        entry->y += 0.018f;
        entry->angle += step;
        if (entry->angle > 360.0f)
            entry->angle -= 360.0f;
        if (entry->angle < 0.0f)
            entry->angle += 360.0f;
        if (entry->opacity <= 0.04f) {
            if (prev >= 0)
                entries[prev].next = entry->next;
            else
                activeHead = entry->next;
            entry->next = freeHead;
            freeHead = i;
        } else {
            prev = i;
        }
    }
}

extern float g_texPoolQuadVertices[], g_texPoolQuadUV[];

void UTexPool::draw()
{
    g_appDisplay.transientTextures.upload(texture);
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    pglDepthMask(0);
    pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
    pgluFlushRegisters();
    for (int i = activeHead; i >= 0; ) {
        Entry *entry = &entries[i];
        pgluSetTextureRegisters(&texture->textures[i & 3]);
        pglTexParameter(PGL_TEXTURE_HAS_ALPHA, 1);
        pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
        unsigned int *colors = (unsigned int *)pglAllocatePacket(1);
        pglPushMatrix();
        pgluTranslate(entry->x, entry->y, entry->z);
        pgluResetBasis();
        pgluRotateZ(entry->angle);
        pgluScale(entry->scale, entry->scale, entry->scale);
        colors[3] = colors[2] = colors[1] = colors[0] =
            entry->color | ((unsigned int)(int)(entry->opacity * 255.0f) << 24);
        pglTriangleStrip(g_texPoolQuadVertices, 0, colors, g_texPoolQuadUV, 4);
        pglPopMatrix();
        i = entry->next;
    }
    pglDisable(PGL_BLEND);
    pglDepthMask(1);
}
