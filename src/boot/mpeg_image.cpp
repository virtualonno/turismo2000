#include "menu_movie.h"
#include "menu_type_info.h"
#include "menu_widgets.h"
#include "pgl.h"

using namespace gt2k_menu;

void MpegImage::buildTexCoords(float uv[][2])
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    float right = (float)g_menuMovie.width / g_menuMovie.textureWidth;
    float bottom = (float)g_menuMovie.height / g_menuMovie.textureHeight;
    uv[1][0] = right;
    uv[2][1] = bottom;
    uv[3][0] = right;
    uv[3][1] = bottom;
}

void MpegImage::draw()
{
    if (g_menuMovie.update()) {
        Drawable::draw();
        g_menuMovie.upload();
        unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
        packVertexColors(vertexColors);
        float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
        buildVertices(vertices);
        float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
        buildTexCoords(uv);
        pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
        pglRequestTextureFlush();
        g_menuMovie.releaseTexture();
    }
}

/* The compiler's copy of the inherited function; nothing uses it. */

extern "C" void updateMpegImageTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

MpegImage::MpegImage(Object *parent) : Transitive<1>(parent)
{
    shape = SHAPE_EMPTY;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuMpegImageTypeName[];
extern const char g_mpegImageTransitive1TypeName[];

extern "C" int *getMenuMpegImageTypeInfo()
{
    if (!__tiQ29gt2k_menu9MpegImage[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu9MpegImage, g_menuMpegImageTypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menu9MpegImage;
}

extern "C" void destroyMenuMpegImage(MpegImage *image, int flags)
    __asm__("_$_Q29gt2k_menu9MpegImage");
extern "C" void destroyMenuMpegImage(MpegImage *image, int flags)
{
    image->MpegImage::~MpegImage();
    if (flags & 1)
        Object::operator delete(image);
}

extern "C" int *getMpegImageTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_mpegImageTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroyMpegImageTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
