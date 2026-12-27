/* RaceContext lifecycle, entry/course ownership, and countdown frame clock. */
#include "race.h"

RaceContext::RaceContext()
{
    entries = 0;
    course = 0;
    timeLimit = 0;
    timeRemaining = 0;
}

RaceContext::~RaceContext()
{
    deleteEntries();
    deleteCourse();
}

/* Deletes the owned RaceEntryBase collection and clears entries to null. */
void RaceContext::deleteEntries()
{
    delete entries;
    entries = 0;
}

/* Replaces the owned RaceEntryBase collection after deleting any previous instance. */
void RaceContext::setEntries(RaceEntryBase *entries)
{
    deleteEntries();
    this->entries = entries;
}

/* Deletes the owned RaceCourse and clears course to null. */
void RaceContext::deleteCourse()
{
    delete course;
    course = 0;
}

/* Replaces the owned RaceCourse after deleting any previous instance. */
void RaceContext::setCourse(RaceCourse *course)
{
    deleteCourse();
    this->course = course;
}

/* Resets timeRemaining to timeLimit and returns the reset value. */
int RaceContext::resetClock()
{
    timeRemaining = timeLimit;
    return timeRemaining;
}

/* Decrements timeRemaining by one frame when a nonzero timeLimit is active. */
void RaceContext::tickClock()
{
    if (timeLimit && timeRemaining)
        --timeRemaining;
}

void doNothingInRaceContext(void)
{
}

/* Returns nonzero when a timeLimit is configured and timeRemaining has reached zero. */
int RaceContext::isTimeUp()
{
    if (!timeLimit)
        return 0;
    return timeRemaining == 0;
}
