/* Lap time mm:ss:mmm formatting and no-op split/lap completion hooks. */
#include "c_library.h"
#include "race_simulation.h"

/* Formats milliseconds as "mm:ss:mmm", or "--:--:---" when time equals NO_LAP_TIME. */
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

/* No-op lap completion hook invoked on start/finish crossing in this demo build. */
extern "C" void handleLapCompletion(RaceSimulation *, int, int, unsigned int, unsigned int,
                                    short, int)
{
}
