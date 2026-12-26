#include "menu_type_info.h"
#include "menu_widgets.h"
#include "pglu.h"

using namespace gt2k_menu;

/* The quad reaches past the top of the ruler by offset, so that the image can roll. */
void SideRuler::buildVertices(float vertices[][3], float offset)
{
    vertices[0][0] = x - width * 0.5f;
    vertices[0][1] = y - height * 0.5f - offset;
    vertices[0][2] = 0.0f;
    vertices[1][0] = x + width * 0.5f;
    vertices[1][1] = y - height * 0.5f - offset;
    vertices[1][2] = 0.0f;
    vertices[2][0] = x - width * 0.5f;
    vertices[2][1] = y + height * 0.5f;
    vertices[2][2] = 0.0f;
    vertices[3][0] = x + width * 0.5f;
    vertices[3][1] = y + height * 0.5f;
    vertices[3][2] = 0.0f;
}

/* Repeats the image as often as rows says. */
void SideRuler::buildTexCoords(float uv[][2], float rows)
{
    uv[0][0] = 0.0f;
    uv[0][1] = 0.0f;
    uv[1][0] = getTextureRight();
    uv[1][1] = 0.0f;
    uv[2][0] = 0.0f;
    uv[2][1] = getTextureBottom() * rows;
    uv[3][0] = getTextureRight();
    uv[3][1] = getTextureBottom() * rows;
}

void SideRuler::update()
{
    Transitive<1>::update();
    target = getRowHeight() * row;
    Motion *motion = &this->motion;
    motion->force += (target - motion->position) * 160.0f;
    float lowest = -48.0f;
    if (motion->velocity < lowest)
        motion->velocity = lowest;
    float highest = 48.0f;
    if (motion->velocity > highest)
        motion->velocity = highest;
    motion->velocity += motion->force * (1.0f / 60.0f);
    motion->velocity -= motion->velocity * (16.0f / 60.0f);
    motion->position += motion->velocity * (1.0f / 60.0f);
    motion->force = 0.0f;
}

/* The remainder of a value above 0, to 16 bits. */
static inline float wrap(float value, float period)
{
    float scale = 65536.0f / period;
    return ((int)(value * scale) & 0xffff) / scale;
}

void SideRuler::draw()
{
    Drawable::draw();
    pgluResetTextureState();
    pgluSetTextureRegisters(&texture->textures[image]);
    pglRequestTextureFlush();
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_REPEAT);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_REPEAT);
    unsigned int *vertexColors = (unsigned int *)pglAllocatePacket(1);
    packVertexColors(vertexColors);
    float (*vertices)[3] = (float (*)[3])pglAllocatePacket(3);
    float (*uv)[2] = (float (*)[2])pglAllocatePacket(2);
    float rowHeight = getRowHeight();
    float offset = wrap(motion.position, rowHeight);
    buildVertices(vertices, offset);
    buildTexCoords(uv, params[0] + offset / rowHeight);
    pglTriangleStrip(vertices[0], 0, vertexColors, uv[0], 4);
    pglTexParameter(PGL_TEXTURE_WRAP_S, PGL_CLAMP);
    pglTexParameter(PGL_TEXTURE_WRAP_T, PGL_CLAMP);
}

/* The compiler's copies of the inline members. */

extern "C" void snapMenuSideRuler(SideRuler *ruler) __asm__("snap__Q29gt2k_menu9SideRuler");
extern "C" void snapMenuSideRuler(SideRuler *ruler)
{
    ruler->snap();
}

extern "C" float getMenuSideRulerRowY(SideRuler *ruler, int row, float y)
    __asm__("getRowY__Q29gt2k_menu9SideRulerif");
extern "C" float getMenuSideRulerRowY(SideRuler *ruler, int row, float y)
{
    return ruler->getRowY(row, y);
}

extern "C" float getMenuSideRulerRowHeight(SideRuler *ruler)
    __asm__("getRowHeight__Q29gt2k_menu9SideRuler");
extern "C" float getMenuSideRulerRowHeight(SideRuler *ruler)
{
    return ruler->getRowHeight();
}

extern "C" void setMenuSideRulerRow(SideRuler *ruler, int row)
    __asm__("setRow__Q29gt2k_menu9SideRuleri");
extern "C" void setMenuSideRulerRow(SideRuler *ruler, int row)
{
    ruler->setRow(row);
}

extern "C" int getMenuSideRulerRow(SideRuler *ruler) __asm__("getRow__Q29gt2k_menu9SideRuler");
extern "C" int getMenuSideRulerRow(SideRuler *ruler)
{
    return ruler->getRow();
}

extern "C" SideRuler::Motion *getMenuSideRulerMotion(SideRuler *ruler)
    __asm__("getMotion__Q29gt2k_menu9SideRuler");
extern "C" SideRuler::Motion *getMenuSideRulerMotion(SideRuler *ruler)
{
    return ruler->getMotion();
}

SideRuler::SideRuler(TexFile *texture, int image, Object *parent) :
    Image<1>(texture, image, parent)
{
    target = 0.0f;
    row = 0;
    motion.clear();
    shape = NO_SHAPE;
}

/* The functions that the compiler writes for the class. */

extern const char g_menuSideRulerTypeName[];
extern const char g_sideRulerImage1TypeName[];
extern const char g_sideRulerTransitive1TypeName[];

extern "C" int *getMenuSideRulerTypeInfo()
{
    if (!__tiQ29gt2k_menu9SideRuler[0]) {
        getMenuImage1TypeInfo();
        __rtti_si(__tiQ29gt2k_menu9SideRuler, g_menuSideRulerTypeName, (const std::type_info *)__tiQ29gt2k_menut5Image1i1);
    }
    return __tiQ29gt2k_menu9SideRuler;
}

extern "C" void destroyMenuSideRuler(SideRuler *ruler, int flags)
    __asm__("_$_Q29gt2k_menu9SideRuler");
extern "C" void destroyMenuSideRuler(SideRuler *ruler, int flags)
{
    ruler->SideRuler::~SideRuler();
    if (flags & 1)
        Object::operator delete(ruler);
}

extern "C" int *getSideRulerImage1TypeInfo()
{
    if (!__tiQ29gt2k_menut5Image1i1[0]) {
        getMenuTransitive1TypeInfo();
        __rtti_si(__tiQ29gt2k_menut5Image1i1, g_sideRulerImage1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menut10Transitive1i1);
    }
    return __tiQ29gt2k_menut5Image1i1;
}

extern "C" int *getSideRulerTransitive1TypeInfo()
{
    if (!__tiQ29gt2k_menut10Transitive1i1[0]) {
        getMenuDrawableTypeInfo();
        __rtti_si(__tiQ29gt2k_menut10Transitive1i1, g_sideRulerTransitive1TypeName,
                  (const std::type_info *)__tiQ29gt2k_menu8Drawable);
    }
    return __tiQ29gt2k_menut10Transitive1i1;
}

extern "C" void updateSideRulerTransitive1(Transitive<1> *object)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::update();
}

extern "C" void destroySideRulerTransitive1(Transitive<1> *object, int flags)
{
    typedef Transitive<1> SingleTrackTransitive;
    object->SingleTrackTransitive::~SingleTrackTransitive();
    if (flags & 1)
        Object::operator delete(object);
}
