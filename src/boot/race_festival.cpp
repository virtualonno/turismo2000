#include "app_display.h"
#include "c_library.h"
#include "ee_fpu.h"
#include "mesh.h"
#include "pglu.h"
#include "race_festival.h"
#include "type_info.h"

RacePS2FestivalEntry::RacePS2FestivalEntry()
{
    capacity = RACE_CARS;
    cars = storage;
}

RacePS2FestivalEntry::~RacePS2FestivalEntry()
{
}

RacePS2Festival::RacePS2Festival()
{
    textureAddress = -1;
    g_controllerManager.attach(&input, 0);
    simulation = new RaceSimulation;
    particles = (ParticleField *)malloc(sizeof(ParticleField));
}

RacePS2Festival::~RacePS2Festival()
{
    free(particles);
    if (textureAddress >= 0)
        g_appDisplay.freeTextureMemory(textureAddress);
    g_controllerManager.detach(&input);
    delete simulation;
}

void RacePS2Festival::finish(int result)
{
    RaceBase::finish(result);
}

void RacePS2Festival::freeCourseTextures()
{
    if (textureAddress >= 0)
        g_appDisplay.freeTextureMemory(textureAddress);
}

void RacePS2Festival::update()
{
    if (finished) {
        finish(RACE_FINISHED);
        return;
    }
    RaceInput *input = getInput();
    Control *control = input;
    /* These buttons freeze the picture. */
    if (input->getHeldButtons() == (BUTTON_L2 | BUTTON_SELECT))
        return;
    if (!paused) {
        RaceContext *race = context;
        CameraSwitcher *view = &camera;
        race->tickClock();
        context->course->update();
        stepRaceSimulation(simulation);
        view->update(race, input);
        pglPushMatrix();
        pgluLoadIdentity();
        view->applyView();
        int count = race->entries->count;
        for (int i = 0; i < count; ++i)
            race->entries->cars[i]->updateSound(view, mode != 0);
        pglPopMatrix();

        switch (mode) {
        case RACE_PLAYER:
            if (isRaceInputRecordingDone(0))
                goto finish;
            break;
        case RACE_REPLAY:
            if (isRaceInputRecordingDone(1))
                goto finish;
            break;
        case RACE_DEMO:
            break;
        }
        if (race->isTimeUp()) {
        finish:
            stopSounds();
            finished = 1;
        } else if (control->getPressedButtons() & BUTTON_START) {
            paused = 1;
            stopSounds();
        }
    } else {
        switch (pause.update(input)) {
        case RacePause::CONTINUE:
            paused = 0;
            startSounds();
            break;
        case RacePause::QUIT:
            finish(RACE_QUIT);
            break;
        }
    }
    updateParticleField(particles);
}

DynamicEnvmapCamera::DynamicEnvmapCamera()
{
    angle = 15.0f;
    height = 0.8f;
}

/* At the car in focus, looking back. */
void DynamicEnvmapCamera::place(CameraSwitcher *view)
{
    RaceEntryCar *car = view->focusCar;

    pglPushMatrix();
    pgluLoadIdentity();
    pgluRotateX(-angle);
    pgluRotateY(180.0f);
    view->applyView();
    if (view->getCarViewKind(car) != VIEW_FROM_CAR) {
        RaceVehicle *vehicle = car->vehicle;
        pgluResetTranslation();
        pgluTranslate(-vehicle->position[0], -vehicle->position[1], -vehicle->position[2]);
    }
    pgluTranslate(0.0f, -height, 0.0f);
    pgluStoreMatrix(matrix);
    pglPopMatrix();
}

void DynamicEnvmapCamera::applyView()
{
    pgluMultMatrix(matrix);
}

extern float g_raceSceneAmbient[4], g_raceLightDirection[4], g_raceLightAmbient[4],
    g_raceLightDiffuse[4];

static inline void setReflectionColor(int bright)
{
    if (bright)
        pglColor4f(0.45f, 0.45f, 0.45f, 1.0f);
    else
        pglColor4f(0.48f, 0.48f, 0.48f, 1.0f);
}

static inline void setOverlayColor(int bright)
{
    if (bright)
        pglColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    else
        pglColor4f(0.2f, 0.2f, 0.2f, 1.0f);
}

