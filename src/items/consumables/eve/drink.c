// Drinking's sips (SwingMark on a drink swing, a potion's: ItemDrink): each a gulp, a share of its ConsumeValue
//  restored, its stat's colour rising round the drinker, the liquid falling in the held jar; the first uses one up;
//  its last mark lowers it with a glassy clink, the next one full (none left: the jar left empty till it goes)
//  - the held jar's level: fun/level.c
const SoundEffect drink_gulp = { "gulp", instrument_gulp, 38, 42, 0.22f, 0.26f, 1.6f, 1.8f };
const SoundEffect drink_clink = { "glass", instrument_clink, 76, 79, 0.35f, 0.35f, 0.8f, 0.8f };
uint zox_drink_sips = 0;    // counted for tst drink_sips

// its stat's colour rising round the drinker, a ring of them (its model's colours if its stat has none)
static inline void drink_particles(ecs* world, entity user, entity item, uint seed) {
    if (!zox_has(user, Position3D)) {
        return;
    }
    const entity stat = zox_get_link(world, item, ConsumeStat);
    const byte coloured = zox_valid(stat) && zox_has(stat, ColorRGB);
    const color_rgb rgb = coloured ? zox_getv(stat, ColorRGB) : (color_rgb) { 0 };
    const float3 at = zox_getv(user, Position3D);
    const byte count = 8;
    for (byte i = 0; i < count; i++) {
        const float angle = i * 2 * M_PI / count;
        const particle3_burst rise = {
            .position = float3_add(at, (float3) { 0.4f * cosf(angle), -0.2f, 0.4f * sinf(angle) }),
            .velocity = { 0, 0.8f, 0 },
            .spread = { 0.08f, 0.25f, 0.08f },
            .gravity = { 0, 0.5f, 0 },
            .life = 1.0f,
            .fallback = { rgb.r, rgb.g, rgb.b, 255 },
            .count = 1 };
        spawn_particle3_burst(world, coloured ? 0 : zox_get_link(world, item, ModelLink), &rise, seed + i * 13);
    }
}

// mark of marks on item drunk by user (its last lowering it)
void item_sip(ecs* world, entity item, entity user, byte mark, byte marks) {
    if (mark < marks) {
        if (mark == 1) {
            if (!zox_getv(item, Quantity)) {
                return;
            }
            item_use_one(world, item);
        }
        item_restore(world, item, user, zox_getv(item, ConsumeValue) / (marks - 1));
        set_sound_source(world, spawn_sound_effect_data(world, &drink_gulp), user);
        drink_particles(world, user, item, (uint) (zox_current_time * 1000) + mark * 31);
        zox_drink_sips++;
    } else {
        set_sound_source(world, spawn_sound_effect_data(world, &drink_clink), user);
    }
    drink_level_set(world, user, item, drink_level(mark, marks, zox_getv(item, Quantity)));
}

void on_drink_sip(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(SwingMark);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(SwingMark, mark);
        const entity item = zox_getv(e, SwingAction);
        if (mark->value && zox_getv(e, SwingKind) == zox_swing_drink && zox_valid(item) && zox_has(item, ItemDrink)) {
            item_sip(world, item, zox_get_parent(world, e), mark->value, swings[zox_swing_drink].marks_count);
        }
    }
}
