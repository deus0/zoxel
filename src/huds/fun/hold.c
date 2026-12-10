static entity hold_particles_pointer(ecs* world, entity element) {
    const entity pointer = zox_get_link(world, element, ZeviceLink);
    return zox_valid(pointer) && zox_has(pointer, ZevicePointerPosition) ? pointer : 0;
}

static byte hold_particles_viewport(ecs* world, entity element, CanvasViewport* viewport) {
    const entity pointer = hold_particles_pointer(world, element);
    entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas));
    if (zox_valid(pointer)) {
        const entity device = zox_get_parent(world, pointer);
        const entity player = zox_valid(device) ? zox_get_parent(world, device) : 0;
        const entity pointer_canvas = zox_valid(player) ? zox_get_link(world, player, CanvasLink) : 0;
        if (zox_valid(pointer_canvas)) {
            canvas = pointer_canvas;
        }
    }
    return get_canvas_viewport(world, canvas, viewport) && viewport->size.x > 0 && viewport->size.y > 0;
}

static float2 hold_particles_position(ecs* world, entity element) {
    const entity pointer = hold_particles_pointer(world, element);
    CanvasViewport viewport;
    if (zox_valid(pointer) && hold_particles_viewport(world, element, &viewport)) {
        const int2 at = zox_getv(pointer, ZevicePointerPosition);
        if (!int2_equals(at, int2_hidden)) {
            return (float2) {
                ((at.x - viewport.position.x) / (float) viewport.size.x - 0.5f) * viewport.aspect_ratio,
                (at.y - viewport.position.y) / (float) viewport.size.y - 0.5f
            };
        }
    }
    return zox_getv(element, Position2);
}

static float2 hold_particles_bounds(ecs* world, entity element, float radius) {
    CanvasViewport viewport;
    if (hold_particles_viewport(world, element, &viewport)) {
        return (float2) { radius * viewport.aspect_ratio / viewport.size.x, radius / viewport.size.y };
    }
    return float2_zero;
}

static float hold_particles_screen_size(ecs* world, entity element) {
    CanvasViewport viewport;
    if (hold_particles_viewport(world, element, &viewport)) {
        return fminf(viewport.size.x, viewport.size.y);
    }
    return 0;
}

static entity hold_particles_spawn(ecs* world, entity element) {
    const entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas));
    const entity effect = spawn_particle2D_emitter(world, canvas, touch_ripple_dots, float2_zero,
        (color) { 255, 180, 64, 255 }, touch_ripple_life, prefab_hold_particle2);
    zox_setv(effect, ParticleWaveInterval, touch_ripple_interval);
    zox_setv(effect, ParticleWaveNoise, 0.35f);
    zox_setv(effect, AnimationStart, zox_current_time);
    zox_setv(effect, ParticleEmitLimit, 2 * touch_ripple_dots);
    zox_setv(effect, DestroyInTime, touch_ripple_life + touch_ripple_interval + 0.1f);
    const float screen_size = hold_particles_screen_size(world, element);
    zox_setv(effect, Position2, hold_particles_position(world, element));
    zox_setv(effect, Bounds2D, hold_particles_bounds(world, element, screen_size * touch_ripple_start_ratio));
    zox_setv(effect, ParticleSize, int_max(3 * ui_scale, (int) roundf(screen_size * touch_ripple_width_ratio)));
    zox_setv(element, HoldEffectLink, effect);
    return effect;
}
