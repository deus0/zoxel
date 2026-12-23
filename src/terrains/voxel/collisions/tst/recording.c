// tst: terrain_recording, what the terrain collisions do to a fixed script of bodies, every step written down, so their
//  code can be moved or split and its results compared bit for bit
//  - the scenes: the bodies, terrains and pushes of terrain_collisions, terrain_ledges, terrain_stairs, terrain_tipping
//    and terrain_friction, and three of its own (below): in all walking into walls, stepping up, sliding into gaps, fast falls,
//    ceilings, seams, being buried, squeezed, landing on turned boxes and on a door as it swings, a skeleton's parts
//  - each scene is run with gravity along each way the frames turn it (frame.c), at 60 and at 10fps, stepping the
//    physics phase itself on one thread (zox_tst_physics_phase): no frame time, thread or system's name in it
//  - its own scenes:
//      gate: a wall with a doorway a block wide, two doors' blocks in it (zox_block_open), one switched on: a body
//          walks through the open one, one is stopped by the shut one, two come turned into the doorway (squeezed), one
//          of them Balanced; one is paused (its clock stands still)
//      models: solid moving bodies (DynamicCollider): two turned boxes bodies land on, a door swinging a quarter turn
//          about its hinge with a body stood on it, one in its way and one walking into where it was
//      bones: skeletons of a head out of their body's box, into a wall, and of a planted foot in the box and out of
//          it, up stairs
//      coarse: a chunk coarser than its terrain
//  - a step a body: a record (zox_tst_tr_record) of its place, speed, turn, spin, Grounded, its ground's grip, its
//    skeleton's easing and its foot's lift; raw, in order, to tst/terrain_collisions/terrain_recording/bodies.raw
//  - checks: the whole script run again gives the same bytes, nothing goes NaN, the script does what it says (bodies
//    land, are lifted, turned and pushed)
//  - compare with a recording from before a change (the same machine and build: -O0, tst.sh's own):
//      zox_tst_before=/path/bodies.raw bash bsh/tst.sh terrain_recording
//    fails at the first record that differs, naming its scene, body, step and field
//  - run: bash bsh/tst.sh terrain_recording
#define zox_tst_tr_most 16
#define zox_tst_tr_seconds 3.0

typedef struct {
    int scene, frame, fps, step, body;
    int grounded;
    float position[3], velocity[3], rotation[4], omega[3];
    float grip, eased[3], foot;
} zox_tst_tr_record;

typedef struct {
    const char* name;
    zox_tst_tc_solid_fun solid;
    const zox_tst_tc_body* bodies;
    int count;
    byte coarse;    // its first chunk made coarser
} zox_tst_tr_scene;

static byte zox_tst_tr_gate_solid(const int3 block) {
    if (block.y < 4) {
        return 1;
    }
    if (block.x != 8 || block.y > 7) {
        return 0;
    }
    if (block.y > 5) {
        return 1;
    }
    // a doorway at z 4 and 7, a shut door at 10, an open one at 13
    return block.z == 4 || block.z == 7 ? 0 : block.z == 10 || block.z == 13 ? 3 : 1;
}

static byte zox_tst_tr_bones_solid(const int3 block) {
    if (block.x >= 8 && block.z >= 8 && block.y == 4) {
        return 2;   // stairs, a step onto a floor of them
    }
    return block.y < 4 || (block.x == 10 && block.z < 8 && block.y < 8);
}

