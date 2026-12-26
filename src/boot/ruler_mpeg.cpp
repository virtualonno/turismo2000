#include "menu_constructors.h"
#include "menu_movie.h"
#include "menu_type_info.h"
#include "pgl.h"

using namespace gt2k_menu;

void RulerMpeg::draw()
{
    y = -(ruler->motion.position - ruler->height / ruler->getFirstScriptSlot() * row) + params[0];
    if (y < top)
        y = top;

    if (g_menuMovie.update()) {
        Drawable::draw();
        g_menuMovie.upload();
        for (int half = 0; half < 2; ++half) {
            unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
            if (half == litHalf) {
                packVertexColors(vertexColors);
            } else {
                vertexColors[0] = packColor(0.2f, 0.2f, 0.2f, colors[0].alpha);
                vertexColors[1] = packColor(0.2f, 0.2f, 0.2f, colors[1].alpha);
                vertexColors[2] = packColor(0.2f, 0.2f, 0.2f, colors[2].alpha);
                vertexColors[3] = packColor(0.2f, 0.2f, 0.2f, colors[3].alpha);
            }
            float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
            buildVertices(vertices);
            float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
            buildTexCoords(uv);
            if (half == 0) {
                vertices[1][0] -= width * 0.5f;
                vertices[3][0] -= width * 0.5f;
                float u = (float)g_menuMovie.width / g_menuMovie.textureWidth * 0.5f;
                uv[1][0] -= u;
                uv[3][0] -= u;
            } else {
                vertices[0][0] += width * 0.5f;
                vertices[2][0] += width * 0.5f;
                float u = (float)g_menuMovie.width / g_menuMovie.textureWidth * 0.5f;
                uv[0][0] += u;
                uv[2][0] += u;
            }
            pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
        }
        g_menuMovie.releaseTexture();
    }
    openMenuScissor(MENU_WIDTH, MENU_HEIGHT);
}

/* The compiler's copies of the inherited function, which nothing uses, and of the inline
   members. */

extern "C" void updateRulerMpegTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" void setMenuRulerMpegLitHalf(RulerMpeg *movie, int half)
    __asm__("setLitHalf__Q29gt2k_menu9RulerMpegi");
extern "C" void setMenuRulerMpegLitHalf(RulerMpeg *movie, int half)
{
    movie->setLitHalf(half);
}

extern "C" void setMenuRulerMpegTop(RulerMpeg *movie, float top)
    __asm__("setTop__Q29gt2k_menu9RulerMpegf");
extern "C" void setMenuRulerMpegTop(RulerMpeg *movie, float top)
{
    movie->setTop(top);
}

RulerMpeg::RulerMpeg(SideRuler *ruler, int row, Object *parent) : MpegImage(parent)
{
    this->ruler = ruler;
    top = -10000.0f;
    litHalf = 0;
    this->row = row;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuRulerMpegTypeName[];
extern const char g_rulerMpegTransitive1TypeName[];

extern "C" int *getMenuRulerMpegTypeInfo()
{
    if (!__tiQ29gt2k_menu9RulerMpeg[0]) {
        getMenuMpegImageTypeInfo();
        __rtti_si(__tiQ29gt2k_menu9RulerMpeg, g_menuRulerMpegTypeName, (const std::type_info *)__tiQ29gt2k_menu9MpegImage);
    }
    return __tiQ29gt2k_menu9RulerMpeg;
}

extern "C" void destroyMenuRulerMpeg(RulerMpeg *movie, int flags)
    __asm__("_$_Q29gt2k_menu9RulerMpeg");
extern "C" void destroyMenuRulerMpeg(RulerMpeg *movie, int flags)
{
    movie->RulerMpeg::~RulerMpeg();
    if (flags & 1)
        Object::operator delete(movie);
}

extern "C" int *getRulerMpegTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_rulerMpegTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void destroyRulerMpegTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