void RacePS2Festival::draw(BackgroundSurface *surface)
{
    CameraSwitcher *view = &camera;
    CourseScene *scene = context->course->scene;
    RaceContext *race = getContext();
    int inside = view->getCarViewKind(view->focusCar) == VIEW_FROM_CAR;

    pglFogRange(75.0f, 0.6f);
    pglFogColor3f(0.45f, 0.42f, 0.4f);
    pglClearColor(0.2f, 0.2f, 0.2f, 0.0f);
    pgluRemapTextures(scene->environmentTextures, g_appDisplay.transientTextures.swap());
    pgluAppendTextureUpload(scene->environmentTextures->images);
    pgluRemapTextures(scene->skyTextures, g_appDisplay.transientTextures.swap());
    pgluAppendTextureUpload(scene->skyTextures->images);
    pglRequestTextureFlush();

    MaterialCallback background(&scene->backgroundTextures, 0, 0);
    MaterialCallback course(&scene->courseTextures, 0, 0);
    MaterialCallback sky(&scene->skyTextures, 0, 0);
    course.upload = 0;
    sky.upload = 0;
    BackgroundSurface reflection(PGL_PSMCT16, 256, 256);
    DynamicEnvmapCamera environment;
    environment.place(view);
    int bright = mode || inside;
    setReflectionColor(bright);
    renderEnvironmentMap(&reflection, scene, &environment);
    pglAppendInterruptTag(PGL_PATH_SIGNAL);
    pglPath(PGL_GIF_PATH);
    pglAppendInterruptTag(PGL_PATH_WAIT);
    pglPath(PGL_VIF_PATH);
    {
        /* The block gives the memory of the image back to the display. */
        BackgroundSurface image(PGL_PSMCT16, 256, 256);
        pglWritePixels(image.address(), PGL_PSMCT16, 256, 0, 0, 256, 256,
                       (const unsigned char *)scene->reflectionImage);
        pglRequestTextureFlush();
        image.bindTexture();
        reflection.bindDrawFrame();
        pglDisable(PGL_ALPHA_TEST);
        pglDisable(PGL_DEPTH_TEST);
        pglEnable(PGL_BLEND);
        pglBlendFunc(PGL_BLEND_ADD_FIXED, 1.0f);
        bright = mode || inside;
        setOverlayColor(bright);
        pglTexRect(0, 0, 256, 256, 0, 0, 256, 256);
        pglDisable(PGL_BLEND);
    }
    BackgroundSurface color(surface, PGL_PSMCT32);
    BackgroundSurface depth(surface, PGL_PSMZ24);
    color.bindDrawFrame();
    depth.bindDepthBuffer();
    pglMatrixMode(PGL_PROJECTION);
    pgluLoadIdentity();
    view->applyProjection();
    PgluFlare *flare = getFlare();
    pgluScaleInverseY(1.098f);
    pglMatrixMode(PGL_MODELVIEW);
    pgluLoadIdentity();
    pglEnable(PGL_DEPTH_TEST);
    pglDepthFunc(PGL_LEQUAL);
    pglEnable(PGL_CULL_FACE);
    enableMeshReflection(0);
    enableMeshDepthBias(0);
    rejectClippedMeshParts(1);
    pglPushMatrix();
    view->applyView();
    pglLightModelfv(PGL_LIGHT_MODEL_AMBIENT, g_raceSceneAmbient);
    pglLightfv(PGL_LIGHT1, PGL_POSITION, g_raceLightDirection);
    pglLightfv(PGL_LIGHT1, PGL_AMBIENT, g_raceLightAmbient);
    pglLightfv(PGL_LIGHT1, PGL_DIFFUSE, g_raceLightDiffuse);
    pglClear(PGL_COLOR_BUFFER | PGL_DEPTH_BUFFER);
    pglPushMatrix();
    pgluResetTranslation();
    float vector[4] __attribute__((aligned(16)));
    float *direction = vector;
    vector[0] = 0.0f;
    vector[1] = 0.0f;
    direction[2] = -500.0f;
    vector[3] = 0.0f;
    pglPushMatrix();
    pgluLoadIdentity();
    pgluRotateY(-45.0f);
    pgluRotateZ(0.0f);
    pgluRotateX(16.0f);
    pgluTransformVector(vector, vector);
    pglPopMatrix();
    {
        float converted;
        int alpha;
        __asm__ volatile ("cvt.w.s %0, %2\n\tmfc1 %1, %0"
                          : "=f"(converted), "=r"(alpha) : "f"(255.0f));
        flare->color = (alpha << 24) | 0x2074cc;
    }
    pgluProjectFlare(flare, vector[0], vector[1], vector[2]);
    sky.bind();
    drawCourseSky(scene);
    pglPopMatrix();
    pglClear(PGL_DEPTH_BUFFER);
    pglPushMatrix();
    float matrix[16] __attribute__((aligned(16)));
    pgluStoreMatrix(matrix);
    pgluLoadIdentity();
    pgluScale(0.01f, 0.01f, 0.01f);
    pgluMultMatrix(matrix);
    background.bind();
    drawCourseBackground(scene);
    pglPopMatrix();
    pglClear(PGL_DEPTH_BUFFER);
    pglEnable(PGL_LIGHT1);
    course.bind();
    pgluEnvironmentTexCoords((float *)1, 0, 0, 0, 0);
    pglSetTexcoordCallback(pgluEnvironmentTexCoords);
    drawCourseMesh(scene);
    pglSetTexcoordCallback(0);
    pglDisable(PGL_LIGHT1);
    enableMeshReflection(1);
    enableMeshDepthBias(1);
    rejectClippedMeshParts(0);
    pglEnable(PGL_LIGHTING);
    pglEnable(PGL_LIGHT1);
    for (int i = 0; i < race->entries->getCount(); ++i) {
        RaceEntryCar *car = race->entries->getEntry(i);
        CarModel *model = car->getModel();
        if (view->getCarViewKind(car) != VIEW_FROM_CAR) {
            model->reflectionAddress = reflection.address();
            model->brakeLights = CarModel::Lit;
            car->draw();
        }
    }
    pglDisable(PGL_LIGHT1);
    pglDisable(PGL_LIGHTING);
    enableMeshDepthBias(0);
    context->course->texturePool.draw();
    if (view->activeCamera->getFlags() & CAMERA_SHOT_PARTICLES)
        drawParticleField(particles, color.address());
    pgluDrawFlare(flare, color.address(), 0.2f, 1.0f);
    pglPopMatrix();
    pglDisable(PGL_CULL_FACE);
    surface->bindAccumFrame();
    pglAccum(PGL_ACCUM_LOAD, 1.0f);
    color.release();
    depth.release();
    if (!getInput()->playback)
        display.draw(surface, race, camera.activeCamera);
    if (paused)
        pause.draw(surface, race, camera.activeCamera);
}

