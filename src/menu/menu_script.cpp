/* Menu script interpreter: dispatches 24 opcodes that advance, animate, colour, and finish menu drawables. */
#include "ee_fpu.h"
#include "menu_transitive.h"

using namespace gt2k_menu;

/* Indexed by MenuScriptOpcode. */
static int (ScriptTrack::*kMenuScriptHandlers[24])(const MenuScriptCommand *, Drawable *) = {
    &ScriptTrack::next,
    &ScriptTrack::jump,
    &ScriptTrack::repeat,
    &ScriptTrack::restart,
    &ScriptTrack::wait,
    &ScriptTrack::finish,
    &ScriptTrack::setRect,
    &ScriptTrack::moveBy,
    &ScriptTrack::moveTo,
    &ScriptTrack::scaleBy,
    &ScriptTrack::scaleTo,
    &ScriptTrack::skip,
    &ScriptTrack::setColor,
    &ScriptTrack::setVertexColor,
    &ScriptTrack::stepColor,
    &ScriptTrack::stepVertexColors,
    &ScriptTrack::fadeToColor,
    &ScriptTrack::setShrink,
    &ScriptTrack::stepShrink,
    &ScriptTrack::setStep,
    &ScriptTrack::stepStep,
    &ScriptTrack::setParams,
    &ScriptTrack::stepParams,
    &ScriptTrack::call,
};

/* Advance to the next menu-script command. */
int ScriptTrack::next(const MenuScriptCommand *command, Drawable *)
{
    ++index;
    return command->yield;
}

/* Move the script cursor by the command's signed jump distance. */
int ScriptTrack::jump(const MenuScriptCommand *command, Drawable *)
{
    index += command->args.numbers[0];
    return command->yield;
}

/* Loop by the command's relative distance until its repeat count is exhausted. */
int ScriptTrack::repeat(const MenuScriptCommand *command, Drawable *)
{
    if (repeats == UNSET)
        repeats = command->args.numbers[1];
    if (--repeats < 0) {
        repeats = UNSET;
        ++index;
    } else {
        index += command->args.numbers[0];
    }
    return command->yield;
}

/* Reset the script cursor to its first command. */
int ScriptTrack::restart(const MenuScriptCommand *command, Drawable *)
{
    index = 0;
    return command->yield;
}

/* Hold the current command for its duration in 60 Hz frames. */
int ScriptTrack::wait(const MenuScriptCommand *command, Drawable *)
{
    if (frames == UNSET)
        frames = (int)(command->values[0] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    }
    return command->yield;
}

/* Mark the target drawable as finished. */
int ScriptTrack::finish(const MenuScriptCommand *command, Drawable *target)
{
    target->finish();
    return command->yield;
}

/* Set the target drawable's position and dimensions. */
int ScriptTrack::setRect(const MenuScriptCommand *command, Drawable *target)
{
    target->setX(command->values[0]);
    target->setY(command->values[1]);
    target->setWidth(command->values[2]);
    target->setHeight(command->values[3]);
    ++index;
    return command->yield;
}

/* Move the target by a constant per-second offset for the command duration. */
int ScriptTrack::moveBy(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[2] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        target->addX(command->values[0] * (1.0f / 60.0f));
        target->addY(command->values[1] * (1.0f / 60.0f));
    }
    return command->yield;
}

/* Move the target toward a position at the requested speed. */
int ScriptTrack::moveTo(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET) {
        float x = target->getX(), y = target->getY();
        float dx = command->values[0] - x;
        float dy = command->values[1] - y;
        float distance = squareRoot(dx * dx + dy * dy);
        if (distance == 0.0f) {
            ++index;
            return command->yield;
        }
        float nx = dx / distance;
        float ny = dy / distance;
        step[0] = command->values[2] * nx * (1.0f / 60.0f);
        step[1] = command->values[2] * ny * (1.0f / 60.0f);
        frames = (int)(distance / command->values[2] * 60.0f);
    }
    if (--frames < 0) {
        target->setX(command->values[0]);
        target->setY(command->values[1]);
        frames = UNSET;
        ++index;
    } else {
        target->addX(step[0]);
        target->addY(step[1]);
    }
    return command->yield;
}

