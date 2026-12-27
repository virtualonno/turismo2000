/* Broad-phase corner caches and narrow-phase car collision response. */
#include "car_simulation.h"
#include "race_simulation.h"

/* Marks both cars' four cached corner observations as out of range for one bank. */
extern "C" void invalidateCornerPair(RaceSimulation *race, int bank, int row, int column)
{
    for (int i = 3; i >= 0; --i)
        race->corners[row][column][i].sides[bank] = CORNER_FAR;
}

/* Clears pair corner caches and initializes hit results for both banks. */
extern "C" void initializeCollisionCache(RaceSimulation *race)
{
    for (int bank = 0; bank < 2; ++bank) {
        for (int row = 0; row < RACE_CARS; ++row) {
            for (int column = 0; column < RACE_CARS - 1; ++column) {
                invalidateCornerPair(race, bank, row, column);
                for (int i = 0; i < 4; ++i) {
                    race->corners[row][column][i].x[bank] = 0;
                    race->corners[row][column][i].y[bank] = 0;
                    race->hitFractions[row][column] = 4096;
                    race->hitCorners[row][column] = -1;
                    race->hitEdges[row][column] = EDGE_NONE;
                }
            }
        }
    }
    race->cornerBank = 1;
}

/* Invalidates every cached pair involving one car. */
extern "C" void invalidateCarCorners(RaceSimulation *race, int index)
{
    for (int bank = 0; bank < 2; ++bank) {
        int j = index;
        for (int i = 0; i < race->vehicleCount - 1; ++i)
            invalidateCornerPair(race, bank, j, i);
        for (j = 0; j < race->vehicleCount; ++j) {
            if (j != index)
                invalidateCornerPair(race, bank, j, index - (j <= index));
        }
    }
}

/* Returns side bits for a point outside the car's front, rear, left, and right bounds. */
extern "C" int classifyCornerAgainstCar(int front, int rear, int halfWidth, int x, int y)
{
    int sides = 0;
    if (y > front)
        sides |= CORNER_AHEAD;
    if (y < -rear)
        sides |= CORNER_BEHIND;
    if (x < -halfWidth)
        sides |= CORNER_LEFT;
    if (x > halfWidth)
        sides |= CORNER_RIGHT;
    return sides;
}

#define IS_BETWEEN(low, value, high) ((((low) - (value)) ^ ((high) - (value))) <= 0)

/* Computes two Q12 products with one truncating shift. */
#define SUM_PRODUCTS(a, b, c, d) ({ \
        long sum = (long)(a) * (b) + (long)(c) * (d); \
        if (sum < 0) \
            sum += 4095; \
        (int)(sum >> 12); \
    })

/* Transforms one car's corners into the indexed car's frame and stores side classifications. */
extern "C" void updateCarCollisionCorners(RaceSimulation *race, int index)
{
    CarState *car = &race->vehicles[index].getState();
    int bank = race->cornerBank;
    if (car->disabled)
        return;

    int sine = g_sineTable[car->yaw & 4095];
    int cosine = g_cosineTable[car->yaw & 4095];
    int i, column = 0, axis;
    for (i = 0; i < race->vehicleCount; ++i) {
        if (index == i)
            continue;
        VehicleRef vehicle = { &race->vehicles[i] };
        CarState *other = vehicle.getState();
        if (!other->disabled) {
            int position[3], offset[2];
            for (axis = 0; axis < 3; ++axis)
                position[axis] = car->position[axis];
            int height = other->position[2] - position[2];
            if (IS_BETWEEN(-(2 << 12), height, 2 << 12)) {
                for (int k = 0; k < 4; ++k) {
                    CollisionCorner *entry = &race->corners[index][column][k];
                    for (axis = 0; axis < 2; ++axis)
                        offset[axis] =
                            other->corners[other->cornerBufferIndex][k][axis] - position[axis];
                    if (!IS_BETWEEN(-65536, offset[1], 65535) ||
                        !IS_BETWEEN(-65536, offset[0], 65535)) {
                        entry->sides[bank] = CORNER_FAR;
                        continue;
                    }

                    int x = entry->x[bank] = SUM_PRODUCTS(cosine, offset[0], sine, offset[1]);
                    int y = entry->y[bank] = SUM_PRODUCTS(-sine, offset[0], cosine, offset[1]);
                    entry->sides[bank] =
                        classifyCornerAgainstCar(car->physics.frontExtent, car->physics.rearExtent,
                                                 car->physics.width / 2, x, y);
                }
            }
        }
        ++column;
    }
}

