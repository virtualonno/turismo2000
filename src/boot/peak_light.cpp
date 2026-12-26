#include "menu_type_info.h"
#include "menu_widgets.h"
#include "pgl.h"

using namespace gt2k_menu;

void PeakLight::draw()
{
    BackgroundSurface sample;
    sample.setSize(8, 8);
    sample.setFormat(PGL_PSMCT32);
    sample.setView(0, 0, 8, 8);
    sample.allocate();

    /* Reduce the part of the screen behind the light to one pixel. */
    BackgroundSurface *screen = g_menuRenderState.current;
    float scaleX = screen->width / MENU_WIDTH;
    float scaleY = screen->height / MENU_HEIGHT;
    float screenX = (x - MENU_LEFT) * scaleX;
    float screenY = (y - MENU_TOP) * scaleY;
    screen->bindTexture();
    sample.bindDrawFrame();
    pglColorMask(1, 1, 1, 1);
    pglColorPacked(0xffffffff);
    int left = (int)(screenX - params[0]);
    int top = (int)(screenY - params[1]);
    int right = (int)(screenX + params[0]);
    int bottom = (int)(screenY + params[1]);
    pglTexRect(0, 0, 8, 8, left, top, right, bottom);
    sample.bindTexture();
    pglColorPacked(0xffffffff);
    downsampleMenuTextureInStages(1, 1, 8, 8);
    pglColorMask(1, 1, 1, 0);
    pglColorPacked(0x80808080);
    pglRect(0, 0, 8, 8);
    pglRequestTextureFlush();

    pglColorMask(1, 1, 1, 1);
    screen->bindDrawFrame();
    Drawable::draw();
    int i;
    float *weights = (float *)pglAllocatePacket(17);
    for (i = 67; i >= 0; --i)
        weights[i] = 0.125f;
    unsigned int inner = packVertexColor(0);
    unsigned int outer = packVertexColor(1);
    for (i = 0; i < (int)params[2]; ++i)
        pglDrawDisc(inner, outer, weights, x, y, 0.0f, width * 0.02f);
    sample.release();
}

/* The compiler's copy of the inherited function; nothing uses it. */

extern "C" void updatePeakLightTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

PeakLight::PeakLight(Object *parent) : Transitive<1>(parent)
{
    shape = NO_SHAPE;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuPeakLightTypeName[];
extern const char g_peakLightTransitive1TypeName[];

extern "C" int *getMenuPeakLightTypeInfo()
{
    if (!__tiQ29gt2k_menu9PeakLight[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu9PeakLight, g_menuPeakLightTypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menu9PeakLight;
}

extern "C" void destroyMenuPeakLight(PeakLight *light, int flags)
    __asm__("_$_Q29gt2k_menu9PeakLight");
extern "C" void destroyMenuPeakLight(PeakLight *light, int flags)
{
    light->PeakLight::~PeakLight();
    if (flags & 1)
        Object::operator delete(light);
}

extern "C" int *getPeakLightTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_peakLightTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroyPeakLightTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