#define zox_tst_tr_walk { 19, 0, 0 }
#define zox_tst_tr_half { 0.2f, 0.4922f, 0.2f }
static const zox_tst_tc_body zox_tst_tr_gate[] = {
    { "open door", { 2.5f, 2.5f, 6.75f }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
    { "shut door", { 2.5f, 2.5f, 5.25f }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
    { "squeezed", { 3, 2.5f, 2.27f }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
    { "squeezed balanced", { 3, 2.5f, 3.72f }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
    { "paused", { 1, 3, 1 }, { 4, -4, 0 }, 0, { 0 }, zox_tst_tr_half },
};
static const zox_tst_tc_body zox_tst_tr_models[] = {
    { "on a turned box", { 1.5f, 4.5f, 1.5f }, { 0, 0, 0 }, 1, { 0 }, zox_tst_tr_half },
    { "on a tilted box", { 1.6f, 5, 5 }, { 0, -8, 0 }, 1, { 0 }, zox_tst_tr_half },
    { "on the door", { 4.6f, 3.9f, 3 }, { 0, 0, 0 }, 1, { 0 }, { 0.15f, 0.25f, 0.15f } },
    { "in its way", { 4.7f, 2.5f, 3.5f }, { 0, 0, 0 }, 1, { 0 }, zox_tst_tr_half },
    { "past it", { 3, 2.5f, 3 }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
};
static const zox_tst_tc_body zox_tst_tr_bones[] = {
    { "head to a wall", { 3, 2.5f, 2 }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
    { "feet up stairs", { 2.5f, 2.5f, 6 }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
    { "foot out at stairs", { 2.5f, 2.5f, 7 }, { 0, 0, 0 }, 1, zox_tst_tr_walk, zox_tst_tr_half, 1.4f },
};
static const zox_tst_tc_body zox_tst_tr_coarse[] = {
    { "coarse drop", { 2, 6, 4 }, { 0, 0, 0 } },
    { "coarse wall", { 2, 2.51f, 4 }, { 80, 0, 0 }, 1 },
};

// the scenes, the other tests' own first
#define zox_tst_tr_scenes 9
#define zox_tst_tr_scene_tipping 3
#define zox_tst_tr_scene_friction 4
#define zox_tst_tr_scene_gate 5
#define zox_tst_tr_scene_models 6
#define zox_tst_tr_scene_bones 7
static const char* const zox_tst_tr_names[zox_tst_tr_scenes] = { "collisions", "ledges", "stairs", "tipping", "friction", "gate",
    "models", "bones", "coarse" };

static zox_tst_tr_scene zox_tst_tr_scene_at(int i) {
    static zox_tst_tc_body tipping[zox_tst_tt_count];
    for (int b = 0; b < zox_tst_tt_count; b++) {
        tipping[b] = zox_tst_tt_bodies[b].body;
    }
    // terrain_collisions' own but its last two, a disabled chunk's and a moving box's
    const zox_tst_tr_scene scenes[zox_tst_tr_scenes] = {
        { zox_tst_tr_names[0], zox_tst_tc_is_solid, zox_tst_tc_bodies, zox_tst_tc_empty_disabled },
        { zox_tst_tr_names[1], zox_tst_tl_is_solid, zox_tst_tl_bodies, zox_tst_tl_count },
        { zox_tst_tr_names[2], zox_tst_ts_is_solid, zox_tst_ts_bodies, zox_tst_ts_count },
        { zox_tst_tr_names[3], zox_tst_tt_is_solid, tipping, zox_tst_tt_count },
        { zox_tst_tr_names[4], zox_tst_tf_is_solid, zox_tst_tf_bodies, 2 },
        { zox_tst_tr_names[5], zox_tst_tr_gate_solid, zox_tst_tr_gate, 5 },
        { zox_tst_tr_names[6], zox_tst_tt_is_solid, zox_tst_tr_models, 5 },
        { zox_tst_tr_names[7], zox_tst_tr_bones_solid, zox_tst_tr_bones, 3 },
        { zox_tst_tr_names[8], zox_tst_tc_is_solid, zox_tst_tr_coarse, 2, 1 },
    };
    return scenes[i];
}

// a turn given in the tests' own frame, about its axis, as the world has it (a mirrored frame turns the other way)
static float4 zox_tst_tr_turn(float3 axis, float angle) {
    const float mirror = float3_dot(float3_cross(zox_tst_tc_world((float3) { 1, 0, 0 }), zox_tst_tc_world((float3) { 0, 1, 0 })),
        zox_tst_tc_world((float3) { 0, 0, 1 }));
    return quaternion_from_axis_angle(zox_tst_tc_world(axis), angle * mirror);
}

// two doors' blocks (voxel 3), the open one's switched on in its chunk
static void zox_tst_tr_doors(ecs* world, entity terrain) {
    const entity door = zox_new();
    zox_setv(door, BlockCollider, zox_block_open);
    add_to_BlockLinks(zox_getm(zox_get_link(world, terrain, RealmLink), BlockLinks), door);
    const int length = octree_size(zox_tst_tc_depth);
    const int3 chunk_position = zox_tst_tc_world_chunk(int3_zero);
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, chunk_position);
    zox_add(chunk, ActiveOctree);
    ActiveOctree* actives = zox_getm(chunk, ActiveOctree);
    create_ActiveOctree(actives);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const int3 block = { chunk_position.x * length + x, chunk_position.y * length + y, chunk_position.z * length + z };
        const int3 local = zox_tst_tc_local_block(block);
        if (local.x == 8 && local.z == 13 && (local.y == 4 || local.y == 5)) {
            set_ActiveOctree(actives, zox_tst_tc_depth, (byte3) { x, y, z }, 1);
        }
    }
}

static entity zox_tst_tr_box(ecs* world, float3 at, float4 turn, float3 half) {
    const entity e = zox_new();
    zox_add(e, DynamicCollider);
    zox_setv(e, Position3D, zox_tst_tc_world(at));
    zox_setv(e, Rotation3D, turn);
    zox_setv(e, Bounds3D, zox_tst_tc_world_half(half));
    return e;
}

// a skeleton of a head out ahead of its body's box (the first), or a planted foot, in the box or out of it (the third)
static void zox_tst_tr_skeleton(ecs* world, entity e, byte foot) {
    const entity skeleton = spawn_skeleton(world, e);
    const float3 at = zox_tst_tc_world(foot ? (float3) { foot == 1 ? 0.05f : 0.1f, -0.4f, 0 } : (float3) { 0.15f, 0.35f, 0 });
    const float3 half = zox_tst_tc_world_half(foot ? (float3) { 0.12f, 0.08f, 0.08f } : (float3) { 0.15f, 0.12f, 0.12f });
    const entity bone = spawn_body_bone(world, prefab_bone, skeleton, skeleton, at, at, half);
    add_to_BoneLinks(zox_getm(skeleton, BoneLinks), bone);
    zox_setv(bone, BoneCentre, at);
    zox_setv(bone, Position3D, float3_add(zox_getv(e, Position3D), at));
    zox_setv(skeleton, LocalPosition3D, float3_zero);
    if (foot) {
        zox_add(skeleton, PlantFeet);
        zox_setv(bone, FootLift, 0);
        zox_setv(bone, FootPlant, float3_add(zox_getv(e, Position3D), at));
    } else {
        zox_set_link(world, skeleton, HeadBoneLink, bone);
    }
}

static void zox_tst_tr_write(ecs* world, entity e, zox_tst_tr_record* r) {
    const float3 position = zox_getv(e, Position3D), velocity = zox_getv(e, Velocity3D);
    const float4 rotation = zox_getv(e, Rotation3D);
    const float3 omega = zox_has(e, Omega3D) ? zox_getv(e, Omega3D) : float3_zero;
    memcpy(r->position, &position, sizeof(position));
    memcpy(r->velocity, &velocity, sizeof(velocity));
    memcpy(r->rotation, &rotation, sizeof(rotation));
    memcpy(r->omega, &omega, sizeof(omega));
    r->grounded = zox_getv(e, Grounded);
    r->grip = zox_has(e, GroundFriction) ? zox_getv(e, GroundFriction) : 1;
    const entity skeleton = get_skeleton(world, e);
    if (zox_valid(skeleton)) {
        const float3 eased = zox_getv(skeleton, LocalPosition3D);
        memcpy(r->eased, &eased, sizeof(eased));
        const entity bone = zox_get(skeleton, BoneLinks)->value[0];
        r->foot = zox_has(bone, FootLift) ? zox_getv(bone, FootLift) : 0;
    }
}

// one scene, one way up at one frame rate: a record a body a step, returns how many
static int zox_tst_tr_run(ecs* world, int s, int frame, int fps, zox_tst_tr_record* records) {
    zox_tst_tc_frame_index = frame;
    const zox_tst_tr_scene scene = zox_tst_tr_scene_at(s);
    const int3 chunks[] = { { 0, 0, 0 }, { -1, 0, 0 } };
    const entity terrain = zox_tst_tc_spawn_terrain(world, chunks, 2, scene.solid);
    zox_tst_tc_body bodies[zox_tst_tr_most];
    entity entities[zox_tst_tr_most];
    for (int i = 0; i < scene.count; i++) {
        bodies[i] = scene.bodies[i];
        bodies[i].grounded = 0;
        const entity e = zox_tst_tc_spawn_body(world, terrain, &bodies[i]);
        entities[i] = e;
        const byte squeezed = s == zox_tst_tr_scene_gate && (i == 2 || i == 3);
        if (s == zox_tst_tr_scene_tipping || squeezed) {
            const zox_tst_tt_body* tipped = &zox_tst_tt_bodies[squeezed ? 0 : i];
            zox_setv(e, Rotation3D, squeezed ? zox_tst_tr_turn((float3) { 0, 1, 0 }, 40 * degreesToRadians) :
                zox_tst_tr_turn(tipped->axis, tipped->angle * degreesToRadians));
            zox_setv(e, Omega3D, float3_zero);
            zox_setv(e, Alpha3D, float3_zero);
            if (squeezed ? i == 3 : tipped->balanced) {
                zox_add(e, Balanced);
            }
        }
        if (s == zox_tst_tr_scene_friction) {
            zox_setv(e, GroundFriction, 1);
            zox_setv(e, Bounce, 0.35f);
        }
        if (s == zox_tst_tr_scene_gate && i == 4) {
            zox_setv(e, ClockDelta, 0);
        }
        if (s == zox_tst_tr_scene_bones) {
            zox_tst_tr_skeleton(world, e, i);
        }
    }
    entity boxes[3] = { 0 };
    const float3 hinge = { 4.25f, 2.75f, 3 }, door_half = { 0.375f, 0.75f, 0.06f };
    if (s == zox_tst_tr_scene_models) {
        boxes[0] = zox_tst_tr_box(world, (float3) { 1.5f, 2.5f, 1.5f }, zox_tst_tr_turn((float3) { 0, 1, 0 }, 0.6f), (float3) { 0.4f, 0.5f, 0.3f });
        boxes[1] = zox_tst_tr_box(world, (float3) { 1.5f, 2.6f, 5 }, zox_tst_tr_turn((float3) { 0, 0, 1 }, 0.5f), (float3) { 0.6f, 0.3f, 0.6f });
        boxes[2] = zox_tst_tr_box(world, hinge, zox_tst_tr_turn((float3) { 0, 1, 0 }, 0), door_half);
        zox_setv(boxes[2], ColliderOffset, zox_tst_tc_world((float3) { door_half.x, 0, 0 }));
        zox_setv(boxes[2], CollisionDisabled, 0);
    }
    if (s == zox_tst_tr_scene_gate) {
        zox_tst_tr_doors(world, terrain);
    }
    if (s == zox_tst_tr_scene_friction) {
        const entity slippery = zox_new();
        zox_setv(slippery, BlockCollider, zox_block_solid);
        zox_setv(slippery, BlockFriction, zox_tst_tf_grip);
        add_to_BlockLinks(zox_getm(zox_get_link(world, terrain, RealmLink), BlockLinks), slippery);
    }
    if (scene.coarse && frame == zox_tst_tc_frame_down) {
        zox_tst_low_lod_coarsen(world, terrain);
    }
    zox_delta_time = 1.0 / fps;
    const int steps = (int) (zox_tst_tr_seconds * fps);
    int count = 0;
    for (int step = 0; step < steps; step++) {
        const float time = (float) step / fps;
        if (boxes[2]) {
            // it stands still a second, swings a quarter turn over half of one, and is let through after two
            zox_setv(boxes[2], Rotation3D, zox_tst_tr_turn((float3) { 0, 1, 0 }, -clampf((time - 1) * 2, 0, 1) * 1.5708f));
            zox_setv(boxes[2], CollisionDisabled, time > 2);
        }
        double moves_ms;
        zox_tst_physics_phase(world, &moves_ms);
        for (int i = 0; i < scene.count; i++) {
            zox_tst_tr_record* r = &records[count++];
            memset(r, 0, sizeof(*r));
            r->scene = s;
            r->frame = frame;
            r->fps = fps;
            r->step = step;
            r->body = i;
            zox_tst_tr_write(world, entities[i], r);
            zox_tst_tc_control(world, entities[i], &bodies[i], 1.0f / fps);
        }
    }
    for (int i = 0; i < scene.count; i++) {
        const entity skeleton = get_skeleton(world, entities[i]);
        if (zox_valid(skeleton)) {
            zox_delete(skeleton);
        }
        zox_delete(entities[i]);
    }
    for (int i = 0; i < 3; i++) {
        if (boxes[i]) {
            zox_delete(boxes[i]);
        }
    }
    return count;
}

// every scene, each way up, at both frame rates
static int zox_tst_tr_script(ecs* world, zox_tst_tr_record* records) {
    const double previous_dt = zox_delta_time;
    const byte previous_frame = zox_tst_tc_frame_index;
    const int rates[] = { 60, 10 };
    int count = 0;
    for (int s = 0; s < zox_tst_tr_scenes; s++) {
        for (int frame = 0; frame < 4; frame++) {
            for (int rate = 0; rate < 2; rate++) {
                count += zox_tst_tr_run(world, s, frame, rates[rate], records + count);
            }
        }
    }
    zox_tst_tc_frame_index = previous_frame;
    zox_delta_time = previous_dt;
    return count;
}

// the first record that differs between two recordings, count when none does; what differs in it
static int zox_tst_tr_differs(const zox_tst_tr_record* a, const zox_tst_tr_record* b, int count, const char** what) {
    for (int i = 0; i < count; i++) {
        if (!memcmp(&a[i], &b[i], sizeof(a[i]))) {
            continue;
        }
#define zox_tst_tr_field(f) if (memcmp(&a[i].f, &b[i].f, sizeof(a[i].f))) { *what = #f; return i; }
        zox_tst_tr_field(position)
        zox_tst_tr_field(velocity)
        zox_tst_tr_field(grounded)
        zox_tst_tr_field(rotation)
        zox_tst_tr_field(omega)
        zox_tst_tr_field(grip)
        zox_tst_tr_field(eased)
        zox_tst_tr_field(foot)
#undef zox_tst_tr_field
        *what = "script";
        return i;
    }
    return count;
}

static void zox_tst_tr_compare(const zox_tst_tr_record* now, const zox_tst_tr_record* before, int count, const char* with) {
    const char* what = "";
    const int at = zox_tst_tr_differs(now, before, count, &what);
    if (at == count) {
        zox_log("[tst] [%i] records the same as %s, bit for bit", count, with);
        return;
    }
    const zox_tst_tr_record* a = &now[at], * b = &before[at];
    zox_tst_check(0, "record [%i] of [%i] isn't %s's: its %s, scene [%s] [%s] [%i]fps body [%s] step [%i], at [%.9g %.9g %.9g] not [%.9g %.9g %.9g]",
        at, count, with, what, zox_tst_tr_names[a->scene], zox_tst_tc_frames[a->frame].name, a->fps,
        zox_tst_tr_scene_at(a->scene).bodies[a->body].label, a->step, a->position[0], a->position[1], a->position[2],
        b->position[0], b->position[1], b->position[2]);
}

static byte zox_tst_tr_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_tr_check(ecs* world) {
    const int most = 4 * (60 + 10) * (int) zox_tst_tr_seconds * zox_tst_tr_scenes * zox_tst_tr_most;
    zox_tst_tr_record* records = malloc(most * sizeof(zox_tst_tr_record));
    zox_tst_tr_record* again = malloc(most * sizeof(zox_tst_tr_record));
    const int count = zox_tst_tr_script(world, records);
    zox_tst_check(zox_tst_tr_script(world, again) == count, "the script's second run made another number of records");
    zox_tst_tr_compare(again, records, count, "the first run");

    // it does what it says: each scene's bodies stand, step up, turn and are pushed
    int broken = 0, stood[zox_tst_tr_scenes] = { 0 }, eased = 0, lifted = 0;
    for (int i = 0; i < count; i++) {
        const zox_tst_tr_record* r = &records[i];
        broken += !isfinite(r->position[0] + r->position[1] + r->position[2] + r->velocity[0] + r->velocity[1] + r->velocity[2] +
            r->rotation[0] + r->omega[0]);
        stood[r->scene] += r->grounded == ground_state_grounded;
        eased += r->eased[0] != 0 || r->eased[1] != 0 || r->eased[2] != 0;
        lifted += r->foot != 0;
        // where each ends, gravity down at 60fps, to read what the script did
        if (!r->frame && r->fps == 60 && r->step == (int) (zox_tst_tr_seconds * 60) - 1) {
            zox_log("[tst] [%s] [%s] ends at [%.3f %.3f %.3f] speed [%.2f %.2f %.2f] turn [%.2f %.2f %.2f %.2f] ground [%i]",
                zox_tst_tr_names[r->scene], zox_tst_tr_scene_at(r->scene).bodies[r->body].label, r->position[0], r->position[1],
                r->position[2], r->velocity[0], r->velocity[1], r->velocity[2], r->rotation[0], r->rotation[1], r->rotation[2],
                r->rotation[3], r->grounded);
        }
    }
    zox_tst_check(!broken, "[%i] records went NaN or infinite", broken);
    for (int s = 0; s < zox_tst_tr_scenes; s++) {
        zox_tst_check(stood[s], "[%s] no body ever stood on the ground", zox_tst_tr_names[s]);
    }
    zox_tst_check(eased, "no skeleton was eased up a step");
    zox_tst_check(lifted, "no foot was lifted onto a step");

    const char* path = zox_tst_path("bodies.raw");
    FILE* file = fopen(path, "wb");
    zox_tst_check(file && fwrite(records, sizeof(zox_tst_tr_record), count, file) == (size_t) count, "couldn't write [%s]", path);
    if (file) {
        fclose(file);
    }
    zox_log("[tst] [metric] terrain_recording: [%i] records of [%i] bytes to [%s]", count, (int) sizeof(zox_tst_tr_record), path);
    const char* before = getenv("zox_tst_before");
    if (before) {
        file = fopen(before, "rb");
        const int read = file ? (int) fread(again, sizeof(zox_tst_tr_record), most, file) : 0;
        zox_tst_check(read == count, "[%s] has [%i] records, not [%i]", before, read, count);
        if (read == count) {
            zox_tst_tr_compare(records, again, count, "the recording before");
        }
        if (file) {
            fclose(file);
        }
    }
    free(records);
    free(again);
}
