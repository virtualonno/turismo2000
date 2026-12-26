#include <eekernel.h>
#include <sif.h>
#include <sifdev.h>
#include "sound_driver.h"
#include "spu2_remote.h"

extern const unsigned short g_soundPitchTable[384];    /* 0x4000 and up, an octave in 384 steps */

void startVolumeFade(struct SeqFadeState *fade, int from, int to, int milliseconds)
{
    int difference = to - from;
    int negative, ticks, step, remainder, direction;

    if (!difference) {
        fade->count = 0;
        return;
    }
    if (difference > 0) {
        negative = 0;
    } else {
        negative = 1;
        difference = -difference;
    }
    ticks = milliseconds * g_sequencer.rate / 1000;
    if (!ticks)
        ticks = 1;
    step = difference / ticks;
    remainder = difference % ticks;
    direction = remainder != 0;
    if (negative) {
        step = -step;
        direction = -direction;
    }
    fade->step = step;
    fade->direction = direction;
    fade->remainder = remainder;
    fade->total = ticks;
    fade->error = ticks >> 1;
    fade->count = ticks;
}

/* The test should be of error. As remainder is never negative, the correction never
   happens, and a fade ends short of its goal by the remainder. */
int stepVolumeFade(struct SeqFadeState *fade)
{
    int delta;

    if (fade->count == 0) {
        return 0;
    }
    fade->count--;
    delta = fade->step;
    if (fade->direction != 0) {
        fade->error -= fade->remainder;
        if (fade->remainder < 0) {
            delta += fade->direction;
            fade->error += fade->total;
        }
    }
    return delta;
}

void fadeSequenceVolume(struct Sequence *sequence, unsigned short volume, int milliseconds)
{
    sequence->fade.count = 0;
    startVolumeFade(&sequence->fade, sequence->volume, volume, milliseconds);
}

void fadeSequencerVolume(unsigned short volume, int milliseconds)
{
    g_sequencer.fade.count = 0;
    startVolumeFade(&g_sequencer.fade, g_sequencer.volume, volume, milliseconds);
}

void uploadSoundSamples(unsigned int address, const unsigned char *data, unsigned int size)
{
    sceSifDmaData dma;
    unsigned char *buffer;
    int id;

    if (size == 0)
        return;
    buffer = (unsigned char *)sceSifAllocIopHeap((size + 63) & ~63);
    dma.data = (unsigned int)data;
    dma.addr = (unsigned int)buffer;
    dma.size = size;
    dma.mode = 0;
    FlushCache(0);
    id = sceSifSetDma(&dma, 1);
    while (sceSifDmaStat(id) >= 0)
        ;
    sceSpu2Remote(1, SPU2_SET_TRANSFER_ADDRESS, address);
    sceSpu2Remote(1, SPU2_SET_TRANSFER_MODE, 0);
    sceSpu2Remote(1, SPU2_WRITE, buffer, size);
    sceSpu2Remote(1, SPU2_WAIT_TRANSFER, 1);
    sceSifFreeIopHeap(buffer);
}

struct SoundInstBank *relocateInstrumentBank(struct SoundInstBank *bank, unsigned int sampleBase)
{
    unsigned int delta, i;

    if (bank->header.magic != INSTRUMENT_BANK_MAGIC)
        return 0;
    delta = (unsigned int)bank - bank->header.base;
    bank->header.base = (unsigned int)bank;
    bank->header.sampleData += delta;
    bank->samples = (struct SoundSample *)((char *)bank->samples + delta);
    bank->programs = (struct SoundProgram **)((char *)bank->programs + delta);
    for (i = 0; i < bank->programCount; i++)
        *(unsigned int *)&bank->programs[i] += delta;
    if (sampleBase) {
        unsigned int sampleDelta = sampleBase - bank->header.sampleBase;
        bank->header.sampleBase = sampleBase;
        for (i = 0; i < bank->sampleCount; i++)
            bank->samples[i].sampleAddress += sampleDelta >> 3;
    }
    return bank;
}

unsigned short getNotePitch(int note, int baseNote)
{
    int shift = -2;
    unsigned short pitch;

    note -= baseNote;
    if (note < 0) {
        do {
            note += 12 << 8;
            --shift;
        } while (note < 0);
    } else {
        while (note >= (12 << 8)) {
            note -= 12 << 8;
            ++shift;
        }
    }
    pitch = g_soundPitchTable[(unsigned int)note >> 3];
    if (shift > 0)
        return pitch << shift;
    return pitch >> -shift;
}
