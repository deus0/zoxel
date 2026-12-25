#ifndef zox_module_universe
// manual test: handling_views, a whole character handles crates, seen from 4 angles (bones/handling)
//  - its fixture: a generated, dressed body alone in the void on gray, seen by 4 cameras, no menu or game
//  - held at its height, its own systems run by the engine's frames at a fixed step; the crates have a floor under its feet
//    (zox_tst_handling_views_land)
//  - it picks a light crate up off the floor, walks with it, stops and lets it go; then puts its hands on a heavy one and
//    pushes it along
//  - checks both hands had the light one off the floor and it went with the body, it's back on the floor after; the heavy
//    one went by its push
//  - run: bash bsh/tst.sh handling_views (--record to look at it)
#define zox_tst_handling_views_speed 1.2f
#define zox_tst_handling_views_fov 40
#define zox_tst_handling_views_cameras_count 4
static const float3 zox_tst_handling_views_spot = { 0, 1000, 0 };
static const float3 zox_tst_handling_views_from_ways[zox_tst_handling_views_cameras_count] = {
    { -1, 0.1f, 0 }, { 0, 0.15f, 1 }, { -0.7f, 0.5f, 0.7f }, { 0, 0.25f, -1 } };    // its side, ahead, ahead and above, behind
static entity zox_tst_handling_views_cameras[zox_tst_handling_views_cameras_count];
static entity zox_tst_handling_views_realm = 0, zox_tst_handling_views_character = 0;
static int zox_tst_handling_views_stage = 0, zox_tst_handling_views_frame = 0;
static entity zox_tst_handling_views_crate = 0;
static float zox_tst_handling_views_up = 0, zox_tst_handling_views_carried = 0, zox_tst_handling_views_landed = 0, zox_tst_handling_views_pushed = 0, zox_tst_handling_views_from = 0;
static byte zox_tst_handling_views_held = 0;

static void zox_tst_handling_views_spawn(ecs* world, entity character, float mass) {
    const float3 bounds = zox_getv(character, Bounds3D), at = zox_getv(character, Position3D);
    const float half = bounds.y * 0.2f;
    const float3 place = { at.x, at.y - bounds.y + half, at.z + bounds.z + half * 1.4f };
    const entity e = zox_tst_handling_views_crate = spawn_cube(world, prefab_cube, place, half * 2);
    zox_setv(e, Color, ((color) { 176, 122, 66, 255 }));
    zox_tst_loose_make(world, e, place, float3_single(half), mass * zox_getv(character, Mass));
    zox_tst_handling_views_from = place.z;
}

// how far its crate's off the floor at its feet, put on it if it's in it
static float zox_tst_handling_views_land(ecs* world, float floor) {
    const entity e = zox_tst_handling_views_crate;
    Position3D* at = zox_getm(e, Position3D);
    const obb box = obb_new(at->value, zox_getv(e, Rotation3D), zox_getv(e, Bounds3D));
    const float low = at->value.y - obb_reach(&box, float3_up) - floor;
    zox_setv(e, Grounded, low <= 0 ? ground_state_grounded : ground_state_air);
    if (low <= 0) {
        at->value.y -= low;
        Velocity3D* velocity = zox_getm(e, Velocity3D);
        velocity->value.y = fmaxf(0, velocity->value.y);
    }
    return low;
}

// all of it in view, hat to feet, with what it holds ahead of it
static void zox_tst_handling_views_look(ecs* world, entity character) {
    const float tall = zox_getv(character, Bounds3D).y;
    const float3 target = float3_add(zox_getv(character, Position3D), (float3) { 0, tall * 0.08f, tall * 0.25f });
    const float distance = tall * 1.4f / tanf(zox_tst_handling_views_fov * 0.5f * degreesToRadians);
    for (int i = 0; i < zox_tst_handling_views_cameras_count; i++) {
        const float3 position = float3_add(target, float3_scale(float3_normalize(zox_tst_handling_views_from_ways[i]), distance));
        const float4 rotation = camera_look_at(position, target);
        entity* camera = &zox_tst_handling_views_cameras[i];
        if (!*camera) {
            *camera = spawn_viewport_camera(world, main_app, position, rotation, zox_tst_handling_views_fov, viewport_grid_cell(i, 2, 2));
            zox_setv(*camera, Color, ((color) { 96, 96, 96, 255 }));
        }
        zox_setv(*camera, Position3D, position);
        zox_setv(*camera, Rotation3D, rotation);
    }
}