/* Change the target dimensions by constant per-second rates for the command duration. */
int ScriptTrack::scaleBy(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[2] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        target->addWidth(command->values[0] * (1.0f / 60.0f));
        target->addHeight(command->values[1] * (1.0f / 60.0f));
    }
    return command->yield;
}

/* Change the target dimensions toward a requested size at the requested speed. */
int ScriptTrack::scaleTo(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET) {
        float width = target->getWidth(), height = target->getHeight();
        float dx = command->values[0] - width;
        float dy = command->values[1] - height;
        float distance = squareRoot(dx * dx + dy * dy);
        if (distance == 0.0f) {
            ++index;
            return command->yield;
        }
        float nx = dx / distance;
        float ny = dy / distance;
        step[0] = command->values[2] * nx * (1.0f / 60.0f);
        step[1] = command->values[2] * ny * (1.0f / 60.0f);
        frames = (int)(distance / command->values[2] * 60.0f);
    }
    if (--frames < 0) {
        target->setWidth(command->values[0]);
        target->setHeight(command->values[1]);
        frames = UNSET;
        ++index;
    } else {
        target->addWidth(step[0]);
        target->addHeight(step[1]);
    }
    return command->yield;
}

/* Advance past the command without changing the target. */
int ScriptTrack::skip(const MenuScriptCommand *command, Drawable *)
{
    ++index;
    return command->yield;
}

/* Set the same RGBA colour on all four target vertices. */
int ScriptTrack::setColor(const MenuScriptCommand *command, Drawable *target)
{
    for (int i = 0; i < 4; ++i) {
        target->setVertexRed(i, command->values[0]);
        target->setVertexGreen(i, command->values[1]);
        target->setVertexBlue(i, command->values[2]);
        target->setVertexAlpha(i, command->values[3]);
    }
    ++index;
    return command->yield;
}

/* Set one target vertex's RGBA colour. */
int ScriptTrack::setVertexColor(const MenuScriptCommand *command, Drawable *target)
{
    int corner = command->args.numbers[0];
    target->setVertexRed(corner, command->values[0]);
    target->setVertexGreen(corner, command->values[1]);
    target->setVertexBlue(corner, command->values[2]);
    target->setVertexAlpha(corner, command->values[3]);
    ++index;
    return command->yield;
}

/* Apply per-frame RGBA changes to all four target vertices. */
int ScriptTrack::stepColor(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[4] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        for (int i = 0; i < 4; ++i) {
            target->addVertexRed(i, command->values[0] * (1.0f / 60.0f));
            target->addVertexGreen(i, command->values[1] * (1.0f / 60.0f));
            target->addVertexBlue(i, command->values[2] * (1.0f / 60.0f));
            target->addVertexAlpha(i, command->values[3] * (1.0f / 60.0f));
        }
    }
    return command->yield;
}

/* Apply per-frame RGBA changes to the two selected target vertices. */
int ScriptTrack::stepVertexColors(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[4] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        int first = command->args.numbers[0];
        target->addVertexRed(first, command->values[0] * (1.0f / 60.0f));
        target->addVertexGreen(first, command->values[1] * (1.0f / 60.0f));
        target->addVertexBlue(first, command->values[2] * (1.0f / 60.0f));
        target->addVertexAlpha(first, command->values[3] * (1.0f / 60.0f));
        int second = command->args.numbers[1];
        target->addVertexRed(second, command->values[0] * (1.0f / 60.0f));
        target->addVertexGreen(second, command->values[1] * (1.0f / 60.0f));
        target->addVertexBlue(second, command->values[2] * (1.0f / 60.0f));
        target->addVertexAlpha(second, command->values[3] * (1.0f / 60.0f));
    }
    return command->yield;
}

