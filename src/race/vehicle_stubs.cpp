/* Demo-build race mode rule stubs returning 0 for Gran Turismo 2 mode queries. */
struct CarState;

/* Returns the race mode rule class (always 0 in this demo build). */
int getRaceModeRuleClass(void)
{
    return 0;
}

/* Returns the per-car mode rule class (always 0 in this demo build). */
extern "C" int getCarModeRuleClass(CarState *)
{
    return 0;
}

/* Reports whether the car runs under licence-test or time-trial rules (always 0 here). */
extern "C" int isCarInTimedMode(void)
{
    return 0;
}

/* Reports whether the race is outside licence-test and time-trial modes (always 0 here). */
extern "C" int isOutsideTimedModes(void)
{
    return 0;
}
