/* RaceEntryCar 3D body/wheel rendering, Doppler/surface audio updates, and RaceEntryBase container. */
#include "race.h"
#include "car_simulation.h"
#include "pglu.h"
#include "vtable.h"

EMIT_HEADER_STRINGS;

RaceEntryCar::RaceEntryCar()
{
    index = -1;
    vehicle = 0;
    input = 0;
    color = 0;
    transmission = 0;
    variant = 0;
    vibration = 0;
}

RaceEntryCar::~RaceEntryCar()
{
    release();
}

void RaceEntryCar::release()
{
}

/* Associates this entry's AutomobileCamera back-pointer with this RaceEntryCar. */
void RaceEntryCar::bindCamera()
{
    camera.car = this;
}

/* Selects car LOD and draws the ground shadow, body, and four steered/rotating wheels. */
void RaceEntryCar::draw()
{
    const float turn = 6.283185307f;
    const float unit = 1.0f / 4096.0f;
    const float degrees = 57.29578f;
    RaceVehicle *vehicle = this->vehicle;
    CarModel *model = &this->model;

    model->color = color;
    model->brakeLights = (CarModel::BrakeLights)(vehicle->state.brakeInput != 0);
    pglPushMatrix();
    pgluTranslate(vehicle->position[0], vehicle->position[1], vehicle->position[2]);
    pgluRotateY(vehicle->state.yaw * turn * unit * degrees);
    pgluRotateX(vehicle->state.pitch * turn * unit * degrees);
    pgluRotateZ(-(vehicle->state.roll * turn * unit * degrees));
    model->selectLevel();
    pglPopMatrix();

    CarModelMaterialCallback callback(model);
    callback.bind();
    pglPushMatrix();
    pgluTranslate(vehicle->groundPosition[0], vehicle->groundPosition[1],
                  vehicle->groundPosition[2]);
    pgluRotateY(vehicle->state.yaw * turn * unit * degrees);
    pgluRotateX(vehicle->state.groundPitch * turn * unit * degrees);
    pgluRotateZ(-(vehicle->state.groundRoll * turn * unit * degrees));
    model->drawShadow();
    pglPopMatrix();

    pglPushMatrix();
    pgluTranslate(vehicle->position[0], vehicle->position[1], vehicle->position[2]);
    pgluRotateY(vehicle->state.yaw * turn * unit * degrees);
    pgluRotateX(vehicle->state.pitch * turn * unit * degrees);
    pgluRotateZ(-(vehicle->state.roll * turn * unit * degrees));
    model->drawBody();

    for (int i = 0; i < 4; ++i) {
        float radius = vehicle->state.physics.transmission.tireRadii[i >> 1] * unit;
        float width = vehicle->state.physics.transmission.tireWidths[i >> 1] * unit;
        pglPushMatrix();

        CarPhysics &physics = vehicle->state.physics;
        int offset = (i >> 1) == 0 ? physics.halfTracks[0] : physics.halfTracks[1];
        if ((i & 1) == 0)
            offset = -offset;
        float x = offset * unit;
        float y = getWheelVerticalOffset(vehicle, i);
        int z = vehicle->state.physics.wheelbase / 2;
        if ((i >> 1) == 0)
            z = -z;
        pgluTranslate(x, y, z * unit);
        float steering = vehicle->state.wheels[i].steeringAngle;
        pgluRotateY(steering * turn * unit * degrees + ((i & 1) ? 180.0f : 0.0f));
        pgluRotateZ(vehicle->state.physics.cambers[i >> 1] * turn * unit * degrees);
        float angle = vehicle->state.wheels[i].rotation * turn * unit * degrees;
        pgluRotateX((i & 1) ? angle : -angle);
        pgluTranslate(width * 0.5f, 0.0f, 0.0f);
        pgluScale(width, radius, radius);
        model->drawWheel();
        pglPopMatrix();
    }
    pglPopMatrix();
}