/* Flips the cache bank and refreshes every car's corner observations. */
extern "C" void updateAllCollisionCorners(RaceSimulation *race)
{
    race->cornerBank = 1 - race->cornerBank;
    for (int i = 0; i < race->vehicleCount; ++i)
        updateCarCollisionCorners(race, i);
}

/* Tests an inclusive integer interval. */
extern "C" int isInInclusiveRange(int low, int value, int high)
{
    return low <= value && value <= high;
}

/* Finds the earliest corner crossing of a car edge between collision-cache banks. */
extern "C" int findFirstCornerEdgeHit(RaceSimulation *race, int row, int column, CarState *car,
                                      int *corner, int *side)
{
    int bank = race->cornerBank;
    int previous = 1 - bank;
    int best = 4096;
    int i;
    int hit = -1, edge = EDGE_NONE;
    CarPhysics *physics = &car->physics;
    CollisionCorner *corners = race->corners[row][column];
    for (i = 0; i < 4; ++i) {
        CollisionCorner *entry = &corners[i];
        int before = entry->sides[previous];
        if (!before || before == CORNER_FAR)
            continue;
        int now = entry->sides[bank];
        if (now == CORNER_FAR || (before & now))
            continue;

        int crossing = before ^ now;
        int oldX = entry->x[previous];
        int oldY = entry->y[previous];
        int x = entry->x[bank];
        int y = entry->y[bank];
        int front = physics->frontExtent;
        int rear = physics->rearExtent;
        int halfWidth = physics->width / 2;

        if (crossing & CORNER_AHEAD) {
            int t = fixedDivQ12(front - oldY, y - oldY);
            if (t < best &&
                isInInclusiveRange(-halfWidth, oldX + mulShift<12>(t, x - oldX), halfWidth)) {
                best = t;
                hit = i;
                edge = EDGE_FRONT;
            }
        }
        if (crossing & CORNER_BEHIND) {
            int t = fixedDivQ12(-rear - oldY, y - oldY);
            if (t < best &&
                isInInclusiveRange(-halfWidth, oldX + mulShift<12>(t, x - oldX), halfWidth)) {
                best = t;
                hit = i;
                edge = EDGE_REAR;
            }
        }
        if (crossing & CORNER_LEFT) {
            int t = fixedDivQ12(-halfWidth - oldX, x - oldX);
            if (t < best && isInInclusiveRange(-rear, oldY + mulShift<12>(t, y - oldY), front)) {
                best = t;
                hit = i;
                edge = EDGE_LEFT;
            }
        }
        if (crossing & CORNER_RIGHT) {
            int t = fixedDivQ12(halfWidth - oldX, x - oldX);
            if (t < best && isInInclusiveRange(-rear, oldY + mulShift<12>(t, y - oldY), front)) {
                best = t;
                hit = i;
                edge = EDGE_RIGHT;
            }
        }
    }
    *corner = hit;
    *side = edge;
    return best;
}

/* Finds the first edge hit for each active car pair. */
extern "C" void detectCarPairCollisions(RaceSimulation *race)
{
    for (int i = 0; i < race->vehicleCount; ++i) {
        CarState *car = &race->vehicles[i].state;
        if (car->disabled)
            continue;
        int column = 0;
        for (int j = 0; j < race->vehicleCount; ++j) {
            if (i == j)
                continue;
            if (!race->vehicles[j].getState().disabled) {
                int corner, side;
                race->hitFractions[i][column] =
                    findFirstCornerEdgeHit(race, i, column, car, &corner, &side);
                race->hitCorners[i][column] = corner;
                race->hitEdges[i][column] = side;
            }
            ++column;
        }
    }
}

