// tst: body_sim, a body near is an active ragdoll's: its parts bodies on their joints (doc/design/physics.md Bodies)
//  - a realm of its own (zox_tst_npc_world), a villager on a brick floor in an air chunk (its chunk the nearest,
//    RenderDistance 0)
//  - near (under simulation_distance): SimulationNear, each bone Jointed with a Mass from its part's voxels, the
//    skeleton's their sum, a chest heavier than a hand; walking, its parts spin (Omega3D) after their pose
//  - the setting to 0: every body far, its bones posed again (no Jointed, no Mass); back to 2: near and weighed again
//  - a box's inertia (physics3_box_inertia): a 2m cube of 6kg, 4 about each axis
//  - run: bash bsh/tst.sh body_sim
byte zox_tst_body_sim_stage = 0;
entity zox_tst_body_sim_npc = 0;
int zox_tst_body_sim_frames = 0;
float zox_tst_body_sim_mass = 0;        // the skeleton's
float zox_tst_body_sim_parts = 0;       // its bones' summed
float zox_tst_body_sim_chest = 0;
float zox_tst_body_sim_hand = 0;
float zox_tst_body_sim_spin = 0;        // the fastest a part spun walking
int zox_tst_body_sim_bones = 0;
int zox_tst_body_sim_jointed = 0;       // near, Jointed with a Mass
int zox_tst_body_sim_far_jointed = -1;  // far, still Jointed
int zox_tst_body_sim_back = -1;         // near again, Jointed with a Mass

// how many of its bones are bodies (Jointed with a Mass)
static int zox_tst_body_sim_count(ecs* world, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    int count = 0;
    for (int i = 0; i < bones->length; i++) {
        const entity bone = bones->value[i];
        count += zox_has(bone, Jointed) && zox_has(bone, Mass);
    }
    return count;
}

static void zox_tst_body_sim_weigh(ecs* world, entity e, entity skeleton) {
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    zox_tst_body_sim_bones = bones->length;
    zox_tst_body_sim_jointed = zox_tst_body_sim_count(world, skeleton);
    zox_tst_body_sim_mass = zox_getv(skeleton, Mass);
    zox_tst_body_sim_parts = 0;
    for (int i = 0; i < bones->length; i++) {
        byte first = 1;     // an index its parent's (a part gone) is the same bone
        for (int j = 0; j < i; j++) {
            first &= bones->value[j] != bones->value[i];
        }
        zox_tst_body_sim_parts += first ? zox_getv(bones->value[i], Mass) : 0;
    }
    const entity chest = zox_get_parent(world, zox_get_link(world, skeleton, HeadBoneLink));
    const entity hand = zox_get_link(world, skeleton, HandBoneLink);
    zox_tst_body_sim_chest = zox_valid(chest) && zox_has(chest, Mass) ? zox_getv(chest, Mass) : 0;
    zox_tst_body_sim_hand = zox_valid(hand) && zox_has(hand, Mass) ? zox_getv(hand, Mass) : 0;
}

