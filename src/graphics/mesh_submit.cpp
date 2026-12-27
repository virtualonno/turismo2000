/* Mesh relocation and VU0-frustum-culled multi-pass strip submission. */
#include "ee_fpu.h"
#include "ee_vu0.h"
#include "pglu.h"
#include "material_callback.h"
#include "mesh.h"

static unsigned int g_meshReflectionEnabled = 1;
static unsigned int g_meshDepthBiasEnabled = 0;
static unsigned int g_meshSecondPassEnabled = 0;
/* What the clip test reports about a corner: two bits for each axis. */
enum { CLIP_FAR = 16, CLIP_ALL = 63 };

/* A part with a corner that has this flag isn't drawn: CLIP_FAR, or 0 to draw every part. */
static int g_meshRejectClipFlag = 0;

extern "C" void enableMeshReflection(unsigned int enabled)
{
    g_meshReflectionEnabled = enabled;
}

extern "C" void enableMeshDepthBias(unsigned int enabled)
{
    g_meshDepthBiasEnabled = enabled;
}

extern "C" void rejectClippedMeshParts(int enabled)
{
    g_meshRejectClipFlag = enabled ? CLIP_FAR : 0;
}

extern "C" void enableMeshSecondPass(unsigned int enabled)
{
    g_meshSecondPassEnabled = enabled;
}

extern "C" void relocateMeshPart(MeshPart *part, int offset)
{
    if (part->base)
        part->base += offset;
    PgluTstripList **lists = part->lists;
    for (int i = 0; i < MESH_PASS_COUNT; ++i) {
        if (lists[i]) {
            RELOCATE(lists[i], offset);
            pgluMapTstrip(lists[i]);
        }
    }
}

/* Relocates a mesh's parts, strip lists, and material highlight tables in place. */
extern "C" void relocateMesh(Mesh *mesh)
{
    int offset = (int)mesh - (int)mesh->base;
    mesh->base = (unsigned char *)mesh;
    if (mesh->parts) {
        RELOCATE(mesh->parts, offset);
        for (int i = 0; i < mesh->partCount; ++i)
            relocateMeshPart(&mesh->parts[i], offset);
    }
    if (mesh->materials) {
        RELOCATE(mesh->materials, offset);
        for (int i = 0; i < mesh->materialCount; ++i) {
            PgluMaterial *material = &mesh->materials[i];
            if (material->highlightTable)
                RELOCATE(material->highlightTable, offset);
        }
    }
}

static float g_reflectionLightDiffuse[4] = { 0.45f, 0.35f, 0.3f, 1.0f };

/* The visibility pass stores one VU clip code per part. */
#define SET_PART_CLIP(codes, part, planes) \
    do { \
        unsigned char &code = (codes)[part]; \
        code = (planes); \
    } while (0)

#define DRAW_SOLID_PART(part) \
    do { \
        pglAlphaFunc(PGL_GEQUAL, 0.2f); \
        pglEnable(PGL_ALPHA_TEST); \
        pglDisable(PGL_BLEND); \
        pgluCallTstrip((part).lists[MESH_SOLID]); \
    } while (0)

namespace {
struct PartClip {
    static int test(MeshCorner *corner) {
        return vu0ClipCornerSplit(corner->xy, corner->z) & CLIP_ALL;
    }
};

struct MeshClip {
    static int test(MeshCorner *corner) {
        return vu0ClipCornerFused(corner->xy, corner->z) & CLIP_ALL;
    }
};

}

/* Culls and draws one mesh part across its solid, blended, reflection, and overlay strips. */
extern "C" void drawMeshPart(Mesh *mesh, int index)
{
    int common = CLIP_ALL;
    pgluLoadVuTransform();
    vu0Nop();
    MeshCorner *corner = mesh->parts[index].corners;
    for (int i = 0; i < 8; ++i, ++corner) {
        int flags = PartClip::test(corner);
        if (flags & g_meshRejectClipFlag)
            return;
        common &= flags;
    }
    if (common)
        return;
    MaterialCallback::setCurrentBank(mesh->parts[index].bank);
    if (mesh->parts[index].lists[MESH_SOLID]) {
        DRAW_SOLID_PART(mesh->parts[index]);
    }
    pglDepthMask(0);
    pglDisable(PGL_ALPHA_TEST);
    pglEnable(PGL_BLEND);
    if (mesh->parts[index].lists[MESH_BLENDED]) {
        pglBlendFunc(PGL_BLEND_ALPHA, 0.0f);
        pgluCallTstrip(mesh->parts[index].lists[MESH_BLENDED]);
    }
    if (mesh->parts[index].lists[MESH_REFLECTION]) {
        unsigned int fogColor = pglFogColorPacked(0);
        if (g_meshDepthBiasEnabled)
            pglDepthBias(2.0f);
        if (g_meshReflectionEnabled)
            MaterialCallback::selectReflectionTexture();
        pgluCallTstrip(mesh->parts[index].lists[MESH_REFLECTION]);
        if (g_meshDepthBiasEnabled)
            pglDepthBias(0.0f);
        pglFogColorPacked(fogColor);
    }
    if (mesh->parts[index].lists[MESH_OVERLAY]) {
        pglBlendFunc(PGL_BLEND_ALPHA, 0.0f);
        pgluCallTstrip(mesh->parts[index].lists[MESH_OVERLAY]);
    }
    pglDepthMask(1);
    pglDisable(PGL_BLEND);
}