// held over its floor, facing ahead
static void zox_tst_handling_views_stand(ecs* world, entity character) {
    float3 position = zox_getv(character, Position3D);
    position.x = zox_tst_handling_views_spot.x;
    position.y = zox_tst_handling_views_spot.y;
    zox_setv(character, Position3D, position);
    zox_setv(character, Rotation3D, quaternion_identity);
    zox_setv(character, Grounded, ground_state_grounded);
    float3 velocity = zox_getv(character, Velocity3D);
    velocity.y = 0;
    zox_setv(character, Velocity3D, velocity);
}

static byte zox_tst_handling_views_fixture(ecs* world) {
    static int stage = 0, frames = 0;
    zox_tst_progress(stage * 100000 + ++frames);
    if (stage == 0) {
        zox_tst_waiting = "the app to spawn a realm into";
        if (!zox_valid(local_game) || !zox_valid(main_app) || !zox_has(main_app, ScreenReady)) {
            return 0;
        }
        nohud = 1;
        zox_tst_handling_views_realm = spawn_realm(world, local_game, 666);
        realm_generate_start(world, zox_tst_handling_views_realm);
        stage = 1;
        return 0;
    }
    if (stage == 1) {
        zox_tst_waiting = "the realm to generate its body parts";
        const entity realm = zox_tst_handling_views_realm;
        if (realm_generating(world, realm) || !zox_tst_shapes_find(world, realm, "chest") || !zox_tst_shapes_find(world, realm, "head")) {
            frames = 0;
            return 0;
        }
        if (frames < 60) {
            return 0;       // its gear finishes a little after
        }
        const entity e = zox_tst_handling_views_character = spawn_character3(world, prefab_character3_skeleton, realm, 0, 666, 0, 0,
            zox_tst_handling_views_spot, quaternion_identity, "handling_views");
        zox_add(e, PlayerCharacter);    // dressed as the player is
        zox_remove(e, InsideBlock);     // no terrain, nothing to aim at
        zox_delete_safe(zox_get_link(world, e, RaycasterLink));
        stage = 2;
        return 0;
    }
    zox_tst_waiting = "the body built and dressed";
    const entity character = zox_tst_handling_views_character;
    const entity skeleton = zox_valid(character) ? get_skeleton(world, character) : 0;
    if (!zox_valid(skeleton)) {
        return 0;
    }
    zox_tst_handling_views_stand(world, character);
    const entity mesh = zox_get_link(world, skeleton, ActiveMesh);
    if (zox_getv(character, BodyDirty) != zox_generate_body_end || !zox_valid(mesh) || zox_has(mesh, SkeletonMeshStale) ||
        !is_skeleton_mesh_ready(world, mesh) || zox_valid(zox_get_link(world, skeleton, PreparingMesh))) {
        frames = 0;
        return 0;
    }
    if (stage == 2) {
        const entity game_view = zox_valid(main_cameras[0]) ? zox_get_link(world, main_cameras[0], RenderTextureLink) : 0;
        if (zox_valid(game_view)) {
            zox_add(game_view, Invisible);
        }
        bone_bodies_add(world, skeleton);
        stage = 3;
    }
    zox_tst_step(1.0 / 60);
    zox_tst_handling_views_look(world, character);
    // dressed and still that long, its cameras drawing
    return frames >= 60 && zox_has(character, Mass) && zox_getv(character, Mass) > 0;
}