/* Computes camera-space position, Doppler pitch, turbo/impact levels, and surface sounds for EntrySound. */
void RaceEntryCar::updateSound(CameraSwitcher *view, int mode)
{
    RaceVehicle *vehicle = this->vehicle;
    CarState *car = &vehicle->state;
    EntrySound *sound = &this->sound;
    EntrySound::Params params;
    float position[4];
    position[0] = vehicle->position[0];
    position[1] = vehicle->position[1];
    position[2] = vehicle->position[2];
    position[3] = 1.0f;
    pgluTransformVector(params.position, position);
    params.distance = sqrtf(params.position[0] * params.position[0] +
                            params.position[1] * params.position[1] +
                            params.position[2] * params.position[2]);
    float doppler = 1.0f;
    if (view->activeCamera->continuous) {
        float cx = view->activeCamera->eye.x;
        float cy = view->activeCamera->eye.y;
        float cz = view->activeCamera->eye.z;
        float x = vehicle->position[0];
        float y = vehicle->position[1];
        float z = vehicle->position[2];
        float dx = x - cx;
        float dy = y - cy;
        float dz = z - cz;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz);
        if (distance == 0.0f)
            distance = 1.0f;
        dx /= distance;
        dy /= distance;
        dz /= distance;
        float ux = cx - view->activeCamera->previousEye.x;
        float uy = cy - view->activeCamera->previousEye.y;
        float uz = cz - view->activeCamera->previousEye.z;
        float vx = x - vehicle->previousPosition[0];
        float vy = y - vehicle->previousPosition[1];
        float vz = z - vehicle->previousPosition[2];
        float listener = dx * ux + dy * uy + dz * uz;
        float source = dx * vx + dy * vy + dz * vz;
        const float speed = 5.524167f;
        doppler = (listener + speed) / (source + speed);
    }
    params.pitch = doppler;
    params.rpm = car->rpm;
    params.primary = this == view->focusCar;
    params.viewKind = view->getViewKind();
    params.engineVolume = car->engineLevel / 64.0f;
    params.exhaustVolume = car->exhaustLevel / 64.0f;
    params.boostRelease = car->boostRelease / 4096.0f;
    params.turboPitch = car->peakTurboRpm / 6144.0f;
    params.volumes[EntrySound::TURBO] = car->boostLevel / 128.0f;
    params.impactVolume = params.primary && !mode && car->impactTimer == FRAME_RATE ?
                     car->impactStrength / 512.0f : 0.0f;

    int roadLevel = 0, kerbLevel = 0, offRoadLevel = 0;
    int kerbCount = 0, offRoadCount = 0, kerbPitch = 0, offRoadPitch = 0;
    float gain = 0.25f, kerbGain = 0.0f;
    if (mode) {
        gain = 0.75f;
        kerbGain = 2.0f;
    }
    if (params.primary) {
        gain = 0.75f;
        kerbGain = 4.0f;
    }
    kerbGain *= gain;
    for (int i = 0; i < 4; ++i) {
        switch (car->wheels[i].surface) {
        case SURFACE_ROAD:
            roadLevel += car->wheels[i].soundLevel;
            break;
        case SURFACE_KERB:
            kerbLevel += car->wheels[i].soundLevel;
            kerbPitch += car->wheels[i].soundPitch;
            ++kerbCount;
            break;
        case SURFACE_OFF_ROAD:
            offRoadLevel += car->wheels[i].soundLevel;
            offRoadPitch += car->wheels[i].soundPitch;
            ++offRoadCount;
            break;
        }
    }
    params.volumes[EntrySound::SQUEAL] = roadLevel * gain * (3.0f / 256.0f);
    params.volumes[EntrySound::KERB] = kerbLevel * kerbGain / 256.0f;
    params.volumes[EntrySound::OFF_ROAD] = offRoadLevel * gain / 256.0f;
    if (kerbCount)
        params.kerbPitch = kerbPitch * 128.0f / kerbCount;
    else
        params.kerbPitch = 0.0f;
    /* This one divides by the number of wheels on a kerb too. */
    if (offRoadCount)
        params.offRoadPitch = offRoadPitch * 19.2f / kerbCount;
    else
        params.offRoadPitch = 0.0f;
    sound->update(&params);
}

RaceEntryBase::RaceEntryBase()
{
    count = 0;
    capacity = 0;
    cars = 0;
}

RaceEntryBase::~RaceEntryBase()
{
    clear();
}

/* Deletes all stored RaceEntryCar instances and resets the entry count to zero. */
void RaceEntryBase::clear()
{
    if (cars) {
        for (unsigned int i = 0; i < count; ++i)
            delete cars[i];
    }
    count = 0;
}

/* Appends an accepted RaceEntryCar, assigns its index and sound banks, and returns the assigned index. */
int RaceEntryBase::add(RaceEntryCar *car)
{
    if (!accept(car))
        return -1;
    cars[count] = car;
    car->index = count;
    car->sound.banks = g_engineSoundBanks[count];
    return count++;
}

int RaceEntryBase::accept(RaceEntryCar *)
{
    return 1;
}

RaceEntryCar *RaceEntryBase::create()
{
    return new RaceEntryCar;
}

/* Invokes the indirect callback function for every RaceEntryCar currently in the entry list. */
void RaceEntryBase::forEach(void *context, void (**callback)(void *, RaceEntryCar *))
{
    int count = this->count;
    for (int i = 0; i < count; ++i)
        (*callback)(context, cars[i]);
}
