# Meshes and reflections

Scene and car rendering sits above PGL in `src/graphics/car_model.cpp`, `src/graphics/mesh_submit.cpp`,
`src/graphics/material_callback.cpp`, `src/graphics/model_submit.cpp`, `src/race/course_background.cpp`,
`src/race/background_quad.cpp`, `src/race/race_entry.cpp`, and `src/race/race_festival.cpp` (`include/graphics/car_model.h`,
`include/graphics/mesh.h`, `include/graphics/material_callback.h`, `include/graphics/pglu_texture.h`).

## Model archive, pass lists, and VU0 clip flags

`loadCarModels("car.dat")` loads six `CarModelFile` slots (each with three LOD levels of `Mesh` + `TexFile`) and
relocates every `MeshPart` (`relocateCarModelFile()` -> `relocateMesh()`). Each `MeshPart` carries eight 12-byte
bounding-box corners (`MeshCorner`) and six pass slots: `MESH_SOLID`, `MESH_SOLID_DETAIL`, `MESH_BLENDED`,
`MESH_REFLECTION`, `MESH_REFLECTION_LIGHT`, and `MESH_OVERLAY`.

- **VU0 part culling:** `drawMeshPart()` and `drawMesh()` load the combined transform into VU0 (`pgluLoadVuTransform()`
  followed by `vu0Nop()` — four `vnop` instructions in `include/system/ee_vu0.h` before reading clip flags) and test all eight
  bounding-box corners against `CLIP_ALL = 0x3f`. When `rejectClippedMeshParts(1)` is active (enabled for course
  scenery, disabled for cars and showroom), any corner hitting `CLIP_FAR = 0x10` rejects the part immediately.
- **Pass ordering:** `drawMesh()` renders all visible parts in six sequential passes (alpha-tested `MESH_SOLID`,
  course-only `MESH_SOLID_DETAIL`, depth-write-off `MESH_BLENDED`, black-fog `MESH_REFLECTION`, course-only specular
  `MESH_REFLECTION_LIGHT`, and `MESH_OVERLAY`). `drawMeshPart()` renders one car part through the four non-course
  passes (`MESH_SOLID`, `MESH_BLENDED`, `MESH_REFLECTION`, `MESH_OVERLAY`), applying `pglDepthBias(2.0f)` on
  `MESH_REFLECTION` during races (`g_meshDepthBiasEnabled`).
- **LOD cutoff:** `CarModel::selectLevel()` projects the body bounding box via `getMeshPartWidth()` to pick LOD `0`,
  `1`, or `2`. `CarModel::drawWheel()` and `CarModel::drawShadow()` return immediately when `level >= 2`.

```mermaid
flowchart TD
  L["loadCarModels('car.dat') -> relocateCarModelFile() -> relocateMesh() [6 cars x 3 LOD]"]
  D["RacePS2Festival::draw()"] --> ENV["renderEnvironmentMap(256x256 PSMCT16) -> 4 x 120-deg views + scene->reflectionImage overlay"]
  ENV --> SC["32-bit color + Z24 depth -> sky (depth clear) -> background x0.01 (depth clear) -> course mesh"]
  SC --> CAR["for each visible car: RaceEntryCar::draw() -> drawMeshPart(Body/Wheel/Shadow)"]
  CAR --> CB["pgluDrawTstripList() -> CarModelMaterialCallback::onMaterial(id) [g_carColorCounts at 0x0029b418]"]
  CB --> FX["UTexPool::draw() -> [if CAMERA_SHOT_PARTICLES] drawParticleField() -> pgluDrawFlare() -> pglAccum(LOAD, 1.0)"]
```

## Dynamic reflection capture and material callback

Before drawing the main 640×224 race scene, `RacePS2Festival::draw()` uploads `scene->environmentTextures` and
`scene->skyTextures` into the two `TransientTextureBuffers` slots, places `DynamicEnvmapCamera` at the focus car
(15 degrees pitch, 0.8 m height, looking backward), and calls `renderEnvironmentMap()` (`src/race/course_background.cpp`)
to render four 120-degree faces of simplified scenery into a 256×256 `PGL_PSMCT16` target, compositing
`scene->reflectionImage` additively on top.

Each strip's 16-bit material ID splits into `newTexture = id & 0x1ff` (bits `0..8`) and `newMaterial = id >> 9` (bits
`9..15`). `CarModelMaterialCallback::onMaterial()` (`src/graphics/car_model.cpp`) reads `g_carColorCounts` (`0x0029b418`
in `src/graphics/car_model.cpp`) and `g_carDefaultColors`:

### Worked material ID and LOD trace

Suppose car index `1` (which has `g_carColorCounts[1] = 8` colours and `g_carDefaultColors[1] = 5`) is painted with
`color = 4` and submits a strip with changed ID `0x0202`:

1. `newTexture = 0x0202 & 0x1ff = 2`; `newMaterial = 0x0202 >> 9 = 1`.
2. Because `newTexture != 0` and `newTexture != 511` (`ReflectionTexture`), the callback uploads the LOD's `TexFile`
   into `TransientTextureBuffers` if the bank changed, computes `variant = (4 + 5) % 8 = 1`, and binds texture register
   entry `(2 - 1) * 8 + 1 = 9`.
3. Because `newMaterial == 1` and `materials != 0`, it binds `materials[0]` (`m - 1`), zeroes emission via
   `g_blackEmission` if `brakeLights == 0`, and copies `materials[0].diffuse` into `PGL_AMBIENT`.
4. **Special IDs:** `newTexture == 0` skips texture binding completely; `newTexture == 511` (`0x1ff`) resets texture
   state, binds `imageAddress` (the 256×256 `PGL_PSMCT16` reflection target), and enables `PGL_BLEND_ADD_FIXED`.
5. **Coarse LOD:** at `level == 2`, `CarModel::drawBody()` draws the body mesh while `drawWheel()` and `drawShadow()`
   return before calling `drawMeshPart()`.

Proof: `src/graphics/car_model.cpp`, `loadCarModels()`, `relocateCarModelFile()`, `CarModelMaterialCallback::onMaterial()`, `CarModel::selectLevel()`, `CarModel::drawWheel()`, `CarModel::drawShadow()`; `src/graphics/mesh_submit.cpp`, `relocateMesh()`, `drawMeshPart()`, `drawMesh()`, `getMeshPartWidth()`; `src/graphics/material_callback.cpp`; `src/graphics/model_submit.cpp`, `relocateCourseScene()`, `drawCourseSky()`, `drawCourseBackground()`, `drawCourseMesh()`; `src/race/course_background.cpp`, `renderEnvironmentMap()`; `src/race/background_quad.cpp`; `src/race/race_entry.cpp`, `RaceEntryCar::draw()`; `src/race/race_festival.cpp`, `RacePS2Festival::draw()`; `include/graphics/car_model.h`, `include/graphics/mesh.h`, `include/graphics/material_callback.h`, `include/graphics/pglu_texture.h`.
