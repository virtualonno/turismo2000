# Course and surface

A loaded track occupies **one contiguous 64-byte-aligned block** of `COURSE_SIZE = 0x788000` bytes inside
`g_courseArena` (`UnitArena<64>`, `src/race/course_loader.cpp`, `src/system/unit_arena.cpp`), not three independent heap
allocations. `RaceCourse::load()` partitions that single block into the render scene, collision/camera course data, and
AI lines, skipping the load altogether when `scene != 0` so replays reuse the already-loaded course without re-reading
`GT2K.VOL`.

## Contiguous arena layout and relocation

| Offset in course unit | Capacity (B) | Source archive path | Structure and relocator |
| --- | ---: | --- | --- |
| `+0x000000` | `0x700000` (7,340,032) | `seattle` | `CourseScene` -> `relocateCourseScene()` (`src/graphics/model_submit.cpp`) |
| `+0x700000` | `0x080000` (524,288) | `oldcourse/seattle.crs` | `CourseData` -> `relocateCourse()` (`src/race/course_surface.cpp`) |
| `+0x780000` | `0x008000` (32,768) | `oldcourse/seattle.ene` | `EnemyLines` -> `initializeEnemyLines()` (called in `initializeRaceSimulation()`) |
| `+0x788000` | end of unit | — | Arena backing is `0x788080` B (+128 B alignment headroom) |

```mermaid
flowchart TD
  I["initializeCourseArena() -> malloc(0x788080) -> g_courseArena UnitArena<64>"] --> L{"RaceCourse::load(): scene == 0?"}
  L -->|"no (replay reuse)"| SKIP["keep scene, course, enemyLines in place"]
  L -->|"yes"| A["allocate 0x788000 B at base"]
  A --> S1["+0x000000: loadVolumeFile('seattle') -> relocateCourseScene()"]
  S1 --> S2["+0x700000: loadVolumeFile('oldcourse/seattle.crs') -> relocateCourse()"]
  S2 --> S3["+0x780000: loadVolumeFile('oldcourse/seattle.ene')"]
  S2 --> RW["relocateCourse(): walk sections[N] -> paired walls (getWallListEnd) + surface (getSurfaceListEnd) -> relocateCameraShots()"]
  END["after demo, quit, or replay"] --> SH["shutdownCourseArena() -> RaceCourse::unload() -> free(releaseMemory())"]
```

`relocateCourse()` requires no stored offsets in `CourseData`: starting immediately after `sections[sectionCount]`, it
writes each section's `walls` pointer, advances via `getWallListEnd()`, writes `surface`, advances via
`getSurfaceListEnd()`, and finally assigns `course->cameraShots` and runs `relocateCameraShots()`, walking variable-size
fixed, mount, linear-path, and curved-path shots via `getCameraShotEnd()` and `getCameraPathEnd()`.

## Section plane walk and surface triangle queries

- **Nearest section and plane walk (`findNearestCourseSection()`, `resolveCourseSection()`):** scans all
  `sections[0..sectionCount-1]` for the minimum horizontal squared distance `(dx^2 + dz^2)`, then walks forward across
  `next` planes while `dot(p - planePoint, planeNormal) >= 0.0f` until the first plane ahead (`dot < 0.0f`), then walks
  backward across `previous` planes while `dot <= 0.0f` until strictly past the starting plane (`dot > 0.0f`).
- **Surface queries (`queryCourseSurface()`, `querySectionSurface()`):** converts Q16 `(x, y, z)` to metres, resolves
  the section, tests every triangle in `sections[index].surface` (issuing `eePrefetchLoad(surface->triangles[i + 1])`
  on each iteration), and checks one `previous` and one `next` neighbour if no triangle hits. Triangles accept either
  winding and solve the 3D plane equation for `query->height` (stored as Q16 metres), returning `COURSE_SURFACE_NONE`
  on miss.
- **Lap distance interpolation (`interpolateCourseDistance()`):** projects the query onto the start and end planes of
  its resolved section, weights by `a->outScale` and `a->inScale` (`t = u / (u + v)`), and wraps both the section span
  and final distance into `[0, course->length]`.

## Worked relocation and section-walk traces

1. **Header and section offset calculation:** `CourseData` places `sections[0]` at byte offset `448` (`0x1c0`), with
   `sizeof(CourseSection) = 64` bytes. For `sectionCount = 2`, the first `CourseWallList` (`sections[0].walls`) begins
   at `448 + 2 * 64 = 576` (`0x240`).
2. **Local plane-walk tie-breaking (`resolveCourseSection()`):** consider three successive parallel section planes at
   `x = 0`, `x = 10`, and `x = 20` with unit normals `(+1, 0, 0)`, starting at section `0` (`x = 0`):
   - Query `x = 10`: forward loop tests next section `1` (`x = 10`, `dot = 0.0f`, not `< 0`, advances to `1`), then
     tests section `2` (`x = 20`, `dot = -10.0f < 0`, breaks at `1`). Backward loop tests section `1` (`dot = 0.0f`,
     not `> 0`, retreats to `0`), then tests section `0` (`dot = +10.0f > 0`, breaks), returning section `0`.
   - Query `x = 11`: forward loop advances to `1` (`dot = +1.0f`), stops before `2` (`dot = -9.0f`), and backward loop
     stops immediately at `1` (`dot = +1.0f > 0`), returning section `1`.

Proof: `src/race/course_loader.cpp`, `initializeCourseArena()`, `shutdownCourseArena()`, `RaceCourse::load()`, `RaceCourse::unload()`; `src/race/course_surface.cpp`, `relocateCourse()`, `getWallListEnd()`, `getSurfaceListEnd()`, `relocateCameraShots()`, `resolveCourseSection()`, `findNearestCourseSection()`, `interpolateCourseDistance()`, `queryCourseSurface()`, `querySectionSurface()`; `src/system/unit_arena.cpp`; `src/graphics/model_submit.cpp`, `relocateCourseScene()`; `src/app/main.cpp`; `include/race/course.h`, `include/system/unit_arena.h`, `include/graphics/mesh.h`, `include/ai/enemy_lines.h`.