static byte zox_tst_handling_views_ready(ecs* world) {
    const entity character = zox_tst_handling_views_character;
    const entity skeleton = zox_valid(character) ? get_skeleton(world, character) : 0;
    if (!zox_valid(skeleton)) {
        zox_tst_check(0, "the character is gone");
        return 1;
    }
    zox_tst_handling_views_stand(world, character);
    zox_tst_handling_views_look(world, character);
    const float3 position = zox_getv(character, Position3D), velocity = zox_getv(character, Velocity3D);
    zox_tst_waiting = "the body and its crates";
    const int f = zox_tst_handling_views_frame++;
    zox_tst_progress(zox_tst_handling_views_stage * 1000 + f);
    if (!zox_tst_handling_views_stage) {
        zox_tst_handling_views_spawn(world, character, 0.15f);
        zox_tst_handling_views_stage = 1;
        zox_tst_handling_views_frame = 0;
        return 0;
    }
    const entity crate = zox_tst_handling_views_crate;
    const float up = zox_tst_handling_views_land(world, position.y - zox_getv(character, Bounds3D).y);
    byte walks = 0;
    if (zox_tst_handling_views_stage == 1) {
        if (f == 20) {
            body_hold(world, character, crate);
        }
        walks = f > 140 && f < 230;
        if (f == 250) {
            zox_tst_handling_views_held = body_holds(world, character, crate);
            zox_tst_handling_views_up = up;
            zox_tst_handling_views_carried = zox_getv(crate, Position3D).z - zox_tst_handling_views_from;
            body_let_go(world, character);
        }
        if (f == 310) {
            zox_tst_handling_views_landed = up;
            zox_delete(crate);
            zox_tst_handling_views_spawn(world, character, 1.2f);
            body_push(world, character, zox_tst_handling_views_crate);
            zox_tst_handling_views_stage = 2;
            zox_tst_handling_views_frame = 0;
            return 0;
        }
    } else {
        walks = f > 60;
        if (f == 200) {
            zox_tst_handling_views_pushed = zox_getv(crate, Position3D).z - zox_tst_handling_views_from;
            return 1;
        }
    }
    zox_setv(skeleton, WalkState, walks);
    if (walks) {
        const float behind = zox_tst_handling_views_speed - velocity.z;
        Acceleration3D* push = zox_getm(character, Acceleration3D);
        push->value.z += zox_tst_handling_views_speed * ground_friction3 + clampf(behind * 60, -19, 19);
    }
    return 0;
}

static void zox_tst_handling_views_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] handling_views: held [%i], [%.2f] off the floor, carried [%.2f], let go [%.3f] off it; pushed the heavy one [%.2f]",
        zox_tst_handling_views_held, zox_tst_handling_views_up, zox_tst_handling_views_carried, zox_tst_handling_views_landed, zox_tst_handling_views_pushed);
    zox_tst_check(zox_tst_handling_views_held && zox_tst_handling_views_up > 0.1f, "it doesn't hold the crate, [%.2f] off the floor", zox_tst_handling_views_up);
    zox_tst_check(zox_tst_handling_views_carried > 0.5f, "carried [%.2f]", zox_tst_handling_views_carried);
    zox_tst_check(zox_tst_handling_views_landed < 0.02f, "let go it's [%.3f] off the floor", zox_tst_handling_views_landed);
    zox_tst_check(zox_tst_handling_views_pushed > 0.2f, "it only pushed the heavy one [%.2f]", zox_tst_handling_views_pushed);
}

void zox_tsts_handling_views(ecs* world) {
    (void) world;
    zox_tst_add("handling_views", zox_tst_handling_views_ready, zox_tst_handling_views_check, 120);
    zox_tst_set_manual("handling_views");
    zox_tst_set_game("handling_views");
    zox_tst_set_fixture("handling_views", zox_tst_handling_views_fixture);
}

#endif