/* Tests every part bounding box with VU0 and submits visible parts by render pass. */
extern "C" void drawMesh(Mesh *mesh)
{
    unsigned char *clip = (unsigned char *)__builtin_alloca(mesh->partCount);
    int i;
    pgluLoadVuTransform();
    vu0Nop();
    for (i = 0; i < mesh->partCount; i++) {
        clip[i] = CLIP_ALL;
        MeshCorner *corner = mesh->parts[i].corners;
        int j = 0;
        do {
            int flags = MeshClip::test(corner);
            int mask = g_meshRejectClipFlag & CLIP_FAR;
            if (mask & flags) {
                SET_PART_CLIP(clip, i, CLIP_FAR);
                break;
            }
            clip[i] &= flags;
            ++corner;
        } while (++j < 8);
    }

    pglAlphaFunc(PGL_GEQUAL, 0.2f);
    pglEnable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    for (i = 0; i < mesh->partCount; i++)
        if (!clip[i] && mesh->parts[i].lists[MESH_SOLID])
            pgluCallTstrip(mesh->parts[i].lists[MESH_SOLID]);
    pglDisable(PGL_ALPHA_TEST);
    if (g_meshSecondPassEnabled) {
        for (i = 0; i < mesh->partCount; i++)
            if (!clip[i] && mesh->parts[i].lists[MESH_SOLID_DETAIL])
                pgluCallTstrip(mesh->parts[i].lists[MESH_SOLID_DETAIL]);
    }
    pglDepthMask(0);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ALPHA, 0.0f);
    for (i = 0; i < mesh->partCount; i++)
        if (!clip[i] && mesh->parts[i].lists[MESH_BLENDED])
            pgluCallTstrip(mesh->parts[i].lists[MESH_BLENDED]);
    if (g_meshDepthBiasEnabled)
        pglDepthBias(2.0f);
    unsigned int fogColor = pglFogColorPacked(0);
    if (g_meshReflectionEnabled)
        MaterialCallback::selectReflectionTexture();
    for (i = 0; i < mesh->partCount; i++)
        if (!clip[i] && mesh->parts[i].lists[MESH_REFLECTION])
            pgluCallTstrip(mesh->parts[i].lists[MESH_REFLECTION]);
    if (g_meshSecondPassEnabled) {
        pglMaterialfv(PGL_FRONT, PGL_DIFFUSE, g_reflectionLightDiffuse);
        pglDisable(PGL_ALPHA_TEST);
        pglShadingMode(PGL_SHADE_SPECULAR);
        pglBlendFunc(PGL_BLEND_ADD_DESTINATION_ALPHA, 1.0f);
        for (i = 0; i < mesh->partCount; i++)
            if (!clip[i] && mesh->parts[i].lists[MESH_REFLECTION_LIGHT])
                pgluCallTstrip(mesh->parts[i].lists[MESH_REFLECTION_LIGHT]);
        pglShadingMode(PGL_SHADE_DIFFUSE);
    }
    pglFogColorPacked(fogColor);
    if (g_meshDepthBiasEnabled)
        pglDepthBias(0.0f);
    for (i = 0; i < mesh->partCount; i++)
        if (!clip[i] && mesh->parts[i].lists[MESH_OVERLAY])
            pgluCallTstrip(mesh->parts[i].lists[MESH_OVERLAY]);
    pglDepthMask(1);
    pglDisable(PGL_BLEND);
}

/* Width of a part's bounding box on the screen, which is 2 wide. */
extern "C" float getMeshPartWidth(Mesh *mesh, int index)
{
    pgluLoadVuTransform();
    vu0Nop();
    MeshCorner *corner = mesh->parts[index].corners;
    float right = -100.0f, left = 100.0f;
    for (int i = 7; i >= 0; --i, ++corner) {
        /* Each 12-byte corner is only word-aligned. Pack XY below Z
           for the transform in vf24..vf27; only projected X is needed. */
        float x = vu0ProjectCornerX(corner->xy, corner->z);
        right = maxFloat(right, x);
        left = minFloat(left, x);
    }
    return right - left;
}
