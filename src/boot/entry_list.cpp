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

void RaceContext::deleteEntries()
{
    delete entries;
    entries = 0;
}

void RaceContext::setEntries(RaceEntryBase *newEntries)
{
    deleteEntries();
    entries = newEntries;
}

void RaceContext::deleteCourse()
{
    delete course;
    course = 0;
}

void RaceContext::setCourse(RaceCourse *newCourse)
{
    deleteCourse();
    course = newCourse;
}

int RaceContext::resetClock()
{
    timeRemaining = timeLimit;
    return timeRemaining;
}

void RaceContext::tickClock()
{
    if (timeLimit && timeRemaining)
        --timeRemaining;
}

void doNothingInRaceContext(void)
{
}

int RaceContext::isTimeUp()
{
    if (!timeLimit)
        return 0;
    return timeRemaining == 0;
}
