# Race effects

Three separate rendering effects run at the tail of each race frame after all cars are drawn: a 256-entry tire-smoke
billboard pool (`UTexPool` in `src/boot/texture_pool.cpp`, emitted by `emitTireSmoke()` in
`src/boot/steering_feedback.cpp`), a 500-particle camera-wrapped drift field (`ParticleField`, `PARTICLE_COUNT = 500`,
32 bytes per `Particle`), and a screen-space sun lens flare (`PgluFlare`). Both the particle field and lens flare live
at the end of `src/boot/videodec.c` alongside the MPEG video decoder, with flare drawing in `src/boot/pglu_sprites.c`
(`include/particle_field.h`, `include/texture_pool.h`, `src/data/texture_floats.c`).

## Three effect stores and lifecycle

| Effect | Backing store | Capacity / address | Update & draw triggers |
| --- | --- | --- | --- |
| Tire smoke | `RaceCourse::texturePool` (`UTexPool`) | 256 `Entry` slots (intrusive active/free lists) | Emitted by `emitTireSmoke()`, stepped by `RaceCourse::update()`, drawn unconditionally in `RacePS2Festival::draw()` |
| Drifting particles | `RacePS2Festival::particles` (`malloc(sizeof(ParticleField))`) | 500 × 32-byte `Particle` records (position + velocity) | Seeded and configured in `RacePS2Festival::start()`, stepped in `RacePS2Festival::update()`, drawn only when `activeCamera->getFlags() & CAMERA_SHOT_PARTICLES` |
| Sun lens flare | `RacePS2Festival::flare` (`PgluFlare`) | GS work target arg `0xff0000` (not an EE pointer; masks to `0xf0000` inside `TransientTextureBuffers` slot 1) | Projected in `RacePS2Festival::draw()` from `(0, 0, -500)` rotated Y −45°, X +16°; drawn after particles via `pgluDrawFlare()` |

```mermaid
flowchart TD
  ST["RacePS2Festival::start()"] --> SD["seedParticleRandom(0x7f7f7f7f) -> pgluInitFlare(..., 0xff0000)"]
  SD --> I1["initializeParticleField() [500 x 5 RNG draws]"]
  I1 --> I2["configureParticleField(6, 24, 8, 24, 0.8, 0.01) [500 x 5 RNG draws]"]
  SIM["updateVehicleMotionAndOrientation() -> emitTireSmoke()"] --> ADD["UTexPool::add(dir, x, y, z, opacity)"]
  UPD["RacePS2Festival::update()"] --> PU["updateParticleField() [add velocity to all 500]"]
  UPD --> TU["RaceCourse::update() -> UTexPool::update()"]
  DRW["RacePS2Festival::draw()"] --> TD["UTexPool::draw() -> [if CAMERA_SHOT_PARTICLES] drawParticleField() -> pgluDrawFlare()"]
```

## Particle wrap volume and lens flare

- **LCG RNG and double spawn:** `nextParticleRandom()` steps `state = state * 0x5d588b65u + 1` and injects the low 23
  bits into `0x3f800000` (a float in `[1.0, 2.0)`). `spawnParticle()` calls `randomParticleRange()` five times (x, y,
  z, vx, vz; `vy = riseSpeed`). Because `RacePS2Festival::start()` calls `initializeParticleField()` (radius 32, height
  8, drift 0.5, rise 0.01) immediately followed by `configureParticleField()` (size 6, radius 24, height 8, distance 24,
  drift 0.8, rise 0.01), the generator advances `2 × 500 × 5 = 5,000` times before the first frame runs.
- **VU0 toroidal wrapping:** `drawParticleField()` transforms `(0, 0, -distance, 1)` by the inverse rigid camera matrix
  to find `field->origin`, reads horizontal projection scale from `PGL_VU0_PROJECTION`, and wraps each particle around
  `origin` via `particleRemainder()` (`vu0PositiveRemainder()`) before emitting a 6-vertex GIF strip that samples the
  rendered 32-bit colour frame buffer as a texture with `PGL_BLEND_FIXED` (`0.5f`).
- **Flare mask:** `pgluProjectFlare()` projects the sun direction into screen coordinates on VU0; `pgluDrawFlare()`
  copies a 64×64 patch around the projected sun from the colour buffer into the GS work area (`pgluCopyFlareMask()`),
  draws an 18-vertex occlusion fan (`pgluDrawFlareMask()`), and blends the flare sprites.

## Worked tire-smoke pool boundary trace

In `src/boot/texture_pool.cpp`, `UTexPool::reset()` sets `activeHead = -1`, `freeHead = 0`, chains
`entries[i].next = i + 1` through `entries[255].next = -1`, and zeroes `addCount`. `g_litLowestSmokeOpacity` is
`0.498f` (`src/data/texture_floats.c`):

1. **Below opacity threshold:** calling `UTexPool::add()` with `opacity = 0.497f` returns immediately; `freeHead` stays
   `0` and `addCount` stays `0`.
2. **At threshold after reset:** calling `UTexPool::add()` with `opacity = 0.498f` pops index `0` from `freeHead`
   (updating `freeHead = 1`, `activeHead = 0`, `entries[0].next = -1`), increments `addCount` to `1`, selects
   `variant = 1 & 7 = 1`, scales `opacity` by `g_texPoolOpacityScales[1]`, sets `angle = 1`, and stores `color = 0x7083b3`.
3. **Full pool:** once all 256 entries are active (`freeHead == -1`), any call to `UTexPool::add()` returns immediately
   even for `opacity = 1.0f`. During `UTexPool::update()`, each active entry grows scale by `+0.05`, rises by
   `+0.018` in Y, decays opacity by `-0.01`, and returns to `freeHead` once `opacity <= 0.04f`.

Proof: `src/boot/race_festival.cpp`, `RacePS2Festival::start()`, `RacePS2Festival::update()`, `RacePS2Festival::draw()`; `src/boot/videodec.c`, `seedParticleRandom()`, `nextParticleRandom()`, `randomParticleRange()`, `spawnParticle()`, `initializeParticleField()`, `configureParticleField()`, `updateParticleField()`, `drawParticleField()`, `pgluInitFlare()`, `pgluProjectFlare()`; `src/boot/texture_pool.cpp`, `UTexPool::reset()`, `UTexPool::add()`, `UTexPool::update()`, `UTexPool::draw()`; `src/boot/steering_feedback.cpp`, `emitTireSmoke()`; `src/boot/pglu_sprites.c`, `pgluDrawFlare()`; `include/particle_field.h`, `include/texture_pool.h`; `src/data/texture_floats.c`.
