// out of its ball beside its owner, and back in it

// somewhere to stand near a point: the ground under it, a body's half height up, the point itself if there's none
static float3 pal_ground(ecs* world, entity terrain, float3 at, float half) {
    float3 point, normal;
    if (zox_valid(terrain) && voxel_ground_ray(world, terrain, float3_add(at, (float3) { 0, 1, 0 }),
        float3_add(at, (float3) { 0, -4, 0 }), &point, &normal) && normal.y > 0.5f)
    {
        return (float3) { at.x, point.y + half + 0.02f, at.z };
    }
    return at;
}

// its place by its owner, fanned out behind them by its order so they don't stand in each other or in the way
float3 pal_place(ecs* world, entity character, entity pal) {
    uint before = 0;
    const uint order = zox_getv(pal, PalOrder);
    const entity owner = zox_get_link(world, pal, PalOwner);
    zox_each_linked(world, PalOwner, owner, other) {
        before += zox_has(other, PalSummoned) && zox_getv(other, PalOrder) < order;
    }
    const float side = before & 1 ? -1 : 1, row = before / 2;
    const float angle = (float) M_PI - side * (0.75f - 0.5f * (before / 2 & 1));
    const float away = pal_follow_distance + 0.7f * row;
    const float3 by = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { sinf(angle) * away, 0, cosf(angle) * away });
    return float3_add(zox_getv(character, Position3D), by);
}

// a clear place to come out at: ahead of its owner, else beside or behind; whether there's any
static byte pal_clear_spot(ecs* world, entity character, entity pal, float3* spot) {
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float3 at = zox_getv(character, Position3D);
    const float half = zox_has(pal, Bounds3D) ? zox_getv(pal, Bounds3D).y : 0.3f;
    const float turns[] = { 0, 0.8f, -0.8f, 1.6f, -1.6f, 2.6f, -2.6f };
    const uint shift = zox_getv(pal, PalOrder);
    for (uint i = 0; i < 7; i++) {
        const float a = turns[i < 5 ? (i + shift) % 5 : i];
        const float3 way = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { sinf(a), 0, cosf(a) });
        const float3 to = float3_add(at, float3_scale(way, pal_out_distance));
        float3 point, normal;
        if (zox_valid(terrain) && voxel_ground_ray(world, terrain, at, float3_add(to, float3_scale(way, 0.3f)), &point, &normal)) {
            continue;       // a wall's in the way
        }
        *spot = pal_ground(world, terrain, to, half);
        return 1;
    }
    return 0;
}

// why a pal can't come out, a player's to read, NULL if it can; its ball in the air aside
static const char* pal_out_refusal(ecs* world, entity owner, entity pal) {
    if (!zox_valid(pal) || !zox_valid(owner) || zox_get_link(world, pal, PalOwner) != owner) {
        return "That's not your pal";
    }
    if (zox_has(pal, PalSummoned)) {
        return "Already out";
    }
    if (zox_has(pal, PalRecalled) || zox_has(pal, PalCaptive)) {
        return "Not yet";
    }
    byte lying = 0;
    zox_each_linked(world, ZoxballCaptive, pal, ball) {
        lying = 1;
    }
    if (lying) {
        return "Its ball isn't picked up";
    }
    const entity character = pal_owner_character(world, owner);
    if (!character || zox_has(character, Dead)) {
        return "Not now";
    }
    if (pal_rest_left(world, pal) > 0) {
        return "It's still resting";
    }
    return pals_out(world, owner) >= pal_limit_of(world, owner) ? "Too many are out" : NULL;
}

const char* pal_summon_refusal(ecs* world, entity owner, entity pal) {
    byte thrown = 0;
    if (zox_valid(pal)) {
        zox_each_linked(world, ZoxballPal, pal, ball) {
            thrown = 1;
        }
    }
    return thrown ? "On its way" : pal_out_refusal(world, owner, pal);
}

