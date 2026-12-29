# Menu flow

`runTopMenu()` (`src/menu/top_menu.cpp`) allocates a 1 MiB (`0x100000`-byte) `pdistd::Allocator` heap
(`g_menuObjectHeap`), installs a stack-local `TopMenu` as the active `GameObject`, constructs `TaikenSequence` under
`g_menuObjectRoot`, and puts the main thread to sleep via `SleepThread` until `closeTopMenu()` frees the heap and
wakes it with the `demonstration` flag (`0` for a player race, `1` for demo). Before the menu runs for the first time,
`playOpeningImages()` (`src/app/opening_image.cpp`) displays two splash images from `opening/logo.img` as separate
`OpeningImage` clients.

## Screen state machine (`TaikenSequence`)

`TaikenSequence` (`src/menu/taiken_sequence.cpp`, `include/menu/taiken_sequence.h`) attaches a `Control` to port 0, loads
`menu/texture.img` and `menu/sphere.raw`, opens `\MOVIE\TOPBG45.PSS;1` in `tmpMpeg::Background` looping mode, starts
menu music index `0`, and steps through seven screens (`INITIALIZE`, `TITLE`, `COLOR_SELECT`, `VARIANT_SELECT`,
`TRANSMISSION_SELECT`, `VIBRATION_SELECT`, `CLOSE`) at 60 Hz. Confirmation accepts any bit in
`CONFIRM_BUTTONS = BUTTON_START | BUTTON_CIRCLE | BUTTON_CROSS` (`0x0860`), not Start alone; cancellation accepts
`CANCEL_BUTTONS = BUTTON_TRIANGLE | BUTTON_SQUARE` (`0x0090`).

```mermaid
stateDiagram-v2
  [*] --> INITIALIZE : "runTopMenu() [1 MiB heap]"
  INITIALIZE --> TITLE : "initialize() [countdown=900, 60 Hz]"
  TITLE --> COLOR_SELECT : "CONFIRM_BUTTONS (0x0860)"
  TITLE --> CLOSE : "--countdown < 0 (*demonstration=1)"
  COLOR_SELECT --> TITLE : "CANCEL_BUTTONS (0x0090)"
  COLOR_SELECT --> VARIANT_SELECT : "CONFIRM_BUTTONS (0x0860)"
  VARIANT_SELECT --> COLOR_SELECT : "CANCEL_BUTTONS"
  VARIANT_SELECT --> TRANSMISSION_SELECT : "CONFIRM_BUTTONS"
  TRANSMISSION_SELECT --> VARIANT_SELECT : "CANCEL_BUTTONS"
  TRANSMISSION_SELECT --> VIBRATION_SELECT : "CONFIRM_BUTTONS"
  VIBRATION_SELECT --> TRANSMISSION_SELECT : "CANCEL_BUTTONS"
  VIBRATION_SELECT --> CLOSE : "CONFIRM_BUTTONS (*demonstration=0)"
  CLOSE --> [*] : "fadeOut -> finish layers -> stop movie -> release() -> closeTopMenu()"
```

Each screen uses an internal `phase` counter to coordinate entrance animations, input polling, and transition timers:

- **`TITLE` (`updateTitle()`):** phase 0 creates the title graphic, sets `countdown = 900` (15 seconds at 60 Hz),
  increments `phase` to `1`, and falls straight through into phase 1 on the same frame. Confirmation starts the
  showroom car and transitions to `COLOR_SELECT`; timeout sets `*demonstration = 1` and transitions to `CLOSE`.
- **`COLOR_SELECT` (`updateColorSelect()`):** Up/Down steps `choices[COLOR]` (`[0, 5)`, `MenuRange::CLAMP`), moving
  `g_menuSideRuler->row = COLOR_ROW + index`. Confirming starts the 2D background blur and advances to `VARIANT_SELECT`.
- **`VARIANT_SELECT` (`updateVariantSelect()`):** Left/Right steps `choices[VARIANT]` (`[0, 2)`, Normal vs Racing).
- **`TRANSMISSION_SELECT` (`updateTransmissionSelect()`):** Left/Right steps `choices[TRANSMISSION]` (`[0, 2)`,
  Automatic vs Manual).
- **`VIBRATION_SELECT` (`updateVibrationSelect()`):** Left increments `choices[VIBRATION]` (`1` = On, displayed on the
  left) and Right decrements it (`0` = Off, on the right). Confirmation sets `*demonstration = 0` and enters `CLOSE`.
- **`CLOSE` (`updateClosing()`):** plays `kMenuFadeOutScript` (`createMenuFadeOut()`), calls `finish()` on all
  layers once the transition signal clears, polls `g_menuMovie.stop()` and `g_menuMovie.stopped()`, calls `release()`
  (writing the four `MenuRange` indices back to `settings`, stopping music, deleting `tmpMpeg`, freeing reflection and
  texture buffers, detaching `control`), and calls `closeTopMenu(threadId)`.

## Title timeout, clamped color selection, and showroom overrides

1. **Title timeout vs confirmation precedence:** because phase 0 falls through into phase 1 on the first frame of
   `TITLE`, `--countdown` executes on frame 1 (900 -> 899). Without a confirm button press:
   - The 900th evaluation decrements `countdown` from `1` to `0` (`0 < 0` is false; menu stays on `TITLE`).
   - The 901st evaluation decrements `countdown` from `0` to `-1` (`-1 < 0` is true; sets `*demonstration = 1` and
     transitions to `CLOSE`).
   - Because `if (getPressedButtons(CONFIRM_BUTTONS))` precedes `else if (--countdown < 0)`, a fresh Cross, Circle, or
     Start press on that 901st frame takes precedence and enters `COLOR_SELECT` instead of demo mode.
2. **Clamped colour range (`MenuRange::step()`):** in `src/menu/menu_range.cpp`, `MenuRange::CLAMP` bounds `index` to
   `[first, limit - 1]` and returns `old != index`. For `choices[COLOR]` (`first = 0`, `limit = 5`), stepping `+1` at
   `index = 4` clamps back to `4` and returns `0` (`MENU_SOUND_BLOCKED` plays instead of `MENU_SOUND_MOVE`).
3. **Live showroom overrides during every screen:** `TaikenSequence::update()` runs before and after screen dispatch,
   clearing `g_menuShowroom.antialias` while `BUTTON_SELECT` is held (`1` otherwise) and setting
   `g_menuShowroom.brakeLights = 1` whenever any shoulder button in `0x000f` is held ([findings.md](../findings.md),
   [showroom](showroom.md)).

Proof: `src/app/opening_image.cpp`; `src/menu/top_menu.cpp`, `runTopMenu()`, `closeTopMenu()`; `src/menu/taiken_sequence.cpp`, `TaikenSequence::initialize()`, `TaikenSequence::updateTitle()`, `TaikenSequence::updateColorSelect()`, `TaikenSequence::updateVibrationSelect()`, `TaikenSequence::updateClosing()`, `TaikenSequence::update()`; `src/menu/menu_range.cpp`, `MenuRange::step()`; `src/menu/select_color_unit.cpp`; `src/menu/side_ruler.cpp`; `src/menu/ruler_unit.cpp`; `include/menu/taiken_sequence.h`, `include/system/control.h`, `include/menu/menu_widgets.h`.
