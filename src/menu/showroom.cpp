/* 3D menu showroom renderer: car body/wheels, lighting, supersampling, and blurred floor reflection. */
#include "background_surface.h"
#include "c_library.h"
#include "car_simulation.h"
#include "control.h"
#include "gt2k_menu.h"
#include "menu_showroom.h"
#include "pglu.h"
#include "volume.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

void MenuShowroom::initialize()
{
    buildCarPhysicsForModel(&physics, 0);
    color = 0;
    brakeLights = 0;

    camera.setAngles(5.0f, 270.0f, 0.0f);
    camera.setPosition(0.0f, 0.0f, 3.5f);
    camera.setFrustum(-320.0f, 320.0f, -224.0f, 224.0f, 0.1f, 1000.0f, 640.0f);
    camera.setSpin(-0.2f);

    antialias = 0;
    blended = 0;
    blendColor[0] = 0.5f;
    blendColor[1] = 0.5f;
    blendColor[2] = 0.5f;
    blendColor[3] = 0.5f;
    blurX = 0.0f;
    blurY = 0.0f;
    blurSamples = 1;
}

void MenuShowroom::loadReflectionImage(const char *path)
{
    reflectionImage = (unsigned short *)loadVolumeFile(path, 0, 0);
}

void MenuShowroom::freeReflectionImage()
{
    free(reflectionImage);
}

void MenuShowroom::updateCamera()
{
    camera.update(&g_idleControl);
}

MenuShowroom g_menuShowroom __attribute__((aligned(8)));
static float g_menuShowroomAmbient[4] = { 0.3f, 0.3f, 0.3f, 1.0f };
static float g_menuShowroomLightColor[4] = { 0.3f, 0.3f, 0.3f, 1.0f };
static float g_menuShowroomKeyLight[4] = { 1.0f, 1.0f, 0.0f, 1.0f };
static float g_menuShowroomFillLight[4] = { -1.0f, 1.0f, 0.0f, 1.0f };
static float g_menuReflectionKeyLight[4] = { 1.0f, -1.0f, 0.0f, 1.0f };
static float g_menuReflectionFillLight[4] = { -1.0f, -1.0f, 0.0f, 1.0f };

void MenuShowroom::applyLights()
{
    if (!mirrored) {
        pglLightModelfv(PGL_LIGHT_MODEL_AMBIENT, g_menuShowroomAmbient);
        pglLightfv(PGL_LIGHT1, PGL_DIFFUSE, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT1, PGL_AMBIENT, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT1, PGL_POSITION, g_menuShowroomKeyLight);
        pglLightfv(PGL_LIGHT2, PGL_DIFFUSE, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT2, PGL_AMBIENT, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT2, PGL_POSITION, g_menuShowroomFillLight);
    } else {
        pglLightModelfv(PGL_LIGHT_MODEL_AMBIENT, g_menuShowroomAmbient);
        pglLightfv(PGL_LIGHT1, PGL_DIFFUSE, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT1, PGL_AMBIENT, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT1, PGL_POSITION, g_menuReflectionKeyLight);
        pglLightfv(PGL_LIGHT2, PGL_DIFFUSE, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT2, PGL_AMBIENT, g_menuShowroomLightColor);
        pglLightfv(PGL_LIGHT2, PGL_POSITION, g_menuReflectionFillLight);
    }
}

void MenuShowroom::drawCar()
{
    const float unit = 1.0f / 4096.0f;
    const float turn = 6.283185307f;

    pglPushMatrix();
    pgluLoadIdentity();
    camera.applyView();
    applyLights();
    pglEnable(PGL_LIGHTING);
    pglEnable(PGL_LIGHT1);
    pglEnable(PGL_LIGHT2);
    pgluTranslate(0.0f, -0.5f, 0.0f);
    if (!mirrored) {
        pglPushMatrix();
        pgluTranslate(0.0f, -0.175f, 0.0f);
        model.drawShadow();
        pglPopMatrix();
    }

    pglPushMatrix();
    if (!mirrored) {
        pglCullFace(PGL_BACK);
    } else {
        pgluTranslate(0.0f, -0.35f, 0.0f);
        pgluScale(1.0f, -1.0f, 1.0f);
        pglCullFace(PGL_FRONT);
    }
    model.drawBody();

    for (int i = 0; i < 4; ++i) {       /* the left ones are even, the rear ones above 1 */
        float radius = physics.transmission.tireRadii[i >> 1] * unit;
        float width = physics.transmission.tireWidths[i >> 1] * unit;
        pglPushMatrix();

        int x = (i >> 1) == 0 ? physics.halfTracks[0] : physics.halfTracks[1];
        int side = i & 1;
        if (!side)
            x = -x;
        int y = physics.suspensions[i >> 1].rideOffset - physics.suspensions[i >> 1].restLength;
        int z = physics.wheelbase / 2;
        if (!(i >> 1))
            z = -z;
        pgluTranslate(x * unit, y * unit, z * unit);
        /* The original gives toe and camber in radians to functions that take degrees. */
        int toe = physics.toes[i >> 1];
        if (!side)
            toe = -toe;
        pgluRotateY(toe * turn * unit + (side ? 180.0f : 0.0f));
        pgluRotateZ(physics.cambers[i >> 1] * turn * unit);
        pgluTranslate(width * 0.5f, 0.0f, 0.0f);
        pgluScale(width, radius, radius);
        model.drawWheel();
        pglPopMatrix();
    }
    pglPopMatrix();
    pglPopMatrix();
}

