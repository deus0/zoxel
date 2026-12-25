// The chance a ball holds what it hit: its power, times how worn down its target is
//  - health: its part of its most, 0 to 1; whole it's hardly ever held, the lower the easier, fastest near none
//  - each level makes it harder, never past capture_chance_min and max: any throw may work, none surely does
static inline float capture_chance(float health, float level, float power) {
    const float hurt = powf(1 - clampf(health, 0, 1), capture_hurt_curve);
    const float held = capture_chance_whole + (capture_chance_hurt - capture_chance_whole) * hurt;
    return clampf(power * held / (1 + capture_level_weight * float_max(0, level)), capture_chance_min, capture_chance_max);
}

// The wobbles a ball holds through from a roll of 0 to 1: all of them (zoxball_wobbles) exactly `chance` of the time;
//  a near miss breaks out later, so how long it held says how close it was
static inline byte capture_holds(float chance, float roll) {
    if (roll < chance) {
        return zoxball_wobbles;
    }
    const float missed = (roll - chance) / (1 - chance);
    return (byte) int_min(zoxball_wobbles - 1, (int) ((1 - missed) * zoxball_wobbles));
}
