/* RaceDisplay HUD draw entry binding the active surface and focus car. */
#include "race_display.h"
#include "race.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

RaceDisplay::~RaceDisplay()
{
}

/* Binds the background draw surface and renders the HUD for the camera's focus vehicle. */
void RaceDisplay::draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera)
{
    surface->bindDrawFrame();
    RaceEntryCar *car = camera->getCar();
    drawRaceHud(car->vehicle, race->timeRemaining);
}