int ScriptTrack::fadeToColor(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET) {
        frames = (int)(command->values[4] * 60.0f);
        /* The steps are 3,600 times too large: * 60 should be / 60. The colour jumps to 0 or 1
           at once and gets its value with the last frame. */
        if (command->values[4] != 0.0f) {
            step[0] = (command->values[0] - target->getVertexRed(0)) / command->values[4] * 60.0f;
            step[1] =
                (command->values[1] - target->getVertexGreen(0)) / command->values[4] * 60.0f;
            step[2] = (command->values[2] - target->getVertexBlue(0)) / command->values[4] * 60.0f;
            step[3] =
                (command->values[3] - target->getVertexAlpha(0)) / command->values[4] * 60.0f;
        }
    }
    if (--frames < 0) {
        for (int i = 0; i < 4; ++i) {
            target->setVertexRed(i, command->values[0]);
            target->setVertexGreen(i, command->values[1]);
            target->setVertexBlue(i, command->values[2]);
            target->setVertexAlpha(i, command->values[3]);
        }
        frames = UNSET;
        ++index;
    } else {
        target->addVertexRed(0, step[0]);
        target->addVertexGreen(0, step[1]);
        target->addVertexBlue(0, step[2]);
        target->addVertexAlpha(0, step[3]);
        for (int i = 1; i < 4; ++i) {
            target->setVertexRed(i, target->getVertexRed(0));
            target->setVertexGreen(i, target->getVertexGreen(0));
            target->setVertexBlue(i, target->getVertexBlue(0));
            target->setVertexAlpha(i, target->getVertexAlpha(0));
        }
    }
    return command->yield;
}

/* Set the target's horizontal and vertical shrink factors. */
int ScriptTrack::setShrink(const MenuScriptCommand *command, Drawable *target)
{
    target->setShrinkX(command->values[0]);
    target->setShrinkY(command->values[1]);
    ++index;
    return command->yield;
}

/* Apply per-frame changes to the target's shrink factors. */
int ScriptTrack::stepShrink(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[2] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        target->addShrinkX(command->values[0] * (1.0f / 60.0f));
        target->addShrinkY(command->values[1] * (1.0f / 60.0f));
    }
    return command->yield;
}

/* Set the target's horizontal and vertical step values. */
int ScriptTrack::setStep(const MenuScriptCommand *command, Drawable *target)
{
    target->setStepX(command->values[0]);
    target->setStepY(command->values[1]);
    ++index;
    return command->yield;
}

/* Apply per-frame changes to the target's step values. */
int ScriptTrack::stepStep(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[2] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        target->addStepX(command->values[0] * (1.0f / 60.0f));
        target->addStepY(command->values[1] * (1.0f / 60.0f));
    }
    return command->yield;
}

/* Set the target's four effect parameters. */
int ScriptTrack::setParams(const MenuScriptCommand *command, Drawable *target)
{
    target->setEffectX(command->values[0]);
    target->setEffectY(command->values[1]);
    target->setEffectZ(command->values[2]);
    target->setEffectW(command->values[3]);
    ++index;
    return command->yield;
}

int ScriptTrack::stepParams(const MenuScriptCommand *command, Drawable *target)
{
    if (frames == UNSET)
        frames = (int)(command->values[4] * 60.0f);
    if (--frames < 0) {
        frames = UNSET;
        ++index;
    } else {
        /* All four passes update the same parameters, not separate corners. */
        for (int i = 0; i < 4; ++i) {
            target->addEffectX(command->values[0] * (1.0f / 60.0f));
            target->addEffectY(command->values[1] * (1.0f / 60.0f));
            target->addEffectZ(command->values[2] * (1.0f / 60.0f));
            target->addEffectW(command->values[3] * (1.0f / 60.0f));
        }
    }
    return command->yield;
}

/* Invoke the command callback on the target and advance the script. */
int ScriptTrack::call(const MenuScriptCommand *command, Drawable *target)
{
    command->args.callback(target);
    ++index;
    return command->yield;
}

/* Execute commands until the current command yields to the next frame. */
void ScriptTrack::run(Drawable *target)
{
    if (!commands)
        return;
    for (;;) {
        const MenuScriptCommand *command = &commands[index];
        if ((this->*kMenuScriptHandlers[command->opcode])(command, target) == 1)
            break;
    }
}
