#include "app_display.h"
#include "control.h"
#include "ee_kernel_calls.h"
#include "game_object.h"
#include "pgl.h"
#include "sound_driver.h"
#include "type_info.h"

enum { FRAME_STACK_SIZE = 0x18000 };

extern int g_frameThreadId;
extern int g_frameStopThreadId;     /* waits for the end of the frame thread, or -1 */
extern int g_framePauseThreadId;    /* waits for its next pause, or -1 */
extern char g_frameThreadStack[FRAME_STACK_SIZE];
extern void *_gp;

/* While one frame is drawn the next one is prepared. */
void runFrameThread()
{
    pglSyncFrames(1);
    for (;;) {
        while (g_framePauseThreadId == -1) {
            updateSequencer();
            updateVoicesIfEnabled();
            g_frameObject = g_nextFrameObject;
            g_controllerManager.update();
            DmaPacketBuffers *packets = &g_dmaPacketBuffers;
            FrameBuffers *frames = &g_appDisplay.frames;
            packets->current = 1 - packets->current;
            pglDMABuffer(packets->buffers[packets->current], packets->size);
            if (g_frameObject)
                g_frameObject->update();
            if (g_frameObject) {
                pglNewFrame();
                g_frameObject->draw(&frames->buffer[frames->current]);
                BackgroundSurface *surface = &frames->buffer[frames->current];
                surface->displayEnabled = 1;
                surface->bindDrawFrame();
                pglEndFrame();
            }
            ChangeThreadPriority(g_frameThreadId, 0);
            pglSyncFrames(1);
            if (g_frameObject)
                pglFinish();
            frames->current = 1 - frames->current;
            frames->buffer[frames->current].show();
            if (g_frameStopThreadId != -1) {
                WakeupThread(g_frameStopThreadId);
                g_frameThreadId = g_frameStopThreadId = -1;
                ExitDeleteThread();
            }
            if (g_frameObject)
                pglExecute(0);
            ChangeThreadPriority(g_frameThreadId, 6);
        }
        WakeupThread(g_framePauseThreadId);
        g_framePauseThreadId = -1;
        SleepThread();
    }
}

int startFrameThread()
{
    ThreadParam thread;

    g_frameStopThreadId = -1;
    g_framePauseThreadId = -1;
    thread.entry = (void *)runFrameThread;
    thread.stack = g_frameThreadStack;
    thread.stackSize = FRAME_STACK_SIZE;
    thread.initPriority = 6;
    thread.gpReg = &_gp;
    thread.option = 0;
    g_frameThreadId = CreateThread(&thread);
    StartThread(g_frameThreadId, 0);
    ChangeThreadPriority(GetThreadId(), 12);
    return g_frameThreadId;
}

void stopFrameThread()
{
    if (g_frameThreadId != -1) {
        g_frameStopThreadId = GetThreadId();
        SleepThread();
    }
}

void pauseFrameThread()
{
    if (g_frameThreadId != -1) {
        CancelWakeupThread(g_frameThreadId);
        g_framePauseThreadId = GetThreadId();
        SleepThread();
    }
}

void resumeFrameThread()
{
    if (g_frameThreadId != -1)
        WakeupThread(g_frameThreadId);
}

void setFrameObject(GameObject *object)
{
    g_nextFrameObject = object;
}

GameObject *getFrameObject()
{
    return g_frameObject;
}

GameObject::~GameObject()
{
}

void GameObject::update()
{
}

void GameObject::draw(BackgroundSurface *surface)
{
    surface->bindDrawFrame();
    pglClearColorPacked(0);
    pglClear(PGL_COLOR_BUFFER);
}

extern "C" int *getGameObjectTypeInfo()
{
    if (!__ti10GameObject[0])
        __rtti_user(__ti10GameObject, "10GameObject");
    return __ti10GameObject;
}
