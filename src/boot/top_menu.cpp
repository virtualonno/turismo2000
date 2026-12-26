#include "c_library.h"
#include "menu_type_info.h"
#include "pglu.h"
#include "taiken_sequence.h"

using namespace gt2k_menu;

extern TaikenSequence *g_taikenSequence;
extern unsigned char *g_menuObjectHeapMemory;

enum { MENU_HEAP_SIZE = 0x100000 };

void TopMenu::update()
{
    g_menuObjectRoot.update();
}

void TopMenu::draw(BackgroundSurface *surface)
{
    pglClearColorPacked(0);
    pglField(PGL_FIELD_CURRENT);
    surface->bindDrawFrame();
    g_menuRenderState.current = surface;
    g_menuRenderState.previous = surface;
    g_menuRenderState.textureAddress = -1;
    pglClear(PGL_COLOR_BUFFER);
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    pglOrtho(MENU_LEFT, -MENU_LEFT, -MENU_TOP, MENU_TOP, 0.0f, 100.0f);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    pglDisable(PGL_ALPHA_TEST);
    pglDisable(PGL_BLEND);
    pglDisable(PGL_DEPTH_TEST);
    pglDisable(PGL_DESTINATION_ALPHA_TEST);
    pglDisable(PGL_CULL_FACE);
    pglEnable(PGL_COLOR_CLAMP);
    pglColorMask(1, 1, 1, 1);
    pglTexParameter(PGL_TEXTURE_HAS_ALPHA, 1);
    pglTexParameter(PGL_TEXTURE_FUNCTION, PGL_MODULATE);
    g_menuObjectRoot.draw();
}

extern "C" int runTopMenu(MenuSettings *settings)
{
    g_menuObjectHeapMemory = (unsigned char *)malloc(MENU_HEAP_SIZE);
    g_menuObjectHeap.clear();
    g_menuObjectHeap.setMemory(g_menuObjectHeapMemory, MENU_HEAP_SIZE);
    TopMenu menu;
    setFrameObject(&menu);
    int demonstration;
    g_taikenSequence = new TaikenSequence(&g_menuObjectRoot, &demonstration, settings);
    SleepThread();
    return demonstration;
}

extern "C" void closeTopMenu(int thread)
{
    delete g_taikenSequence;
    setFrameObject(0);
    free(g_menuObjectHeapMemory);
    WakeupThread(thread);
}

/* The compiler's calls of the constructor and the destructor of g_menuObjectHeap. */

extern "C" void destroyMenuObjectHeap()
{
    g_menuObjectHeap.pdistd::Allocator::~Allocator();
}

extern "C" void constructMenuObjectHeap()
{
    new (&g_menuObjectHeap) pdistd::Allocator(0);
}

/* The compiler's copy of the inline constructor. */
extern "C" TopMenu *constructTopMenu(TopMenu *menu) __asm__("__Q29gt2k_menu7TopMenu");
extern "C" TopMenu *constructTopMenu(TopMenu *menu)
{
    return new (menu) TopMenu;
}

/* The functions that the compiler writes for the class. */

extern const char g_topMenuTypeName[];

extern "C" int *getMenuTopMenuTypeInfo()
{
    if (!__tiQ29gt2k_menu7TopMenu[0]) {
        getGameObjectTypeInfo();
        __rtti_si(__tiQ29gt2k_menu7TopMenu, g_topMenuTypeName, (const std::type_info *)__ti10GameObject);
    }
    return __tiQ29gt2k_menu7TopMenu;
}

extern "C" void destroyTopMenu(TopMenu *menu, int flags) __asm__("_$_Q29gt2k_menu7TopMenu");
extern "C" void destroyTopMenu(TopMenu *menu, int flags)
{
    destroyGameObject(menu, flags);
}
