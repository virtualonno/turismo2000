/* Race heap allocator wrapper, RaceContext factory, and class-specific new/delete operators. */

#include "pdistd.h"
#include "race_festival.h"

static pdistd::Allocator g_raceHeap(0);

/* Configures the backing memory buffer for the race object heap. */
void addRaceHeapMemory(void *base, unsigned int size)
{
    g_raceHeap.setMemory(base, size);
}

/* Allocates and wires a RaceContext, its entry list, course, and RACE_CARS entry cars. */
extern "C" RaceContext *createRaceContext(int)
{
    RaceContext *context = new RaceContext;
    RacePS2FestivalEntry *entries = new RacePS2FestivalEntry;
    RaceCourse *course = new RaceCourse;
    context->setEntries(entries);
    context->setCourse(course);
    context->timeLimit = 2 * 60 * FRAME_RATE;
    for (int i = 0; i < RACE_CARS; ++i) {
        RaceEntryCar *car = new RaceEntryCar;
        context->entries->add(car);
    }
    return context;
}

/* Class-specific 16-byte-aligned new/delete operators routing all race objects through g_raceHeap. */

void *RaceBase::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RaceBase::operator delete(void *p, __SIZE_TYPE__)
{
    g_raceHeap.free(p);
}

void *RaceCourse::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RaceCourse::operator delete(void *course)
{
    g_raceHeap.free(course);
}

void *RaceEntryBase::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RaceEntryBase::operator delete(void *p, __SIZE_TYPE__)
{
    g_raceHeap.free(p);
}

void *RaceEntryCar::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RaceEntryCar::operator delete(void *p)
{
    g_raceHeap.free(p);
}

void *RaceContext::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RaceContext::operator delete(void *p)
{
    g_raceHeap.free(p);
}

void *RacePS2Festival::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RacePS2Festival::operator delete(void *p, __SIZE_TYPE__)
{
    g_raceHeap.free(p);
}

void *RacePS2FestivalEntry::operator new(__SIZE_TYPE__ size)
{
    return g_raceHeap.allocate(size, 16);
}

void RacePS2FestivalEntry::operator delete(void *p, __SIZE_TYPE__)
{
    g_raceHeap.free(p);
}