// rested in its ball: a part of its health back a second it was in, half of it at least after fainting
static void pal_rest(ecs* world, entity pal) {
    const entity health = pal_health(world, pal);
    if (!zox_valid(health)) {
        return;
    }
    const float most = zox_getv(health, StatValueMax), now = zox_getv(health, StatValue);
    const float in = zox_has(pal, PalStoredAt) ? (float) (zox_current_time - zox_getv(pal, PalStoredAt)) : 0;
    float value = now <= 0 ? most * 0.5f : now;
    value = float_min(most, value + most * pal_rest_rate * in);
    if (value != now) {
        zox_setv(health, StatValue, value);
        zox_add(health, DataDirty);
    }
    zox_remove(pal, Fainted);
}

static void pal_come_out(ecs* world, entity character, entity pal, float3 from, float3 spot) {
    pal_rest(world, pal);
    zox_add(pal, PalSummoned);
    zox_link(world, pal, AllyLink, character);
    pal_bring_out(world, pal, from, spot);
    zoxball_sparks(world, from, pal_ball_color(world, pal), 14, 2, 0.4f);
    spawn_sound_effect_data_at(world, &zoxball_sound_open, from);
}

// out it comes, thrown out of its owner's hand to a clear spot near them: the same character, as it was put away
const char* pal_summon(ecs* world, entity owner, entity pal) {
    const char* why = pal_summon_refusal(world, owner, pal);
    if (why) {
        return why;
    }
    const entity character = pal_owner_character(world, owner);
    float3 spot;
    if (!pal_clear_spot(world, character, pal, &spot)) {
        return "No room for it here";
    }
    pal_come_out(world, character, pal, zoxball_hand(world, character), spot);
    return NULL;
}

// out of its ball where that lies, to fight who it hit on its way there (0 no one); why not, or NULL
const char* pal_summon_at(ecs* world, entity owner, entity pal, float3 at, entity foe) {
    const char* why = pal_out_refusal(world, owner, pal);
    if (why) {
        return why;
    }
    const entity character = pal_owner_character(world, owner);
    const float half = zox_has(pal, Bounds3D) ? zox_getv(pal, Bounds3D).y : 0.3f;
    pal_come_out(world, character, pal, at, pal_ground(world, zox_get_link(world, character, TerrainLink), at, half));
    if (zox_valid(foe)) {
        zox_set_link(world, pal, AttackerLink, foe);    // its own to fight from when it lands (sys/guard.c)
    }
    return NULL;
}

// back in: drawn to its owner's hand (sys/recall.c), then put away
void pal_dismiss(ecs* world, entity pal) {
    if (!zox_valid(pal) || !zox_has(pal, PalSummoned)) {
        return;
    }
    zox_remove(pal, PalSummoned);
    if (zox_has(pal, PalReleased)) {
        zox_remove(pal, PalReleased);       // on its way out still
    }
    pal_hold(world, pal);
    pal_leave_combat(world, pal);
    zox_setv(pal, PalFrom, zox_getv(pal, Position3D));
    zox_setv(pal, PalRecalled, 0);
    spawn_sound_effect_data_at(world, &zoxball_sound_draw, zox_getv(pal, Position3D));
}

// a pal toggled: in if it's out, else out; why not, or NULL
const char* pal_toggle(ecs* world, entity owner, entity pal) {
    if (zox_valid(pal) && zox_has(pal, PalSummoned)) {
        pal_dismiss(world, pal);
        return NULL;
    }
    return pal_summon(world, owner, pal);
}

// all of them in if any's out, else out as many as it can have, in the order they were caught; how many came out or in
uint pals_call(ecs* world, entity owner) {
    entity_array_d* pals = pals_collect(world, owner);
    const byte any = pals_out(world, owner) > 0;
    const uint limit = pal_limit_of(world, owner);
    uint count = 0;
    for (size_t i = 0; i < pals->size && (any || count < limit); i++) {
        if (any) {
            count += zox_has(pals->data[i], PalSummoned);
            pal_dismiss(world, pals->data[i]);
        } else {
            count += !pal_summon(world, owner, pals->data[i]);
        }
    }
    dispose_entity_array_d(pals);
    return count;
}
