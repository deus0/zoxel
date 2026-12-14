// the device's battery (SDL's power info) for logs while play testing: its percent, and its drain an hour since the
//  first reading (-1 while unknown: no battery, charging, or too soon to tell)
int power_first_percent = -1;
double power_first_time = 0;

static inline int power_percent() {
#ifdef zox_sdl
    int seconds = 0, percent = -1;
    SDL_GetPowerInfo(&seconds, &percent);
    return percent;
#else
    return -1;
#endif
}

// percent drained an hour, from the first reading to now (now: seconds, any clock)
static inline float power_drain(int percent, double now) {
    if (percent < 0) {
        return -1;
    }
    if (power_first_percent < 0 || percent > power_first_percent) {     // first, or charged since
        power_first_percent = percent;
        power_first_time = now;
        return -1;
    }
    const double hours = (now - power_first_time) / 3600.0;
    return hours > 0.05 ? (float) ((power_first_percent - percent) / hours) : -1;
}
