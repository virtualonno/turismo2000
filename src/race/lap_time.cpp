#include "c_library.h"
#include "race_simulation.h"

extern "C" void formatLapTime(char *out, int time)
{
    if (time == NO_LAP_TIME) {
        strcpy(out, "--:--:---");
        return;
    }

    int digit;
    digit = 0;
    while (time >= 600000) {
        time -= 600000;
        digit++;
    }
    *out++ = '0' + digit;
    digit = 0;
    while (time >= 60000) {
        time -= 60000;
        digit++;
    }
    *out++ = '0' + digit;
    *out++ = ':';

    digit = 0;
    while (time >= 10000) {
        time -= 10000;
        digit++;
    }
    *out++ = '0' + digit;
    digit = 0;
    while (time >= 1000) {
        time -= 1000;
        digit++;
    }
    *out++ = '0' + digit;
    *out++ = ':';

    digit = 0;
    while (time >= 100) {
        time -= 100;
        digit++;
    }
    *out++ = '0' + digit;
    digit = 0;
    while (time >= 10) {
        time -= 10;
        digit++;
    }
    *out++ = '0' + digit;
    *out++ = '0' + time;
    *out = '\0';
}

/* Both are empty in this program. */
extern "C" void recordSplitTime(RaceSimulation *, int, int, int, unsigned int, unsigned int, int)
{
}

extern "C" void handleLapCompletion(RaceSimulation *, int, int, unsigned int, unsigned int,
                                    short, int)
{
}
