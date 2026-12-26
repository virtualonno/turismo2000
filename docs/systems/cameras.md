# Cameras

Race views are owned by `CameraSwitcher` (`src/boot/camera_switcher.cpp`), dispatching across `AutomobileCamera`
(`src/boot/automobile_camera.cpp`), `CourseCamera` (`src/boot/course_camera.cpp`), and the course's shot table
(`src/boot/course_surface.cpp`, `src/boot/course_loader.cpp`). `CameraSwitcher` initializes its projection frustum to
`left = -320`, `right = 320`, `bottom = -224`, `top = 224`, `nearPlane = 0.1`, `farPlane = 550.0`
(`src/data/mesh_floats.c`), and `distance = 320.0`, sharing `CameraBase` and `RaceCameraBase`
(`src/boot/camera_base.cpp`, `src/boot/race_camera.cpp`, `include/camera.h`, `include/mount_camera.h`,
`src/data/camera_vtables.c`).

## View selection state machine (`CameraSwitcher::update()`)

`RacePS2Festival::update()` ticks `race->tickClock()`, steps the simulation, and calls `camera.update(race, input)`:

```mermaid
stateDiagram-v2
  [*] --> MODE : "CameraSwitcher::update(race, input)"
  MODE --> MOUNT : "RACE_PLAYER -> goto carCamera"
  MODE --> REPLAY_FOCUS : "RACE_REPLAY -> Up (0x1000) / Down (0x4000) steps rank 1..count"
  MODE --> DEMO_FOCUS : "RACE_DEMO -> index = timeRemaining / 1200 (if >= count: index -= count)"
  REPLAY_FOCUS --> SHOT : "findCourseCameraShot(lap, linePosition / 65536.0f)"
  DEMO_FOCUS --> SHOT
  SHOT --> COURSE_CAM : "index >= 0 -> applyCourseCameraShot() -> CourseCamera"
  SHOT --> MOUNT : "index < 0 -> fallback to focusCar->camera (AutomobileCamera)"
  COURSE_CAM --> VIEW : "activeCamera->updateView(input); if changed -> continuous = 0"
  MOUNT --> VIEW
```

- **Car-mounted chase/bumper views (`AutomobileCamera`):** updates behind the focus car using a fixed 1/60-second
  angular spring (`src/boot/angle_step.cpp`) and preset offsets from `g_mountCameras` (`src/data/race_params.c`).
- **Trackside shots (`findCourseCameraShot()`, `applyCourseCameraShot()`):** converts Q16 `linePosition` to metres,
  wraps `lap` modulo `CameraShotList::period` when `period != 0 && lap > period`, and returns the first shot covering
  `[start, end)` (extending `end += length` for start-line straddlers). Four shot types exist:
  1. `CAMERA_SHOT_FIXED`: static world position, Euler angles, and zoom.
  2. `CAMERA_SHOT_MOUNT`: attaches one of `g_mountCameras` (`MOUNT_DRIVER` sets `VIEW_FROM_CAR`, hiding the car model).
  3. `CAMERA_SHOT_PATH`: samples a linear (`CameraPathPoint`, 16 B) or curved (`CameraPathCurve`, 56 B) path and aims at
     `vehicle->position + (0, 0.8, 0)` with linearly interpolated zoom.
  4. `CAMERA_SHOT_TRACKING`: samples a path and sets zoom dynamically to `clamp(distance / 3.0f, minZoom, maxZoom)`.
- **Curved-path stride defect:** `sampleCurvedPath()` scans segment lengths using `path->points[i].length` (16-byte
  stride) instead of `path->curves[i].start.length` (56-byte stride), reading `curves[0].scale` at `i = 1` and
  potentially indexing `path->curves[i]` out of bounds ([findings.md](../findings.md)).
- **Cut discontinuity flag:** when replay focus changes (`changed == 1`), `CameraSwitcher::update()` clears
  `camera->continuous = 0` so downstream audio Doppler and smoothing treat the frame as a camera cut.

## Worked replay rank and demo-window traces

With six cars (`count = 6`):

1. **Replay Up/Down rank wrap (`RACE_REPLAY`):** `step = (buttons & BUTTON_UP ? -1 : 0) + (buttons & BUTTON_DOWN ? 1 : 0)`.
   - Pressing `BUTTON_UP` (`0x1000`) while focusing place `1` gives `position = 0 <= 0`, wrapping via `position += 6` to
     place `6`, then scanning `entries->getEntry(0..5)` for `racePosition == 6` and setting `changed = 1`.
   - Pressing `BUTTON_DOWN` (`0x4000`) at place `6` gives `position = 7 > 6`, wrapping to place `1`.
   - Pressing both Up and Down on the same frame yields `step = -1 + 1 = 0`, cancelling with no focus change.
2. **Demo 20-second car rotation (`RACE_DEMO`):** demo mode indexes by **entry index** (`0..5`), not race rank, using
   `index = race->timeRemaining / (20 * FRAME_RATE)` (`timeRemaining / 1200`) with a single `if (index >= count) index -= count`
   subtraction rather than a modulo loop:
   - `timeRemaining = 6000`: `6000 / 1200 = 5` (entry 5).
   - `timeRemaining = 5999`: `5999 / 1200 = 4` (entry 4).
   - At `timeRemaining = 7200`, `7200 / 1200 = 6 >= 6` subtracts `6` once to yield `0`; in normal race flow,
     `race->tickClock()` decrements `7200 -> 7199` before `CameraSwitcher::update()` runs, so frame 1 evaluates
     `7199 / 1200 = 5` (entry 5).

Proof: `src/boot/camera_switcher.cpp`, `CameraSwitcher::CameraSwitcher()`, `CameraSwitcher::update()`, `CameraSwitcher::applyProjection()`; `src/boot/camera_base.cpp`; `src/boot/race_camera.cpp`; `src/boot/automobile_camera.cpp`; `src/boot/course_camera.cpp`; `src/boot/course_surface.cpp`, `findCourseCameraShot()`, `sampleLinearPath()`, `sampleCurvedPath()`, `applyCourseCameraShot()`; `src/boot/course_loader.cpp`, `RaceCourse::findCameraShot()`, `RaceCourse::applyCameraShot()`; `src/boot/angle_step.cpp`; `src/boot/race_festival.cpp`; `include/camera.h`, `include/mount_camera.h`, `include/course.h`; `src/data/mesh_floats.c`, `src/data/camera_vtables.c`.
