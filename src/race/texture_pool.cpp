/* Maintains, animates, and renders the fixed-size tire-smoke sprite pool. */
#include "texture_pool.h"
#include "app_display.h"
#include "pglu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;
#include "smoke_texture_data.inc"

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
    texture = (TexFile *)&kSmokeTexture;
    pgluMapTexFile(texture);
}

void UTexPool::add(int direction, float x, float y, float z, float opacity)
{
    static const float kOpacityScales[8] = {
        0.995322f, 0.00440771f, 0.118569f, 0.510142f, 0.0352504f, 0.767226f, 0.276326f, 0.941884f
    };

    if (opacity < 0.498f)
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
    opacity *= kOpacityScales[variant];
    entry->scale = 0.1f;
    entry->opacity = opacity;
    if (direction == 1)
        entry->flags |= POSITIVE_ANGLES;
    entry->angle = addCount & 255;
    entry->x = x;
    entry->y = y;
    entry->z = z;
}

void UTexPool::update()
{
    static const float kSpinScales[8] = {
        0.00661152f, 1.0f, 0.726524f, 0.404117f, 0.99552f, 0.177035f, 0.699705f, 0.0528541f
    };

    int previous = -1;
    int next;
    for (int i = activeHead; i >= 0; i = next) {
        Entry *entry = &entries[i];
        next = entry->next;
        float step = entry->flags & POSITIVE_ANGLES ? 1.9f : -1.9f;
        step *= kSpinScales[entry->flags & VARIANT_MASK];
        entry->scale += 0.05f;
        entry->opacity -= 0.01f;
        entry->y += 0.018f;
        entry->angle += step;
        if (entry->angle > 360.0f)
            entry->angle -= 360.0f;
        if (entry->angle < 0.0f)
            entry->angle += 360.0f;
        if (entry->opacity <= 0.04f) {
            if (previous >= 0)
                entries[previous].next = entry->next;
            else
                activeHead = entry->next;
            entry->next = freeHead;
            freeHead = i;
        } else {
            previous = i;
        }
    }
}

void UTexPool::draw()
{
    static const float kQuadVertices[4][3] = {
        { 1.0f, 1.0f, 0.0f }, { -1.0f, 1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f }, { -1.0f, -1.0f, 0.0f }
    };
    static const float kQuadUV[4][2] = {
        { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }
    };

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
        pglTriangleStrip((float *)kQuadVertices, 0, colors, (float *)kQuadUV, 4);
        pglPopMatrix();
        i = entry->next;
    }
    pglDisable(PGL_BLEND);
    pglDepthMask(1);
}
