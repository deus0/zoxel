// on to a ball's next stage, from its start
#define zoxball_stage(world, e, from, to) {\
    zox_remove(e, from);\
    zox_add(e, to);\
    zox_setv(e, ZoxballTime, 0);\
}

// a ball's body moves by physics (thrown, falling), or by its stage
void zoxball_physics(ecs* world, entity e, byte on) {
    zox_setv(e, Acceleration3D, float3_zero);
    zox_setv(e, Omega3D, float3_zero);
    zox_setv(e, Grounded, 0);
    if (on) {
        zox_remove(e, NoClip);
        zox_remove(e, DisableGravity);
    } else {
        zox_setv(e, Velocity3D, float3_zero);
        zox_add(e, NoClip);
        zox_add(e, DisableGravity);
    }
}

// stood up, its front turned level along a way
static inline float4 zoxball_upright(float3 way) {
    return quaternion_from_axis_angle(float3_up, atan2f(way.x, way.z));
}

// where a thrower's ball is held: its hand, or over its shoulder without one
float3 zoxball_hand(ecs* world, entity user) {
    const entity skeleton = get_skeleton(world, user);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    if (zox_valid(hand)) {
        return float3_add(zox_getv(hand, Position3D), (float3) { 0, zoxball_radius * 0.8f, 0 });
    }
    const float3 half = zox_has(user, Bounds3D) ? zox_getv(user, Bounds3D) : float3_zero;
    return float3_add(zox_getv(user, Position3D), (float3) { 0, half.y * 0.7f, 0 });
}

// a ball on a hand's palm: where, and its turn, its base on the palm and its mouth away from it, its lid's hinge up
float3 zoxball_palm(ecs* world, entity user, float4* rotation) {
    const entity skeleton = get_skeleton(world, user);
    const entity hand = zox_valid(skeleton) ? zox_get_link(world, skeleton, HandBoneLink) : 0;
    if (!zox_valid(hand) || !zox_has(hand, BoneCentre)) {
        *rotation = zox_getv(user, Rotation3D);
        return zoxball_hand(world, user);
    }
    const float4 turn = zox_getv(hand, Rotation3D);
    const float3 way = float4_rotate_float3(turn, (float3) { 0, 0, 1 });
    const float3 middle = float3_sub(zox_getv(hand, BoneCentre), zox_getv(hand, BonePosition));
    *rotation = ik_turn_to(float3_up, (float3) { 0, 0, 1 }, way, float3_down);
    return float3_add(float3_add(zox_getv(hand, Position3D), float4_rotate_float3(turn, middle)), float3_scale(way, zoxball_held * 0.5f + 0.01f));
}

// what a thrower's looking at: an npc its RaycastAim, a player a body within `assist` of its view's middle (0 none), else
//  the ground there, else as far as it throws
float3 zoxball_aim(ecs* world, entity user, float assist) {
    if (zox_has(user, RaycastAim)) {
        return zox_getv(user, RaycastAim);
    }
    const entity camera = zox_get_link(world, user, CameraLink), terrain = zox_get_link(world, user, TerrainLink);
    const float3 body = zox_getv(user, Position3D);
    float3 eye = body, way = float4_rotate_float3(zox_getv(user, Rotation3D), (float3) { 0, 0, 1 });
    if (zox_valid(camera)) {
        eye = zox_getv(camera, Position3D);
        way = float4_rotate_float3(zox_getv(camera, Rotation3D), (float3) { 0, 0, -1 });
        eye = float3_add(eye, float3_scale(way, float_max(0, float3_dot(float3_sub(body, eye), way))));   // from behind it
    }
    float3 to = float3_add(eye, float3_scale(way, zoxball_range)), normal;
    if (zox_valid(terrain)) {
        float3 ground;
        if (voxel_ground_ray(world, terrain, eye, to, &ground, &normal)) {
            to = ground;
        }
    }
    float along;
    const entity target = assist > 0 ? zoxball_sweep(world, terrain, user, eye, to, assist, &along) : 0;
    return target ? zox_getv(target, Position3D) : to;
}

// let go: from the hand in an arc to where it's aimed, turning over; its stack one less, none left there (dropped, given
//  away since) and there's no ball
//  - one with a pal in it isn't off a stack, and goes just where it's aimed (past a foe, to come out behind it)
void zoxball_throw(ecs* world, entity e, entity user, float3 from) {
    const byte carries = zox_is_linked_any(world, e, ZoxballPal);
    const entity stack = zox_get_link(world, e, ZoxballStack);
    if (carries ? !zox_valid(zox_get_link(world, e, ZoxballPal)) :
        !zox_valid(stack) || !zox_getv(stack, Quantity) || zox_get_parent(world, stack) != user)
    {
        zox_delete(e);
        return;
    }
    if (!carries) {
        item_use_one(world, stack);
    }
    const float3 aim = zoxball_aim(world, user, carries ? 0 : zoxball_aim_assist), away = float3_sub(aim, from);
    const float seconds = float_max(0.08f, float3_length(away) / zoxball_speed);
    zoxball_physics(world, e, 1);
    launch_projectile(world, e, user, zox_get_link(world, e, ProjectileSkill), ballistic_velocity(from, aim, (float3) { 0, -zoxball_gravity, 0 }, seconds));
    const entity terrain = zox_get_link(world, user, TerrainLink);
    if (zox_valid(terrain)) {
        zox_link(world, e, ZoxballWorld, terrain);
    }
    const float3 side = { away.z, 0, -away.x };
    zox_setv(e, Omega3D, float3_scale(float3_normalize(side), 14));
    zox_setv(e, Position3D, from);
    zox_setv(e, ZoxballFrom, from);
    zoxball_stage(world, e, ZoxballInHand, ZoxballFlying);
    spawn_sound_effect_at(world, sound_effect_swing, from);
}
