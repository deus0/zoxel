// tst: ghost_body, the realm's ghost (doc/design/ghosts.md, fun/ghost.c): a humanoid with no legs, see through,
//  streaming particles off its hips, floating over the ground
//  - its kind (realm_ghost_kind) spawned over a brick floor in an air chunk (its top y 4), held over its middle
//  - once hovering steadily: no leg bones (ThighBone), its kind's see through material (a TransparentMaterial, Alpha under 1), its
//    streamer (a child) letting particles out, and its bottom ghost_hover over the floor (within 0.1m), still
//  - run: bash bsh/tst.sh ghost_body
byte zox_tst_ghost_stage = 0;
entity zox_tst_ghost = 0;
byte zox_tst_ghost_steady = 0;
int zox_tst_ghost_thighs = -1;
float zox_tst_ghost_alpha = 1;
byte zox_tst_ghost_streams = 0;
float zox_tst_ghost_gap = -1;       // its bottom over the floor (metres)
float zox_tst_ghost_rising = 1;     // its speed up or down (metres a second)

byte zox_tst_ghost_body_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    if (zox_tst_ghost_stage == 0) {
        const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 1; x <= 14; x++) for (byte z = 1; z <= 14; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = bricks, .position = (byte3) { x, 3, z } });
        }
        zox_tst_ghost_stage = 1;
        return 0;
    }
    zox_tst_waiting = "the realm's ghost kind";
    const entity kind = realm_ghost_kind(world, realm);
    if (!zox_valid(kind)) {
        return 0;
    }
    if (!zox_tst_ghost) {
        zox_tst_ghost = spawn_character3_npc(world, kind, realm, terrain, 1, 0, 0,
            zox_tst_air_position(world, chunk, (float3) { 7, 6, 7 }), quaternion_identity, NULL);
        return 0;
    }
    const entity e = zox_tst_ghost;
    const entity skeleton = get_skeleton(world, e);
    if (zox_tst_ghost_stage == 1) {
        zox_tst_waiting = "the ghost's body";
        if (!zox_valid(skeleton) || !zox_has(skeleton, BoneLinks) || !zox_get(skeleton, BoneLinks)->length) {
            return 0;
        }
        zox_tst_ghost_stage = 2;
        return 0;
    }
    Position3D* position = zox_getm(e, Position3D);  // kept over the floor's middle, not wandering off it
    const float3 middle = zox_tst_air_position(world, chunk, (float3) { 7, 6, 7 });
    position->value.x = middle.x;
    position->value.z = middle.z;
    const float scale = zox_getv(terrain, BlockScale);
    const float floor = (zox_getv(chunk, ChunkPosition).y * octree_size(zox_getv(terrain, NodeDepth)) + 4) * scale;
    zox_tst_ghost_gap = position->value.y - zox_getv(e, Bounds3D).y - floor;
    zox_tst_ghost_rising = zox_getv(e, Velocity3D).y;
    static char waiting[128];
    snprintf(waiting, sizeof(waiting), "steady hover at [%.3f] m, currently [%.3f] m at [%.3f] m/s",
        ghost_hover, zox_tst_ghost_gap, zox_tst_ghost_rising);
    zox_tst_waiting = waiting;
    const byte hovering = fabsf(zox_tst_ghost_gap - ghost_hover) < 0.1f && fabsf(zox_tst_ghost_rising) < 0.05f;
    zox_tst_ghost_steady = hovering ? zox_tst_ghost_steady + 1 : 0;
    if (zox_tst_ghost_steady < 3) {
        return 0;
    }
    zox_tst_ghost_thighs = 0;
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    for (int i = 0; i < bones->length; i++) {
        zox_tst_ghost_thighs += zox_valid(bones->value[i]) && zox_has(bones->value[i], ThighBone);
    }
    const entity material = zox_get_link(world, e, MaterialLink);
    zox_tst_ghost_alpha = zox_valid(material) && zox_has(material, TransparentMaterial) ? zox_getv(material, Alpha) : 1;
    const entity streamer = get_particle3_streamer(world, e);
    zox_tst_ghost_streams = zox_valid(streamer) && zox_getv(streamer, ParticleEmitRate) > 0;
    return 1;
}

void zox_tst_ghost_body_check(ecs* world) {
    zox_log("[tst] ghost_body: thighs [%i], alpha [%.2f], streams [%i], over the floor [%.3f] (want [%.3f]), rising [%.3f]",
        zox_tst_ghost_thighs, zox_tst_ghost_alpha, zox_tst_ghost_streams, zox_tst_ghost_gap, ghost_hover, zox_tst_ghost_rising);
    zox_tst_check(zox_tst_ghost_thighs == 0, "the ghost has legs [%i]", zox_tst_ghost_thighs);
    zox_tst_check(zox_tst_ghost_alpha < 1, "the ghost isn't see through");
    zox_tst_check(zox_tst_ghost_streams, "the ghost has no particles streaming off it");
    zox_tst_check(fabsf(zox_tst_ghost_gap - ghost_hover) < 0.1f, "the ghost isn't floating: [%f] over the floor", zox_tst_ghost_gap);
    zox_tst_check(fabsf(zox_tst_ghost_rising) < 0.05f, "the ghost isn't floating still [%f]", zox_tst_ghost_rising);
}
