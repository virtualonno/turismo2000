#ifndef PARTICLE_FIELD_H
#define PARTICLE_FIELD_H

enum { PARTICLE_COUNT = 500 };

struct Particle {
    float position[4];
    float velocity[4];
};

/* Drifting particles in a box around a point in front of the camera. Each one
   magnifies the picture behind it. */
struct ParticleField {
    float origin[4];
    float size;
    float radius, height;       /* half the width of the box, and its height */
    float distance;             /* from the camera to the centre */
    float driftX, riseSpeed, driftZ;
    float unused44;
    struct Particle particles[PARTICLE_COUNT];
};

#ifdef __cplusplus
extern "C" {
#endif

void seedParticleRandom(unsigned int seed);
float nextParticleRandom(void);
float randomParticleRange(float min, float max);
int randomParticleChance(float probability);
void spawnParticle(struct Particle *particle, float radius, float height,
                   float driftX, float riseSpeed, float driftZ);
int drawParticle(float x, float y, float z, float size);
void initializeParticleField(struct ParticleField *field);
void configureParticleField(struct ParticleField *field, float size, float radius, float height,
                            float distance, float drift, float riseSpeed);
void updateParticleField(struct ParticleField *field);
/* The frame is the GS address of the picture the particles magnify. */
void drawParticleField(struct ParticleField *field, int frame);
void drawWrappedParticle(float *position, float *origin, float width, float height, float size);

#ifdef __cplusplus
}
#endif

#endif
