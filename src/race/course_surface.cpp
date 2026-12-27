#include "camera.h"
#include "car_state.h"
#include "ee_cpu.h"
#include "mount_camera.h"
#include "pglu.h"

/* The records of the file have no gaps, so each one ends where the next begins. */

char *getCameraPathEnd(CameraPath *path)
{
    unsigned int bytes;

    /* Only the two kinds of path are valid. */
    switch (path->kind) {
    case CAMERA_PATH_LINEAR:
        bytes = path->count * sizeof(CameraPathPoint) + 4;
        goto end;
    case CAMERA_PATH_CURVED:
        bytes = path->count * sizeof(CameraPathCurve) + 4;
    end:
        return (char *)path + bytes;
    }
}

MountCamera g_mountCameras[MOUNT_CAMERA_COUNT] __attribute__((aligned(8))) = {
    { 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 4.318854f, 201.18135f, 7.125016f, 0.0f, 7.6186504f, -15.0f, 0.0f },
    { 0.0f, 0.5f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f, -15.0f, 0.0f },
    { 0.0f, 0.0f, 4.318854f, 158.81865f, 7.125016f, 0.0f, -7.6186504f, -15.0f, 0.0f },
    { 0.0f, 0.0f, 4.318854f, -21.181349f, 7.125016f, 0.0f, -7.6186504f, -15.0f, 0.0f },
    { 0.0f, 0.5f, 4.0f, 0.0f, 0.0f, 0.0f, 0.0f, -15.0f, 0.0f },
    { 0.0f, 0.0f, 4.318854f, 21.181349f, 7.125016f, 0.0f, 7.6186504f, -15.0f, 0.0f },
    { 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 0.0f, 0.0f },
    { -1.5f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { 1.5f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
    { -1.5f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 0.0f, 0.0f },
    { 1.5f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 15.0f, 0.0f, 90.0f, 0.0f, 0.0f, 0.0f, 0.0f }
};

char *getCameraShotEnd(CameraShot *shot)
{
    CameraPath *path;
    /* Only the four kinds of shot are valid. */
    switch (shot->flags & CAMERA_SHOT_KIND_MASK) {
    case CAMERA_SHOT_FIXED:
        return (char *)(&shot->fixed + 1);
    case CAMERA_SHOT_MOUNT:
        return (char *)(&shot->mount + 1);
    case CAMERA_SHOT_PATH:
        path = &shot->path.path;
        goto variable;
    case CAMERA_SHOT_TRACKING:
        path = &shot->tracking.path;
    variable:
        return getCameraPathEnd(path);
    }
}

char *relocateCameraShots(CameraShotList *list)
{
    int count = list->count;
    char *next = (char *)&list->shots[count];

    for (int i = 0; i < count; ++i) {
        list->shots[i] = (CameraShot *)next;
        next = getCameraShotEnd((CameraShot *)next);
    }
    return next;
}

char *getWallListEnd(CourseWallList *list)
{
    return (char *)&list->walls[list->count];
}

char *getSurfaceListEnd(CourseSurface *surface)
{
    return (char *)&surface->triangles[surface->count];
}

CourseData *relocateCourse(CourseData *course)
{
    CourseData *data = course;
    int count = data->sectionCount;
    char *next = (char *)&data->sections[count];

    for (int i = 0; i < count; ++i) {
        data->sections[i].walls = (CourseWallList *)next;
        next = getWallListEnd((CourseWallList *)next);
        data->sections[i].surface = (CourseSurface *)next;
        next = getSurfaceListEnd((CourseSurface *)next);
    }
    data->cameraShots = (CameraShotList *)next;
    relocateCameraShots((CameraShotList *)next);
    return course;
}

int resolveCourseSection(CourseData *course, int index, float x, float y, float z)
{
    float dx, dy, dz, nx, ny, nz;
    /* Walk forward to the first plane beyond the query, then back past ties. */
    for (;;) {
        int next = course->sections[index].next;
        dx = x - course->sections[next].x;
        dy = y - course->sections[next].y;
        dz = z - course->sections[next].z;
        nx = course->sections[next].normalX;
        ny = course->sections[next].normalY;
        nz = course->sections[next].normalZ;
        float dot = dx * nx + dy * ny + dz * nz;
        if (dot < 0.0f)
            break;
        index = next;
    }
    for (;;) {
        dx = x - course->sections[index].x;
        dy = y - course->sections[index].y;
        dz = z - course->sections[index].z;
        nx = course->sections[index].normalX;
        ny = course->sections[index].normalY;
        nz = course->sections[index].normalZ;
        float dot = dx * nx + dy * ny + dz * nz;
        if (dot > 0.0f)
            break;
        index = course->sections[index].previous;
    }
    return index;
}

int findNearestCourseSection(CourseData *course, float x, float y, float z)
{
    /* Seed the walk with the closest point in the horizontal plane. */
    float best = 3.402823466e+38f;
    int index = -1;

    for (unsigned int i = 0; i < course->sectionCount; i++) {
        float dx = course->sections[i].x - x;
        float dz = course->sections[i].z - z;
        float squared = dx * dx + 0.0f + dz * dz;
        if (squared < best) {
            best = squared;
            index = i;
        }
    }
    return resolveCourseSection(course, index, x, y, z);
}

float interpolateCourseDistance(CourseData *course, const CoursePosition *position)
{
    float x = position->x * (1.0f / 65536.0f);
    float y = position->y * (1.0f / 65536.0f);
    float z = position->z * (1.0f / 65536.0f);
    int index = findNearestCourseSection(course, x, y, z);
    int next = course->sections[index].next;
    CourseSection *a = &course->sections[index];
    /* The original takes the offset of the next section first and then adds the course. */
    CourseSection *b = &((CourseData *)0)->sections[next];
    int offset = (char *)b - (char *)0;
    b = (CourseSection *)((char *)course + offset);

    float dy, dx, dz;
    dx = x - a->x;
    dy = y - a->y;
    dz = z - a->z;
    float fromStart = dx * a->normalX + dy * a->normalY + dz * a->normalZ;
    dx = b->x - x;
    dy = b->y - y;
    dz = b->z - z;
    float toEnd = dx * b->normalX + dy * b->normalY + dz * b->normalZ;
    float u = a->outScale * fromStart;
    float v = a->inScale * toEnd;
    float t = u + v == 0.0f ? 0.0f : u / (u + v);

    /* Wrap the span of the section before interpolation, then wrap the result. */
    float start = a->distance;
    float span = b->distance - start;
    float length = course->length;
    if (span > length)
        span -= length;
    else if (span < 0.0f)
        span += length;
    span = span * t + start;
    if (span > length)
        span -= length;
    else if (span < 0.0f)
        span += length;
    return span;
}

void queryCourseSurface(CourseData *course, CourseHeightQuery *query)
{
    query->surface = 0;
    query->material = 0;
    query->pit = 0;
    query->height = COURSE_SURFACE_NONE;

    int index =
        findNearestCourseSection(course, query->x * (1.0f / 65536.0f),
                                 query->y * (1.0f / 65536.0f), query->z * (1.0f / 65536.0f));
    if (querySectionSurface(course, query, course->sections[index].surface)) {
        query->section = index;
        return;
    }

    /* Search one neighbouring section in each direction. */
    int previous = index;
    int next = index;
    for (int i = 0; i < 1; i++) {
        previous = course->sections[previous].previous;
        if (querySectionSurface(course, query, course->sections[previous].surface)) {
            query->section = previous;
            return;
        }
        next = course->sections[next].next;
        if (querySectionSurface(course, query, course->sections[next].surface)) {
            query->section = next;
            return;
        }
    }
}

int querySectionSurface(CourseData *, CourseHeightQuery *query, CourseSurface *surface)
{
    float x = query->x * (1.0f / 65536.0f);
    float z = query->z * (1.0f / 65536.0f);

    int count = surface->count;
    for (int i = 0; i < count; ++i) {
        float az, ax;
        ax = surface->triangles[i].vertex(0).x;
        az = surface->triangles[i].vertex(0).z;
        float bx = surface->triangles[i].vertex(1).x;
        float bz = surface->triangles[i].vertex(1).z;
        float cx = surface->triangles[i].vertex(2).x;
        float cz = surface->triangles[i].vertex(2).z;
        eePrefetchLoad(surface->triangles[i + 1]);

        ax -= x;
        az -= z;
        bx -= x;
        bz -= z;
        cx -= x;
        cz -= z;
        float ab = bx * az - ax * bz;
        float bc = cx * bz - bx * cz;
        float ca = ax * cz - cx * az;

        /* Accept either winding. On a shared edge, keep the first triangle. */
        if (!(ab < 0 && bc < 0 && ca < 0) &&
            !(ab > 0 && bc > 0 && ca > 0) &&
            !((ab == 0 || bc == 0 || ca == 0) &&
              ((ax == 0 && az == 0) ||
               (bx == 0 && bz == 0) ||
               (cx == 0 && cz == 0) ||
               (ab == 0 && ax * bx + az * bz <= 0) ||
               (bc == 0 && bx * cx + bz * cz <= 0) ||
               (ca == 0 && cx * ax + cz * az <= 0))))
            continue;

        /* Rebuild both edges in 3D and solve the plane for the query height. */
        ax = surface->triangles[i].vertex(0).x;
        float ay = surface->triangles[i].vertex(0).y;
        az = surface->triangles[i].vertex(0).z;
        bx = surface->triangles[i].vertex(1).x;
        float by = surface->triangles[i].vertex(1).y;
        bz = surface->triangles[i].vertex(1).z;
        cx = surface->triangles[i].vertex(2).x;
        float cy = surface->triangles[i].vertex(2).y;
        cz = surface->triangles[i].vertex(2).z;
        bx -= ax;
        by -= ay;
        bz -= az;
        cx -= ax;
        cy -= ay;
        cz -= az;
        float nx = by * cz - bz * cy;
        float ny = bz * cx - bx * cz;
        float nz = bx * cy - by * cx;
        ax -= x;
        az -= z;
        query->height = (int)(((nx * ax + ny * ay + nz * az) / ny) * 65536.0f);
        query->surface = surface->triangles[i].vertex(0).attribute;
        query->material = surface->triangles[i].vertex(1).attribute;
        return 1;
    }
    return 0;
}

void traceCourseWalls(CourseData *course, CourseWallQuery *query)
{
    query->fraction = 4096;
    int index = findNearestCourseSection(course, query->start[0] * (1.0f / 65536.0f),
                                         query->start[1] * (1.0f / 65536.0f),
                                         query->start[2] * (1.0f / 65536.0f));
    traceSectionWalls(course, query, course->sections[index].walls);

    /* Search one neighbouring section in each direction. */
    int previous = index;
    int next = index;
    for (int i = 0; i < 1; i++) {
        previous = course->sections[previous].previous;
        traceSectionWalls(course, query, course->sections[previous].walls);
        next = course->sections[next].next;
        traceSectionWalls(course, query, course->sections[next].walls);
    }
}

void traceSectionWalls(CourseData *, CourseWallQuery *query, CourseWallList *list)
{
    float x0 = query->start[0] * (1.0f / 65536.0f);
    float z0 = query->start[2] * (1.0f / 65536.0f);
    float x1 = query->end[0] * (1.0f / 65536.0f);
    float z1 = query->end[2] * (1.0f / 65536.0f);
    float best = (unsigned int)query->fraction * (1.0f / 4096.0f);
    int count = list->count;

    for (int i = 0; i < count; ++i) {
        float ax = list->walls[i].x0;
        float az = list->walls[i].z0;
        float bx = list->walls[i].x1;
        float bz = list->walls[i].z1;
        eePrefetchLoad(list->walls[i + 1]);

        /* The directed edge must cross the query segment in the accepted direction. */
        float ax0 = ax - x0, az0 = az - z0;
        float bx0 = bx - x0, bz0 = bz - z0;
        float ax1 = ax - x1, az1 = az - z1;
        float bx1 = bx - x1, bz1 = bz - z1;
        float a = bx0 * az0 - ax0 * bz0;
        float b = bx1 * bz0 - bx0 * bz1;
        float c = ax1 * bz1 - bx1 * az1;
        float d = ax0 * az1 - ax1 * az0;
        if (a >= 0.0f && b >= 0.0f && c >= 0.0f && d >= 0.0f) {
            float dx = x1 - x0;
            float dz = z1 - z0;
            float len2 = dx * dx + dz * dz;
            float length = len2 != 0.0f ? sqrtf(len2) : 1.0f;
            float ex = bx - ax;
            float ez = bz - az;
            float edgeLength = sqrtf(ex * ex + ez * ez);
            /* Of the way, only its share along the wall is left. */
            float projection = (dx * ex + dz * ez) / (length * edgeLength);
            if (projection < 0.0f)
                projection = -projection;
            if (projection < best) {
                best = projection;
                query->fraction = (int)(best * 4096.0f);
                query->directionX = (int)(ex * 4096.0f / edgeLength);
                query->directionY = (int)(-ez * 4096.0f / edgeLength);
            }
        }
    }
}

int findCourseCameraShot(CourseData *course, int lap, float distance)
{
    CameraShotList *list = course->cameraShots;
    float length = course->length;
    int period = list->period;
    if (period && lap > period)
        lap = (lap - 1) % period + 1;

    int count = list->count;
    for (int i = 0; i < count; ++i) {
        CameraShot *shot = list->shots[i];
        int first = shot->firstLap;
        int last = shot->lastLap;
        if (first <= lap && lap <= last) {
            float start = shot->start;
            float end = shot->end;
            float position = distance;
            if (end < start)
                end += length;
            if (lap > first)
                position += length;
            if (start <= position && position < end)
                return i;
        }
    }
    return -1;
}

float getLinearPathLength(const CameraPath *path)
{
    float length = 0.0f;
    for (int i = 0; i < path->count; ++i)
        length += path->points[i].length;
    return length;
}

void sampleLinearPath(float *position, const CameraPath *path, float distance)
{
    float length = getLinearPathLength(path);
    if (length == 0.0f || path->count < 2) {
        position[0] = path->points[0].position[0];
        position[1] = path->points[0].position[1];
        position[2] = path->points[0].position[2];
        return;
    }

    float remaining = length * distance;
    int i, count = path->count;
    for (i = 1; i < count; ++i) {
        length = path->points[i].length;
        if (remaining < length)
            break;
        remaining -= length;
    }
    distance = length == 0.0f ? 0.0f : remaining / length;
    if (distance < 0.0f)
        distance = 0.0f;
    if (distance > 1.0f)
        distance = 1.0f;

    const float *a = path->points[i - 1].position;
    const float *b = path->points[i].position;
    position[0] = (b[0] - a[0]) * distance + a[0];
    position[1] = (b[1] - a[1]) * distance + a[1];
    position[2] = (b[2] - a[2]) * distance + a[2];
}

float getCurvedPathLength(const CameraPath *path)
{
    float length = 0.0f;
    for (int i = 0; i < path->count; ++i)
        length += path->curves[i].start.length;
    return length;
}

void sampleCurvedPath(float *position, const CameraPath *path, float distance)
{
    float length = getCurvedPathLength(path);
    if (length == 0.0f || path->count < 2) {
        position[0] = path->curves[0].start.position[0];
        position[1] = path->curves[0].start.position[1];
        position[2] = path->curves[0].start.position[2];
        return;
    }

    /* The original looks for the curve with the size of a linear path's point, not of a curve. */
    float remaining = length * distance;
    int i, count = path->count;
    for (i = 0; i < count; ++i) {
        length = path->points[i].length;
        if (remaining < length)
            break;
        remaining -= length;
    }
    distance = length == 0.0f ? 0.0f : remaining / length;
    if (distance < 0.0f)
        distance = 0.0f;
    if (distance > 1.0f)
        distance = 1.0f;

    float squared = distance * distance;
    float cubed = squared * distance;
    const CameraPathCurve &curve = path->curves[i];
    position[0] = (curve.x[0] * cubed + curve.x[1] * squared + curve.x[2] * distance) * curve.scale
                + curve.start.position[0];
    position[1] = (curve.y[0] * cubed + curve.y[1] * squared + curve.y[2] * distance) * curve.scale
                + curve.start.position[1];
    position[2] = (curve.z[0] * cubed + curve.z[1] * squared + curve.z[2] * distance) * curve.scale
                + curve.start.position[2];
}

void sampleCameraPath(float *position, const CameraPath *path, float distance)
{
    if (path->kind)
        sampleCurvedPath(position, path, distance);
    else
        sampleLinearPath(position, path, distance);
}

void applyLookDirection(float x, float y, float z)
{
    const float degrees = 57.29577951308232f;
    float pitch = -atan2f(y, sqrtf(x * x + z * z));
    pgluRotateX(pitch * degrees);
    float yaw = -atan2f(x, z) + 3.141592653589793;
    pgluRotateY(yaw * degrees);
}

void applyCourseCameraShot(CourseData *course, CourseCamera *camera, int index,
                           const RaceVehicle *vehicle)
{
    CameraShot *shot = course->cameraShots->shots[index];
    float distance = vehicle->state.linePosition * (1.0f / 65536.0f);
    float start = shot->start, end = shot->end;
    /* A shot can straddle the lap boundary. */
    float length = course->length;
    if (end < start)
        end += length;
    if (distance < start)
        distance += length;
    distance -= start;
    end -= start;
    float t = distance / end;
    camera->flags = shot->flags;
    camera->viewKind = VIEW_OUTSIDE;

    switch (shot->flags & CAMERA_SHOT_KIND_MASK) {
    case CAMERA_SHOT_FIXED: {
        const CameraShot::Fixed *view = &shot->fixed;
        camera->zoom = view->zoom;
        pglPushMatrix();
        pgluLoadIdentity();
        pgluRotateZ(-view->roll);
        pgluRotateX(-view->pitch);
        pgluRotateY(-view->yaw);
        pgluTranslate(-view->x, -view->y, -view->z);
        pgluStoreMatrix(camera->pendingMatrix.m);
        pglPopMatrix();
        break;
    }
    case CAMERA_SHOT_MOUNT: {
        float offset = 1.5f;
        g_mountCameras[MOUNT_RIGHT].x = g_mountCameras[MOUNT_RIGHT_REAR].x = offset;
        g_mountCameras[MOUNT_LEFT_REAR].x = g_mountCameras[MOUNT_LEFT].x = -offset;
        const CameraShot::Mount *mount = &shot->mount;
        const MountCamera *view = &g_mountCameras[mount->index];
        if (mount->index == MOUNT_DRIVER)
            camera->viewKind = VIEW_FROM_CAR;
        camera->zoom = mount->zoom;
        pglPushMatrix();
        pgluLoadIdentity();
        pgluRotateZ(-view->roll);
        pgluRotateX(view->pitch);
        pgluRotateY(-view->yaw);
        pgluTranslate(-view->x, -view->y, -view->z);
        pgluRotateZ(-view->carRoll);
        pgluRotateX(view->carPitch);
        pgluRotateY(-view->carYaw);
        if (mount->index < MOUNT_ABOVE) {
            const float turn = 6.28318530718f;
            const float degrees = 57.29577951308232f;
            pgluRotateZ(-(vehicle->state.roll * turn * (1.0f / 4096.0f)) * degrees);
            pgluRotateX(-(vehicle->state.pitch * turn * (1.0f / 4096.0f)) * degrees);
            pgluRotateY(-(vehicle->state.yaw * turn * (1.0f / 4096.0f)) * degrees);
        }
        pgluTranslate(-vehicle->position[0], -vehicle->position[1], -vehicle->position[2]);
        pgluStoreMatrix(camera->pendingMatrix.m);
        pglPopMatrix();
        break;
    }
    case CAMERA_SHOT_PATH: {
        const CameraShot::Path *view = &shot->path;
        float position[3];
        sampleCameraPath(position, &view->path, t);
        camera->zoom = (view->endZoom - view->startZoom) * t + view->startZoom;
        pglPushMatrix();
        pgluLoadIdentity();
        applyLookDirection(vehicle->position[0] - position[0],
                           vehicle->position[1] - position[1] + 0.8f,
                           vehicle->position[2] - position[2]);
        pgluTranslate(-position[0], -position[1], -position[2]);
        pgluStoreMatrix(camera->pendingMatrix.m);
        pglPopMatrix();
        break;
    }
    case CAMERA_SHOT_TRACKING: {
        const CameraShot::Tracking *view = &shot->tracking;
        float position[3];
        sampleCameraPath(position, &view->path, t);
        float dx = vehicle->position[0] - position[0];
        float dy = vehicle->position[1] - position[1] + 0.8f;
        float dz = vehicle->position[2] - position[2];
        float zoom = sqrtf(dx * dx + dy * dy + dz * dz) / 3.0f;
        if (view->maximumZoom < zoom)
            zoom = view->maximumZoom;
        if (zoom < view->minimumZoom)
            zoom = view->minimumZoom;
        camera->zoom = zoom;
        pglPushMatrix();
        pgluLoadIdentity();
        applyLookDirection(dx, dy, dz);
        pgluTranslate(-position[0], -position[1], -position[2]);
        pgluStoreMatrix(camera->pendingMatrix.m);
        pglPopMatrix();
        break;
    }
    }
}
