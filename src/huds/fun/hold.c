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
    zox_setv(effect, ParticleWaveNoise, 0.065f);
    zox_setv(effect, AnimationStart, zox_current_time);
    zox_setv(effect, ParticleEmitLimit, 2 * touch_ripple_dots);
    zox_setv(effect, DestroyInTime, touch_ripple_life + touch_ripple_interval + 0.1f);
    const float screen_size = hold_particles_screen_size(world, element);
    zox_setv(effect, Position2, hold_particles_position(world, element));
    zox_setv(effect, ParticleRing, hold_particles_bounds(world, element, screen_size * touch_ripple_start_ratio));
    zox_setv(effect, ParticleSize, int_max(ui_scale, (int) roundf(screen_size * touch_ripple_width_ratio)));
    zox_setv(element, HoldEffectLink, effect);
    return effect;
}

// Four curved rows of sparks sweep through the pickup point, then fan out on the far side.
static void hold_particles_star(ecs* world, entity element) {
    const float screen = hold_particles_screen_size(world, element);
    if (screen <= 0) {
        return;
    }
    const float2 rim = hold_particles_bounds(world, element, screen * 0.07f);
    const float2 center = hold_particles_position(world, element);
    const entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas));
    if (!zox_valid(canvas)) {
        return;
    }
    const int width = int_max(1, (int) roundf(screen * 0.003f));
    for (int arm = 0; arm < 4; arm++) {
        for (int bead = 0; bead < 7; bead++) {
            const float t = bead / 6.0f;
            const float angle = arm * M_PI * 0.5f + 0.18f + t * 0.65f;
            const float radius = 0.4f + 0.6f * t;
            const float2 offset = { rim.x * radius * cosf(angle), rim.y * radius * sinf(angle) };
            const float life = 0.34f + 0.12f * t;
            const color tint = { 255, (byte) (247 - 112 * t), (byte) (209 + 46 * t), 255 };
            const int2 size = int2_single(int_max(1, (int) roundf(width * (1.35f - 0.65f * t))));
            const entity spark = zox_ins(world, prefab_hold_particle2);
            zox_set_parent_non_fragment(world, spark, canvas);
            zox_setv(spark, Position2, float2_add(center, offset));
            zox_setv(spark, Velocity2D, float2_multiply_float(offset, -1 / (0.12f + t * 0.05f)));
            zox_setv(spark, LayoutSize, size);
            zox_setv(spark, TextureSize, size);
            zox_setv(spark, FillColor, tint);
            zox_setv(spark, OutlineColor, tint);
            zox_setv(spark, Color, tint);
            zox_setv(spark, Alpha, 1);
            zox_setv(spark, AnimationStart, zox_current_time);
            zox_setv(spark, FadeOutTime, life);
            zox_setv(spark, DestroyInTime, life);
        }
    }
}
