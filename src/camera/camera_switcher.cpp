/* Race camera switcher managing player, replay, and demo viewpoints and projection settings. */
#include "control.h"
#include "race.h"

/* Initializes default 640x448 perspective frustum bounds and clears active camera state. */
CameraSwitcher::CameraSwitcher()
{
    activeCamera = 0;
    left = -320.0f;
    right = 320.0f;
    top = 224.0f;
    bottom = -224.0f;
    nearPlane = 0.1f;
    farPlane = 550.0f;
    distance = 320.0f;
    state = 0;
}

CameraSwitcher::~CameraSwitcher()
{
}

/* The player looks from the car. In a replay the buttons change the car, and the
   demonstration changes it every 20 seconds; both use the cameras beside the course. */
void CameraSwitcher::update(RaceContext *race, RaceInput *input)
{
    int changed = 0;

    switch (input->getPlayback()) {
    case RACE_PLAYER:
        goto carCamera;
    case RACE_REPLAY: {
        int buttons = input->getPressedButtons();
        int step = (buttons & BUTTON_UP) ? -1 : 0;
        if (buttons & BUTTON_DOWN)
            ++step;
        if (step) {
            int position = focusCar->vehicle->state.racePosition;
            position += step;
            RaceEntryBase *entries = race->entries;
            int count = entries->getCount();
            if (position <= 0)
                position += count;
            else if (position > count)
                position = 1;
            for (int i = 0; i < count; ++i) {
                RaceEntryCar *car = race->entries->getEntry(i);
                if (car->vehicle->state.racePosition == position) {
                    focusCar = car;
                    changed = 1;
                    break;
                }
            }
        }
        break;
    }
    case RACE_DEMO: {
        int index = race->timeRemaining / (20 * FRAME_RATE);
        RaceEntryBase *entries = race->entries;
        int count = entries->getCount();
        if (index >= count)
            index -= count;
        focusCar = entries->getEntry(index);
        break;
    }
    }

    switch (state) {
    case 0:
        state = 1;
        /* fall through */
    case 1: {
        RaceVehicle *vehicle = focusCar->vehicle;
        RaceCourse *course = race->course;
        CarState *car = &vehicle->state;
        int index = course->findCameraShot(car->lap, car->linePosition / 65536.0f);
        if (index >= 0) {
            activeCamera = course->applyCameraShot(index, vehicle);
            activeCamera->car = focusCar;
            break;
        }
    }
    default:
    carCamera:
        activeCamera = &focusCar->camera;
    }
    RaceCameraBase *camera = activeCamera;
    camera->updateView(input);
    if (changed)
        camera->continuous = 0;
}

/* Applies the switcher's stored frustum bounds to the active camera. */
void CameraSwitcher::applyProjection()
{
    activeCamera->setProjection(left, right, bottom, top, nearPlane, farPlane, distance);
}

/* Delegates view matrix setup to the active camera. */
void CameraSwitcher::applyView()
{
    activeCamera->applyView();
}

int CameraSwitcher::getViewKind()
{
    return activeCamera->getViewKind();
}

/* Returns VIEW_OUTSIDE for non-focus cars, or the active camera's view kind for focusCar. */
int CameraSwitcher::getCarViewKind(RaceEntryCar *car)
{
    if (car != focusCar)
        return VIEW_OUTSIDE;
    return activeCamera->getViewKind();
}

float CameraSwitcher::getPreviousEyeZ()
{
    return activeCamera->previousEye.z;
}

float CameraSwitcher::getPreviousEyeY()
{
    return activeCamera->previousEye.y;
}

float CameraSwitcher::getPreviousEyeX()
{
    return activeCamera->previousEye.x;
}

float CameraSwitcher::getEyeZ()
{
    return activeCamera->eye.z;
}

float CameraSwitcher::getEyeY()
{
    return activeCamera->eye.y;
}

float CameraSwitcher::getEyeX()
{
    return activeCamera->eye.x;
}

int CameraSwitcher::getContinuous()
{
    return activeCamera->continuous;
}

int CameraSwitcher::getFlags()
{
    return activeCamera->getFlags();
}

int CameraSwitcher::isFocusCar(RaceEntryCar *car)
{
    return car == focusCar;
}

RaceCameraBase *CameraSwitcher::getActiveCamera()
{
    return activeCamera;
}

void CameraSwitcher::setActiveCamera(RaceCameraBase *camera)
{
    activeCamera = camera;
}

RaceEntryCar *CameraSwitcher::getFocusCar()
{
    return focusCar;
}

void CameraSwitcher::setFocusCar(RaceEntryCar *car)
{
    focusCar = car;
}