/* Applies pair collision impulses and advances cars away from the contact. */
extern "C" void resolveCarCollisionImpulses(RaceSimulation *const race)
{
    int i, j, k, ia, ib;
    CarState *a, *b;
    for (i = 1; i < race->vehicleCount; ++i) {
        for (j = 0; j < i; ++j) {
            short first = race->hitFractions[i][j];
            short second = race->hitFractions[j][i - 1];
            if (first == 4096 && second == 4096)
                continue;

            int edge;
            short time;
            if (first <= second) {
                time = first;
                a = &race->vehicles[i].getState();
                b = &race->vehicles[j].getState();
                ia = i;
                ib = j;
                edge = race->hitEdges[i][j];
            } else {
                time = second;
                a = &race->vehicles[j].getState();
                b = &race->vehicles[i].getState();
                ia = j;
                ib = i;
                edge = race->hitEdges[j][i - 1];
            }
            short remaining = 4096 - time;
            int impulse[3];
            short delta[3], normal[3];
            int da, db;
            normal[0] = normal[1] = normal[2] = 0;
            delta[0] = delta[1] = delta[2] = 0;
            impulse[0] = impulse[1] = impulse[2] = 0;
            short angle = a->yaw;
            short s = sineQ12(angle);
            short c = cosineQ12(angle);
            switch (edge) {
            case EDGE_FRONT:
                normal[0] = -s;
                normal[1] = c;
                break;
            case EDGE_REAR:
                normal[0] = s;
                normal[1] = -c;
                break;
            case EDGE_LEFT:
                normal[0] = -c;
                normal[1] = -s;
                break;
            case EDGE_RIGHT:
                normal[0] = c;
                normal[1] = s;
                break;
            }
            normal[2] = 0;
            int va, vb;
            va = vb = 0;
            for (k = 0; k < 3; ++k) {
                va += fixedMulQ12(normal[k], a->velocity[k]);
                vb -= fixedMulQ12(normal[k], b->velocity[k]);
            }
            int speed = fixedDivQ12(fixedMulQ12(a->timeScale, va) + fixedMulQ12(b->timeScale, vb),
                                    a->timeScale + b->timeScale);
            for (k = 0; k < 3; ++k)
                impulse[k] = fixedMulQ12(normal[k], speed);
            if (speed < 0)
                speed = -speed;
            speed = speed * 164 >> 12;      /* by 25 m/s */
            a->impactStrength += speed;
            b->impactStrength += speed;
            a->collisionFlags |= COLLISION_CAR;
            b->collisionFlags |= COLLISION_CAR;
            for (k = 0; k < 3; ++k) {
                int v = impulse[k] + fixedMulQ12(normal[k], 0);
                a->velocity[k] -= v;
                b->velocity[k] += v;
            }
            for (k = 0; k < 3; ++k) {
                int step = fixedMulQ12(remaining, impulse[k]);
                delta[k] = mulShift<16>(step, FRAME_TIME);
                delta[k] += fixedMulQ12Shift(normal[k], 4096, 5);
            }
            for (k = 0; k < 3; ++k) {
                a->motionDelta[k] = -delta[k];
                b->motionDelta[k] = delta[k];
            }
            a->motionDelta[3] = 0;
            b->motionDelta[3] = 0;
            int hit1 = advanceAndTestWallContact(&race->vehicles[ia], a->motionDelta, &da, 2);
            int hit2 = advanceAndTestWallContact(&race->vehicles[ib], b->motionDelta, &db, 2);
            if (hit1) {
                if (!hit2) {
                    int scale = da;
                    for (k = 0; k < 3; ++k)
                        b->position[k] += fixedMulQ12(scale, delta[k]);
                }
            } else if (hit2) {
                int scale = db;
                for (k = 0; k < 3; ++k)
                    a->position[k] -= fixedMulQ12(scale, delta[k]);
            }
        }
    }
}

/* Rebuilds collision corners for cars impacted by another car. */
extern "C" void refreshImpactedCarCorners(RaceSimulation *race)
{
    for (int i = 0; i < race->vehicleCount; ++i) {
        VehicleRef vehicle = { &race->vehicles[i] };
        CarState *car = vehicle.getState();
        if (car->collisionFlags & COLLISION_CAR) {
            computeCarWorldCorners(car);
            updateCarCollisionCorners(race, i);
        }
    }
}

