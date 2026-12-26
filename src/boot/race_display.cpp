#include "race_festival.h"
#include "type_info.h"

RaceDisplay::~RaceDisplay()
{
}

void RaceDisplay::draw(BackgroundSurface *surface, RaceContext *race, RaceCameraBase *camera)
{
    surface->bindDrawFrame();
    RaceEntryCar *car = camera->getCar();
    drawRaceHud(car->vehicle, race->timeRemaining);
}

extern "C" int *getRaceDisplayTypeInfo()
{
    if (!__ti11RaceDisplay[0])
        __rtti_user(__ti11RaceDisplay, "11RaceDisplay");
    return __ti11RaceDisplay;
}
