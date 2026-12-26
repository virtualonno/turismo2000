# Menu objects and scripts

Every menu widget inherits from `gt2k_menu::Object` (`src/boot/menu_object.cpp`, `include/gt2k_menu.h`) and lives in
`g_menuObjectHeap`. `TopMenu::update()` and `TopMenu::draw()` traverse the single global tree rooted at
`g_menuObjectRoot` (`0x0026a640`). Both GNU v2 virtual table entries (`VtableEntry`) and nonvirtual pointer-to-member
function descriptors (`MemberFunction`, `include/vtable.h`) occupy 8 bytes (`short delta`, `short index`, `void *fn`),
distinguished by `index`: `0` (or slot index) for vtable entries vs `-1` for direct member-function pointers in
`g_menuScriptHandlers` (`0x0026aa90`, 24 × 8 = 192 bytes in `src/data/command_handlers.c`).

## Object tree lifecycle and script dispatch

`ObjectRoot::updateList()` visits each sibling in depth-first pre-order:

- **`ACTIVE`:** invokes virtual `object->update()`, then recurses into `object->first`.
- **`FINISHING`:** calls `object->onRemove()` if `notifyOnRemove` is set, marks every direct child `FINISHING`, sets
  `object->state = DEAD`, and recurses into `object->first` (so children transition to `DEAD` in the same pass).
- **`DEAD`:** unlinks `object` from `parent->first` / `parent->last` / sibling pointers and calls `delete object` on
  the **subsequent** frame visit, returning its memory to `g_menuObjectHeap`.

`ObjectRoot::drawList()` draws active nodes pre-order (`draw()`, children, `afterDraw()`). `Transitive<1>` and
`Transitive<2>` drawables (`include/menu_drawable.h`, `src/boot/menu_drawables.cpp`) own one or two `ScriptTrack`
instances stepped during `update()`.

```mermaid
flowchart TD
  U["TopMenu::update() -> ObjectRoot::updateList()"] --> S{"object->state"}
  S -->|"ACTIVE"| V["virtual object->update() -> children"]
  S -->|"FINISHING"| F["optional onRemove() -> mark children FINISHING -> state=DEAD -> children"]
  S -->|"DEAD (next visit)"| D["unlink from parent/siblings -> delete object (g_menuObjectHeap)"]
  V --> T["ScriptTrack::run(target) [if !commands return]"]
  T --> H["command = &commands[index] (48 B MenuScriptCommand)"]
  H --> G["(this->*g_menuScriptHandlers[opcode])(command, target) [0x0026aa90, 24 x 8 B]"]
  G -->|"opcode 23 (MENU_SCRIPT_CALL)"| CB["command->args.callback(target)"]
  CB --> Y{"return value == 1?"}
  G --> Y
  Y -->|"0 (continue)"| H
  Y -->|"1 (yield frame)"| END["return to updateList()"]
```

## 24-opcode `ScriptTrack` interpreter

Each `MenuScriptCommand` (`include/menu_script.h`) occupies 48 bytes: `opcode`, `yield` flag, five `float values[5]`,
and an `args` union holding integer parameters or a `MenuScriptCallback` pointer. `ScriptTrack::run()`
(`src/boot/menu_script.cpp`) returns immediately if `commands == 0`; otherwise it dispatches through
`g_menuScriptHandlers[command->opcode]` in a tight loop until a handler returns `command->yield == 1`:

- **Control flow (0–5, 11, 23):** `next`, `jump` (relative `index += args.numbers[0]`), `repeat`, `restart`, `wait`
  (`int(values[0] * 60.0f)` frames), `finish` (`target->finish()`), `skip`, and `call` (indirect callback edge
  `args.callback(target)`).
- **Geometry and shrink/step (6–10, 17–20):** `setRect`, `moveBy`, `moveTo`, `scaleBy`, `scaleTo`, `setShrink`,
  `stepShrink`, `setStep`, `stepStep`.
- **Colour and generic script slots (12–16, 21–22):** `setColor`, `setVertexColor`, `stepColor`, `stepVertexColors`,
  `fadeToColor`, `setParams`, and `stepParams` (writing `Drawable`'s four generic script slots, interpreted by `Model`
  as blur/mirror, `PeakLight` as extent, `RulerMpeg` as displacement, and `Drawable` as blend weight).

## Worked script execution trace (`g_menuFadeOutScript`)

`createMenuFadeOut()` attaches `g_menuFadeOutScript` (`src/data/menu_dispatch.c`, offset `+840` inside `MenuConstants`,
four commands past `g_menuFadeInScript` at `+648`):

1. **Command 0 (`MENU_SCRIPT_SET_COLOR`, `yield = 0`):** writes RGBA `(0, 0, 0, 0)` to all four corners, increments
   `index` to `1`, and returns `0`, continuing in the same frame.
2. **Command 1 (`MENU_SCRIPT_STEP_COLOR`, `values = {0, 0, 0, 2.0f, 0.5f}`, `yield = 1`):** on first execution
   (`frames == UNSET`), initializes `frames = int(0.5f * 60.0f) = 30`. Across 30 frames (`--frames` from `29` down to
   `0`), each invocation adds `2.0f * (1.0f / 60.0f) = 1 / 30` to all four vertices' alpha (`ADD_CLAMPED` saturating at
   `1.0`) and returns `yield = 1`.
3. **Invocation 31:** `--frames` reaches `-1 < 0`, resets `frames = UNSET`, advances `index` to `2`, and still returns
   `yield = 1`.
4. **Invocation 32:** command 2 (`MENU_SCRIPT_CALL`, `yield = 0`) invokes `setMenuTransitionSignalPositive()`,
   advances `index` to `3`, and continues immediately to command 3 (`MENU_SCRIPT_JUMP`, `args.numbers[0] = 0`,
   `yield = 1`), which leaves `index = 3` and yields every subsequent frame until the object finishes.

In contrast, opcode 16 (`ScriptTrack::fadeToColor()`) computes `(target - current) / duration * 60.0f` instead of
dividing by `60.0f`, scaling the colour step by 3,600 and saturating on the first frame ([findings.md](../findings.md)).
Separately, `Timer` (`src/boot/menu_timer.cpp`) schedules one-shot callbacks after `int(seconds * 60.0f)` updates
without using `ScriptTrack`.

Proof: `src/boot/menu_object.cpp`, `ObjectRoot::updateList()`, `ObjectRoot::drawList()`; `src/boot/menu_drawables.cpp`; `src/boot/menu_script.cpp`, `ScriptTrack::run()`, `ScriptTrack::stepColor()`, `ScriptTrack::fadeToColor()`, `ScriptTrack::call()`, `ScriptTrack::jump()`; `src/boot/menu_timer.cpp`; `src/boot/taiken_sequence.cpp`, `createMenuFadeOut()`; `include/gt2k_menu.h`, `include/menu_drawable.h`, `include/menu_script.h`, `include/vtable.h`; `src/data/command_handlers.c`, `g_menuScriptHandlers`; `src/data/menu_dispatch.c`, `g_menuFadeInScript`, `g_menuFadeOutScript`.
