// a realm's time as its sun's time of day, "14:05": a minute is under a second played, so a fight's lines differ
static void game_log_clock_text(ecs* world, entity log, double time, char* text, uint size) {
    const entity realm = zox_get_link(world, zox_get_parent(world, log), RealmLink);
    const entity sun = zox_valid(realm) ? zox_get_child_by_id(world, realm, zox_id(Sun)) : 0;
    const float day = sun_time_of_day(time, sun ? zox_getv(sun, DayLength) : sun_day_length,
        sun ? zox_getv(sun, DayStart) : sun_day_start);
    const int minutes = (int) (day * 24 * 60);
    snprintf(text, size, "%02i:%02i", minutes / 60 % 24, minutes % 60);
}
