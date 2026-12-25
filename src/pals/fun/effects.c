// what a ball throws off, all bursts (particles3) in its kind's colour or the moment's

// sparks out every way from a point
void zoxball_sparks(ecs* world, float3 at, color c, byte count, float speed, float life) {
    const particle3_burst burst = { .position = at, .velocity = { 0, speed * 0.35f, 0 }, .spread = float3_single(speed),
        .gravity = { 0, -speed * 1.2f, 0 }, .life = life, .fallback = c, .count = count, .prefab = prefab_particle3_cube };
    spawn_particle3_burst(world, 0, &burst, (uint) zox_rand());
}

// a ring along the ground, opening
void zoxball_ring(ecs* world, float3 at, color c, byte count, float speed, float rise, float life) {
    for (byte i = 0; i < count; i++) {
        const float a = i * 2 * (float) M_PI / count;
        const entity e = spawn_particle3(world, at, float3_zero, c);
        zox_setv(e, Velocity3D, ((float3) { cosf(a) * speed, rise, sinf(a) * speed }));
        zox_setv(e, Gravity3D, float3_zero);
        zox_setv(e, DestroyInTime, life);
    }
}

// motes off a body on their way into the ball: each from somewhere on it, there in `seconds`
void zoxball_motes(ecs* world, float3 body, float3 half, float3 ball, color c, byte count, float seconds) {
    for (byte i = 0; i < count; i++) {
        const float3 from = float3_add(body, ((float3) { half.x * randf_range(-1, 1), half.y * randf_range(-1, 1), half.z * randf_range(-1, 1) }));
        const entity e = spawn_particle3(world, from, float3_zero, c);
        zox_setv(e, Velocity3D, float3_scale(float3_sub(ball, from), 1 / seconds));
        zox_setv(e, Gravity3D, float3_zero);
        zox_setv(e, DestroyInTime, seconds);
    }
}

// a line in the world over a place, what happened
void zoxball_words(ecs* world, const char* text, color c, float3 at) {
    spawn_popup3_easy(world, text, c, float3_add(at, (float3) { 0, 0.5f, 0 }), zox_popup_scale * 1.6f, 2.4f);
}

// what it's called, a player's to read, into out
const char* pal_name(ecs* world, entity pal, char* out, uint size) {
    return zox_has(pal, ZoxName) ? name_text(zox_getv(pal, ZoxName), out, size) : "it";
}
