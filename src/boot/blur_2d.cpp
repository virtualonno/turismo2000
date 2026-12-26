#include "menu_type_info.h"
#include "menu_widgets.h"
#include "pgl.h"

using namespace gt2k_menu;

extern const float g_menuBlurOffsets[][2];

void Blur2D::draw()
{
    BackgroundSurface *screen = g_menuRenderState.current;
    BackgroundSurface blurred(*screen);
    blurred.setFormat(PGL_PSMCT32);
    blurred.allocate();
    blurred.bindDrawFrame();
    screen->bindTexture();
    pglClearColorPacked(0);
    pglClear(PGL_COLOR_BUFFER);
    pglDisable(PGL_DEPTH_TEST);
    pglEnable(PGL_BLEND);
    pglBlendFunc(PGL_BLEND_ADD_FIXED, 0.125f);
    pglColorPacked(0xffffffff);
    pglTexParameter(PGL_TEXTURE_MIN_FILTER, PGL_NEAREST);
    pglTexParameter(PGL_TEXTURE_MAG_FILTER, PGL_NEAREST);
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_REGION_CLAMP);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_REGION_CLAMP);
    pglTexRegion(0, 0, screen->width);
    pglTexRegion(1, 0, screen->height);
    pglField(PGL_FIELD_NONE);

    for (int i = 0; i < 8; ++i) {
        float offsetX = g_menuBlurOffsets[i][0] * width;
        float offsetY = g_menuBlurOffsets[i][1] * height;
        pglTexRectf(offsetX, offsetY, offsetX + blurred.width, offsetY + blurred.height, 0, 0,
                    screen->width, screen->height - 0.5f);
    }

    blurred.bindTexture();
    screen->bindDrawFrame();
    pglDisable(PGL_BLEND);
    pglField(PGL_FIELD_CURRENT);
    pglTexRectf(0, 0, screen->width, screen->height * 2.0f,
                0, 0, blurred.width, blurred.height);
    blurred.release();
}

/* The compiler's copy of the inherited function; nothing uses it. */

extern "C" void updateBlur2DTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

Blur2D::Blur2D(Object *parent) : Transitive<1>(parent)
{
    shape = SHAPE_EMPTY;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuBlur2DTypeName[];
extern const char g_blur2DTransitive1TypeName[];

extern "C" int *getMenuBlur2DTypeInfo()
{
    if (!__tiQ29gt2k_menu6Blur2D[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu6Blur2D, g_menuBlur2DTypeName, (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menu6Blur2D;
}

extern "C" void destroyMenuBlur2D(Blur2D *blur, int flags) __asm__("_$_Q29gt2k_menu6Blur2D");
extern "C" void destroyMenuBlur2D(Blur2D *blur, int flags)
{
    blur->Blur2D::~Blur2D();
    if (flags & 1)
        Object::operator delete(blur);
}

extern "C" int *getBlur2DTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_blur2DTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroyBlur2DTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
