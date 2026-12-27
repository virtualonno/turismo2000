/* Bootstraps IOP, display, sound, car data, and the opening/menu/race state loop. */
#include <libcdvd.h>
#include <sifdev.h>
#include <sifrpc.h>
#include "app_display.h"
#include "c_library.h"
#include "car_model.h"
#include "control.h"
#include "game_font.h"
#include "game_sound.h"
#include "pgl.h"
#include "race_festival.h"
#include "volume.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

/* Loads the car archive and adds its race heap allocation to the race arena. */
extern "C" void initializeCarData()
{
    loadCarModels("car.dat");
    addRaceHeapMemory(malloc(0x8000), 0x4000);
}

/* Builds an uppercase cdrom path for an IOP module, loads it through SIF, and exits on failure. */
extern "C" void loadIopModule(const char *name)
{
    static const char kPrefix[9] __attribute__((aligned(8))) = "cdrom0:\\";
    char path[128];
    __builtin_memcpy(path, kPrefix, sizeof(kPrefix));
    char *p = path + strlen(path);
    while (*name) {
        *p = *name;
        if (*p >= 'a' && *p <= 'z')
            *p -= 'a' - 'A';
        ++name;
        ++p;
    }
    *p++ = ';';
    *p++ = '1';
    *p = 0;
    /* By now, name stands at its end, so the original's message doesn't show it. */
    printf("Loading IOP module `%s' ... ", name);
    if (sceSifLoadModule(path, 0, 0) < 0) {
        printf("Can't load module %s.\n", path);
        exit(0);
    }
    printf("done.\n");
}

static unsigned char g_cdCallbackThreadStack[8192] __attribute__((aligned(16)));

/* Reboots and synchronizes the IOP, resets CD access, installs the EE callback stack, and loads the required IOP modules. */
extern "C" void initializeIop()
{
    sceSifInitRpc(0);
    sceCdInit(0);
    while (!sceSifRebootIop("cdrom0:\\IOPRP144.IMG;1"))
        ;
    while (!sceSifSyncIop())
        ;

    sceSifInitRpc(0);
    sceCdInit(0);
    sceFsReset();
    sceCdInitEeCB(0, g_cdCallbackThreadStack, sizeof(g_cdCallbackThreadStack));
    loadIopModule("sio2man.irx");
    loadIopModule("padman.irx");
    loadIopModule("rspu2drv.irx");
    loadIopModule("libsd.irx");
    loadIopModule("sdrdrv.irx");
    loadIopModule("cdstream.irx");
}

enum GameStep { STEP_OPENING, STEP_MENU, STEP_RACE, STEP_REPLAY, STEP_DEMO };

/* Initializes platform services, starts the frame thread, and cycles opening, menu, race, replay, and demo states. */
int main(int argc, char **argv)
{
    initializeIop();
    openVolume("gt2k.vol");
    pglInit();
    sceSifInitIopHeap();
    playAttractMovie();
    g_appDisplay.initialize();
    g_appDisplay.transientTextures.allocate();
    g_controllerManager.initialize();
    loadGameFont(&g_gameFont);
    initializeSound();
    initializeCarData();
    RaceContext *context = createRaceContext(0);
    RacePS2Festival race;
    RaceEntryCar *car = context->entries->cars[0];
    startFrameThread();
    g_appDisplay.transientTextures.allocate();
    MenuSettings settings;
    settings.color = 0;
    settings.variant = 0;
    settings.transmission = 0;
    settings.vibration = 1;
    int step = STEP_OPENING;
    for (;;) {
        switch (step) {
        case STEP_OPENING:
            playOpeningImages();
            pglSyncFrames(2);
            step = STEP_MENU;
            break;
        case STEP_MENU: {
            int demo = runTopMenu(&settings);
            pglSyncFrames(2);
            if (demo) {
                step = STEP_DEMO;
            } else {
                car->color = settings.color;
                int variant = settings.variant != 0;
                int transmission = settings.transmission != 0;
                int vibration = settings.vibration != 0;
                car->variant = variant;
                car->transmission = transmission;
                car->vibration = vibration;
                step = STEP_RACE;
            }
            break;
        }
        case STEP_RACE:
            initializeCourseArena();
            race.context = context;
            race.start(RACE_PLAYER);
            setFrameObject(&race);
            playRaceMusic(0);
            SleepThread();
            stopRaceMusic();
            pglSyncFrames(2);
            race.freeCourseTextures();
            step = STEP_REPLAY;
            if (race.result == RACE_QUIT) {
                shutdownCourseArena();
                step = STEP_MENU;
            }
            break;
        case STEP_REPLAY:
            race.context = context;
            race.start(RACE_REPLAY);
            setFrameObject(&race);
            playRaceMusic(0);
            SleepThread();
            stopRaceMusic();
            pglSyncFrames(2);
            race.freeCourseTextures();
            shutdownCourseArena();
            step = STEP_MENU;
            break;
        case STEP_DEMO:
            initializeCourseArena();
            race.context = context;
            race.start(RACE_DEMO);
            setFrameObject(&race);
            playRaceMusic(0);
            SleepThread();
            stopRaceMusic();
            pglSyncFrames(2);
            race.freeCourseTextures();
            shutdownCourseArena();
            step = STEP_MENU;
            break;
        }
    }
}