byte zox_tst_body_sim_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (zox_tst_body_sim_stage == 0) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte z = 1; z <= 14; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, 3, z } });
        }
        zox_tst_body_sim_stage = 1;
        return 0;
    }
    if (!zox_tst_body_sim_npc) {
        zox_tst_body_sim_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, terrain, 1, 0, 0,
            zox_tst_air_position(world, chunk, (float3) { 4, 5, 7 }), quaternion_identity, NULL);
        return 0;
    }
    const entity e = zox_tst_body_sim_npc;
    const entity skeleton = get_skeleton(world, e);
    if (!zox_valid(skeleton)) {
        return 0;
    }
    zox_tst_body_sim_frames++;
    if (zox_tst_body_sim_stage == 1) {
        zox_tst_waiting = "the body near and weighed";
        if (!zox_has(e, SimulationNear) || !zox_has(skeleton, Mass) || zox_getv(skeleton, Mass) <= 0) {
            return 0;
        }
        zox_tst_body_sim_weigh(world, e, skeleton);
        zox_tst_body_sim_stage = 2;
        zox_tst_body_sim_frames = 0;
        return 0;
    }
    if (zox_tst_body_sim_stage == 2) {
        // walking a second: its arms and legs swing
        zox_tst_waiting = "the body walking";
        float3 velocity = zox_getv(e, Velocity3D);
        velocity.x = 2;
        zox_setv(e, Velocity3D, velocity);
        const BoneLinks* bones = zox_get(skeleton, BoneLinks);
        for (int i = 0; i < bones->length; i++) {
            if (zox_has(bones->value[i], Omega3D)) {
                zox_tst_body_sim_spin = float_max(zox_tst_body_sim_spin, float3_length(zox_getv(bones->value[i], Omega3D)));
            }
        }
        if (zox_tst_body_sim_frames < 60) {
            return 0;
        }
        simulation_distance = 0;
        bodies_simulation_refresh(world);
        zox_tst_body_sim_stage = 3;
        zox_tst_body_sim_frames = 0;
        return 0;
    }
    if (zox_tst_body_sim_stage == 3) {
        zox_tst_waiting = "the body far";
        if (zox_has(e, SimulationNear) && zox_tst_body_sim_frames < 30) {
            return 0;
        }
        zox_tst_body_sim_far_jointed = zox_tst_body_sim_count(world, skeleton) + zox_has(e, SimulationNear);
        simulation_distance = 2;
        bodies_simulation_refresh(world);
        zox_tst_body_sim_stage = 4;
        zox_tst_body_sim_frames = 0;
        return 0;
    }
    zox_tst_waiting = "the body near again";
    zox_tst_body_sim_back = zox_tst_body_sim_count(world, skeleton);
    return zox_tst_body_sim_back == zox_tst_body_sim_bones || zox_tst_body_sim_frames > 60;
}

void zox_tst_body_sim_check(ecs* world) {
    const float3 inertia = physics3_box_inertia(6, float3_single(1));
    zox_log("[tst] body_sim: [%i] bones, [%i] bodies, mass [%.2f]kg (parts [%.2f]), chest [%.2f] hand [%.3f], spun [%.2f]",
        zox_tst_body_sim_bones, zox_tst_body_sim_jointed, zox_tst_body_sim_mass, zox_tst_body_sim_parts,
        zox_tst_body_sim_chest, zox_tst_body_sim_hand, zox_tst_body_sim_spin);
    zox_tst_check(zox_tst_body_sim_stage == 4, "stopped at stage [%i]", zox_tst_body_sim_stage);
    zox_tst_check(zox_tst_body_sim_bones > 0 && zox_tst_body_sim_jointed == zox_tst_body_sim_bones,
        "near, [%i] of [%i] bones bodies", zox_tst_body_sim_jointed, zox_tst_body_sim_bones);
    zox_tst_check(fabsf(zox_tst_body_sim_mass - zox_tst_body_sim_parts) < 0.01f * zox_tst_body_sim_mass,
        "the skeleton's mass [%f] isn't its parts' [%f]", zox_tst_body_sim_mass, zox_tst_body_sim_parts);
    zox_tst_check(zox_tst_body_sim_chest > zox_tst_body_sim_hand && zox_tst_body_sim_hand > 0,
        "the chest [%f] not heavier than a hand [%f]", zox_tst_body_sim_chest, zox_tst_body_sim_hand);
    zox_tst_check(zox_tst_body_sim_spin > 0.1f, "walking, no part spun [%f]", zox_tst_body_sim_spin);
    zox_tst_check(zox_tst_body_sim_far_jointed == 0, "far, [%i] still bodies", zox_tst_body_sim_far_jointed);
    zox_tst_check(zox_tst_body_sim_back == zox_tst_body_sim_bones, "near again, [%i] of [%i] bodies",
        zox_tst_body_sim_back, zox_tst_body_sim_bones);
    zox_tst_check(fabsf(inertia.x - 4) < 1e-4f && fabsf(inertia.y - 4) < 1e-4f && fabsf(inertia.z - 4) < 1e-4f,
        "a box's inertia [%f %f %f], not 4", inertia.x, inertia.y, inertia.z);
}

void zox_tsts_body_sim(ecs* world) {
    zox_tst_add("body_sim", zox_tst_body_sim_ready, zox_tst_body_sim_check, 60);
    zox_tst_set_setup("body_sim", NULL, 1);
}
