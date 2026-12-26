#include "race_display.h"
#include "race.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

RaceDisplay::~RaceDisplay()
{
}

void RaceDisplay::draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera)
{
    surface->bindDrawFrame();
    RaceEntryCar *car = camera->getCar();
    drawRaceHud(car->vehicle, race->timeRemaining);
}