void RacePS2Festival::start(int mode)
{
    RaceContext *race = context;
    this->mode = mode;
    finished = 0;
    race->resetClock();
    RaceEntryCar *car = race->entries->cars[0];
    camera.focusCar = car;
    car->input = 0;
    RaceInput *input = &this->input;
    if (mode != RACE_DEMO) {
        car->input = input;
        input->vibration = car->vibration;
    }
    input->playback = this->mode;
    rewindRaceInputRecording();
    seedParticleRandom(0x7f7f7f7f);
    pgluInitFlare(&flare, 0.01875f, 0xff2074cc, 0xff0000);
    initializeParticleField(particles);
    configureParticleField(particles, 6.0f, 24.0f, 8.0f, 24.0f, 0.8f, 0.01f);
    RaceBase::start(mode);

    CourseScene *scene = context->course->scene;
    pglDisable(PGL_GIF_PATH);
    textureAddress = g_appDisplay.allocateTextureMemory(scene->courseTextures->blockCount << 6, 0);
    pgluRemapTextures(scene->courseTextures, textureAddress);
    pgluUploadTextures(scene->courseTextures->images);
    pglEnable(PGL_GIF_PATH);
    pglDisable(PGL_LIGHT2);
}

extern const char g_dynamicEnvmapCameraTypeName[];

extern "C" int *getDynamicEnvmapCameraTypeInfo()
{
    if (!__ti19DynamicEnvmapCamera[0]) {
        getCameraBaseTypeInfo();
        __rtti_si(__ti19DynamicEnvmapCamera, g_dynamicEnvmapCameraTypeName, (const std::type_info *)__ti10CameraBase);
    }
    return __ti19DynamicEnvmapCamera;
}

/* The compiler's own destructor: it only has the base class to destroy. */
extern "C" void destroyDynamicEnvmapCamera(DynamicEnvmapCamera *camera, int flags)
    __asm__("_$_19DynamicEnvmapCamera");
extern "C" void destroyDynamicEnvmapCamera(DynamicEnvmapCamera *camera, int flags)
{
    destroyCameraBase(camera, flags);
}

/* The compiler's copy of the inline member. */
extern "C" RaceInput *getFestivalInput(RacePS2Festival *race)
    __asm__("getInput__15RacePS2Festival");
extern "C" RaceInput *getFestivalInput(RacePS2Festival *race)
{
    return race->getInput();
}

extern const char g_racePS2FestivalTypeName[];

extern "C" int *getRacePS2FestivalTypeInfo()
{
    if (!__ti15RacePS2Festival[0]) {
        getRaceBaseTypeInfo();
        __rtti_si(__ti15RacePS2Festival, g_racePS2FestivalTypeName, (const std::type_info *)__ti8RaceBase);
    }
    return __ti15RacePS2Festival;
}

extern const char g_racePS2FestivalEntryTypeName[];

extern "C" int *getRacePS2FestivalEntryTypeInfo()
{
    if (!__ti20RacePS2FestivalEntry[0]) {
        getRaceEntryBaseTypeInfo();
        __rtti_si(__ti20RacePS2FestivalEntry, g_racePS2FestivalEntryTypeName, (const std::type_info *)__ti13RaceEntryBase);
    }
    return __ti20RacePS2FestivalEntry;
}