void MenuShowroom::draw()
{
    CarModel *car = &model;
    car->select(0);
    car->color = color;
    car->brakeLights = brakeLights != 0 ? CarModel::Lit : CarModel::Dark;

    /* Allocate offscreen colour (when compositing), 24-bit depth, and 256x256 environment map. */
    BackgroundSurface *screen = g_menuRenderState.current;
    BackgroundSurface picture;
    if (blended) {
        picture = *screen;
        picture.setFormat(PGL_PSMCT32);
        picture.allocate();
    }
    BackgroundSurface depth(*screen);
    depth.setFormat(PGL_PSMZ24);
    depth.allocate();
    BackgroundSurface reflection(PGL_PSMCT16, 256, 256);
    depth.bindDepthBuffer();
    if (blended) {
        picture.bindDrawFrame();
        pglField(PGL_FIELD_NONE);
    }
    pglWritePixels(reflection.base, PGL_PSMCT16, 256, 0, 0, 256, 256,
                   (const unsigned char *)reflectionImage);
    car->reflectionAddress = reflection.base;
    pglRequestTextureFlush();
    pglMatrixMode(PGL_PROJECTION);
    pglPushMatrix();
    pgluLoadIdentity();
    camera.applyProjection();
    pgluScaleInverseY(1.098f);
    CarModelMaterialCallback material(car);
    material.bind();
    pglDisable(PGL_FOG);
    pglEnable(PGL_DEPTH_TEST);
    pglDepthFunc(PGL_LEQUAL);
    pglColorMask(1, 1, 1, 1);
    enableMeshReflection(1);
    enableMeshDepthBias(0);
    rejectClippedMeshParts(0);
    pglMatrixMode(PGL_MODELVIEW);
    pglClearColorPacked(0);
    if (blended)
        pglClear(PGL_COLOR_BUFFER | PGL_DEPTH_BUFFER);
    else
        pglClear(PGL_DEPTH_BUFFER);
    if (!antialias) {
        pglField(PGL_FIELD_CURRENT);
        drawCar();
    } else if (blended && !mirrored) {
        /* Two-pass half-weight vertical supersampling (0.25 px Y offset on the second pass). */
        BackgroundSurface firstPass(picture);
        firstPass.allocate();
        pglColorMask(1, 1, 1, 0);
        g_menuRenderState.current->bindDrawFrame();
        firstPass.bindAccumFrame();
        pglAccum(PGL_ACCUM_LOAD, 1.0f);
        firstPass.bindDrawFrame();
        picture.bindAccumFrame();
        pglColorMask(1, 1, 1, 1);
        drawCar();
        pglAccum(PGL_ACCUM_LOAD, 0.5f);
        pglField(PGL_FIELD_CURRENT);
        pglOffsetY(0.25f);
        drawCar();
        pglField(PGL_FIELD_CURRENT);
        pglAccum(PGL_ACCUM, 0.5f);
        g_menuRenderState.previous->bindAccumFrame();
        picture.bindDrawFrame();
        firstPass.release();
    } else {
        drawCar();
    }
    pglMatrixMode(PGL_PROJECTION);
    pglPopMatrix();
    pglMatrixMode(PGL_MODELVIEW);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_LIGHTING);
    pglDisable(PGL_LIGHT1);
    pglDisable(PGL_LIGHT2);
    if (blended) {
        /* Composite offscreen car (alpha-blended) or 8-tap blurred floor reflection (additive). */
        pglColorMask(1, 1, 1, 0);
        picture.bindTexture();
        screen->bindDrawFrame();
        pglEnable(PGL_BLEND);
        if (!mirrored)
            pglBlendFunc(PGL_BLEND_ALPHA, 1.0f);
        else
            pglBlendFunc(PGL_BLEND_ADD_FIXED, 0.125f);
        pglColor4f(blendColor[0], blendColor[1], blendColor[2], blendColor[3]);
        pglField(PGL_FIELD_CURRENT);
        pglField(PGL_FIELD_NONE);
        if (!mirrored) {
            pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_NEAREST);
            pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_NEAREST);
            pglTexRectf(0.0f, 0.0f, screen->width, screen->height,
                        0.0f, 0.0f, picture.width, picture.height - 0.5f);
            pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_LINEAR);
            pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_LINEAR);
        } else {
            static const float offsets[8][2] = {
                { -0.4375f, 0.4375f }, { -0.3125f, -0.1875f }, { -0.1875f, 0.1875f },
                { -0.0625f, -0.4375f }, { 0.0625f, -0.0625f }, { 0.1875f, 0.3125f },
                { 0.3125f, -0.3125f }, { 0.4375f, 0.0625f }
            };
            for (int i = 0; i < blurSamples; ++i) {
                float x = offsets[i][0] * blurX;
                float y = offsets[i][1] * blurY;
                pglTexRectf(x, y, x + screen->width, y + screen->height,
                            0.0f, 0.0f, picture.width, picture.height - 0.5f);
            }
            pglField(PGL_FIELD_CURRENT);
        }
        pglField(PGL_FIELD_CURRENT);
        pglColorMask(1, 1, 1, 1);
    }
    depth.release();
    if (blended) {
        screen->bindDrawFrame();
        picture.release();
    }
}
