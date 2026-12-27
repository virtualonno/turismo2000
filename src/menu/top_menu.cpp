/* Top-level menu lifecycle: owns the menu heap, frame object, and TaikenSequence wake/sleep handoff. */
#pragma implementation "top_menu.h"

#include "taiken_sequence.h"
#include "top_menu.h"
#include "c_library.h"
#include "pglu.h"
#include "vtable.h"

using namespace gt2k_menu;

EMIT_HEADER_STRINGS;

static TaikenSequence *g_taikenSequence = 0;
static unsigned char *g_menuObjectHeapMemory;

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

/* Allocates and installs the menu heap, starts the TaikenSequence, then sleeps until closeTopMenu wakes this thread. */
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

/* Destroys the TaikenSequence, releases the menu heap, and wakes the sleeping menu thread. */
extern "C" void closeTopMenu(int thread)
{
    delete g_taikenSequence;
    setFrameObject(0);
    free(g_menuObjectHeapMemory);
    WakeupThread(thread);
}

pdistd::Allocator g_menuObjectHeap(0);
