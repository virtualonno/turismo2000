#ifndef GT2K_MENU_H
#define GT2K_MENU_H

#ifdef __cplusplus
/* The data units hold the virtual tables of these classes. */
#pragma interface
#endif

#ifdef __cplusplus
#define __EMBEDDED_CXX__
#include <new>
#include "game_object.h"
#include "pdistd.h"
#endif

#include "background_surface.h"

/* What the menu objects draw with. */
struct MenuRenderState {
    struct BackgroundSurface *current, *previous;
    int textureAddress;         /* GS memory of g_menuTextureFile, -1 while it is not there */
};

#ifdef __cplusplus
extern "C" {
#endif
extern struct MenuRenderState g_menuRenderState;
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern pdistd::Allocator g_menuObjectHeap;

/* The menu of the demo. The type information names the namespace and the classes in it. */
namespace gt2k_menu {
/* Node of the tree of menu objects. An object draws before its children. When it finishes,
   its children finish with it, and it is deleted one frame later. */
class Object {
public:
    enum State { ACTIVE, FINISHING, DEAD };

    void moveToFrontLayer() { layer = 1; }
    void moveToBackLayer() { layer = 0; }
    void reset()
    {
        prev = 0;
        next = 0;
        first = 0;
        last = 0;
        parent = 0;
        layer = 0;
        notifyOnRemove = 0;
        state = ACTIVE;
    }
    Object() { reset(); }
    Object(Object *parent)
    {
        reset();
        if (parent)
            appendTo(parent);
    }
    virtual ~Object();
    void *operator new(__SIZE_TYPE__ size) { return g_menuObjectHeap.allocate(size, 16); }
    void operator delete(void *object) { g_menuObjectHeap.free(object); }
    void insertAfter(Object *object);
    void appendTo(Object *parent);
    Object *getParent() { return parent; }
    void finish() { state = FINISHING; }
    State getState() { return state; }
    int isActive() { return state == ACTIVE; }
    void clearRemoveNotice() { notifyOnRemove = 0; }

    virtual void update();
    virtual void draw();
    virtual void afterDraw();       /* after the children */
    virtual void onRemove();

    Object *prev, *next;
    Object *first, *last;           /* children */
    Object *parent;
    int layer;                      /* 0 behind the car, 1 before it */
    int notifyOnRemove;             /* calls onRemove when the object finishes */
    State state;
};

class ObjectRoot : public Object {
public:
    ObjectRoot() {}
    virtual ~ObjectRoot();
    void update();
    void draw();
    void drawBackLayer();
    void drawFrontLayer();
    void clear();

private:
    void deleteTree(Object *object);
    void deleteChildren();
    void updateList(Object *parent, Object *object);
    void drawList(Object *object);
    void drawLayer(Object *object, int layer);
};

}

extern gt2k_menu::ObjectRoot g_menuObjectRoot;

namespace gt2k_menu {
/* The screen of the menu; the objects in it do the work. */
class TopMenu : public GameObject {
public:
    TopMenu() { g_menuObjectRoot.reset(); }
    virtual void update();
    virtual void draw(BackgroundSurface *surface);
};

}

#endif

#endif