/* Q12 force applied while car bodies overlap. */
enum { OVERLAP_FORCE = 8000 * KGF_SCALE / 4096 };

/* Computes separating corrections for overlapping car bodies. */
extern "C" void computeCarOverlapCorrections(RaceSimulation *race)
{
    int x[4], y[4], inside[4], normal[2];
    int i, j, m, k, n;
    for (i = 0; i < race->vehicleCount; ++i) {
        CarState *car = &race->vehicles[i].state;
        for (m = 1; m >= 0; --m)
            car->overlapCorrection[m] = 0;
    }
    for (i = 0; i < race->vehicleCount; ++i) {
        CarState *a = &race->vehicles[i].getState();
        CarPhysics *physics = &a->physics;
        int front = physics->frontExtent * 15 / 16;
        int rear = physics->rearExtent * 15 / 16;
        int halfWidth = physics->width * 15 / 32;
        if (a->disabled)
            continue;
        int slot = 0;
        for (j = 0; j < race->vehicleCount; ++j) {
            if (i == j)
                continue;
            CarState *b = &race->vehicles[j].state;
            if (!b->disabled) {
                int any = 0;
                int side = race->cornerBank;
                for (k = 0; k < 4; ++k) {
                    inside[k] = 0;
                    if (race->corners[i][slot][k].sides[side] != CORNER_FAR) {
                        int px = race->corners[i][slot][k].x[side];
                        if (px < halfWidth && px > -halfWidth) {
                            int py = race->corners[i][slot][k].y[side];
                            if (py < front && py > -rear) {
                                x[k] = px;
                                y[k] = py;
                                inside[k] = any = 1;
                            }
                        }
                    }
                }
                if (any) {
                    int angle = a->yaw & 4095;
                    short s = g_sineTable[angle];
                    short c = g_cosineTable[angle];
                    int dx = b->position[0] - a->position[0];
                    int dy = b->position[1] - a->position[1];
                    int localX = fixedSumProductsQ12(c, dx, s, dy);
                    int localY = fixedSumProductsQ12(-s, dx, c, dy);
                    int rx = localX;
                    if (rx < 0)
                        rx = -localX;
                    rx = (rx << 12) / halfWidth;
                    int ry = localY >= 0 ? (localY << 12) / front : (-localY << 12) / rear;
                    int depth = 0;
                    int edge = EDGE_NONE;
                    if (rx > ry) {
                        for (k = 0; k < 4; ++k) {
                            if (inside[k]) {
                                int d;
                                if (localX > 0)
                                    d = fixedDivQ12(halfWidth - x[k], halfWidth * 2);
                                else
                                    d = fixedDivQ12(halfWidth + x[k], halfWidth * 2);
                                if (d > depth) {
                                    depth = d;
                                    edge = localX > 0 ? EDGE_RIGHT : EDGE_LEFT;
                                }
                            }
                        }
                    } else {
                        for (k = 0; k < 4; ++k) {
                            if (inside[k]) {
                                int d;
                                if (localY > 0)
                                    d = fixedDivQ12(front - y[k], front + rear);
                                else
                                    d = fixedDivQ12(rear + y[k], front + rear);
                                if (d > depth) {
                                    depth = d;
                                    edge = localY > 0 ? EDGE_FRONT : EDGE_REAR;
                                }
                            }
                        }
                    }
                    if (depth) {
                        switch (edge) {
                        case EDGE_FRONT:
                            normal[0] = -s;
                            normal[1] = c;
                            break;
                        case EDGE_REAR:
                            normal[0] = s;
                            normal[1] = -c;
                            break;
                        case EDGE_RIGHT:
                            normal[0] = c;
                            normal[1] = s;
                            break;
                        case EDGE_LEFT:
                            normal[0] = -c;
                            normal[1] = -s;
                            break;
                        }
                        depth += 2048;
                        if (depth > 4096)
                            depth = 4096;
                        int force = mulQ12Floor(depth, OVERLAP_FORCE);
                        for (n = 0; n < 2; ++n) {
                            int component = mulShiftWide<12>(normal[n], force);
                            b->overlapCorrection[n] += component;
                            a->overlapCorrection[n] -= component;
                        }
                    }
                }
            }
            ++slot;
        }
    }
}
