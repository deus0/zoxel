// Apply a signed change to a resource and report whether its displayed whole value changed.
// Callers own the dirty notifications appropriate to discrete or continuous changes.
byte change_stat_state(ecs* world, entity stat, float delta) {
    const float max = zox_getv(stat, StatValueMax);
    StatValue* value = zox_getm(stat, StatValue);
    const int previous = (int) value->value;
    value->value = float_min(max, float_max(0, value->value + delta));
    return previous != (int) value->value;
}
