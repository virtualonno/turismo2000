# Showroom

The 3D car rotating behind the menu is owned by the 1,304-byte global `g_menuShowroom` (`0x002693b8` in
`src/menu/showroom.cpp`), driven by `gt2k_menu::Model` (`src/menu/menu_model.cpp`) and `MenuCarCamera`
(`src/camera/menu_car_camera.cpp`, `src/camera/simple_camera.cpp`). Every frame `MenuShowroom::draw()` (`src/menu/showroom.cpp`)
uploads a 256×256 16-bit reflection map (`menu/sphere.raw`, 131,072 bytes) into a transient `PGL_PSMCT16` surface,
allocates a `PGL_PSMZ24` depth buffer and optional `PGL_PSMCT32` offscreen colour buffer (`blended != 0`), renders the
car body, shadow, and four wheels, and composites the result onto the menu frame buffer.

## Initialization, update, and draw flow

`MenuShowroom::initialize()` calls `buildCarPhysicsForModel(&physics, 0)` (selecting row 0 of `g_raceCarSpecs`), sets
`MenuCarCamera` to angles `(5.0, 270.0, 0.0)`, position `(0.0, 0.0, 3.5)`, frustum `(-320, 320, -224, 224, 0.1, 1000.0, 640.0)`,
and orbit spin `-0.2` degrees per tick. On the menu scene graph, `TaikenSequence` creates two `Model` nodes: one for
the upright car (`params[2] <= 0.0f`) and one for the floor reflection (`params[2] > 0.0f`).

```mermaid
flowchart TD
  MU["Model::update() -> Transitive<1>::update()"] --> UC["MenuShowroom::updateCamera() -> MenuCarCamera::update(&g_idleControl)"]
  MD["Model::draw() [read colors[0], params[0..2]]"] --> SD["MenuShowroom::draw() [select car 0, color, Lit/Dark, upload 256x256 PSMCT16 reflection]"]
  SD --> AA{"antialias == 0?"}
  AA -->|"yes"| D1["pglField(CURRENT) -> drawCar() [1 pass]"]
  AA -->|"no, blended && !mirrored"| D2["alloc firstPass -> drawCar() (accum 0.5) -> pglOffsetY(0.25) -> drawCar() (accum 0.5)"]
  AA -->|"no, mirrored or !blended"| D3["drawCar() [1 pass]"]
  D1 --> C["drawCar(): !mirrored -> shadow + PGL_BACK; mirrored -> scale(1,-1,1) + PGL_FRONT -> body + 4 wheels"]
  D2 --> C
  D3 --> C
  C --> COMP{"blended != 0?"}
  COMP -->|"!mirrored"| C1["PGL_BLEND_ALPHA (1.0) nearest blit to screen"]
  COMP -->|"mirrored"| C2["PGL_BLEND_ADD_FIXED (0.125) x blurSamples jitter blits"]
```

## Pass selection, lights, and wheel transforms

- **`Model::draw()` parameter binding:** copies `colors[0]` into `blendColor`; if `params[0] > 0.0f || params[1] > 0.0f`,
  calls `setBlur(params[0], params[1])`, otherwise resets `blurSamples = 1`; sets `mirrored = (params[2] > 0.0f)`.
- **Antialiasing and brake lights:** `TaikenSequence::update()` sets `antialias = 0` when `BUTTON_SELECT` is held (`1`
  otherwise) and `brakeLights = 1` when any shoulder button (`0x000f`) is held (`CarModel::Lit` vs `CarModel::Dark`).
  When `antialias != 0`, `blended != 0`, and `!mirrored`, `MenuShowroom::draw()` allocates `firstPass`, copies the
  current frame buffer into it, draws the car twice (second pass offset by `pglOffsetY(0.25f)`), and accumulates each
  pass with weight `0.5f`. A mirrored pass never enters that two-draw branch.
- **Lighting and culling:** `MenuShowroom::applyLights()` loads upright key/fill vectors (`g_menuShowroomKeyLight`,
  `g_menuShowroomFillLight`) for `!mirrored` and inverted reflection lights (`g_menuReflectionKeyLight`,
  `g_menuReflectionFillLight`) for `mirrored`. `drawCar()` translates `(0, -0.5, 0)` and then draws the shadow at
  `y = -0.175` with `PGL_BACK` when upright; when mirrored, it skips the shadow, applies an additional `(0, -0.35, 0)`
  translation, scales `(1, -1, 1)`, and switches to `PGL_FRONT`.

### Worked pass and wheel-index trace

1. **Blended composite boundary:** for a `Model` node with `params = {0.0f, 0.0f, 1.0f}`, `params[0]` and `params[1]`
   are nonpositive so `blurSamples = 1`, and `params[2] > 0.0f` sets `mirrored = 1`. Even with `antialias = 1`, the
   branch skips the two-pass accumulation, executes one mirrored `drawCar()`, and composites with
   `pglBlendFunc(PGL_BLEND_ADD_FIXED, 0.125f)` once at `offsets[0]` (the local 8-tap offset table in `MenuShowroom::draw()`). For `params[2] = 0.0f` with
   `blended = 1` and `antialias = 1`, it executes the two half-weight passes and composites with `PGL_BLEND_ALPHA`.
2. **Wheel index 3 (right rear) transform:** in `drawCar()`, `axle = i >> 1 = 1` (rear) and `side = i & 1 = 1` (odd,
   right). Translation places the wheel at `(+halfTracks[1], rideOffset - restLength, +wheelbase / 2) / 4096.0f`. Toe
   and camber undergo the double angle conversion documented in [findings.md](../findings.md): `toe * 6.283185307f / 4096.0f`
   converts Q12 turns to radians before passing into degree-taking `pgluRotateY()`, which scales again by
   `0.017453292f` ($\pi / 180$). Because `side == 1`, `+ 180.0f` is added **after** the first conversion, so the
   180-degree wheel flip retains full degree scale while toe and camber shrink by $\pi / 180$.

Proof: `src/menu/menu_model.cpp`, `Model::update()`, `Model::draw()`; `src/camera/menu_car_camera.cpp`, `MenuCarCamera::update()`; `src/camera/simple_camera.cpp`; `src/menu/showroom.cpp`, `MenuShowroom::initialize()`, `MenuShowroom::applyLights()`, `MenuShowroom::drawCar()`, `MenuShowroom::draw()`; `src/menu/taiken_sequence.cpp`, `TaikenSequence::update()`; `include/menu/menu_showroom.h`, `include/menu/menu_widgets.h`, `include/camera/camera.h`; `src/menu/showroom.cpp`, `g_menuShowroom`.
