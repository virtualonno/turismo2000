/* Runs the frame-thread lifecycle and supplies the base GameObject update and clear behavior. */
#pragma implementation "game_object.h"

#include "game_object.h"
#include "app_display.h"
#include "control.h"
#include "ee_kernel_calls.h"
#include "pgl.h"
#include "sound_driver.h"
#include "vtable.h"

enum { FRAME_STACK_SIZE = 0x18000 };

EMIT_HEADER_STRINGS;

static char g_frameThreadStack[FRAME_STACK_SIZE] __attribute__((aligned(16)));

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

/* Builds the frame-thread parameters, creates and starts the thread, lowers the caller priority, and returns its thread ID. */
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

/* Requests a running frame thread to stop and sleeps until the frame thread completes the handoff. */
void stopFrameThread()
{
    if (g_frameThreadId != -1) {
        g_frameStopThreadId = GetThreadId();
        SleepThread();
    }
}

/* Cancels the frame thread wakeup, records the caller as the pause waiter, and sleeps until the frame thread wakes it. */
void pauseFrameThread()
{
    if (g_frameThreadId != -1) {
        CancelWakeupThread(g_frameThreadId);
        g_framePauseThreadId = GetThreadId();
        SleepThread();
    }
}

/* Wakes the frame thread when it exists. */
void resumeFrameThread()
{
    if (g_frameThreadId != -1)
        WakeupThread(g_frameThreadId);
}

/* Selects the next GameObject for the frame thread to update and draw. */
void setFrameObject(GameObject *object)
{
    g_nextFrameObject = object;
}

/* Returns the GameObject currently owned by the frame thread. */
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

GameObject *g_frameObject = 0;
GameObject *g_nextFrameObject = 0;
int g_frameThreadId = -1;
int g_frameStopThreadId = -1;     /* waits for the end of the frame thread, or -1 */
int g_framePauseThreadId = -1;    /* waits for its next pause, or -1 */
